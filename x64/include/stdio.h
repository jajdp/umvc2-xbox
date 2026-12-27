#ifndef STDIO32_H
#define STDIO32_H
#include <features32.h>
#include <stdarg.h>
typedef struct FILE32 FILE;
typedef long long fpos_t;
extern FILE* stdin32;
extern FILE* stdout32;
extern FILE* stderr32;
#define stdin stdin32
#define stdout stdout32
#define stderr stderr32
#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#define _IOFBF 0
#define _IOLBF 1
#define _IONBF 2
#define BUFSIZ 4096
#define FILENAME_MAX 4096
FILE* fopen(const char* path, const char* mode);
FILE* fdopen(int fd, const char* mode);
FILE* freopen(const char* path, const char* mode, FILE* f);
FILE* tmpfile(void);
int fclose(FILE* f);
size_t fread(void* p, size_t size, size_t n, FILE* f);
size_t fwrite(const void* p, size_t size, size_t n, FILE* f);
int fseek(FILE* f, long at, int from);
int fseeko(FILE* f, long long at, int from);
long ftell(FILE* f);
long long ftello(FILE* f);
void rewind(FILE* f);
int fflush(FILE* f);
int feof(FILE* f);
int ferror(FILE* f);
void clearerr(FILE* f);
int fileno(FILE* f);
int setvbuf(FILE* f, char* buf, int mode, size_t size);
int fgetc(FILE* f);
int getc(FILE* f);
int ungetc(int c, FILE* f);
char* fgets(char* s, int n, FILE* f);
int fputc(int c, FILE* f);
int putc(int c, FILE* f);
int putchar(int c);
int fputs(const char* s, FILE* f);
int puts(const char* s);
void perror(const char* s);
int remove(const char* path);
int rename(const char* from, const char* to);
int printf(const char* fmt, ...) __attribute__((format(gnu_printf, 1, 2)));
int fprintf(FILE* f, const char* fmt, ...) __attribute__((format(gnu_printf, 2, 3)));
int sprintf(char* s, const char* fmt, ...) __attribute__((format(gnu_printf, 2, 3)));
int snprintf(char* s, size_t n, const char* fmt, ...) __attribute__((format(gnu_printf, 3, 4)));
int vprintf(const char* fmt, va_list ap);
int vfprintf(FILE* f, const char* fmt, va_list ap);
int vsprintf(char* s, const char* fmt, va_list ap);
int vsnprintf(char* s, size_t n, const char* fmt, va_list ap);
int sscanf(const char* s, const char* fmt, ...) __attribute__((format(gnu_scanf, 2, 3)));
int fscanf(FILE* f, const char* fmt, ...) __attribute__((format(gnu_scanf, 2, 3)));
#endif
