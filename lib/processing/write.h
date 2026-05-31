#pragma once

#include <ostream>
#include <utility>

#include "processing/common.h"

template <typename Separator>
// этот адаптер завершает пайплайн и печатает элементы в поток вывода,
// вставляя между ними заданный разделитель.
class WriteAdapter {
public:
  WriteAdapter(std::ostream &output, Separator separator)
      : output_(output), separator_(std::move(separator)) {}

  // здесь ленивость заканчивается: мы реально проходим по всему диапазону и
  // выполняем побочный эффект записи.
  template <typename Range> WriteResult operator()(Range &&range) const {
    for (auto &&item : range) {
      output_ << item << separator_;
    }
    return {};
  }

private:
  // поток хранится по ссылке, потому что сам адаптер не владеет std::ostream.
  std::ostream &output_;
  // разделитель может быть строкой, символом или любым печатаемым объектом.
  Separator separator_;
};

// фабрика сохраняет короткий вызываемый синтаксис.
template <typename Separator>
auto Write(std::ostream &output, Separator separator) {
  return WriteAdapter<Separator>(output, std::move(separator));
}
