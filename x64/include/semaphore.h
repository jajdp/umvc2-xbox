#ifndef SEMAPHORE32_H
#define SEMAPHORE32_H
#include <sys/types.h>
typedef struct { unsigned long long handle; } sem_t;
int sem_init(sem_t* s, int shared, unsigned value);
int sem_destroy(sem_t* s);
int sem_wait(sem_t* s);
int sem_trywait(sem_t* s);
int sem_post(sem_t* s);
#endif
