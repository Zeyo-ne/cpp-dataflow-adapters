#pragma once

#include <functional>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "processing/common.h"

template <typename Seed, typename Aggregator, typename KeySelector>
// этот адаптер специально не ленивый. чтобы посчитать агрегаты по ключам,
// ему нужно пройти весь входной диапазон и накопить состояние.
class AggregateByKeyAdapter {
public:
  AggregateByKeyAdapter(Seed seed, Aggregator aggregator,
                        KeySelector key_selector)
      : seed_(std::move(seed)), aggregator_(std::move(aggregator)),
        key_selector_(std::move(key_selector)) {}

  template <typename Range> auto operator()(Range &&range) const {
    // item_type описывает один элемент входного потока.
    using item_type = detail::range_reference_t<std::remove_reference_t<Range>>;
    // key_type — это тип ключа, который возвращает key_selector.
    using key_type =
        std::remove_cvref_t<std::invoke_result_t<KeySelector &, item_type>>;
    // value_type — тип накопленного значения для каждого ключа.
    using value_type = std::remove_cvref_t<Seed>;

    // result хранит итог в порядке первого появления ключей.
    std::vector<std::pair<key_type, value_type>> result;
    // index_by_key помогает быстро находить, в какой позиции result лежит
    // агрегат для очередного ключа.
    std::unordered_map<key_type, std::size_t> index_by_key;

    // на каждом шаге получаем ключ, при необходимости создаём для него seed и
    // затем обновляем накопленное значение через пользовательский агрегатор.
    for (auto &&item : range) {
      auto key = std::invoke(key_selector_, item);
      auto [position, inserted] = index_by_key.emplace(key, result.size());
      if (inserted) {
        result.emplace_back(position->first, seed_);
      }
      std::invoke(aggregator_, item, result[position->second].second);
    }

    return result;
  }

private:
  // начальное значение для нового ключа, например 0 для подсчёта.
  Seed seed_;
  // функция, которая обновляет накопленное значение.
  [[no_unique_address]] Aggregator aggregator_;
  // функция, которая извлекает ключ из элемента входного потока.
  [[no_unique_address]] KeySelector key_selector_;
};

// фабрика убирает необходимость явно писать длинный шаблонный тип адаптера.
template <typename Seed, typename Aggregator, typename KeySelector>
auto AggregateByKey(Seed seed, Aggregator aggregator,
                    KeySelector key_selector) {
  return AggregateByKeyAdapter<Seed, Aggregator, KeySelector>(
      std::move(seed), std::move(aggregator), std::move(key_selector));
}
