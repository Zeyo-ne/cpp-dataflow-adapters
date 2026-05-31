#pragma once

#include <iterator>
#include <utility>

#include "processing/common.h"

template <typename Range>
// этот класс превращает обычный контейнер в первый источник данных для
// пайплайна. сам контейнер не копируется без необходимости.
// NOLINTBEGIN(readability-identifier-naming)
class DataFlow {
public:
  // эти alias-ы помогают дальше писать код не через исходный шаблонный тип, а
  // через уже нормализованные типы хранения и обхода.
  using storage_type = detail::stored_t<Range>;
  using base_range = detail::unwrapped_t<storage_type>;
  using value_type = detail::range_value_t<base_range>;

  // конструктор сохраняет контейнер в правильной форме:
  // либо как ссылку на внешний объект, либо как собственное значение.
  explicit DataFlow(Range &&range)
      : range_(detail::Store(std::forward<Range>(range))) {}

  // begin/end просто проксируют обход к исходному контейнеру.
  auto begin() { return std::begin(detail::Unwrap(range_)); }

  auto end() { return std::end(detail::Unwrap(range_)); }

  auto begin() const { return std::begin(detail::Unwrap(range_)); }

  auto end() const { return std::end(detail::Unwrap(range_)); }

private:
  storage_type range_;
};
// NOLINTEND(readability-identifier-naming)

// эта фабричная функция делает запись короче и удобнее для пользователя.
template <typename Container> auto AsDataFlow(Container &&container) {
  return DataFlow<Container>(std::forward<Container>(container));
}
