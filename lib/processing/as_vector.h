#pragma once

#include <utility>
#include <vector>

#include "processing/common.h"

// этот адаптер собирает все элементы из ленивого пайплайна в обычный vector.
// после него результат уже полностью материализован в памяти.
class AsVectorAdapter {
public:
  template <typename Range> auto operator()(Range &&range) const {
    // тип элемента будущего vector берётся из типа значений входного диапазона.
    using value_type = detail::range_value_t<std::remove_reference_t<Range>>;
    std::vector<value_type> result;

    // проходим по всему диапазону и добавляем элементы в результирующий vector.
    for (auto &&item : range) {
      result.emplace_back(std::forward<decltype(item)>(item));
    }

    return result;
  }
};

// фабрика нужна только для удобной записи в pipe.
inline auto AsVector() { return AsVectorAdapter{}; }
