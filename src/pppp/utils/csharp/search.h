#pragma once

#include "pppp/utils/csharp/math.h"

#include <cstddef>
#include <vector>

namespace pppp { namespace utils {
    namespace internal {
        inline int compare_to(double element, double value) { return utils::compare_to(element, value); }

        inline int compare_to(int element, int value) {
            return element < value ? -1 : (value < element ? 1 : 0);
        }

        template <typename T>
        int compare_to(const T& element, const T& value) {
            return element.compare_to(value);
        }
    } // namespace internal

    // .NET 8 List<T>.BinarySearch
    // https://github.com/dotnet/runtime/blob/26d2fafe1c84107e03ccdd8d6d8974ee7b49d9a5/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/ArraySortHelper.cs#L352
    template <typename T>
    int binary_search(const std::vector<T>& list, const T& value) {
        int lo = 0;
        int hi = static_cast<int>(list.size()) - 1;
        while (lo <= hi) {
            const int i = lo + ((hi - lo) >> 1);
            const int order = internal::compare_to(list[static_cast<size_t>(i)], value);
            if (order == 0) return i;
            if (order < 0) lo = i + 1;
            else hi = i - 1;
        }
        return ~lo;
    }
}} // namespace pppp::utils
