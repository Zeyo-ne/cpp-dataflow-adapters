#pragma once

#include <utility>

#include "processing/common.h"
#include "processing/filter.h"
#include "processing/transform.h"

// этот адаптер не придумывает новый способ обхода. он просто комбинирует уже
// существующие фильтрацию и преобразование для потока optional-значений.
class DropNulloptAdapter {
public:
  template <typename Range> auto operator()(Range &&range) const {
    // сначала оставляем только те элементы, в которых реально есть значение.
    auto HasValue = [](const auto &optional_value) {
      static_assert(detail::optional_like<decltype(optional_value)>);
      return optional_value.has_value();
    };

    // затем снимаем оболочку optional и отдаём само внутреннее значение.
    auto UnwrapValue = [](auto &&optional_value) -> decltype(auto) {
      return *std::forward<decltype(optional_value)>(optional_value);
    };

    return Transform(UnwrapValue)(Filter(HasValue)(std::forward<Range>(range)));
  }
};

// фабрика делает использование адаптера единообразным.
inline auto DropNullopt() { return DropNulloptAdapter{}; }
