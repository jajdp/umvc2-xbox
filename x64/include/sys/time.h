#ifndef SYS_TIME32_H
#define SYS_TIME32_H
#include <sys/types.h>
struct timeval {
    time_t tv_sec;
    long tv_usec;
};
#endif
