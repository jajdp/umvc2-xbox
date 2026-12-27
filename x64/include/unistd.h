#ifndef UNISTD32_H
#define UNISTD32_H
#include <sys/types.h>
#define F_OK 0
#define X_OK 1
#define W_OK 2
#define R_OK 4
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#define _SC_NPROCESSORS_ONLN 84
#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif
int close(int fd);
ssize_t read(int fd, void* p, size_t n);
ssize_t write(int fd, const void* p, size_t n);
off_t lseek(int fd, off_t at, int from);
int fsync(int fd);
int access(const char* path, int mode);
int unlink(const char* path);
int rmdir(const char* path);
int isatty(int fd);
pid_t getpid(void);
long sysconf(int what);
int usleep(unsigned us);
char* getcwd(char* p, size_t n);
void _exit(int code) __attribute__((noreturn));
#endif
