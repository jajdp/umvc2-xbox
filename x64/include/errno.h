#ifndef ERRNO32_H
#define ERRNO32_H
extern int errno32;
#define errno errno32
#define EPERM 1
#define ENOENT 2
#define EINTR 4
#define EIO 5
#define ENXIO 6
#define EBADF 9
#define EAGAIN 11
#define ENOMEM 12
#define EACCES 13
#define EBUSY 16
#define EEXIST 17
#define EXDEV 18
#define ENOTDIR 20
#define EISDIR 21
#define EINVAL 22
#define EMFILE 24
#define EFBIG 27
#define ENOSPC 28
#define EROFS 30
#define EPIPE 32
#define ERANGE 34
#define ENAMETOOLONG 38
#define EDEADLK 36
#define ENOSYS 40
#define ENOTEMPTY 41
#define ELOOP 114
#define ENOTSUP 129
#define EOPNOTSUPP 130
#define ETIMEDOUT 138
#define EWOULDBLOCK EAGAIN
#endif
