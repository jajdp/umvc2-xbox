#ifndef TIME32_H
#define TIME32_H
#include <features32.h>
typedef long long time_t;
typedef long clock_t;
typedef int clockid_t;
#define CLOCKS_PER_SEC 1000L     /* as Windows */
#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1
#define CLOCK_PROCESS_CPUTIME_ID 2
#define CLOCK_THREAD_CPUTIME_ID 3
struct timespec {
    time_t tv_sec;
    long tv_nsec;
};
struct tm {
    int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst;
};
time_t time(time_t* t);
struct tm* localtime(const time_t* t);
struct tm* gmtime(const time_t* t);
struct tm* localtime_r(const time_t* t, struct tm* tm);
struct tm* gmtime_r(const time_t* t, struct tm* tm);
time_t mktime(struct tm* tm);
size_t strftime(char* s, size_t n, const char* fmt, const struct tm* tm);
clock_t clock(void);
int clock_gettime(clockid_t id, struct timespec* t);
int nanosleep(const struct timespec* t, struct timespec* left);
#endif
