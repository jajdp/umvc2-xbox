#ifndef SETJMP32_H
#define SETJMP32_H
typedef unsigned long long jmp_buf[8];      /* rbx, rbp, r12 to r15, rsp and the return */
int setjmp(jmp_buf b) __attribute__((returns_twice));
void longjmp(jmp_buf b, int v) __attribute__((noreturn));
#endif
