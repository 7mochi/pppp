#ifndef FOSU_WINDOWS_COMPAT_H
#define FOSU_WINDOWS_COMPAT_H

#include <cstring>
#include <cwchar>
#include <new>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace fosu { namespace internal {
    inline bool windows_9x() {
#if defined(_WIN64)
        return false;
#else
        return (GetVersion() & 0x80000000ul) != 0;
#endif
    }

    inline FARPROC kernel_proc(const char* name) {
        return GetProcAddress(GetModuleHandleA("kernel32.dll"), name);
    }

    // Win9x and early NT versions do not consistently support CP_UTF8 with strict flags.
    inline wchar_t* legacy_utf8_to_wide(const char* path) {
        wchar_t* wide = new (std::nothrow) wchar_t[std::strlen(path) + 1];
        if (!wide) {
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
            return 0;
        }
        const unsigned char* input = reinterpret_cast<const unsigned char*>(path);
        wchar_t* output = wide;
        for (;;) {
            if (!*input) {
                *output = 0;
                return wide;
            }
            unsigned long value = *input++;
            unsigned count = 0;
            unsigned long minimum = 0;
            if (value < 0x80) {
                *output++ = static_cast<wchar_t>(value);
                continue;
            } else if (value >= 0xc2 && value <= 0xdf) {
                value &= 0x1f;
                count = 1;
                minimum = 0x80;
            } else if (value >= 0xe0 && value <= 0xef) {
                value &= 0x0f;
                count = 2;
                minimum = 0x800;
            } else if (value >= 0xf0 && value <= 0xf4) {
                value &= 0x07;
                count = 3;
                minimum = 0x10000;
            } else {
                break;
            }
            while (count && (*input & 0xc0) == 0x80) {
                value = (value << 6) | (*input++ & 0x3f);
                --count;
            }
            if (count || value < minimum || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff)) {
                break;
            }
            if (value >= 0x10000) {
                value -= 0x10000;
                *output++ = static_cast<wchar_t>(0xd800 + (value >> 10));
                value = 0xdc00 + (value & 0x3ff);
            }
            *output++ = static_cast<wchar_t>(value);
        }
        delete[] wide;
        SetLastError(ERROR_NO_UNICODE_TRANSLATION);
        return 0;
    }

    inline wchar_t* utf8_to_wide(const char* path, bool ansi) {
        if (ansi) {
            return legacy_utf8_to_wide(path);
        }
        const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, 0, 0);
        if (!length) {
            const DWORD error = GetLastError();
            if (error == ERROR_INVALID_FLAGS || error == ERROR_INVALID_PARAMETER) {
                return legacy_utf8_to_wide(path);
            }
            return 0;
        }
        wchar_t* wide = new (std::nothrow) wchar_t[length];
        if (!wide) {
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
            return 0;
        }
        if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide, length)) {
            const DWORD error = GetLastError();
            delete[] wide;
            SetLastError(error);
            return 0;
        }
        return wide;
    }

    inline char* wide_to_ansi(const wchar_t* wide) {
        const int bytes = WideCharToMultiByte(CP_ACP, 0, wide, -1, 0, 0, 0, 0);
        if (!bytes) {
            return 0;
        }
        char* local = new (std::nothrow) char[bytes];
        const size_t length = std::wcslen(wide) + 1;
        wchar_t* roundtrip = new (std::nothrow) wchar_t[length];
        const bool valid = local && roundtrip &&
                           WideCharToMultiByte(CP_ACP, 0, wide, -1, local, bytes, 0, 0) &&
                           MultiByteToWideChar(CP_ACP, 0, local, -1, roundtrip, static_cast<int>(length)) &&
                           std::wcscmp(wide, roundtrip) == 0;
        const DWORD error = !local || !roundtrip ? ERROR_NOT_ENOUGH_MEMORY : ERROR_NO_UNICODE_TRANSLATION;
        delete[] roundtrip;
        if (!valid) {
            delete[] local;
            SetLastError(error);
            return 0;
        }
        return local;
    }
}} // namespace fosu::internal

#endif
