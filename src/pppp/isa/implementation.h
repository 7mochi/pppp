// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/backend.h"
#include "pppp/isa/instruction_set.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

#if defined(_MSC_VER)
#define PPPP_ALIGNED(n) __declspec(align(n))
#else
#define PPPP_ALIGNED(n) __attribute__((aligned(n)))
#endif

namespace pppp { namespace isa {
    namespace detail {
        // The level names, indexed by the EngineKind values: SCALAR, AVX2,
        // NEON, SSE2, SSSE3, AVX, AVX512.
        inline const char* const* engine_names(size_t& count) {
            static const char* const names[] = {"scalar", "avx2", "neon", "sse2", "ssse3", "avx", "avx512"};
            count = sizeof(names) / sizeof(names[0]);
            return names;
        }
    } // namespace detail

    // The level name of an engine kind and its inverse. The tests use them;
    // selection itself looks implementations up by name in the available list.
    inline const char* name(EngineKind::Value kind) {
        size_t count = 0;
        const char* const* names = detail::engine_names(count);
        const int index = kind;
        if (index < 0 || static_cast<size_t>(index) >= count) return "unknown";
        return names[index];
    }

    inline bool from_name(const char* text, EngineKind::Value& kind) {
        if (!text) return false;
        size_t count = 0;
        const char* const* names = detail::engine_names(count);
        for (size_t i = 0; i < count; i++) {
            if (std::strcmp(names[i], text) == 0) {
                kind = static_cast<EngineKind::Value>(i);
                return true;
            }
        }
        return false;
    }

    // The compiled implementations of one component, ordered best-first so that
    // the walk in `detect_best_supported()` returns the fastest one the machine
    // can run. This is the `simdjson::internal::available_implementation_list`
    // pattern: iterate, index, look up by name, and detect.
    //
    // `Impl` is the component's implementation type. It must have a `name`
    // member and `required_instruction_sets()` and
    // `supported_by_runtime_system()` members, exactly like simdjson's
    // `implementation`.
    template <typename Impl>
    class AvailableImplementationList {
    public:
        // The list stores pointers to the singletons; iterating yields them.
        typedef const Impl* const* const_iterator;

        AvailableImplementationList(const Impl* const* impls, size_t count)
            : impls_(impls),
              count_(count),
              supported_(detect_supported_architectures(detect_cpu_features())) {}

        size_t size() const { return count_; }

        const_iterator begin() const { return impls_; }

        const_iterator end() const { return impls_ + count_; }

        const Impl& at(size_t index) const { return *impls_[index]; }

        // The compiled implementation with this name, or 0 when the component
        // has none. The environment override is looked up here, the equivalent
        // of simdjson's `get_available_implementations()["name"]` with
        // `SIMDJSON_FORCE_IMPLEMENTATION`.
        const Impl* operator[](const char* implementation_name) const {
            if (!implementation_name) return 0;
            for (size_t i = 0; i < count_; i++)
                if (std::strcmp(impls_[i]->name, implementation_name) == 0) return impls_[i];
            return 0;
        }

        // The first implementation the current CPU and OS can run. Every list
        // ends with the scalar implementation, whose required set is empty, so
        // the walk always lands on something runnable; the last-element return
        // is a fallback that lists cannot reach in practice.
        const Impl* detect_best_supported() const { return detect_best_supported(supported_); }

        // The same walk against a given feature mask, so tests can drive the
        // unsupported levels deterministically on any machine.
        const Impl* detect_best_supported(unsigned supported_sets) const {
            for (size_t i = 0; i < count_; i++) {
                const Impl* impl = impls_[i];
                // Every required bit has to be in the supported mask, simdjson's
                // `(~required_instruction_sets() & detected_instruction_sets) != 0`
                // skip written for the plain required-set semantics.
                if ((impl->required_instruction_sets() & ~supported_sets) != 0u) continue;
                if (!impl->supported_by_runtime_system()) continue;
                return impl;
            }
            return count_ ? impls_[count_ - 1] : 0;
        }

        // The mask `detect_best_supported()` checks against.
        unsigned supported_architectures() const { return supported_; }

    private:
        const Impl* const* impls_;
        size_t count_;
        unsigned supported_;
    };

    // Chooses an engine once, from the `PPPP_ISA` override, then
    // `detect_best_supported()`. An unknown or unsupported name falls back to
    // the detection, the equivalent of simdjson's
    // `SIMDJSON_FORCE_IMPLEMENTATION`. Both components run this at static init
    // and cache the result, so the selection procedure lives here once instead
    // of in each dispatcher.
    template <typename Impl>
    const Impl* select_engine(const AvailableImplementationList<Impl>& available) {
        const char* text = std::getenv("PPPP_ISA");
        if (text && *text && std::strcmp(text, "auto") != 0) {
            const Impl* forced = available[text];
            if (forced && forced->supported_by_runtime_system()) return forced;
        }
        return available.detect_best_supported();
    }

    // The process-wide dispatch of one component: the compiled list and the
    // selected implementation. Every component registers its own list and keeps
    // its own API; the selection procedure and the state live here once.
    template <typename Impl>
    class EngineDispatch {
    public:
        EngineDispatch(const Impl* const* implementations, size_t count, const Impl& fallback)
            : available_(implementations, count),
              active_(&fallback) {
            active_ = select_engine(available_);
        }

        const AvailableImplementationList<Impl>& available() const { return available_; }

        const Impl*& active() { return active_; }

        const Impl* find(EngineKind::Value kind) const {
            for (size_t i = 0; i < available_.size(); ++i)
                if (available_.at(i).kind == kind) return &available_.at(i);
            return 0;
        }

        void force(EngineKind::Value kind, const Impl& fallback) {
            const Impl* impl = find(kind);
            active_ = impl ? impl : &fallback;
        }

    private:
        AvailableImplementationList<Impl> available_;
        const Impl* active_;
    };
}} // namespace pppp::isa
