#pragma once

#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>

#include "processing/common.h"

template <typename Range, typename Func>
// этот поток ничего не меняет заранее. преобразование выполняется только тогда,
// когда пользователь реально берёт очередной элемент через итератор.
// NOLINTBEGIN(readability-identifier-naming)
class TransformFlow {
public:
  // alias-ы ниже один раз вычисляют все важные типы, чтобы потом не повторять
  // длинные шаблонные выражения.
  using storage_type = detail::stored_t<Range>;
  using base_range = detail::unwrapped_t<storage_type>;
  using base_iterator = detail::iterator_t<base_range>;
  using base_sentinel = detail::sentinel_t<base_range>;
  using base_reference = detail::range_reference_t<base_range>;
  using value_type =
      std::remove_cvref_t<std::invoke_result_t<Func &, base_reference>>;

  // итератор хранит позицию в исходном диапазоне и указатель на функцию
  // преобразования. собственного массива результатов у него нет.
  class Iterator {
  public:
    using iterator_category = std::input_iterator_tag;
    using iterator_concept = std::input_iterator_tag;
    using difference_type = std::ptrdiff_t;
    using value_type =
        std::remove_cvref_t<std::invoke_result_t<Func &, base_reference>>;

    Iterator() = default;

    Iterator(base_iterator current, base_sentinel end, Func *func)
        : current_(std::move(current)), end_(std::move(end)), func_(func) {}

    // при разыменовании берём текущий элемент исходного диапазона и сразу
    // пропускаем его через пользовательскую функцию.
    decltype(auto) operator*() const { return std::invoke(*func_, *current_); }

    // переход вперёд у transform простой: достаточно сдвинуть базовый итератор.
    Iterator &operator++() {
      ++current_;
      return *this;
    }

    Iterator operator++(int) {
      Iterator copy(*this);
      ++(*this);
      return copy;
    }

    friend bool operator==(const Iterator &it, std::default_sentinel_t) {
      return it.current_ == it.end_;
    }

    friend bool operator==(std::default_sentinel_t sentinel,
                           const Iterator &it) {
      return it == sentinel;
    }

    friend bool operator!=(const Iterator &it,
                           std::default_sentinel_t sentinel) {
      return !(it == sentinel);
    }

    friend bool operator!=(std::default_sentinel_t sentinel,
                           const Iterator &it) {
      return !(it == sentinel);
    }

  private:
    base_iterator current_{};
    base_sentinel end_{};
    Func *func_ = nullptr;
  };

  TransformFlow(Range &&range, Func func)
      : range_(detail::Store(std::forward<Range>(range))),
        func_(std::move(func)) {}

  // begin создаёт итератор на начало исходного диапазона и передаёт ему доступ
  // к функции преобразования.
  auto begin() {
    return Iterator(std::begin(detail::Unwrap(range_)),
                    std::end(detail::Unwrap(range_)), &func_);
  }

  auto begin() const {
    return Iterator(std::begin(detail::Unwrap(range_)),
                    std::end(detail::Unwrap(range_)),
                    const_cast<Func *>(&func_));
  }

  std::default_sentinel_t end() const { return {}; }

private:
  storage_type range_;
  // no_unique_address позволяет не тратить память, если callable пустой,
  // например обычная stateless-лямбда.
  [[no_unique_address]] Func func_;
};
// NOLINTEND(readability-identifier-naming)

template <typename Func>
// адаптер хранит только функцию. конкретный обход появится позже, когда справа
// от pipe к нему подключат диапазон.
class TransformAdapter {
public:
  explicit TransformAdapter(Func func) : func_(std::move(func)) {}

  template <typename Range> auto operator()(Range &&range) const {
    return TransformFlow<Range, Func>(std::forward<Range>(range), func_);
  }

private:
  [[no_unique_address]] Func func_;
};

// фабрика позволяет создавать этот адаптер без явного указания шаблонного типа.
template <typename Func> auto Transform(Func func) {
  return TransformAdapter<Func>(std::move(func));
}
