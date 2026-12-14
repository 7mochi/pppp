#pragma once

#include "pppp/config.h"

#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
#include <intrin.h>
#elif defined(__x86_64__) || defined(__i386__)
#include <cpuid.h>
#endif

#if defined(_WIN32) && (defined(_M_IX86) || defined(__i386__))
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#if defined(__aarch64__) && defined(__linux__)
#include <asm/hwcap.h>
#include <elf.h>
#include <sys/auxv.h>
#endif

namespace pppp { namespace isa {
    inline bool supports_neon() {
#if defined(__aarch64__) && defined(__APPLE__)
        return true; // Required by the Apple arm64 platform.
#elif defined(_M_ARM64)
        return true; // Required by the Windows arm64 platform.
#elif defined(__aarch64__) && defined(__linux__)
        return (getauxval(AT_HWCAP) & HWCAP_ASIMD) != 0;
#else
        return false;
#endif
    }

    // CPUID feature bits and OS-enabled extended register state.
    struct CpuFeatures {
        unsigned leaf1;
        unsigned leaf1_edx;
        unsigned leaf7;
        unsigned extended;
        pppp_uint64 xcr0;

        CpuFeatures()
            : leaf1(0),
              leaf1_edx(0),
              leaf7(0),
              extended(0),
              xcr0(0) {}
    };

    // These legacy SIMD predicates describe hardware only. A 32-bit Windows caller
    // must also check OS support for XMM state before executing SSE instructions.
    inline bool cpu_has_mmx(const CpuFeatures& f) { return (f.leaf1_edx & (1u << 23)) != 0; }
    inline bool cpu_has_sse(const CpuFeatures& f) { return (f.leaf1_edx & (1u << 25)) != 0; }
    inline bool cpu_has_sse2(const CpuFeatures& f) { return (f.leaf1_edx & (1u << 26)) != 0; }
    inline bool cpu_has_sse3(const CpuFeatures& f) { return (f.leaf1 & (1u << 0)) != 0; }
    inline bool cpu_has_ssse3(const CpuFeatures& f) { return (f.leaf1 & (1u << 9)) != 0; }
    inline bool cpu_has_sse41(const CpuFeatures& f) { return (f.leaf1 & (1u << 19)) != 0; }
    inline bool cpu_has_sse42(const CpuFeatures& f) { return (f.leaf1 & (1u << 20)) != 0; }

    const unsigned avx_leaf1 = (1u << 26) | (1u << 27) | (1u << 28);
    inline bool supports_avx(const CpuFeatures& f) {
        return (f.leaf1 & avx_leaf1) == avx_leaf1 && (f.xcr0 & 6) == 6;
    }
    inline bool supports_fma(const CpuFeatures& f) { return supports_avx(f) && (f.leaf1 & (1u << 12)) != 0; }
    inline bool supports_avx2_instructions(const CpuFeatures& f) {
        return supports_avx(f) && (f.leaf7 & (1u << 5)) != 0;
    }
    inline bool supports_avx512f(const CpuFeatures& f) {
        if (!supports_avx(f) || (f.leaf7 & (1u << 16)) == 0) return false;

        bool os_support = (f.xcr0 & 0xe6) == 0xe6;
#if defined(__APPLE__) && defined(__x86_64__)
        // On darwin, machines with AVX512 support, by default, threads are created with
        // AVX512 masked off in XCR0 and an AVX-sized savearea is used.
        // However, AVX512 capabilities are advertised in the commpage and via sysctl.
        // for more information, check:
        //  - https://github.com/apple/darwin-xnu/blob/0a798f6738bc1db01281fc08ae024145e84df927/osfmk/i386/fpu.c#L175-L201
        //  - https://github.com/golang/go/issues/43089
        //  - https://github.com/numpy/numpy/issues/19319
        if (!os_support) {
            const pppp_uint64 commpage = static_cast<pppp_uint64>(0x00007fffffe00000ULL);
            const unsigned short version =
                *reinterpret_cast<const unsigned short*>(commpage + static_cast<pppp_uint64>(0x01E));
            if (version > 12) {
                const pppp_uint64 capabilities =
                    *reinterpret_cast<const pppp_uint64*>(commpage + static_cast<pppp_uint64>(0x010));
                os_support = (capabilities & static_cast<pppp_uint64>(0x0000004000000000ULL)) != 0;
            }
        }
#endif
        return os_support;
    }

    // The AVX2 engine requires all of x86-64-v3, not just AVX2.
    const unsigned required_leaf1 = (1u << 0) | (1u << 9) | (1u << 12) | (1u << 13) | (1u << 19) |
                                    (1u << 20) | (1u << 22) | (1u << 23) | (1u << 26) | (1u << 27) |
                                    (1u << 28) | (1u << 29);
    const unsigned required_leaf7 = (1u << 3) | (1u << 5) | (1u << 8);
    const unsigned required_extended = (1u << 0) | (1u << 5);
    inline bool supports_avx2(const CpuFeatures& f) {
        return (f.leaf1 & required_leaf1) == required_leaf1 && (f.leaf7 & required_leaf7) == required_leaf7 &&
               (f.extended & required_extended) == required_extended && (f.xcr0 & 6) == 6;
    }
    // MSVC /arch:AVX512 permits the F, DQ, CD, BW and VL extensions in addition to AVX2.
    // Require the same conservative feature set for the math kernel on all compilers.
    const unsigned avx512_kernel_leaf7 = (1u << 16) | (1u << 17) | (1u << 28) | (1u << 30) | (1u << 31);
    inline bool supports_avx512(const CpuFeatures& f) {
        return supports_avx2(f) && supports_avx512f(f) &&
               (f.leaf7 & avx512_kernel_leaf7) == avx512_kernel_leaf7;
    }

    inline CpuFeatures detect_cpu_features() {
        CpuFeatures f;
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
        // CPUID is present on the minimum supported x86 processor (i586).
        int registers[4];
        __cpuid(registers, 0);
        const unsigned max_basic = static_cast<unsigned>(registers[0]);
        if (max_basic < 1) return f;
        __cpuidex(registers, 1, 0);
        f.leaf1 = static_cast<unsigned>(registers[2]);
        f.leaf1_edx = static_cast<unsigned>(registers[3]);
        if ((f.leaf1 & avx_leaf1) == avx_leaf1) f.xcr0 = _xgetbv(0);
        if (max_basic >= 7) {
            __cpuidex(registers, 7, 0);
            f.leaf7 = static_cast<unsigned>(registers[1]);
        }
        __cpuid(registers, static_cast<int>(0x80000000u));
        if (static_cast<unsigned>(registers[0]) >= 0x80000001u) {
            __cpuid(registers, static_cast<int>(0x80000001u));
            f.extended = static_cast<unsigned>(registers[2]);
        }
#elif defined(__x86_64__) || defined(__i386__)
        unsigned a, b, c, d;
        const unsigned max_basic = __get_cpuid_max(0, 0);
        if (max_basic < 1) return f;
        __cpuid(1, a, b, c, d);
        f.leaf1 = c;
        f.leaf1_edx = d;
        if ((f.leaf1 & avx_leaf1) == avx_leaf1) {
            unsigned lo, hi;
            // named form of xgetbv not supported on OSX, so must use byte form, see:
            // https://github.com/asmjit/asmjit/issues/78
            __asm__(".byte 0x0F, 0x01, 0xd0" : "=a"(lo), "=d"(hi) : "c"(0));
            f.xcr0 = (static_cast<pppp_uint64>(hi) << 32) | lo;
        }
        if (max_basic >= 7) {
            __cpuid_count(7, 0, a, b, c, d);
            f.leaf7 = b;
        }
        if (__get_cpuid(0x80000001, &a, &b, &c, &d)) f.extended = c;
#endif
        return f;
    }

    inline bool supports_sse2(const CpuFeatures& f) {
        if (!cpu_has_sse2(f)) return false;
#if defined(_WIN32) && (defined(_M_IX86) || defined(__i386__))
        // Windows must support saving XMM state as well as the CPU itself.
        typedef BOOL(WINAPI * processor_feature)(DWORD);
        HMODULE kernel = GetModuleHandleA("kernel32.dll");
        processor_feature feature = kernel ? reinterpret_cast<processor_feature>(reinterpret_cast<void*>(
                                                 GetProcAddress(kernel, "IsProcessorFeaturePresent")))
                                           : 0;
        return feature && feature(10); // PF_XMMI64_INSTRUCTIONS_AVAILABLE
#else
        return true;
#endif
    }
}} // namespace pppp::isa
