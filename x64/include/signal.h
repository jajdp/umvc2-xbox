#ifndef SIGNAL32_H
#define SIGNAL32_H
#include <sys/types.h>
typedef int sig_atomic_t;
typedef unsigned long long sigset_t;
#define SIGINT 2
#define SIGILL 4
#define SIGABRT 6
#define SIGBUS 7
#define SIGFPE 8
#define SIGKILL 9
#define SIGSEGV 11
#define SIGPIPE 13
#define SIGTERM 15
#define SIG_DFL ((void (*)(int))0)
#define SIG_IGN ((void (*)(int))1)
#define SIG_ERR ((void (*)(int))-1)
void (*signal(int sig, void (*fn)(int)))(int);
int raise(int sig);
#endif
