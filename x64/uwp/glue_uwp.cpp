/*
 * glue_uwp.cpp  The way in on the Xbox (UWP), and what the system does its own way there (glue.h).
 *
 *   - Memory is asked for with VirtualAllocFromApp. The console only starts programs with large addresses, and nearly all
 *     it hands out is above 4 GB: that's why glue_mem.c's zone is set aside first.
 *   - The port's folder is LocalState, as the package's own can't be written to: data, umvc2.cfg, the save, mods and the
 *     logs go there, laid out as beside the program on a PC.
 *   - umvc2-env.txt, in that folder and with a NAME=value line for each, sets environment variables: that's how the port's
 *     tests are run on the console (MVC2_FRAMES, MVC2_PRESS...).
 *   - If the GPU is lost or stops, the game opens again by itself. And if the one before has just ended, it waits up to
 *     four seconds before using it.
 */
#include "../glue.h"

#include <initializer_list>
#include <io.h>
#include <crtdbg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <roapi.h>
#include <winstring.h>
#include <windows.applicationmodel.core.h>

#include <SDL3/SDL.h>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>

extern "C" int glue_sdl_memory(void);

/* measured with MVC2_GPUTIME */
#define BUDGET_SERIES_X 75
#define BUDGET_SERIES_S 25

extern "C" void* glue_reserve(uintptr_t at, size_t size) {
    return VirtualAllocFromApp((void*)at, size, MEM_RESERVE, PAGE_READWRITE);
}

extern "C" int glue_commit(void* at, size_t size) {
    return VirtualAllocFromApp(at, size, MEM_COMMIT, PAGE_READWRITE) != nullptr;
}

extern "C" void glue_release(void* at, size_t size) {
    VirtualFree(at, size, MEM_DECOMMIT);
}

extern "C" void* glue_kernel(const char* name) {
    for (const wchar_t* from : { L"kernelbase.dll", L"kernel32.dll" }) {
        HMODULE m = GetModuleHandleW(from);
        void* p = m != nullptr ? (void*)GetProcAddress(m, name) : nullptr;
        if (p != nullptr) {
            return p;
        }
    }
    return nullptr;
}

extern "C" SYSV int x32_sys64_console(void) { return 1; }

/* What each console's GPU draws in time (rd_gpu.c). The Series S has a third of the Series X's, and a hyper combo that fills
   the screen with layers costs it two frames. The function that tells the model returns an HRESULT: 0 is that it went well.
   MVC2_GPUBUDGET sets another one (0, no limit) */
extern "C" SYSV int x32_sys64_gpu_budget(void) {
    static int budget = -1;
    if (budget < 0) {
        struct { unsigned maker, model; } info = { 0, 0 };
        auto ask = (HRESULT(WINAPI*)(void*))glue_kernel("GetGamingDeviceModelInformation");
        HRESULT r = ask != nullptr ? ask(&info) : E_NOTIMPL;
        bool series_x = info.model == 0x2F7A3DFF || info.model == 0xDE8A5661;     /* and the development one */
        char text[16];
        budget = GetEnvironmentVariableA("MVC2_GPUBUDGET", text, sizeof text) != 0 ? atoi(text)
               : series_x ? BUDGET_SERIES_X : BUDGET_SERIES_S;
        glue_log("the console's model is %08X (%08lX), its budget %d", info.model, (unsigned long)r, budget);
    }
    return budget;
}

/* something for the player to read: in the log, and on the screen if SDL can by then */
extern "C" void glue_box(const char* text) {
    glue_log("%s", text);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "UMVC2", text, nullptr);
}

/* A C function given an argument it doesn't take ends the process without a trace (0xC0000409). With this it returns its
   error, and where it was called from is written down */
static void on_bad_argument(const wchar_t*, const wchar_t*, const wchar_t*, unsigned, uintptr_t) {
    static LONG told;
    void* at[12];
    char line[400];
    int n, i, used = 0;
    if (InterlockedIncrement(&told) > 20) {
        return;
    }
    n = CaptureStackBackTrace(1, 12, at, nullptr);
    for (i = 0; i < n && used < (int)sizeof line - 24; i++) {
        used += snprintf(line + used, sizeof line - used, " %llx", (unsigned long long)(uintptr_t)at[i]);
    }
    glue_log("the C library refused an argument, called from%s", used > 0 ? line : " ?");
}

/* stdout and stderr go nowhere in an app, and writing to them is one of those arguments: each to its own file (a single
   one for both won't do: they write over each other) */
static void outputs(void) {
    FILE* f;
    if (_wfreopen_s(&f, L"umvc2-stdout.txt", L"w", stdout) == 0) {
        setvbuf(stdout, nullptr, _IOFBF, 4096);
    }
    if (_wfreopen_s(&f, L"umvc2-stderr.txt", L"w", stderr) == 0) {
        setvbuf(stderr, nullptr, _IONBF, 0);
    }
}

/* AC\Temp is the only folder of the app's that Windows gives without WinRT, which isn't running here yet */
static bool home(void) {
    wchar_t temp[MAX_PATH], path[1024];
    if (GetTempPathW(MAX_PATH, temp) == 0) {
        return false;
    }
    wcscat_s(temp, L"..\\..\\LocalState\\");
    if (GetFullPathNameW(temp, 1024, path, nullptr) == 0) {
        return false;
    }
    SetCurrentDirectoryW(path);
    return WideCharToMultiByte(CP_UTF8, 0, path, -1, glue_home, sizeof glue_home, nullptr, nullptr) > 0;
}

/* where the player leaves things, as in the PC's download: the two discs, and their music, stages and fighters */
static void folders(void) {
    for (const wchar_t* one : { L"disc", L"mods", L"mods\\music", L"mods\\stages", L"mods\\fighters" }) {
        CreateDirectoryW(one, nullptr);
    }
}

static void environment(void) {
    FILE* f;
    char* text;
    size_t n, i, from = 0;
    if (_wfopen_s(&f, L"umvc2-env.txt", L"rb") != 0) {
        return;
    }
    text = (char*)malloc(1 << 20);
    n = text != nullptr ? fread(text, 1, (1 << 20) - 1, f) : 0;
    fclose(f);
    for (i = 0; i <= n; i++) {
        if (i == n || text[i] == '\n' || text[i] == '\r') {
            text[i] = 0;
            char* line = text + from;
            char* equal = strchr(line, '=');
            if (equal != nullptr && line[0] != '#') {
                size_t len = strlen(equal + 1) + 1;
                wchar_t name[128];
                wchar_t* value = (wchar_t*)malloc(len * sizeof *value);
                *equal = 0;
                glue_wide(line, name, 128);
                if (value != nullptr) {
                    glue_wide(equal + 1, value, len);
                    SetEnvironmentVariableW(name, value);
                    glue_log("umvc2-env.txt: %s (%u bytes)", line, (unsigned)len - 1);
                }
                free(value);
            }
            from = i + 1;
        }
    }
    free(text);
}

/* what's only seen from inside: the room left (the console's portal doesn't say) and where the system hands out memory */
static void state(void) {
    ULARGE_INTEGER left, total;
    void* at = VirtualAllocFromApp(nullptr, 65536, MEM_RESERVE, PAGE_READWRITE);
    if (GetDiskFreeSpaceExW(L".", &left, &total, nullptr)) {
        glue_log("room left: %llu of %llu MB; the system hands out memory at %llx", left.QuadPart >> 20, total.QuadPart >> 20,
                 (unsigned long long)(uintptr_t)at);
    }
    if (at != nullptr) {
        VirtualFree(at, 0, MEM_RELEASE);
    }
}

/* ---- the GPU, lost or stopped ----
   Now and then the console takes it away from a game that opens just as it ends another one, which is what it does on
   updating it or on coming back from Home: it gives it up as lost, or its queue stops moving and the picture stays still
   for good. Nothing it had is of any use then. SDL calls gpu_gave_up (it's in its Direct3D 12 driver, with our patch): it's
   noted in a file, and the console is asked to open the game again; the new one, on seeing the file, lets four seconds go
   by before using the GPU. At the fourth in a row it closes: better the console's home than a still picture */
static const wchar_t* const GPU_NOTE = L"umvc2-gpu.txt";
static ULONGLONG gpu_since;
static int gpu_times;           /* the starts in a row that ended like this */

static DWORD WINAPI start_again(void*) {
    namespace core = ABI::Windows::ApplicationModel::Core;
    static const wchar_t app_class[] = L"Windows.ApplicationModel.Core.CoreApplication";
    ABI::Windows::Foundation::IAsyncOperation<core::AppRestartFailureReason>* asked = nullptr;
    core::AppRestartFailureReason why = core::AppRestartFailureReason_Other;
    core::ICoreApplication3* app = nullptr;
    HSTRING_HEADER header;
    HSTRING name = nullptr;
    HRESULT hr;
    int i;
    RoInitialize(RO_INIT_MULTITHREADED);
    WindowsCreateStringReference(app_class, ARRAYSIZE(app_class) - 1, &header, &name);
    hr = RoGetActivationFactory(name, __uuidof(core::ICoreApplication3), (void**)&app);
    if (SUCCEEDED(hr)) {
        hr = app->RequestRestartAsync(nullptr, &asked);
    }
    /* if it agrees, the console ends this process while it waits */
    for (i = 0; SUCCEEDED(hr) && i < 200; i++) {
        Sleep(50);
        if (SUCCEEDED(asked->GetResults(&why)) && why != core::AppRestartFailureReason_RestartPending) {
            break;
        }
    }
    glue_log("the console did not start it again (0x%08lx, reason %d)", hr, (int)why);
    return 0;
}

static void SDLCALL gpu_gave_up(const char* why) {
    static LONG one;
    ULONGLONG lived = GetTickCount64() - gpu_since;
    int times = lived > 60000 ? 1 : gpu_times + 1;
    FILE* f;
    if (InterlockedIncrement(&one) > 1) {
        Sleep(INFINITE);        /* another thread is already at it */
    }
    if (times <= 3 && _wfopen_s(&f, GPU_NOTE, L"w") == 0) {     /* if it closes, whoever opens it next starts from zero */
        fprintf(f, "%d\n", times);
        fclose(f);
    }
    glue_log("the GPU %s %.1f s after the start, %d in a row: %s", why, lived / 1000.0, times,
             times > 3 ? "the app ends" : "the app asks to be started again");
    if (times <= 3) {
        HANDLE t = CreateThread(nullptr, 0, start_again, nullptr, 0, nullptr);
        if (t != nullptr) {
            WaitForSingleObject(t, 15000);
        }
    }
    TerminateProcess(GetCurrentProcess(), 0);
}

/* The console ends games without telling them, so a thread keeps noting that this one is alive: that way the next one knows
   how long ago it ended, and doesn't use the GPU too soon */
static const wchar_t* const ALIVE = L"umvc2-alive.bin";
static const DWORD REST = 4000;

static DWORD WINAPI alive(void*) {
    HANDLE f = CreateFile2(ALIVE, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, CREATE_ALWAYS, nullptr);
    while (f != INVALID_HANDLE_VALUE) {
        FILETIME now;
        DWORD n;
        GetSystemTimeAsFileTime(&now);
        SetFilePointer(f, 0, nullptr, FILE_BEGIN);
        WriteFile(f, &now, sizeof now, &n, nullptr);
        Sleep(1000);
    }
    return 0;
}

/* the milliseconds left until the one before has been over for REST */
static DWORD rest(void) {
    HANDLE f = CreateFile2(ALIVE, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, OPEN_EXISTING, nullptr);
    ULARGE_INTEGER was = {}, now;
    FILETIME t;
    DWORD n;
    if (f != INVALID_HANDLE_VALUE) {
        ReadFile(f, &was, sizeof was, &n, nullptr);
        CloseHandle(f);
    }
    GetSystemTimeAsFileTime(&t);
    now.LowPart = t.dwLowDateTime, now.HighPart = t.dwHighDateTime;
    ULONGLONG ago = now.QuadPart > was.QuadPart ? (now.QuadPart - was.QuadPart) / 10000 : REST;
    return ago < REST ? REST - (DWORD)ago : 0;
}

static void gpu_watch() {
    FILE* f;
    DWORD wait = rest();
    if (_wfopen_s(&f, GPU_NOTE, L"r") == 0) {
        if (fscanf_s(f, "%d", &gpu_times) != 1) {
            gpu_times = 1;
        }
        fclose(f);
        _wremove(GPU_NOTE);
        wait = REST;
        glue_log("the last start ended without the GPU (%d in a row)", gpu_times);
    }
    if (wait > 0) {
        glue_log("the last one has just ended: %.1f s before using the GPU", wait / 1000.0);
        Sleep(wait);
    }
    CloseHandle(CreateThread(nullptr, 0, alive, nullptr, 0, nullptr));
    gpu_since = GetTickCount64();
    SDL_SetPointerProperty(SDL_GetGlobalProperties(), "umvc2.gpu.give_up", (void*)gpu_gave_up);
}

static int entry(int, char**) {
    static char name[] = "umvc2";
    static char* argv[] = { name, nullptr };
    /* an app's controllers come only through Windows.Gaming.Input, and SDL doesn't use it unless asked */
    SDL_SetHintWithPriority(SDL_HINT_JOYSTICK_WGI, "1", SDL_HINT_OVERRIDE);
    /* the B button is also "back" on the console, which leaves the game if nobody answers it */
    SDL_SetHintWithPriority(SDL_HINT_WINRT_HANDLE_BACK_BUTTON, "1", SDL_HINT_OVERRIDE);
    gpu_watch();
    int r = glue_run(1, argv);
    fflush(nullptr);
    exit(r);        /* with its atexit: from here on the app has nothing else to do */
}

int CALLBACK WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    bool low = glue_zone_open() != 0;       /* before anything else: nobody else should get those addresses */
    _set_invalid_parameter_handler(on_bad_argument);
    if (home()) {
        outputs();
        folders();
        environment();
    }
    if (!low) {
        glue_log("the memory below 4 GB that the game needs is taken");
        return 1;
    }
    glue_faults();
    state();
    if (!glue_sdl_memory()) {
        glue_log("SDL did not take the memory functions");
        return 1;
    }
    return SDL_RunApp(0, nullptr, entry, nullptr);
}
