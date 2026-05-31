#pragma once

#include <functional>
#include <iterator>
#include <utility>

#include "processing/common.h"

template <typename Range, typename Predicate>
// этот поток лениво отбрасывает элементы, которые не проходят проверку
// предикатом.
// NOLINTBEGIN(readability-identifier-naming)
class FilterFlow {
public:
  // alias-ы описывают, какой диапазон реально хранится внутри и какими
  // итераторами он обходится.
  using storage_type = detail::stored_t<Range>;
  using base_range = detail::unwrapped_t<storage_type>;
  using base_iterator = detail::iterator_t<base_range>;
  using base_sentinel = detail::sentinel_t<base_range>;
  using value_type = detail::range_value_t<base_range>;

  // итератор знает, где находится сейчас, где конец диапазона и каким
  // предикатом нужно проверять элементы.
  class Iterator {
  public:
    using iterator_category = std::input_iterator_tag;
    using iterator_concept = std::input_iterator_tag;
    using difference_type = std::ptrdiff_t;
    using value_type = detail::range_value_t<base_range>;

    Iterator() = default;

    Iterator(base_iterator current, base_sentinel end, Predicate *predicate)
        : current_(std::move(current)), end_(std::move(end)),
          predicate_(predicate) {
      Satisfy();
    }

    // после фильтрации возвращается сам исходный элемент без копирования.
    decltype(auto) operator*() const { return *current_; }

    // после каждого сдвига сразу ищем следующий подходящий элемент.
    Iterator &operator++() {
      ++current_;
      Satisfy();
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
    // весь смысл итератора сводится к переходу к следующему подходящему
    // элементу, поэтому проверка вынесена в отдельный helper.
    void Satisfy() {
      while (current_ != end_ &&
             !static_cast<bool>(std::invoke(*predicate_, *current_))) {
        ++current_;
      }
    }

    base_iterator current_{};
    base_sentinel end_{};
    Predicate *predicate_ = nullptr;
  };

  FilterFlow(Range &&range, Predicate predicate)
      : range_(detail::Store(std::forward<Range>(range))),
        predicate_(std::move(predicate)) {}

  // begin сразу приводит первый итератор к валидному элементу, который прошёл
  // фильтр.
  auto begin() {
    return Iterator(std::begin(detail::Unwrap(range_)),
                    std::end(detail::Unwrap(range_)), &predicate_);
  }

  auto begin() const {
    return Iterator(std::begin(detail::Unwrap(range_)),
                    std::end(detail::Unwrap(range_)),
                    const_cast<Predicate *>(&predicate_));
  }

  std::default_sentinel_t end() const { return {}; }

private:
  storage_type range_;
  // если предикат пустой, место под него может быть оптимизировано
  // компилятором.
  [[no_unique_address]] Predicate predicate_;
};
// NOLINTEND(readability-identifier-naming)

template <typename Predicate>
// адаптер отделяет настройку фильтра от конкретного диапазона. благодаря этому
// его удобно передавать в пайплайн как самостоятельный объект.
class FilterAdapter {
public:
  explicit FilterAdapter(Predicate predicate)
      : predicate_(std::move(predicate)) {}

  template <typename Range> auto operator()(Range &&range) const {
    return FilterFlow<Range, Predicate>(std::forward<Range>(range), predicate_);
  }

private:
  [[no_unique_address]] Predicate predicate_;
};

// фабрика делает вызов короче и убирает необходимость писать шаблонные
// аргументы.
template <typename Predicate> auto Filter(Predicate predicate) {
  return FilterAdapter<Predicate>(std::move(predicate));
}
