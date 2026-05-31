#pragma once

#include <istream>
#include <iterator>
#include <memory>
#include <string>
#include <utility>

#include "processing/common.h"

template <typename Range>
// этот поток принимает диапазон открытых stream-ов и по очереди отдаёт строки,
// разделённые любым символом из набора delimiters.
// NOLINTBEGIN(readability-identifier-naming)
class SplitFlow {
public:
  // здесь описаны типы исходного диапазона и итогового значения, которое будет
  // видеть пользователь. после split это всегда std::string.
  using storage_type = detail::stored_t<Range>;
  using base_range = detail::unwrapped_t<storage_type>;
  using base_iterator = detail::iterator_t<base_range>;
  using base_sentinel = detail::sentinel_t<base_range>;
  using value_type = std::string;

  // итератор хранит не только позицию по диапазону файлов, но и состояние
  // чтения внутри текущего stream-а.
  class Iterator {
  public:
    using iterator_category = std::input_iterator_tag;
    using iterator_concept = std::input_iterator_tag;
    using difference_type = std::ptrdiff_t;
    using value_type = std::string;

    Iterator() = default;

    Iterator(base_iterator current, base_sentinel end, std::string delimiters)
        : current_source_(std::move(current)), end_source_(std::move(end)),
          delimiters_(std::move(delimiters)) {
      ReadNext();
    }

    // разыменование возвращает текущий найденный токен.
    std::string &operator*() { return current_token_; }

    const std::string &operator*() const { return current_token_; }

    Iterator &operator++() {
      ReadNext();
      return *this;
    }

    Iterator operator++(int) {
      Iterator copy(*this);
      ++(*this);
      return copy;
    }

    friend bool operator==(const Iterator &it, std::default_sentinel_t) {
      return it.at_end_;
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
    using source_reference = std::iter_reference_t<base_iterator>;

    // split работает не с путями, а уже с открытыми stream-ами, поэтому здесь
    // приводим элемент исходного диапазона к std::istream.
    static std::istream &
    AsStream(std::remove_reference_t<source_reference> &value) {
      return static_cast<std::istream &>(value);
    }

    // delimiter-ом считается любой символ, который найден в строке delimiters.
    bool IsDelimiter(char ch) const {
      return delimiters_.find(ch) != std::string::npos;
    }

    // когда текущий stream закончился, переходим к следующему и сбрасываем
    // промежуточное состояние.
    void MoveToNextStream() {
      current_stream_ = nullptr;
      pending_empty_token_ = false;
      ++current_source_;
    }

    // эта функция является сердцем split:
    // она продвигается по символам, находит следующий токен и подготавливает
    // итератор к следующему разыменованию.
    void ReadNext() {
      while (true) {
        if (current_stream_ == nullptr) {
          if (current_source_ == end_source_) {
            at_end_ = true;
            return;
          }
          current_stream_ = std::addressof(AsStream(*current_source_));
          pending_empty_token_ = false;
        }

        if (pending_empty_token_) {
          const int peeked = current_stream_->peek();
          if (peeked == std::char_traits<char>::eof()) {
            current_token_.clear();
            MoveToNextStream();
            at_end_ = false;
            return;
          }
        }

        current_token_.clear();

        while (true) {
          const int peeked = current_stream_->peek();
          if (peeked == std::char_traits<char>::eof()) {
            if (!current_token_.empty() || pending_empty_token_) {
              pending_empty_token_ = false;
              MoveToNextStream();
              at_end_ = false;
              return;
            }
            MoveToNextStream();
            break;
          }

          const char current_char = static_cast<char>(current_stream_->get());
          if (IsDelimiter(current_char)) {
            pending_empty_token_ = true;
            at_end_ = false;
            return;
          }

          pending_empty_token_ = false;
          current_token_.push_back(current_char);
        }
      }
    }

    base_iterator current_source_{};
    base_sentinel end_source_{};
    // указатель на текущий открытый stream из диапазона.
    std::istream *current_stream_ = nullptr;
    // набор символов-разделителей, например " ,.;".
    std::string delimiters_;
    // сюда записывается текущий найденный токен.
    std::string current_token_;
    // этот флаг нужен, чтобы корректно отдавать пустые токены между соседними
    // разделителями и на границе файла.
    bool pending_empty_token_ = false;
    // общий признак окончания всего диапазона stream-ов.
    bool at_end_ = true;
  };

  SplitFlow(Range &&range, std::string delimiters)
      : range_(detail::Store(std::forward<Range>(range))),
        delimiters_(std::move(delimiters)) {}

  // begin создаёт итератор на первый токен первого доступного stream-а.
  auto begin() {
    return Iterator(std::begin(detail::Unwrap(range_)),
                    std::end(detail::Unwrap(range_)), delimiters_);
  }

  auto begin() const {
    return Iterator(std::begin(detail::Unwrap(range_)),
                    std::end(detail::Unwrap(range_)), delimiters_);
  }

  std::default_sentinel_t end() const { return {}; }

private:
  storage_type range_;
  // строка хранится в самом потоке, чтобы каждый новый итератор получал тот же
  // набор разделителей.
  std::string delimiters_;
};
// NOLINTEND(readability-identifier-naming)

class SplitAdapter {
public:
  // адаптер запоминает только строку разделителей.
  // чтение данных начнётся позже, после подключения диапазона.
  explicit SplitAdapter(std::string delimiters)
      : delimiters_(std::move(delimiters)) {}

  template <typename Range> auto operator()(Range &&range) const {
    return SplitFlow<Range>(std::forward<Range>(range), delimiters_);
  }

private:
  std::string delimiters_;
};

// фабрика упрощает создание адаптера split.
inline auto Split(std::string delimiters) {
  return SplitAdapter(std::move(delimiters));
}
