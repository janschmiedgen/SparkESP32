// Host tests for the usage lines (firmware/main/usage.c, protocol v3).
// Built and run by `make check` with the system C compiler; no ESP-IDF needed.
#include <stdio.h>
#include <string.h>

#include "spark_data.h"
#include "usage.h"

int64_t g_fake_us;
static int failures, total;

#define CHECK(cond, ...) do { total++; if (!(cond)) { failures++; \
    printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int apply(const char *text, const char **why)
{
    char buf[512], *argv[16];
    int n = 0;
    snprintf(buf, sizeof buf, "%s", text);
    for (char *t = strtok(buf, " "); t && n < 16; t = strtok(NULL, " ")) argv[n++] = t;
    return !strcmp(argv[0], "users") ? usage_apply_users(n, argv, why) : usage_apply_top(n, argv, why);
}

static void accepts(const char *line)
{
    const char *why = NULL;
    CHECK(apply(line, &why) == 0, "rejected (%s): %s", why ? why : "?", line);
}

static void rejects(const char *line)
{
    usage_live_t live = g_live;
    usage_top_t m = g_top_month, a = g_top_all;
    const char *why = NULL;
    CHECK(apply(line, &why) != 0, "accepted: %s", line);
    CHECK(!memcmp(&live, &g_live, sizeof live) && !memcmp(&m, &g_top_month, sizeof m) &&
          !memcmp(&a, &g_top_all, sizeof a), "a rejected line changed the model: %s", line);
}

int main(void)
{
    g_fake_us = 1000000;
    accepts("users 2 41 hermes-ada 4 hermes-ada:62:1 Jan_S.:30:1 sd:8:0");
    CHECK(g_live.valid && g_live.running == 2 && g_live.tok_s == 41 && g_live.last_age_s == 4, "live header");
    CHECK(g_live.n == 3 && !strcmp(g_live.rows[1].name, "Jan S.") && g_live.rows[1].val == 30 &&
          g_live.rows[1].active && !g_live.rows[2].active, "live rows");
    CHECK(usage_fresh(g_live.fed_ms, g_live.valid), "fresh after a line");
    g_fake_us += (int64_t)USAGE_STALE_MS * 1000 + 1000;
    CHECK(!usage_fresh(g_live.fed_ms, g_live.valid), "stale after USAGE_STALE_MS");

    accepts("users - - - -");
    CHECK(g_live.n == 0 && g_live.running == SPARK_UNKNOWN && !g_live.last_name[0], "unknowns");
    accepts("top m - sl:48200 hermes-ada:34100 hermes-runkel:18000");
    CHECK(g_top_month.n == 3 && g_top_month.rows[0].val == 48200 && !g_top_month.label[0], "month");
    accepts("top a 15.09.2026 sl:361109");
    CHECK(g_top_all.n == 1 && !strcmp(g_top_all.label, "15.09.2026"), "all time");

    rejects("users 2 41 ada 4 ada:101:1");                 // over 100 %
    rejects("users 2 41 ada 4 ada:50");                    // no active flag
    rejects("users 2 41 ada 4 ada:50:2");
    rejects("users 2 41 a;b 4");                           // not a name
    rejects("users 2 41 ada 4 a:1:1 b:1:1 c:1:1 d:1:1 e:1:1 f:1:1");   // more rows than fit
    rejects("users 2 41 ada");                             // too few fields
    rejects("users 2 41 ada 4 abcdefghijklmnopq:1:1");     // name over 16
    rejects("top x - a:1");                                // kind
    rejects("top m - a:1 b:2 c:3 d:4");                    // more rows than fit
    rejects("top a 2026-09-15T00:00 a:1");                 // label characters
    rejects("top m - a:-5");

    printf("%d/%d usage checks passed\n", total - failures, total);
    return failures != 0;
}
