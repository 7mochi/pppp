#include <fosu/engine/parse_document.h>
#include <fosu/engine/parsing/string_lookup.h>
#include <fosu/engine/parsing_engine.h>
#include <fosu/engine/primitives/vector_ops.h>
#include <fosu/engine/runtime/loader.h>
#include <fosu/engine/runtime/sse_support.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <cwchar>
#include <fosu/windows_compat.h>
#include <windows.h>
#else
#include <dlfcn.h>
#include <limits.h>
#include <unistd.h>
#endif

namespace fosu { namespace internal {
#if FOSU_SIMD
#error "the core embeds only the scalar engine"
#endif
    namespace {
        // Trivial lifetime permits a host's late exit callback to initialize again
        // after library cleanup. No parser or arena lives in an engine library.
        const ParsingEngine& embedded_scalar_engine = compiled_engine;
        const ParsingEngine* selected = 0;
        nonstd::atomic_flag selecting;
#if defined(_WIN32)
        typedef HMODULE EngineLibrary;
#else
        typedef void* EngineLibrary;
#endif
        EngineLibrary library = 0;
        const StringEntry<EngineKind::Value> engine_kind_entries[] = {
            {"scalar", EngineKind::Scalar}, {"avx2", EngineKind::Avx2},   {"neon", EngineKind::Neon},
            {"sse2", EngineKind::Sse2},     {"ssse3", EngineKind::Ssse3},
        };
        const StringLookup<EngineKind::Value>
            kEngineKinds(engine_kind_entries, sizeof(engine_kind_entries) / sizeof(engine_kind_entries[0]));

#if defined(_WIN32)
        const size_t kPathCapacity = 32768;
        int module_anchor;

        struct EnginePath {
            bool ansi;
            char local[MAX_PATH];
            wchar_t wide[kPathCapacity];
        };

        bool engine_path(const char* name, EnginePath& path) {
            MEMORY_BASIC_INFORMATION info;
            if (!VirtualQuery(&module_anchor, &info, sizeof(info))) {
                return false;
            }
            HMODULE module = static_cast<HMODULE>(info.AllocationBase);
            path.ansi = windows_9x();
            if (path.ansi) {
                const DWORD length = GetModuleFileNameA(module, path.local, MAX_PATH);
                if (!length || length >= MAX_PATH) {
                    return false;
                }
                char* slash = 0;
                for (char* p = path.local; *p; ++p) {
                    if (IsDBCSLeadByte(static_cast<BYTE>(*p)) && p[1]) {
                        ++p;
                    } else if (*p == '\\') {
                        slash = p;
                    }
                }
                if (!slash) {
                    return false;
                }
                const char prefix[] = "fosu_engine_", suffix[] = ".dll";
                char filename[32];
                const size_t prefix_length = sizeof(prefix) - 1;
                const size_t name_length = std::strlen(name);
                if (prefix_length + name_length + sizeof(suffix) > sizeof(filename)) {
                    return false;
                }
                std::memcpy(filename, prefix, prefix_length);
                std::memcpy(filename + prefix_length, name, name_length);
                std::memcpy(filename + prefix_length + name_length, suffix, sizeof(suffix));
                const size_t directory_length = static_cast<size_t>(slash - path.local) + 1;
                const size_t filename_length = std::strlen(filename) + 1;
                if (directory_length + filename_length > MAX_PATH) {
                    return false;
                }
                std::memcpy(path.local + directory_length, filename, filename_length);
                return true;
            }
            typedef DWORD(WINAPI * ModuleFileNameWide)(HMODULE, LPWSTR, DWORD);
            ModuleFileNameWide module_filename =
                reinterpret_cast<ModuleFileNameWide>(kernel_proc("GetModuleFileNameW"));
            const DWORD length = module_filename ? module_filename(module, path.wide, kPathCapacity) : 0;
            if (!length || length >= kPathCapacity) {
                return false;
            }
            wchar_t* slash = std::wcsrchr(path.wide, L'\\');
            if (!slash) {
                return false;
            }
            const wchar_t prefix[] = L"fosu_engine_", suffix[] = L".dll";
            wchar_t filename[32];
            size_t offset = sizeof(prefix) / sizeof(prefix[0]) - 1;
            const size_t name_length = std::strlen(name);
            if (offset + name_length + sizeof(suffix) / sizeof(suffix[0]) >
                sizeof(filename) / sizeof(filename[0])) {
                return false;
            }
            std::wmemcpy(filename, prefix, offset);
            for (size_t i = 0; i < name_length; ++i) {
                filename[offset++] = static_cast<wchar_t>(name[i]);
            }
            std::wmemcpy(filename + offset, suffix, sizeof(suffix) / sizeof(suffix[0]));
            const size_t directory_length = static_cast<size_t>(slash - path.wide) + 1;
            const size_t filename_length = std::wcslen(filename) + 1;
            if (directory_length + filename_length > kPathCapacity) {
                return false;
            }
            std::wmemcpy(path.wide + directory_length, filename, filename_length);
            return true;
        }

        HMODULE open_engine(const EnginePath& path) {
            if (path.ansi) {
                return LoadLibraryA(path.local);
            }
            typedef HMODULE(WINAPI * LoadLibraryWide)(LPCWSTR);
            LoadLibraryWide load = reinterpret_cast<LoadLibraryWide>(kernel_proc("LoadLibraryW"));
            return load ? load(path.wide) : 0;
        }

        bool engine_file_exists(const EnginePath& path) {
            if (path.ansi) {
                return GetFileAttributesA(path.local) != INVALID_FILE_ATTRIBUTES;
            }
            typedef DWORD(WINAPI * GetFileAttributesWide)(LPCWSTR);
            GetFileAttributesWide attributes =
                reinterpret_cast<GetFileAttributesWide>(kernel_proc("GetFileAttributesW"));
            return attributes && attributes(path.wide) != INVALID_FILE_ATTRIBUTES;
        }

#else
        bool engine_path(const char* name, char (&path)[PATH_MAX]) {
            Dl_info info = {};
            if (!dladdr(reinterpret_cast<const void*>(&engine_path), &info)) {
                return false;
            }
            const char* slash = std::strrchr(info.dli_fname, '/');
            if (!slash) {
                return false;
            }
            const int length = std::snprintf(path, sizeof(path), "%.*s/libfosu_engine_%s" FOSU_ENGINE_SUFFIX,
                                             static_cast<int>(slash - info.dli_fname), info.dli_fname, name);
            return length > 0 && static_cast<size_t>(length) < sizeof(path);
        }
#endif

        const ParsingEngine* load_engine_library(const char* name) {
#if defined(_WIN32)
            EnginePath path;
            if (!engine_path(name, path)) {
                return 0;
            }
            HMODULE loaded = open_engine(path);
            if (!loaded) {
                return 0;
            }
            const ParsingEngine* (*entry)() =
                reinterpret_cast<const ParsingEngine* (*)()>(GetProcAddress(loaded, "fosu_engine_v2"));
            if (!entry) {
                FreeLibrary(loaded);
                return 0;
            }
#else
            char path[PATH_MAX];
            if (!engine_path(name, path)) {
                return 0;
            }
            void* loaded = dlopen(path, RTLD_NOW | RTLD_LOCAL);
            if (!loaded) {
                return 0;
            }
            const ParsingEngine* (*entry)() =
                reinterpret_cast<const ParsingEngine* (*)()>(dlsym(loaded, "fosu_engine_v2"));
            if (!entry) {
                dlclose(loaded);
                return 0;
            }
#endif
            library = loaded;
            return entry();
        }

        const ParsingEngine* select_engine_from_environment() {
#if defined(_WIN32)
            char request_buffer[16];
            const DWORD request_length =
                GetEnvironmentVariableA("FOSU_BACKEND", request_buffer, sizeof(request_buffer));
            if (request_length >= sizeof(request_buffer)) {
                return &embedded_scalar_engine;
            }
            const char* request = request_length ? request_buffer : FOSU_DEFAULT_BACKEND;
#else
            const char* request = std::getenv("FOSU_BACKEND");
            if (!request) {
                request = FOSU_DEFAULT_BACKEND;
            }
#endif
            if (std::strcmp(request, "auto") == 0) {
                const EngineKind::Value kinds[] = {EngineKind::Avx2, EngineKind::Neon, EngineKind::Ssse3,
                                                   EngineKind::Sse2};
                for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
                    if (engine_available(kinds[i])) {
                        const ParsingEngine* engine = load_engine_library(engine_name(kinds[i]));
                        if (engine) {
                            return engine;
                        }
                    }
                }
                return &embedded_scalar_engine;
            }
            const EngineKind::Value* kind = find_engine_kind(request);
            if (!kind || *kind == EngineKind::Scalar) {
                return &embedded_scalar_engine;
            }
            if (engine_available(*kind)) {
                const ParsingEngine* engine = load_engine_library(engine_name(*kind));
                if (engine) {
                    return engine;
                }
            }
            return &embedded_scalar_engine;
        }
    } // namespace

    const EngineKind::Value* find_engine_kind(nonstd::string_view name) { return kEngineKinds.find(name); }

    const char* engine_name(EngineKind::Value kind) {
        switch (kind) {
        case EngineKind::Scalar: return "scalar";
        case EngineKind::Avx2: return "avx2";
        case EngineKind::Neon: return "neon";
        case EngineKind::Sse2: return "sse2";
        case EngineKind::Ssse3: return "ssse3";
        }
        return 0;
    }

    bool engine_available(EngineKind::Value kind) {
        if (kind == EngineKind::Scalar) {
            return true;
        }
        bool supported = false;
#ifdef FOSU_HAS_SSE2
        if (kind == EngineKind::Sse2 || kind == EngineKind::Ssse3) {
            const fosu_dispatch::CpuFeatures features = fosu_dispatch::detect_cpu_features();
            supported = fosu_dispatch::host_supports_sse2(features);
            if (kind == EngineKind::Ssse3) {
#ifdef FOSU_HAS_SSSE3
                supported = supported && fosu_dispatch::cpu_has_ssse3(features);
#else
                supported = false;
#endif
            }
        }
#endif
#ifdef FOSU_HAS_AVX2
        if (kind == EngineKind::Avx2) {
            static const bool avx2 = fosu_dispatch::host_supports_avx2();
            supported = avx2;
        }
#endif
#ifdef FOSU_HAS_NEON
        if (kind == EngineKind::Neon) {
            static const bool neon = fosu_dispatch::host_supports_neon();
            supported = neon;
        }
#endif
#if defined(_WIN32)
        EnginePath path;
        return supported && engine_path(engine_name(kind), path) && engine_file_exists(path);
#else
        char path[PATH_MAX];
        return supported && engine_path(engine_name(kind), path) && access(path, R_OK) == 0;
#endif
    }

    // atomic-lite's clear() is a compiler barrier only on GCC, so a release fence is needed
    // before publishing `selected` to keep a concurrent selector on a weakly-ordered target from
    // observing a stale null. MSVC's clear() already emits a hardware barrier.
    void release_selected() {
#if defined(_MSC_VER)
        MemoryBarrier();
#else
        __sync_synchronize();
#endif
    }

    // The embedded scalar engine is the never-null fallback: a requested engine
    // that the build or the host cannot provide resolves to scalar rather than to
    // no engine at all (upstream returns null in that case).
    const ParsingEngine* selected_engine() {
        const ParsingEngine* engine = selected;
        if (!engine) {
            while (selecting.test_and_set()) {}
            engine = selected;
            if (!engine) {
                engine = select_engine_from_environment();
                if (!engine) {
                    engine = &embedded_scalar_engine;
                }
                selected = engine;
            }
            release_selected();
            selecting.clear();
        }
        return engine;
    }

    void unload_engine() {
        selected = 0;
        if (library) {
#if defined(_WIN32)
            FreeLibrary(library);
#else
            dlclose(library);
#endif
        }
        library = 0;
    }
}} // namespace fosu::internal
