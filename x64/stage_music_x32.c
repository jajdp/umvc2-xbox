/* stage_music_x32.c  The local music (snd/stage_music.c) in the 64-bit build: the folders open by their place in a table,
   as on Windows. The <fcntl.h> flags sdl/stage_music_win32.c wants mean nothing to the 64-bit layer, which always opens
   in binary and with nothing inherited */
#include <fcntl.h>
#undef O_CLOEXEC
#undef O_NONBLOCK
#undef O_DIRECTORY
#define O_NOINHERIT 0
#include "../sdl/stage_music_win32.c"
