#pragma once
// Who uses the Spark: the model behind the "users" and "top" console lines.
//
// The agent forwards them from a usage file on the Spark (protocol v3, see
// docs/protocol.md); a firmware that reads protocol 2 never gets them.
//
//   users <running> <tok_s> <last_name> <last_age_s> [<name>:<pct>:<active> ...]
//       running     requests the inference server is working on now
//       tok_s       tokens per second it generates now
//       last_name   who sent the most recent request; last_age_s: how long ago
//       name:pct:active   up to USAGE_LIVE_MAX rows, busiest first: share of the
//                   tokens in the last minutes (0-100), 1 if a request ended
//                   within the last minute
//   top <m|a> <label> [<name>:<ktok> ...]
//       m: this month, a: all time; label: where "all time" starts ("15.09.2026",
//       "-" for none); up to USAGE_TOP_MAX rows, thousands of tokens, largest first
//
// Any number may be "-" (unknown). A name is 1-16 characters of [A-Za-z0-9._-];
// "_" stands for a space.
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define USAGE_NAME_MAX  16
#define USAGE_LIVE_MAX  5
#define USAGE_TOP_MAX   3
#define USAGE_LABEL_MAX 15
#define USAGE_STALE_MS  90000          // no usage line for this long: the screens say so

typedef struct {
    char    name[USAGE_NAME_MAX + 1];  // "_" already turned into " "
    int32_t val;                       // live: percent; top: thousands of tokens
    bool    active;                    // live only
} usage_row_t;

typedef struct {
    bool        valid;
    uint32_t    fed_ms;
    int32_t     running, tok_s;        // or SPARK_UNKNOWN
    char        last_name[USAGE_NAME_MAX + 1];   // "" if unknown
    int32_t     last_age_s;            // or SPARK_UNKNOWN
    int         n;
    usage_row_t rows[USAGE_LIVE_MAX];
} usage_live_t;

typedef struct {
    bool        valid;
    uint32_t    fed_ms;
    char        label[USAGE_LABEL_MAX + 1];
    int         n;
    usage_row_t rows[USAGE_TOP_MAX];
} usage_top_t;

// written only under display_lock()
extern usage_live_t g_live;
extern usage_top_t  g_top_month, g_top_all;

// Parse a tokenized line (argv[0] "users" or "top") and, if well-formed, commit it.
// 0 on success; else *why names what's wrong and nothing changes. Caller holds the lock.
int usage_apply_users(int argc, char **argv, const char **why);
int usage_apply_top(int argc, char **argv, const char **why);

// true if the data is there and younger than USAGE_STALE_MS
bool usage_fresh(uint32_t fed_ms, bool valid);

// Synthetic data for bench QA (screenshots of the usage screens).
void usage_demo(void);

#ifdef __cplusplus
}
#endif
