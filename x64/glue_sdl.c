/*
 * glue_sdl.c  SDL3 for the x32 code. The functions with no pointers inside their structures are written by
 * glue_sdl_gen.py into glue_sdl_auto.inc; the rest are here, with each structure turned from one shape into the other.
 * SDL's objects (windows, textures, controllers...) fit in 32 bits, because SDL asks the zone for its memory (glue_mem.c)
 */
#include "glue.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>

/* a surface has its pointer to the pixels 4 bytes further on than on the x32 side, and right there a gap SDL doesn't use:
   it's written in it */
static P32 surface_out(SDL_Surface* s) {
    if (s != NULL) {
        _Static_assert(offsetof(SDL_Surface, pitch) == 16 && offsetof(SDL_Surface, pixels) == 24, "SDL_Surface");
        *(P32*)((char*)s + 20) = LOW(s->pixels);
    }
    return LOW(s);
}

#include "glue_sdl_auto.inc"

/* ---- the log and the errors: the text comes already made (fmt_x32.c) ---- */

SYSV void x32_sys64_sdl_log(P32 s) { SDL_Log("%s", AT(const char*, s)); }
SYSV int x32_sys64_sdl_error(P32 s) { return SDL_SetError("%s", AT(const char*, s)); }

static P32 log_fn, log_user;

static void SDLCALL on_log(void* user, int category, SDL_LogPriority priority, const char* text) {
    char* low = SDL_strdup(text);
    (void)user;
    if (low != NULL) {
        call32(log_fn, log_user, (uint64_t)category, (uint64_t)priority, LOW(low));
        SDL_free(low);
    }
}

SYSV void x32_SDL_SetLogOutputFunction(P32 fn, P32 user) {
    log_fn = fn, log_user = user;
    SDL_SetLogOutputFunction(on_log, NULL);
}

/* ---- the keyboard: a copy where the x32 side can see it ---- */

SYSV P32 x32_SDL_GetKeyboardState(P32 count) {
    static bool keys[SDL_SCANCODE_COUNT];
    int n = 0;
    const bool* now = SDL_GetKeyboardState(&n);
    memcpy(keys, now, (size_t)(n < SDL_SCANCODE_COUNT ? n : SDL_SCANCODE_COUNT));
    if (count != 0) {
        *AT(int*, count) = n;
    }
    return LOW(keys);
}

/* ---- displays and files: lists of pointers ---- */

/* n pointers in 32 bits in a single block, which the caller frees with SDL_free */
static P32 list_out(void* const* from, int n) {
    P32* to = zone_malloc(((size_t)n + 1) * sizeof *to);
    int i;
    for (i = 0; to != NULL && i < n; i++) {
        to[i] = LOW(from[i]);
    }
    if (to != NULL) {
        to[n] = 0;
    }
    return LOW(to);
}

SYSV P32 x32_SDL_GetFullscreenDisplayModes(SDL_DisplayID id, P32 count) {
    int n = 0;
    SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(id, &n);
    P32 out = 0;
    if (modes != NULL) {
        out = list_out((void* const*)modes, n);     /* each mode is SDL's, and lasts */
        SDL_free(modes);
    }
    if (count != 0) {
        *AT(int*, count) = out != 0 ? n : 0;
    }
    return out;
}

SYSV bool x32_SDL_SetWindowFullscreenMode(P32 window, P32 mode) {
    SDL_DisplayMode m;
    if (mode == 0) {
        return SDL_SetWindowFullscreenMode(AT(SDL_Window*, window), NULL);
    }
    _Static_assert(offsetof(SDL_DisplayMode, internal) == 32, "SDL_DisplayMode");
    memcpy(&m, AT(const void*, mode), 32);
    m.internal = AT(SDL_DisplayModeData*, *AT(const P32*, mode + 32));
    return SDL_SetWindowFullscreenMode(AT(SDL_Window*, window), &m);
}

SYSV P32 x32_SDL_GlobDirectory(P32 path, P32 pattern, SDL_GlobFlags flags, P32 count) {
    int n = 0, i;
    char** names = SDL_GlobDirectory(AT(const char*, path), AT(const char*, pattern), flags, &n);
    P32* to = NULL;
    if (names != NULL) {
        size_t size = ((size_t)n + 1) * sizeof *to, at = size;
        for (i = 0; i < n; i++) {
            size += strlen(names[i]) + 1;
        }
        if ((to = zone_malloc(size)) != NULL) {
            for (i = 0; i < n; i++) {
                size_t len = strlen(names[i]) + 1;
                memcpy((char*)to + at, names[i], len);
                to[i] = LOW((char*)to + at);
                at += len;
            }
            to[n] = 0;
        }
        SDL_free(names);
    }
    if (count != 0) {
        *AT(int*, count) = to != NULL ? n : 0;
    }
    return LOW(to);
}

typedef struct {
    P32 fn, user;
    int filters;
    SDL_DialogFileFilter filter[];
} DIALOG32;

static void SDLCALL on_dialog(void* user, const char* const* files, int filter) {
    DIALOG32* d = user;
    P32 list = 0;
    int n = 0, i;
    if (files != NULL) {
        P32* to;
        for (; files[n] != NULL; n++) {
        }
        to = zone_calloc((size_t)n + 1, sizeof *to);
        for (i = 0; to != NULL && i < n; i++) {
            to[i] = LOW(SDL_strdup(files[i]));
        }
        list = LOW(to);
    }
    call32(d->fn, d->user, list, (uint64_t)(int64_t)filter, 0);
    for (i = 0; list != 0 && i < n; i++) {
        zone_free(AT(void*, AT(P32*, list)[i]));
    }
    zone_free(AT(void*, list));
    zone_free(d);
}

SYSV void x32_SDL_ShowOpenFileDialog(P32 fn, P32 user, P32 window, P32 filters, int n, P32 where, bool many) {
    const P32* from = AT(const P32*, filters);
    DIALOG32* d = zone_calloc(1, sizeof *d + (size_t)n * sizeof d->filter[0]);
    int i;
    if (d == NULL) {
        return;
    }
    d->fn = fn, d->user = user, d->filters = n;
    for (i = 0; i < n; i++) {
        d->filter[i].name = AT(const char*, from[2 * i]);
        d->filter[i].pattern = AT(const char*, from[2 * i + 1]);
    }
    SDL_ShowOpenFileDialog(on_dialog, d, AT(SDL_Window*, window), d->filter, n, AT(const char*, where), many);
}

/* ---- threads and sound: the caller is one of SDL's threads, with its 64-bit stack ---- */

typedef struct {
    P32 fn, arg;
} CALLBACK32;

static int SDLCALL on_thread(void* p) {
    CALLBACK32 c = *(CALLBACK32*)p;
    zone_free(p);
    return (int)call32(c.fn, c.arg, 0, 0, 0);
}

SYSV P32 x32_SDL_CreateThreadRuntime(P32 fn, P32 name, P32 arg, P32 begin, P32 end) {
    CALLBACK32* c = zone_malloc(sizeof *c);
    SDL_Thread* t;
    (void)begin, (void)end;
    if (c == NULL) {
        return 0;
    }
    c->fn = fn, c->arg = arg;
    t = SDL_CreateThreadRuntime(on_thread, AT(const char*, name), c, NULL, NULL);
    if (t == NULL) {
        zone_free(c);
    }
    return LOW(t);
}

/* the port has a single output stream at a time: one of each is enough */
static CALLBACK32 stream_cb, mix_cb;

static void SDLCALL on_stream(void* user, SDL_AudioStream* s, int more, int total) {
    (void)user;
    if (stream_cb.fn != 0) {
        call32(stream_cb.fn, stream_cb.arg, LOW(s), (uint64_t)(int64_t)more, (uint64_t)(int64_t)total);
    }
}

static void SDLCALL on_mix(void* user, const SDL_AudioSpec* spec, float* samples, int size) {
    static SDL_AudioSpec low_spec;          /* in the program itself: below 4 GB */
    static float* room;
    static int room_size;
    float* p = samples;
    (void)user;
    low_spec = *spec;
    if ((uintptr_t)samples >> 32) {
        if (room_size < size) {
            zone_free(room);
            room = zone_malloc((size_t)size);
            room_size = room != NULL ? size : 0;
        }
        if (room == NULL) {
            return;
        }
        memcpy(room, samples, (size_t)size);
        p = room;
    }
    if (mix_cb.fn != 0) {
        call32(mix_cb.fn, mix_cb.arg, LOW(&low_spec), LOW(p), (uint64_t)size);
    }
    if (p != samples) {
        memcpy(samples, p, (size_t)size);
    }
}

SYSV P32 x32_SDL_OpenAudioDeviceStream(SDL_AudioDeviceID id, P32 spec, P32 fn, P32 user) {
    stream_cb.fn = fn, stream_cb.arg = user;
    return LOW(SDL_OpenAudioDeviceStream(id, AT(const SDL_AudioSpec*, spec), fn != 0 ? on_stream : NULL, NULL));
}

SYSV bool x32_SDL_SetAudioStreamGetCallback(P32 stream, P32 fn, P32 user) {
    SDL_AudioStream* s = AT(SDL_AudioStream*, stream);
    bool ok;
    SDL_LockAudioStream(s);
    stream_cb.fn = fn, stream_cb.arg = user;
    ok = SDL_SetAudioStreamGetCallback(s, fn != 0 ? on_stream : NULL, NULL);
    SDL_UnlockAudioStream(s);
    return ok;
}

SYSV bool x32_SDL_SetAudioPostmixCallback(SDL_AudioDeviceID id, P32 fn, P32 user) {
    mix_cb.fn = fn, mix_cb.arg = user;
    return SDL_SetAudioPostmixCallback(id, fn != 0 ? on_mix : NULL, NULL);
}

/* ---- the tests' make-believe controller ---- */

SYSV SDL_JoystickID x32_SDL_AttachVirtualJoystick(P32 desc) {
    const char* from = AT(const char*, desc);
    SDL_VirtualJoystickDesc d;
    _Static_assert(offsetof(SDL_VirtualJoystickDesc, name) == 40, "SDL_VirtualJoystickDesc");
    SDL_zero(d);
    memcpy(&d, from, 36);                       /* the numbers; the port sets neither sensors nor functions */
    d.version = sizeof d;
    d.name = AT(const char*, *(const P32*)(from + 36));
    return SDL_AttachVirtualJoystick(&d);
}

/* ---- what can take long at the start: with its time in the log if it goes past a quarter of a second ---- */

static void slow(const char* who, Uint64 since) {
    Uint64 ms = SDL_GetTicks() - since;
    if (ms >= 250) {
        glue_log("%s took %u ms", who, (unsigned)ms);
    }
}

SYSV P32 x32_SDL_CreateWindow(P32 title, int w, int h, SDL_WindowFlags flags) {
    Uint64 t = SDL_GetTicks();
    SDL_Window* window = SDL_CreateWindow(AT(const char*, title), w, h, flags);
    slow("SDL_CreateWindow", t);
    return LOW(window);
}

/* MVC2_GPUDEBUG=1: the graphics system's validation layer and all it has to say, to the log. An Xbox in developer mode has
   it too, and it's the only one that says why something isn't drawn there */
SYSV P32 x32_SDL_CreateGPUDevice(SDL_GPUShaderFormat formats, bool debug, P32 name) {
    Uint64 t = SDL_GetTicks();
    SDL_GPUDevice* dev;
    if (GetEnvironmentVariableW(L"MVC2_GPUDEBUG", NULL, 0) != 0) {
        debug = true;
        SDL_SetLogPriority(SDL_LOG_CATEGORY_GPU, SDL_LOG_PRIORITY_VERBOSE);
    }
    dev = SDL_CreateGPUDevice(formats, debug, AT(const char*, name));
    SDL_Log("the GPU device: %s, %u ms", dev != NULL ? "made" : SDL_GetError(), (unsigned)(SDL_GetTicks() - t));
    return LOW(dev);
}

SYSV P32 x32_SDL_CreateGPURenderer(P32 dev, P32 window) {
    Uint64 t = SDL_GetTicks();
    SDL_Renderer* r = SDL_CreateGPURenderer(AT(SDL_GPUDevice*, dev), AT(SDL_Window*, window));
    slow("SDL_CreateGPURenderer", t);
    return LOW(r);
}

/* ---- SDL_GPU: what gets created ---- */

typedef struct {
    uint64_t code_size;
    P32 code, entrypoint;
    uint32_t rest[7];
} SHADER32;

SYSV P32 x32_SDL_CreateGPUShader(P32 dev, P32 info) {
    const SHADER32* f = AT(const SHADER32*, info);
    SDL_GPUShaderCreateInfo t;
    _Static_assert(sizeof t - offsetof(SDL_GPUShaderCreateInfo, format) >= sizeof f->rest, "SDL_GPUShaderCreateInfo");
    SDL_zero(t);
    t.code_size = (size_t)f->code_size;
    t.code = AT(const Uint8*, f->code);
    t.entrypoint = AT(const char*, f->entrypoint);
    memcpy(&t.format, f->rest, sizeof f->rest);
    return LOW(SDL_CreateGPUShader(AT(SDL_GPUDevice*, dev), &t));
}

typedef struct {
    uint64_t code_size;
    P32 code, entrypoint;
    uint32_t rest[11];
} COMPUTE32;

/* On the Xbox it's the driver that compiles the shaders, on the thread that creates the pipeline: that goes on one of
   Windows', with a big ordinary stack, and not on the game's low one */
typedef struct {
    SDL_GPUDevice* dev;
    const SDL_GPUGraphicsPipelineCreateInfo* graphics;
    const SDL_GPUComputePipelineCreateInfo* compute;
    void* made;
    char error[256];
} MAKE;

static DWORD WINAPI make_now(void* arg) {
    MAKE* m = arg;
    m->made = m->graphics != NULL ? (void*)SDL_CreateGPUGraphicsPipeline(m->dev, m->graphics)
                                  : (void*)SDL_CreateGPUComputePipeline(m->dev, m->compute);
    if (m->made == NULL) {
        SDL_strlcpy(m->error, SDL_GetError(), sizeof m->error);
    }
    return 0;
}

static void* make(MAKE* m) {
    uint64_t since = SDL_GetTicks();
    HANDLE t = CreateThread(NULL, (size_t)64 << 20, make_now, m, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    if (t == NULL) {
        make_now(m);
    } else {
        WaitForSingleObject(t, INFINITE);
        CloseHandle(t);
    }
    if (m->made == NULL) {
        SDL_SetError("%s", m->error);
    }
    if (GetEnvironmentVariableW(L"MVC2_PIPETHREADS", NULL, 0) != 0) {
        glue_log("pipeline: %u ms", (unsigned)(SDL_GetTicks() - since));
    }
    return m->made;
}

SYSV P32 x32_SDL_CreateGPUComputePipeline(P32 dev, P32 info) {
    const COMPUTE32* f = AT(const COMPUTE32*, info);
    SDL_GPUComputePipelineCreateInfo t;
    _Static_assert(offsetof(SDL_GPUComputePipelineCreateInfo, props) - offsetof(SDL_GPUComputePipelineCreateInfo, format) ==
                       40, "SDL_GPUComputePipelineCreateInfo");
    SDL_zero(t);
    t.code_size = (size_t)f->code_size;
    t.code = AT(const Uint8*, f->code);
    t.entrypoint = AT(const char*, f->entrypoint);
    memcpy(&t.format, f->rest, sizeof f->rest);
    MAKE m = { AT(SDL_GPUDevice*, dev), NULL, &t, NULL, "" };
    return LOW(make(&m));
}

typedef struct {
    P32 vertex_shader, fragment_shader;
    P32 buffers;
    uint32_t n_buffers;
    P32 attributes;
    uint32_t n_attributes;
    SDL_GPUPrimitiveType primitive;
    SDL_GPURasterizerState rasterizer;
    SDL_GPUMultisampleState multisample;
    SDL_GPUDepthStencilState depth;
    P32 targets;
    uint32_t n_targets;
    SDL_GPUTextureFormat depth_format;
    bool has_depth;
    uint8_t pad[3];
    SDL_PropertiesID props;
} PIPELINE32;

SYSV P32 x32_SDL_CreateGPUGraphicsPipeline(P32 dev, P32 info) {
    const PIPELINE32* f = AT(const PIPELINE32*, info);
    SDL_GPUGraphicsPipelineCreateInfo t;
    SDL_zero(t);
    t.vertex_shader = AT(SDL_GPUShader*, f->vertex_shader);
    t.fragment_shader = AT(SDL_GPUShader*, f->fragment_shader);
    t.vertex_input_state.vertex_buffer_descriptions = AT(const SDL_GPUVertexBufferDescription*, f->buffers);
    t.vertex_input_state.num_vertex_buffers = f->n_buffers;
    t.vertex_input_state.vertex_attributes = AT(const SDL_GPUVertexAttribute*, f->attributes);
    t.vertex_input_state.num_vertex_attributes = f->n_attributes;
    t.primitive_type = f->primitive;
    t.rasterizer_state = f->rasterizer;
    t.multisample_state = f->multisample;
    t.depth_stencil_state = f->depth;
    t.target_info.color_target_descriptions = AT(const SDL_GPUColorTargetDescription*, f->targets);
    t.target_info.num_color_targets = f->n_targets;
    t.target_info.depth_stencil_format = f->depth_format;
    t.target_info.has_depth_stencil_target = f->has_depth;
    t.props = f->props;
    MAKE m = { AT(SDL_GPUDevice*, dev), &t, NULL, NULL, "" };
    return LOW(make(&m));
}

/* ---- SDL_GPU: the transfer buffers. The memory the GPU gives is above 4 GB: the x32 side writes in a copy, which goes
   over when it lets go of it. rd_gpu.c says how much it has written (sys64_gpu_used), so as not to copy the rest ---- */

typedef struct {
    P32 buffer;
    uint32_t size, used;
    bool download;
    void *copy, *real;
} TRANSFER32;

static TRANSFER32 transfers[64];        /* only from the game's thread, like all of SDL_GPU in the port */

static TRANSFER32* transfer_of(P32 buffer) {
    size_t i;
    for (i = 0; i < sizeof transfers / sizeof transfers[0]; i++) {
        if (transfers[i].buffer == buffer) {
            return &transfers[i];
        }
    }
    return NULL;
}

SYSV P32 x32_SDL_CreateGPUTransferBuffer(P32 dev, P32 info) {
    const SDL_GPUTransferBufferCreateInfo* f = AT(const SDL_GPUTransferBufferCreateInfo*, info);
    SDL_GPUTransferBuffer* b = SDL_CreateGPUTransferBuffer(AT(SDL_GPUDevice*, dev), f);
    TRANSFER32* t = b != NULL ? transfer_of(0) : NULL;
    if (b != NULL && t == NULL) {
        glue_fatal("more transfer buffers than the 64-bit side keeps");
    }
    if (t != NULL) {
        t->buffer = LOW(b);
        t->size = t->used = f->size;
        t->download = f->usage == SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
        t->copy = t->real = NULL;
    }
    return LOW(b);
}

SYSV void x32_SDL_ReleaseGPUTransferBuffer(P32 dev, P32 buffer) {
    TRANSFER32* t = buffer != 0 ? transfer_of(buffer) : NULL;
    if (t != NULL) {
        zone_free(t->copy);
        memset(t, 0, sizeof *t);
    }
    SDL_ReleaseGPUTransferBuffer(AT(SDL_GPUDevice*, dev), AT(SDL_GPUTransferBuffer*, buffer));
}

SYSV P32 x32_SDL_MapGPUTransferBuffer(P32 dev, P32 buffer, bool cycle) {
    TRANSFER32* t = buffer != 0 ? transfer_of(buffer) : NULL;
    if (t == NULL) {
        return 0;
    }
    if (t->copy == NULL && (t->copy = zone_malloc(t->size)) == NULL) {
        return 0;
    }
    t->real = SDL_MapGPUTransferBuffer(AT(SDL_GPUDevice*, dev), AT(SDL_GPUTransferBuffer*, buffer), cycle);
    if (t->real == NULL) {
        return 0;
    }
    t->used = t->size;
    if (t->download) {
        memcpy(t->copy, t->real, t->size);
    }
    return LOW(t->copy);
}

SYSV void x32_sys64_gpu_used(P32 buffer, uint32_t bytes) {
    TRANSFER32* t = buffer != 0 ? transfer_of(buffer) : NULL;
    if (t != NULL && bytes < t->size) {
        t->used = bytes;
    }
}

SYSV void x32_SDL_UnmapGPUTransferBuffer(P32 dev, P32 buffer) {
    TRANSFER32* t = buffer != 0 ? transfer_of(buffer) : NULL;
    if (t != NULL && t->real != NULL && !t->download) {
        memcpy(t->real, t->copy, t->used);
    }
    if (t != NULL) {
        t->real = NULL;
    }
    SDL_UnmapGPUTransferBuffer(AT(SDL_GPUDevice*, dev), AT(SDL_GPUTransferBuffer*, buffer));
}

/* a pointer and then only numbers: the rest is copied as it is */
#define HEAD32(type, out, from, last)                                                                  \
    type out;                                                                                          \
    SDL_zero(out);                                                                                     \
    *(void**)&out = AT(void*, *AT(const P32*, from));                                                  \
    memcpy((char*)&out + 8, AT(const char*, from) + 4, offsetof(type, last) + sizeof out.last - 8)

SYSV P32 x32_SDL_SubmitGPUCommandBufferAndAcquireFence(P32 cmd) {
    return LOW(SDL_SubmitGPUCommandBufferAndAcquireFence(AT(SDL_GPUCommandBuffer*, cmd)));
}

SYSV void x32_SDL_UploadToGPUBuffer(P32 pass, P32 from, P32 to, bool cycle) {
    HEAD32(SDL_GPUTransferBufferLocation, a, from, offset);
    HEAD32(SDL_GPUBufferRegion, b, to, size);
    SDL_UploadToGPUBuffer(AT(SDL_GPUCopyPass*, pass), &a, &b, cycle);
}

SYSV void x32_SDL_UploadToGPUTexture(P32 pass, P32 from, P32 to, bool cycle) {
    HEAD32(SDL_GPUTextureTransferInfo, a, from, rows_per_layer);
    HEAD32(SDL_GPUTextureRegion, b, to, d);
    SDL_UploadToGPUTexture(AT(SDL_GPUCopyPass*, pass), &a, &b, cycle);
}

SYSV void x32_SDL_DownloadFromGPUTexture(P32 pass, P32 from, P32 to) {
    HEAD32(SDL_GPUTextureRegion, a, from, d);
    HEAD32(SDL_GPUTextureTransferInfo, b, to, rows_per_layer);
    SDL_DownloadFromGPUTexture(AT(SDL_GPUCopyPass*, pass), &a, &b);
}

SYSV void x32_SDL_CopyGPUTextureToTexture(P32 pass, P32 from, P32 to, Uint32 w, Uint32 h, Uint32 d, bool cycle) {
    HEAD32(SDL_GPUTextureLocation, a, from, z);
    HEAD32(SDL_GPUTextureLocation, b, to, z);
    SDL_CopyGPUTextureToTexture(AT(SDL_GPUCopyPass*, pass), &a, &b, w, h, d, cycle);
}

/* ---- SDL_GPU: what gets bound to a pass ---- */

#define MOST 16
#define FITS(n) \
    if ((n) > MOST) glue_fatal("%s: %u of them", __func__, (unsigned)(n))

typedef struct {
    P32 texture;
    uint32_t mip, layer;
    SDL_FColor clear;
    SDL_GPULoadOp load;
    SDL_GPUStoreOp store;
    P32 resolve;
    uint32_t resolve_mip, resolve_layer;
    bool cycle, cycle_resolve;
    uint8_t pad[2];
} COLOR32;

SYSV P32 x32_SDL_BeginGPURenderPass(P32 cmd, P32 colors, Uint32 n, P32 depth) {
    const COLOR32* f = AT(const COLOR32*, colors);
    SDL_GPUColorTargetInfo t[MOST];
    SDL_GPUDepthStencilTargetInfo d;
    Uint32 i;
    FITS(n);
    SDL_zeroa(t);
    for (i = 0; i < n; i++) {
        t[i].texture = AT(SDL_GPUTexture*, f[i].texture);
        t[i].mip_level = f[i].mip, t[i].layer_or_depth_plane = f[i].layer;
        t[i].clear_color = f[i].clear;
        t[i].load_op = f[i].load, t[i].store_op = f[i].store;
        t[i].resolve_texture = AT(SDL_GPUTexture*, f[i].resolve);
        t[i].resolve_mip_level = f[i].resolve_mip, t[i].resolve_layer = f[i].resolve_layer;
        t[i].cycle = f[i].cycle, t[i].cycle_resolve_texture = f[i].cycle_resolve;
    }
    if (depth != 0) {
        SDL_zero(d);
        d.texture = AT(SDL_GPUTexture*, *AT(const P32*, depth));
        memcpy((char*)&d + 8, AT(const char*, depth) + 4, 24);
    }
    return LOW(SDL_BeginGPURenderPass(AT(SDL_GPUCommandBuffer*, cmd), t, n, depth != 0 ? &d : NULL));
}

SYSV P32 x32_SDL_BeginGPUComputePass(P32 cmd, P32 textures, Uint32 nt, P32 buffers, Uint32 nb) {
    const uint32_t* a = AT(const uint32_t*, textures);          /* texture, level, layer, cycle */
    const uint32_t* b = AT(const uint32_t*, buffers);           /* buffer, cycle */
    SDL_GPUStorageTextureReadWriteBinding t[MOST];
    SDL_GPUStorageBufferReadWriteBinding u[MOST];
    Uint32 i;
    FITS(nt);
    FITS(nb);
    SDL_zeroa(t);
    SDL_zeroa(u);
    for (i = 0; i < nt; i++) {
        t[i].texture = AT(SDL_GPUTexture*, a[4 * i]);
        t[i].mip_level = a[4 * i + 1], t[i].layer = a[4 * i + 2], t[i].cycle = (a[4 * i + 3] & 0xFF) != 0;
    }
    for (i = 0; i < nb; i++) {
        u[i].buffer = AT(SDL_GPUBuffer*, b[2 * i]), u[i].cycle = (b[2 * i + 1] & 0xFF) != 0;
    }
    return LOW(SDL_BeginGPUComputePass(AT(SDL_GPUCommandBuffer*, cmd), t, nt, u, nb));
}

static const SDL_GPUTextureSamplerBinding* samplers(P32 from, Uint32 n, SDL_GPUTextureSamplerBinding* t) {
    const P32* f = AT(const P32*, from);
    Uint32 i;
    FITS(n);
    for (i = 0; i < n; i++) {
        t[i].texture = AT(SDL_GPUTexture*, f[2 * i]);
        t[i].sampler = AT(SDL_GPUSampler*, f[2 * i + 1]);
    }
    return t;
}

SYSV void x32_SDL_BindGPUFragmentSamplers(P32 pass, Uint32 first, P32 from, Uint32 n) {
    SDL_GPUTextureSamplerBinding t[MOST];
    SDL_BindGPUFragmentSamplers(AT(SDL_GPURenderPass*, pass), first, samplers(from, n, t), n);
}

SYSV void x32_SDL_BindGPUComputeSamplers(P32 pass, Uint32 first, P32 from, Uint32 n) {
    SDL_GPUTextureSamplerBinding t[MOST];
    SDL_BindGPUComputeSamplers(AT(SDL_GPUComputePass*, pass), first, samplers(from, n, t), n);
}

SYSV void x32_SDL_BindGPUComputeStorageBuffers(P32 pass, Uint32 first, P32 from, Uint32 n) {
    SDL_GPUBuffer* t[MOST];
    Uint32 i;
    FITS(n);
    for (i = 0; i < n; i++) {
        t[i] = AT(SDL_GPUBuffer*, AT(const P32*, from)[i]);
    }
    SDL_BindGPUComputeStorageBuffers(AT(SDL_GPUComputePass*, pass), first, t, n);
}

SYSV void x32_SDL_BindGPUVertexBuffers(P32 pass, Uint32 first, P32 from, Uint32 n) {
    const uint32_t* f = AT(const uint32_t*, from);
    SDL_GPUBufferBinding t[MOST];
    Uint32 i;
    FITS(n);
    for (i = 0; i < n; i++) {
        t[i].buffer = AT(SDL_GPUBuffer*, f[2 * i]);
        t[i].offset = f[2 * i + 1];
    }
    SDL_BindGPUVertexBuffers(AT(SDL_GPURenderPass*, pass), first, t, n);
}

SYSV bool x32_SDL_WaitForGPUFences(P32 dev, bool all, P32 from, Uint32 n) {
    SDL_GPUFence* t[MOST];
    Uint32 i;
    FITS(n);
    for (i = 0; i < n; i++) {
        t[i] = AT(SDL_GPUFence*, AT(const P32*, from)[i]);
    }
    return SDL_WaitForGPUFences(AT(SDL_GPUDevice*, dev), all, t, n);
}

/* ---- the start ---- */

/* the folder the port takes for the program's, where it looks for data and umvc2.cfg and where it saves: on the Xbox it's
   LocalState, as the package's own can't be written to */
SYSV P32 x32_SDL_GetBasePath(void) {
    return LOW(glue_home);
}

typedef struct {
    int argc, result;
    P32 argv;
} START32;

static void start(void* p) {
    START32* s = p;
    s->result = port_main(s->argc, s->argv);
}

static void* SDLCALL sdl_malloc(size_t n) { return zone_malloc(n); }
static void* SDLCALL sdl_calloc(size_t n, size_t size) { return zone_calloc(n, size); }
static void* SDLCALL sdl_realloc(void* p, size_t n) { return zone_realloc(p, n); }
static void SDLCALL sdl_free(void* p) { zone_free(p); }

/* before anything of SDL's: its memory, from the zone */
int glue_sdl_memory(void) {
    return SDL_SetMemoryFunctions(sdl_malloc, sdl_calloc, sdl_realloc, sdl_free);
}

int glue_run(int argc, char** argv) {
    START32 s = { argc, 0, 0 };
    P32* list = zone_calloc((size_t)argc + 1, sizeof *list);
    int i;
    for (i = 0; i < argc; i++) {
        list[i] = LOW(SDL_strdup(argv[i]));
    }
    s.argv = LOW(list);
    glue_crt_start();
    glue_on_low_stack(start, &s, (size_t)8 << 20);
    return s.result;
}
