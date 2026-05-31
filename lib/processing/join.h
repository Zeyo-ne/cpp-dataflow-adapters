#pragma once

#include <functional>
#include <optional>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "processing/common.h"

template <typename RightRange, typename LeftKeySelector,
          typename RightKeySelector, typename LeftProjector,
          typename RightProjector>
// этот адаптер объединяет два потока по ключу.
// сначала он строит быстрый индекс по правому потоку, а потом проходит по
// левому и собирает результат по правилам left join.
class JoinAdapter {
public:
  // правый диапазон может прийти как ссылка или как временный объект, поэтому
  // для него используется тот же механизм хранения, что и у остальных потоков.
  using right_storage_type = detail::stored_t<RightRange>;

  JoinAdapter(RightRange &&right_range, LeftKeySelector left_key_selector,
              RightKeySelector right_key_selector, LeftProjector left_projector,
              RightProjector right_projector)
      : right_range_(detail::Store(std::forward<RightRange>(right_range))),
        left_key_selector_(std::move(left_key_selector)),
        right_key_selector_(std::move(right_key_selector)),
        left_projector_(std::move(left_projector)),
        right_projector_(std::move(right_projector)) {}

  template <typename LeftRange> auto operator()(LeftRange &&left_range) const {
    // типы ниже описывают элементы левого и правого потоков, тип ключа и типы
    // значений, которые попадут в итоговую структуру результата.
    using left_item_type =
        detail::range_reference_t<std::remove_reference_t<LeftRange>>;
    using right_base_range = detail::unwrapped_t<right_storage_type>;
    using right_item_type = detail::range_reference_t<right_base_range>;
    using key_type = std::remove_cvref_t<
        std::invoke_result_t<RightKeySelector &, right_item_type>>;
    using left_output_type = std::remove_cvref_t<
        std::invoke_result_t<LeftProjector &, left_item_type>>;
    using right_output_type = std::remove_cvref_t<
        std::invoke_result_t<RightProjector &, right_item_type>>;

    // правый поток складываем в hash-таблицу, чтобы потом искать совпадения по
    // ключу за амортизированное o(1).
    std::unordered_map<key_type, right_output_type> right_index;

    // если ключ встречается несколько раз справа, сохраняется первое значение.
    for (auto &&item : detail::Unwrap(right_range_)) {
      auto key = std::invoke(right_key_selector_, item);
      if (!right_index.contains(key)) {
        right_index.emplace(std::move(key),
                            detail::ToOwned<right_output_type>(
                                std::invoke(right_projector_, item)));
      }
    }

    // сюда последовательно складываются результаты для всех элементов слева.
    std::vector<JoinResult<left_output_type, right_output_type>> result;
    // каждый левый элемент попадает в ответ ровно один раз:
    // либо с найденной правой частью, либо с std::nullopt.
    for (auto &&item : left_range) {
      auto key = std::invoke(left_key_selector_, item);
      auto found = right_index.find(key);

      if (found == right_index.end()) {
        result.push_back(JoinResult<left_output_type, right_output_type>{
            detail::ToOwned<left_output_type>(
                std::invoke(left_projector_, item)),
            std::nullopt});
      } else {
        result.push_back(JoinResult<left_output_type, right_output_type>{
            detail::ToOwned<left_output_type>(
                std::invoke(left_projector_, item)),
            found->second});
      }
    }

    return result;
  }

private:
  // сохранённый правый диапазон.
  right_storage_type right_range_;
  // функция получения ключа из левого элемента.
  [[no_unique_address]] LeftKeySelector left_key_selector_;
  // функция получения ключа из правого элемента.
  [[no_unique_address]] RightKeySelector right_key_selector_;
  // функция, которая превращает левый элемент в итоговую "левую" часть ответа.
  [[no_unique_address]] LeftProjector left_projector_;
  // функция, которая превращает правый элемент в итоговую "правую" часть
  // ответа.
  [[no_unique_address]] RightProjector right_projector_;
};

template <typename RightRange> auto Join(RightRange &&right_range) {
  // эта перегрузка удобна для потока структур вида { key, value }.
  auto key_selector = [](const auto &item) -> decltype(auto) {
    return item.key;
  };

  auto value_selector = [](const auto &item) -> decltype(auto) {
    return item.value;
  };

  return JoinAdapter<RightRange, decltype(key_selector), decltype(key_selector),
                     decltype(value_selector), decltype(value_selector)>(
      std::forward<RightRange>(right_range), key_selector, key_selector,
      value_selector, value_selector);
}

template <typename RightRange, typename LeftKeySelector,
          typename RightKeySelector>
// эта перегрузка позволяет явно задать, как получить ключи у левого и правого
// потоков. сами элементы при этом попадают в ответ без дополнительных
// преобразований.
auto Join(RightRange &&right_range, LeftKeySelector left_key_selector,
          RightKeySelector right_key_selector) {
  return JoinAdapter<RightRange, LeftKeySelector, RightKeySelector,
                     std::identity, std::identity>(
      std::forward<RightRange>(right_range), std::move(left_key_selector),
      std::move(right_key_selector), std::identity{}, std::identity{});
}
