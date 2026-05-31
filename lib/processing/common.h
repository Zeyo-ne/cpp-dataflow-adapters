#pragma once

#include <concepts>
#include <expected>
#include <functional>
#include <iterator>
#include <optional>
#include <type_traits>
#include <utility>

#include "processing/types.h"

// сравнение нужно в тестах и в местах, где удобно проверять результат
// пайплайна как обычные значения.
template <typename Key, typename Value>
inline bool operator==(const KV<Key, Value> &lhs, const KV<Key, Value> &rhs) {
  return lhs.key == rhs.key && lhs.value == rhs.value;
}

// для результата join логика такая же: равны и левая часть, и optional-правая.
template <typename Base, typename Joined>
inline bool operator==(const JoinResult<Base, Joined> &lhs,
                       const JoinResult<Base, Joined> &rhs) {
  return lhs.base == rhs.base && lhs.joined == rhs.joined;
}

// терминальные адаптеры по смыслу только выполняют действие, например печатают
// данные в поток. отдельный пустой тип делает такой результат явным.
struct WriteResult {};

namespace detail {

// в этом namespace лежат маленькие строительные блоки, из которых собраны все
// адаптеры. так основной код остаётся короче и читается проще.
template <typename T> struct IsReferenceWrapper : std::false_type {};

template <typename T>
struct IsReferenceWrapper<std::reference_wrapper<T>> : std::true_type {};

// эта константа даёт удобный короткий ответ на вопрос:
// "является ли тип обёрткой std::reference_wrapper?".
template <typename T>
inline constexpr bool kIsReferenceWrapper =
    IsReferenceWrapper<std::remove_cvref_t<T>>::value;

// этот alias выбирает, как именно хранить входной объект:
// lvalue сохраняется по ссылке через reference_wrapper,
// а временный объект сохраняется как полноценное значение.
template <typename T>
using stored_t =
    std::conditional_t<std::is_lvalue_reference_v<T>,
                       std::reference_wrapper<std::remove_reference_t<T>>,
                       std::remove_cvref_t<T>>;

template <typename T> constexpr auto Store(T &&value) -> stored_t<T> {
  if constexpr (std::is_lvalue_reference_v<T>) {
    return std::ref(value);
  } else {
    return std::forward<T>(value);
  }
}

// следующая пара overload-ов достаёт исходный объект из reference_wrapper
// или просто возвращает его как есть, если никакой обёртки нет.
template <typename T>
  requires kIsReferenceWrapper<T>
constexpr auto Unwrap(T &value) noexcept -> decltype(auto) {
  return value.get();
}

template <typename T>
  requires(!kIsReferenceWrapper<T>)
constexpr auto Unwrap(T &value) noexcept -> T & {
  return value;
}

template <typename T>
  requires kIsReferenceWrapper<T>
constexpr auto Unwrap(const T &value) noexcept -> decltype(auto) {
  return value.get();
}

template <typename T>
  requires(!kIsReferenceWrapper<T>)
constexpr auto Unwrap(const T &value) noexcept -> const T & {
  return value;
}

// этот alias помогает получить "настоящий" тип после unwrap.
template <typename T> using unwrapped_t = decltype(Unwrap(std::declval<T &>()));

// эти alias-ы позволяют единообразно обращаться к итератору, sentinel-у,
// ссылочному типу и значению любого диапазона.
template <typename Range>
using iterator_t = decltype(std::begin(std::declval<Range &>()));

template <typename Range>
using sentinel_t = decltype(std::end(std::declval<Range &>()));

template <typename Range>
using range_reference_t = std::iter_reference_t<iterator_t<Range>>;

template <typename Range>
using range_value_t = std::iter_value_t<iterator_t<Range>>;

// эта функция создаёт обычный владеющий объект нужного типа.
// она особенно полезна там, где проектор может вернуть ссылку, а результат
// должен жить самостоятельно.
template <typename T, typename U> T ToOwned(U &&value) {
  return T(std::forward<U>(value));
}

// concept проверяет, похож ли тип на std::optional:
// должен быть value_type, has_value() и оператор разыменования.
template <typename T>
concept optional_like = requires(T value) {
  typename std::remove_cvref_t<T>::value_type;
  { value.has_value() } -> std::convertible_to<bool>;
  *value;
};

// concept проверяет, похож ли тип на std::expected:
// у него должны быть value_type, error_type и has_value().
template <typename T>
concept expected_like = requires(T value) {
  typename std::remove_cvref_t<T>::value_type;
  typename std::remove_cvref_t<T>::error_type;
  { value.has_value() } -> std::convertible_to<bool>;
};

} // namespace detail

template <typename Left, typename Adapter>
  requires requires(Adapter &&adapter, Left &&left) {
    std::forward<Adapter>(adapter)(std::forward<Left>(left));
  }
// этот оператор и делает запись через pipe возможной:
// слева находится поток данных, справа адаптер, который умеет этот поток
// принять и вернуть новый поток или готовый результат.
decltype(auto) operator|(Left &&left, Adapter &&adapter) {
  return std::forward<Adapter>(adapter)(std::forward<Left>(left));
}
