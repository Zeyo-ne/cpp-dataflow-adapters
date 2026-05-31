#pragma once

#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <utility>

#include "processing/common.h"

template <typename Range>
// этот поток берёт пути из предыдущего этапа и по одному открывает
// соответствующие файлы.
// NOLINTBEGIN(readability-identifier-naming)
class OpenFilesFlow {
public:
  // alias-ы описывают типы входного диапазона и то, что наружу после адаптера
  // будут отдаваться объекты std::ifstream.
  using storage_type = detail::stored_t<Range>;
  using base_range = detail::unwrapped_t<storage_type>;
  using base_iterator = detail::iterator_t<base_range>;
  using base_sentinel = detail::sentinel_t<base_range>;
  using value_type = std::ifstream;

  // итератор хранит позицию по путям и один живой файловый поток, который
  // переоткрывается при переходе к следующему элементу.
  class Iterator {
  public:
    using iterator_category = std::input_iterator_tag;
    using iterator_concept = std::input_iterator_tag;
    using difference_type = std::ptrdiff_t;
    using value_type = std::ifstream;

    Iterator() = default;

    Iterator(base_iterator current, base_sentinel end)
        : current_(std::move(current)), end_(std::move(end)) {
      OpenCurrent();
    }

    // при разыменовании пользователь получает открытый файловый поток.
    std::ifstream &operator*() { return *file_; }

    const std::ifstream &operator*() const { return *file_; }

    Iterator &operator++() {
      ++current_;
      OpenCurrent();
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
    // здесь происходит вся работа с файлом:
    // старый поток закрывается, а новый открывается по текущему пути.
    void OpenCurrent() {
      if (file_ == nullptr) {
        file_ = std::make_shared<std::ifstream>();
      } else {
        file_->close();
        file_->clear();
      }

      if (current_ == end_) {
        return;
      }

      file_->open(std::filesystem::path(*current_));
    }

    base_iterator current_{};
    base_sentinel end_{};
    // shared_ptr позволяет копиям input-итератора делить одно и то же состояние
    // потока, что ближе к ожидаемой семантике однопроходного обхода.
    std::shared_ptr<std::ifstream> file_ = std::make_shared<std::ifstream>();
  };

  explicit OpenFilesFlow(Range &&range)
      : range_(detail::Store(std::forward<Range>(range))) {}

  // begin создаёт итератор на первый путь и сразу пытается открыть файл.
  auto begin() {
    return Iterator(std::begin(detail::Unwrap(range_)),
                    std::end(detail::Unwrap(range_)));
  }

  auto begin() const {
    return Iterator(std::begin(detail::Unwrap(range_)),
                    std::end(detail::Unwrap(range_)));
  }

  std::default_sentinel_t end() const { return {}; }

private:
  storage_type range_;
};
// NOLINTEND(readability-identifier-naming)

// адаптер не хранит параметров, поэтому это просто пустой объект-обёртка.
class OpenFilesAdapter {
public:
  template <typename Range> auto operator()(Range &&range) const {
    return OpenFilesFlow<Range>(std::forward<Range>(range));
  }
};

// фабрика нужна для единообразного синтаксиса вместе с остальными адаптерами.
inline auto OpenFiles() { return OpenFilesAdapter{}; }
