/* sys64.h  What the x32 code asks of the 64-bit layer besides the C library and SDL */
#ifndef SYS64_H
#define SYS64_H

#include <stdint.h>
#include <stdio.h>

int sys64_console(void);                                    /* 1 on the Xbox */
int sys64_gpu_budget(void);     /* the layers the GPU draws in time (peel_work, in rd_gpu.c); 0: however many there are */
int sys64_map_ram(uint32_t base, uint32_t size);            /* the game's RAM at its address; 1 if it could be */
void sys64_image_span(uint32_t* lo, uint32_t* hi);          /* the program in memory */
void* sys64_fiber_self(void);                               /* the thread, made a fiber */
void* sys64_fiber_create(uint32_t stack, void (*fn)(void*), void* arg);
void sys64_fiber_delete(void* fiber);
void sys64_fiber_switch(void* fiber);
FILE* sys64_open_new(char* path);                           /* a new file: fills in the XXXXXX at the end */
int sys64_flush_file(FILE* f);                              /* all the way to the disk: 0 if it got there */
int sys64_take_name(const char* from, const char* to);      /* renaming over whatever is there: 1 if it could */
/* diagnosis (sdl/diag.c): the game's thread noted down, and where it is now, a line for each frame of its stack */
void sys64_watch_thread(const char* crash_path);
void sys64_thread_stack(char* out, size_t size);
/* printf and scanf: the arguments already collected, one in each 64-bit slot (fmt_x32.c) */
int sys64_format(char* out, size_t size, const char* fmt, const uint64_t* slots);
int sys64_scan(const char* s, const char* fmt, const uint64_t* slots);
int sys64_scan_file(FILE* f, const char* fmt, const uint64_t* slots);
/* how many bytes of an SDL_GPU transfer buffer have been written, before letting go of it */
void sys64_gpu_used(void* buffer, uint32_t bytes);
/* SDL_Log and SDL_SetError with the text already made */
void sys64_sdl_log(const char* text);
int sys64_sdl_error(const char* text);

#endif
