/* gl_none_x32.c  The 64-bit build leaves out the drawing with OpenGL (render/rd_gl1.c and sdl/gl_sdl.c): where there's no
   Direct3D 12, the drawing is done in software */
#include "gl_sdl.h"
#include "rd_gl1.h"

RD_GL1_STATS rd_gl1_stats;

SDL_Renderer* gl_open(SDL_Window* window) {
    (void)window;
    SDL_SetError("not in this build");
    return NULL;
}

SDL_Texture* gl_frame(SDL_Renderer* renderer, int w, int h) {
    (void)renderer, (void)w, (void)h;
    return NULL;
}

void gl_read(SDL_Renderer* renderer, uint32_t* argb) {
    (void)renderer, (void)argb;
}

void gl_close(SDL_Renderer* renderer) {
    (void)renderer;
}

const char* gl_name(void) {
    return "none";
}
