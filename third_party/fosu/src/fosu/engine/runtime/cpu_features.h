#ifndef FOSU_ENGINE_RUNTIME_CPU_FEATURES_H
#define FOSU_ENGINE_RUNTIME_CPU_FEATURES_H

#include <fosu/types.h>

#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
#include <intrin.h>
#elif defined(__x86_64__) || defined(__i386__)
#include <cpuid.h>
#endif

#if defined(__aarch64__) && defined(__linux__)
#include <asm/hwcap.h>
#include <elf.h>
#include <sys/auxv.h>
#endif

namespace fosu_dispatch {
    using fosu::u32;
    using fosu::u64;

    inline bool host_supports_neon() {
#if defined(__aarch64__) && defined(__APPLE__)
        return true; // Required by the Apple arm64 platform.
#elif defined(__aarch64__) && defined(__linux__)
        return (getauxval(AT_HWCAP) & HWCAP_ASIMD) != 0;
#else
        return false;
#endif
    }

    // CPUID feature bits and OS-enabled extended register state.
    struct CpuFeatures {
        u32 leaf1;
        u32 leaf1_edx;
        u32 leaf7;
        u32 extended;
        u64 xcr0;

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

    const u32 avx_leaf1 = (1u << 26) | (1u << 27) | (1u << 28);
    inline bool supports_avx(const CpuFeatures& f) {
        return (f.leaf1 & avx_leaf1) == avx_leaf1 && (f.xcr0 & 6) == 6;
    }
    inline bool supports_fma(const CpuFeatures& f) {
        return supports_avx(f) && (f.leaf1 & (1u << 12)) != 0;
    }
    inline bool supports_avx2_instructions(const CpuFeatures& f) {
        return supports_avx(f) && (f.leaf7 & (1u << 5)) != 0;
    }
    inline bool supports_avx512f(const CpuFeatures& f) {
        return supports_avx(f) && (f.leaf7 & (1u << 16)) != 0 && (f.xcr0 & 0xe6) == 0xe6;
    }

    // The existing parser engine requires all of x86-64-v3, not just AVX2.
    const u32 required_leaf1 = (1u << 0) | (1u << 9) | (1u << 12) | (1u << 13) | (1u << 19) | (1u << 20) |
                               (1u << 22) | (1u << 23) | (1u << 26) | (1u << 27) | (1u << 28) | (1u << 29);
    const u32 required_leaf7 = (1u << 3) | (1u << 5) | (1u << 8);
    const u32 required_extended = (1u << 0) | (1u << 5);
    inline bool supports_avx2(const CpuFeatures& f) {
        return (f.leaf1 & required_leaf1) == required_leaf1 && (f.leaf7 & required_leaf7) == required_leaf7 &&
               (f.extended & required_extended) == required_extended && (f.xcr0 & 6) == 6;
    }
    // MSVC /arch:AVX512 permits the F, DQ, CD, BW and VL extensions in addition to AVX2.
    // Require the same conservative feature set for the math kernel on all compilers.
    const u32 avx512_kernel_leaf7 = (1u << 16) | (1u << 17) | (1u << 28) | (1u << 30) | (1u << 31);
    inline bool supports_avx512_kernel(const CpuFeatures& f) {
        return supports_avx2(f) && supports_avx512f(f) &&
               (f.leaf7 & avx512_kernel_leaf7) == avx512_kernel_leaf7;
    }
    inline CpuFeatures detect_cpu_features() {
        CpuFeatures f;
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
        // CPUID is present on the minimum supported x86 processor (i586).
        int registers[4];
        __cpuid(registers, 0);
        const u32 max_basic = static_cast<u32>(registers[0]);
        if (max_basic < 1) {
            return f;
        }
        __cpuidex(registers, 1, 0);
        f.leaf1 = static_cast<u32>(registers[2]);
        f.leaf1_edx = static_cast<u32>(registers[3]);
        if ((f.leaf1 & avx_leaf1) == avx_leaf1) {
            f.xcr0 = _xgetbv(0);
        }
        if (max_basic >= 7) {
            __cpuidex(registers, 7, 0);
            f.leaf7 = static_cast<u32>(registers[1]);
        }
        __cpuid(registers, static_cast<int>(0x80000000u));
        if (static_cast<u32>(registers[0]) >= 0x80000001u) {
            __cpuid(registers, static_cast<int>(0x80000001u));
            f.extended = static_cast<u32>(registers[2]);
        }
#elif defined(__x86_64__) || defined(__i386__)
        unsigned a, b, c, d;
        const unsigned max_basic = __get_cpuid_max(0, 0);
        if (max_basic < 1) {
            return f;
        }
        __cpuid(1, a, b, c, d);
        f.leaf1 = c;
        f.leaf1_edx = d;
        if ((f.leaf1 & avx_leaf1) == avx_leaf1) {
            unsigned lo, hi;
            __asm__ volatile("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
            f.xcr0 = (static_cast<u64>(hi) << 32) | lo;
        }
        if (max_basic >= 7) {
            __cpuid_count(7, 0, a, b, c, d);
            f.leaf7 = b;
        }
        if (__get_cpuid(0x80000001, &a, &b, &c, &d)) {
            f.extended = c;
        }
#endif
        return f;
    }
    inline bool host_supports_avx2() {
#if defined(_M_X64) || defined(__x86_64__)
        return supports_avx2(detect_cpu_features());
#else
        // The parser's AVX2 library is still built only for x86-64.
        return false;
#endif
    }
} // namespace fosu_dispatch

#endif
