#pragma once

#include <ostream>

#include "processing/common.h"

// этот адаптер делает самый частый вариант вывода: печатает каждый элемент
// на новой строке.
class OutAdapter {
public:
  explicit OutAdapter(std::ostream &output) : output_(output) {}

  // как и в write, здесь происходит полный проход по диапазону.
  template <typename Range> WriteResult operator()(Range &&range) const {
    for (auto &&item : range) {
      output_ << item << '\n';
    }
    return {};
  }

private:
  std::ostream &output_;
};

// фабрика оставляет единый стиль использования терминальных адаптеров.
inline auto Out(std::ostream &output) { return OutAdapter(output); }
