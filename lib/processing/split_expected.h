#pragma once

#include <type_traits>
#include <utility>
#include <vector>

#include "processing/common.h"

// этот адаптер завершает работу с потоком expected-значений и раскладывает
// успешные результаты и ошибки в две разные коллекции.
class SplitExpectedAdapter {
public:
  template <typename Range> auto operator()(Range &&range) const {
    // сначала убеждаемся, что элементы диапазона действительно похожи на
    // std::expected.
    using item_type = detail::range_value_t<std::remove_reference_t<Range>>;

    static_assert(detail::expected_like<item_type>);

    // дальше извлекаем тип полезного значения и тип ошибки.
    using value_type = typename std::remove_cvref_t<item_type>::value_type;
    using error_type = typename std::remove_cvref_t<item_type>::error_type;

    // в эти vector-ы будут собираться ошибки и успешные результаты.
    std::vector<error_type> unexpected_values;
    std::vector<value_type> expected_values;

    // каждый элемент идёт либо в список ошибок, либо в список успешных
    // значений.
    for (auto &&item : range) {
      if (item.has_value()) {
        expected_values.emplace_back(
            std::forward<decltype(item)>(item).value());
      } else {
        unexpected_values.emplace_back(
            std::forward<decltype(item)>(item).error());
      }
    }

    return std::make_pair(std::move(unexpected_values),
                          std::move(expected_values));
  }
};

// фабрика оставляет интерфейс таким же коротким, как у остальных адаптеров.
inline auto SplitExpected() { return SplitExpectedAdapter{}; }
