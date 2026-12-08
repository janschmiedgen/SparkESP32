// Parser for the "users" and "top" lines (protocol v3, usage.h).
#include "usage.h"
#include "spark_data.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

usage_live_t g_live = { .running = SPARK_UNKNOWN, .tok_s = SPARK_UNKNOWN, .last_age_s = SPARK_UNKNOWN };
usage_top_t  g_top_month, g_top_all;

bool usage_fresh(uint32_t fed_ms, bool valid)
{
    return valid && spark_now_ms() - fed_ms < USAGE_STALE_MS;   // wrap-safe
}

// a whole token that is a number in [lo, hi], or "-" for unknown
static bool num(const char *tok, int32_t lo, int32_t hi, int32_t *out)
{
    if (!strcmp(tok, "-")) { *out = SPARK_UNKNOWN; return true; }
    char *end;
    errno = 0;
    long v = strtol(tok, &end, 10);
    if (errno || end == tok || *end || v < lo || v > hi) return false;
    *out = (int32_t)v;
    return true;
}

// 1-16 of [A-Za-z0-9._-], copied with "_" as a space; len bytes of tok only
static bool name(const char *tok, size_t len, char out[USAGE_NAME_MAX + 1])
{
    if (len < 1 || len > USAGE_NAME_MAX) return false;
    for (size_t i = 0; i < len; i++) {
        char c = tok[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                  c == '.' || c == '_' || c == '-';
        if (!ok) return false;
        out[i] = c == '_' ? ' ' : c;
    }
    out[len] = '\0';
    return true;
}

// "<name>:<v>[:<flag>]": the parts split at ':' into a scratch copy
static int split(const char *tok, char buf[48], char **parts, int max)
{
    if (strlen(tok) >= 48) return 0;
    strcpy(buf, tok);
    int n = 0;
    for (char *p = buf; n < max;) {
        parts[n++] = p;
        char *c = strchr(p, ':');
        if (!c) break;
        *c = '\0';
        p = c + 1;
    }
    return n;
}

int usage_apply_users(int argc, char **argv, const char **why)
{
    usage_live_t u = {0};
    if (argc < 5 || argc > 5 + USAGE_LIVE_MAX || strcmp(argv[0], "users")) { *why = "fields"; return -1; }
    if (!num(argv[1], 0, 100000, &u.running))  { *why = "running"; return -1; }
    if (!num(argv[2], 0, 10000000, &u.tok_s))  { *why = "tok_s";   return -1; }
    if (strcmp(argv[3], "-") && !name(argv[3], strlen(argv[3]), u.last_name)) { *why = "last_name"; return -1; }
    if (!num(argv[4], 0, INT32_MAX, &u.last_age_s)) { *why = "last_age"; return -1; }
    for (int i = 5; i < argc; i++) {
        char buf[48], *p[3];
        int32_t pct, act;
        if (split(argv[i], buf, p, 3) != 3 || !name(p[0], strlen(p[0]), u.rows[u.n].name) ||
            !num(p[1], 0, 100, &pct) || pct == SPARK_UNKNOWN || !num(p[2], 0, 1, &act) || act == SPARK_UNKNOWN) {
            *why = "row";
            return -1;
        }
        u.rows[u.n].val = pct;
        u.rows[u.n].active = act == 1;
        u.n++;
    }
    u.valid = true;
    u.fed_ms = spark_now_ms();
    g_live = u;
    return 0;
}

int usage_apply_top(int argc, char **argv, const char **why)
{
    usage_top_t t = {0};
    if (argc < 3 || argc > 3 + USAGE_TOP_MAX || strcmp(argv[0], "top")) { *why = "fields"; return -1; }
    usage_top_t *dst = !strcmp(argv[1], "m") ? &g_top_month : !strcmp(argv[1], "a") ? &g_top_all : NULL;
    if (!dst) { *why = "kind"; return -1; }
    if (strlen(argv[2]) > USAGE_LABEL_MAX) { *why = "label"; return -1; }
    if (strcmp(argv[2], "-")) {
        for (const char *c = argv[2]; *c; c++)
            if (!((*c >= '0' && *c <= '9') || *c == '.' || *c == '-' || *c == '/')) { *why = "label"; return -1; }
        strcpy(t.label, argv[2]);
    }
    for (int i = 3; i < argc; i++) {
        char buf[48], *p[2];
        int32_t k;
        if (split(argv[i], buf, p, 2) != 2 || !name(p[0], strlen(p[0]), t.rows[t.n].name) ||
            !num(p[1], 0, INT32_MAX, &k) || k == SPARK_UNKNOWN) {
            *why = "row";
            return -1;
        }
        t.rows[t.n++].val = k;
    }
    t.valid = true;
    t.fed_ms = spark_now_ms();
    *dst = t;
    return 0;
}

void usage_demo(void)
{
    static const usage_row_t live[] = {
        {"hermes-ada", 62, true}, {"hermes-runkel", 30, true}, {"sd", 8, false},
    };
    static const usage_row_t month[] = { {"sl", 48200, false}, {"hermes-ada", 34100, false}, {"hermes-runkel", 18000, false} };
    static const usage_row_t all[]   = { {"sl", 361109, false}, {"hermes-ada", 225130, false}, {"hermes-runkel", 116435, false} };
    g_live = (usage_live_t){ .valid = true, .fed_ms = spark_now_ms(), .running = 2, .tok_s = 41,
                             .last_name = "hermes-ada", .last_age_s = 4, .n = 3 };
    memcpy(g_live.rows, live, sizeof(live));
    g_top_month = (usage_top_t){ .valid = true, .fed_ms = spark_now_ms(), .label = "", .n = 3 };
    memcpy(g_top_month.rows, month, sizeof(month));
    g_top_all = (usage_top_t){ .valid = true, .fed_ms = spark_now_ms(), .label = "15.09.2026", .n = 3 };
    memcpy(g_top_all.rows, all, sizeof(all));
}
