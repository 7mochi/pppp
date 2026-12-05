/* Load the C ABI dynamically, including from a thread that predates the DLL. */
#include <pppp/capi.h>
#include <stdio.h>
#include <string.h>
#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#include <pthread.h>
#include <semaphore.h>
#endif

static const char map_text[] =
    "osu file format v14\n\n[General]\nMode: 0\n\n[Difficulty]\n"
    "CircleSize: 4\nOverallDifficulty: 5\nApproachRate: 5\n"
    "SliderMultiplier: 1.4\nSliderTickRate: 1\n\n[TimingPoints]\n"
    "1000,500,4,2,1,60,1,0\n\n[HitObjects]\n"
    "256,192,1000,1,0,0:0:0:0:\n128,192,1500,1,0,0:0:0:0:\n";

static const char* (*version)(void);
static const char* (*backend)(void);
static const char* (*last_error)(void);
static PpppErrorCode (*from_text)(const char*, PpppNativeBeatmap*);
static PpppErrorCode (*from_file)(const char*, PpppNativeBeatmap*);
static void (*destroy_map)(PpppBeatmap*);
static PpppErrorCode (*create_ruleset)(PpppInt32, PpppNativeRuleset*);
static void (*destroy_ruleset)(PpppRuleset*);
static PpppErrorCode (*create_calc)(PpppRuleset*, PpppBeatmap*, PpppNativeOsuDifficultyCalculator*);
static void (*destroy_calc)(PpppOsuDifficultyCalculator*);
static PpppErrorCode (*calculate)(PpppOsuDifficultyCalculator*, PpppMods*, PpppOsuDifficultyAttributes*);
static PpppErrorCode (*timed)(PpppOsuDifficultyCalculator*, PpppMods*, PpppTimedResult**);
static PpppErrorCode (*count)(PpppTimedResult*, PpppInt32*);
static void (*destroy_timed)(PpppTimedResult*);

static int run_map(const char* path) {
    PpppNativeBeatmap map;
    PpppNativeRuleset ruleset;
    PpppNativeOsuDifficultyCalculator calc;
    PpppOsuDifficultyAttributes attrs;
    PpppTimedResult* result = 0;
    PpppInt32 entries = 0;
    int ok = 0;
    if ((path ? from_file(path, &map) : from_text(map_text, &map)) != Pppp_Success) return 0;
    if (create_ruleset(0, &ruleset) == Pppp_Success) {
        if (create_calc(ruleset.handle, map.handle, &calc) == Pppp_Success) {
            if (calculate(calc.handle, 0, &attrs) == Pppp_Success &&
                timed(calc.handle, 0, &result) == Pppp_Success &&
                count(result, &entries) == Pppp_Success && entries > 0 &&
                attrs.star_rating >= 0 && attrs.star_rating < 10000 &&
                attrs.max_combo > 0 && (path || entries == 2)) {
                printf("%s: %d timed entries, %.17g stars, combo %d\n",
                       path ? "file" : "text", entries, attrs.star_rating, attrs.max_combo);
                ok = 1;
            }
            if (result) destroy_timed(result);
            destroy_calc(calc.handle);
        }
        destroy_ruleset(ruleset.handle);
    }
    destroy_map(map.handle);
    return ok;
}

static int worker_ok, ready;
#if defined(_WIN32)
static HANDLE gate, started;
static DWORD WINAPI worker(LPVOID unused) {
    (void)unused;
    SetEvent(started);
    WaitForSingleObject(gate, INFINITE);
#else
static sem_t gate, started;
static void* worker(void* unused) {
    (void)unused;
    sem_post(&started);
    while (sem_wait(&gate) != 0) {}
#endif
    if (ready) {
        /* The main thread's error must not appear here. */
        worker_ok = !last_error() && from_file(0, 0) == Pppp_InvalidArgument &&
                    last_error() && run_map(0) && !last_error();
    }
    return 0;
}

#if defined(_WIN32)
#define RESOLVE(name) GetProcAddress(dll, name)
#else
#define RESOLVE(name) dlsym(dll, name)
#endif
/* Both Windows and POSIX support resolving C function addresses this way. */
#define LOAD(ptr, name) do { \
    void (*address)(void) = (void (*)(void))RESOLVE(name); \
    if (!address) { fprintf(stderr, "Missing export: %s\n", name); goto finish; } \
    memcpy(&(ptr), &address, sizeof(ptr)); \
} while (0)

int main(int argc, char** argv) {
    int status = 1;
    const char* message;
    char saved[256];
#if defined(_WIN32)
    HMODULE dll = 0;
    HANDLE thread;
#else
    void* dll = 0;
    pthread_t thread;
#endif
    if (argc < 2 || argc > 4) {
        fprintf(stderr, "Usage: legacy_smoke DLL [expected-backend] [UTF-8 beatmap path]\n");
        return 2;
    }
#if defined(_WIN32)
    gate = CreateEventA(0, TRUE, FALSE, 0);
    if (!gate) return 2;
    started = CreateEventA(0, TRUE, FALSE, 0);
    if (!started) { CloseHandle(gate); return 2; }
    thread = CreateThread(0, 0, worker, 0, 0, 0);
    if (!thread) { CloseHandle(started); CloseHandle(gate); return 2; }
    WaitForSingleObject(started, INFINITE);
    CloseHandle(started);
    dll = LoadLibraryA(argv[1]);
    if (!dll) { fprintf(stderr, "LoadLibrary failed: %lu\n", (unsigned long)GetLastError()); goto finish; }
#else
    if (sem_init(&gate, 0, 0) != 0) return 2;
    if (sem_init(&started, 0, 0) != 0) { sem_destroy(&gate); return 2; }
    if (pthread_create(&thread, 0, worker, 0) != 0) { sem_destroy(&started); sem_destroy(&gate); return 2; }
    while (sem_wait(&started) != 0) {}
    sem_destroy(&started);
    dll = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!dll) { fprintf(stderr, "dlopen failed: %s\n", dlerror()); goto finish; }
#endif
    LOAD(version, "Pppp_Version");
    LOAD(backend, "Pppp_Backend");
    LOAD(last_error, "Pppp_ErrorHandler_GetLastMessage");
    LOAD(from_text, "Pppp_Beatmap_CreateFromText");
    LOAD(from_file, "Pppp_Beatmap_CreateFromFile");
    LOAD(destroy_map, "Pppp_Beatmap_Destroy");
    LOAD(create_ruleset, "Pppp_Ruleset_CreateFromId");
    LOAD(destroy_ruleset, "Pppp_Ruleset_Destroy");
    LOAD(create_calc, "Pppp_OsuDifficultyCalculator_Create");
    LOAD(destroy_calc, "Pppp_OsuDifficultyCalculator_Destroy");
    LOAD(calculate, "Pppp_OsuDifficultyCalculator_Calculate");
    LOAD(timed, "Pppp_OsuDifficultyCalculator_CalculateTimed");
    LOAD(count, "Pppp_TimedResult_GetCount");
    LOAD(destroy_timed, "Pppp_TimedResult_Destroy");
    printf("PPPP %s; parser %s\n", version(), backend());
    if (argc >= 3 && strcmp(argv[2], backend()) != 0) goto finish;
    if (!run_map(0) || (argc == 4 && !run_map(argv[3]))) goto finish;
    if (from_text(0, 0) != Pppp_InvalidArgument || !(message = last_error())) goto finish;
    if (strlen(message) >= sizeof(saved)) goto finish;
    strcpy(saved, message);
    ready = 1;
finish:
#if defined(_WIN32)
    SetEvent(gate);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    CloseHandle(gate);
#else
    sem_post(&gate);
    pthread_join(thread, 0);
    sem_destroy(&gate);
#endif
    if (ready && worker_ok && last_error() && strcmp(saved, last_error()) == 0 && run_map(0) && !last_error()) {
        puts("TLS isolation and timed calculation passed.");
        status = 0;
    }
#if defined(_WIN32)
    if (dll && !FreeLibrary(dll)) status = 1;
#else
    if (dll && dlclose(dll) != 0) status = 1;
#endif
    puts(status ? "FAIL" : "PASS");
    return status;
}
