#ifndef FOSU_ENGINE_RUNTIME_SSE_SUPPORT_H
#define FOSU_ENGINE_RUNTIME_SSE_SUPPORT_H

#include <fosu/engine/runtime/cpu_features.h>

#if defined(_WIN32) && (defined(_M_IX86) || defined(__i386__))
#include <fosu/windows_compat.h>
#endif

namespace fosu_dispatch {
    inline bool host_supports_sse2(const CpuFeatures& features) {
        if (!cpu_has_sse2(features)) {
            return false;
        }
#if defined(_WIN32) && (defined(_M_IX86) || defined(__i386__))
        // Windows must support saving XMM state as well as the CPU itself.
        typedef BOOL(WINAPI * ProcessorFeature)(DWORD);
        ProcessorFeature feature =
            reinterpret_cast<ProcessorFeature>(fosu::internal::kernel_proc("IsProcessorFeaturePresent"));
        return feature && feature(10); // PF_XMMI64_INSTRUCTIONS_AVAILABLE
#else
        return true;
#endif
    }
} // namespace fosu_dispatch

#endif
