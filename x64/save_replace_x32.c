/* save_replace_x32.c  The saves (sys/save_replace.c) in the 64-bit build: the same as sdl/save_replace_win32.c, with the
   three calls it needs made by the 64-bit layer */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "save_replace.h"
#include "sys64.h"
#include <SDL3/SDL_filesystem.h>

static FILE *open_file(const char *path, const char *mode) {
    return strchr(mode, 'x') ? sys64_open_new((char *)path) : fopen(path, mode);
}

#define fopen(path, mode) open_file(path, mode)
#define fflush(file) sys64_flush_file(file)
#define SDL_RenamePath(from, to) sys64_take_name(from, to)
#define rename(from, to) (sys64_take_name(from, to) ? 0 : -1)
#include "../sys/save_replace.c"
