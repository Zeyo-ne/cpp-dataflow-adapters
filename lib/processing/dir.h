#pragma once

#include <filesystem>
#include <iterator>
#include <utility>
#include <variant>

#include "processing/common.h"

// этот поток проходит по директории и выдаёт только пути к обычным файлам.
// различие между рекурсивным и нерекурсивным обходом спрятано внутри.
class DirFlow {
public:
  using value_type = std::filesystem::path;

  // NOLINTBEGIN(readability-identifier-naming)
  // итератор хранит состояние обхода файловой системы и в каждый момент умеет
  // вернуть ровно один текущий путь.
  class Iterator {
  public:
    using iterator_category = std::input_iterator_tag;
    using iterator_concept = std::input_iterator_tag;
    using difference_type = std::ptrdiff_t;
    using value_type = std::filesystem::path;

    Iterator() = default;

    Iterator(const std::filesystem::path &root, bool recursive)
        : recursive_(recursive) {
      // skip_permission_denied позволяет не падать на каталогах, к которым нет
      // доступа: такие места просто пропускаются.
      const auto options =
          std::filesystem::directory_options::skip_permission_denied;
      std::error_code error;

      if (recursive_) {
        iterator_
            .template emplace<std::filesystem::recursive_directory_iterator>(
                root, options, error);
      } else {
        iterator_.template emplace<std::filesystem::directory_iterator>(
            root, options, error);
      }

      if (error) {
        at_end_ = true;
        return;
      }

      at_end_ = false;
      Satisfy();
    }

    // наружу всегда отдаётся уже готовый путь к текущему файлу.
    std::filesystem::path &operator*() { return current_path_; }

    const std::filesystem::path &operator*() const { return current_path_; }

    Iterator &operator++() {
      IncrementBase();
      Satisfy();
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
    // variant хранит один из двух стандартных итераторов файловой системы.
    // благодаря этому внешняя логика обхода остаётся общей.
    using iterator_variant =
        std::variant<std::filesystem::directory_iterator,
                     std::filesystem::recursive_directory_iterator>;

    // проверяем, закончился ли базовый итератор того типа, который сейчас
    // реально лежит внутри variant.
    bool BaseAtEnd() const {
      if (recursive_) {
        return std::get<std::filesystem::recursive_directory_iterator>(
                   iterator_) ==
               std::filesystem::recursive_directory_iterator{};
      }
      return std::get<std::filesystem::directory_iterator>(iterator_) ==
             std::filesystem::directory_iterator{};
    }

    // сдвигаем базовый итератор на следующую запись файловой системы.
    void IncrementBase() {
      std::error_code error;
      if (recursive_) {
        auto &recursive_iterator =
            std::get<std::filesystem::recursive_directory_iterator>(iterator_);
        recursive_iterator.increment(error);
      } else {
        auto &flat_iterator =
            std::get<std::filesystem::directory_iterator>(iterator_);
        flat_iterator.increment(error);
      }
      if (error) {
        at_end_ = true;
      }
    }

    // получаем текущую directory_entry независимо от режима обхода.
    std::filesystem::directory_entry CurrentEntry() const {
      if (recursive_) {
        return *std::get<std::filesystem::recursive_directory_iterator>(
            iterator_);
      }
      return *std::get<std::filesystem::directory_iterator>(iterator_);
    }

    // двигаемся вперёд, пока не найдём обычный файл.
    // каталоги и проблемные записи просто пропускаем.
    void Satisfy() {
      while (!at_end_ && !BaseAtEnd()) {
        const auto entry = CurrentEntry();
        std::error_code error;
        if (entry.is_regular_file(error) && !error) {
          current_path_ = entry.path();
          return;
        }
        IncrementBase();
      }
      at_end_ = true;
    }

    iterator_variant iterator_{std::filesystem::directory_iterator{}};
    // здесь хранится путь, который увидит пользователь при разыменовании.
    std::filesystem::path current_path_;
    // флаг режима обхода: false означает один каталог, true означает обход всех
    // вложенных подкаталогов.
    bool recursive_ = false;
    // когда он становится true, итератор считается дошедшим до конца.
    bool at_end_ = true;
  };
  // NOLINTEND(readability-identifier-naming)

  DirFlow(std::filesystem::path path, bool recursive)
      : path_(std::move(path)), recursive_(recursive) {}

  // NOLINTBEGIN(readability-identifier-naming)
  // begin создаёт новый итератор, который сам найдёт первый подходящий файл.
  Iterator begin() const { return Iterator(path_, recursive_); }

  std::default_sentinel_t end() const { return {}; }
  // NOLINTEND(readability-identifier-naming)

private:
  // корневая директория, с которой начинается обход.
  std::filesystem::path path_;
  // режим рекурсивного обхода.
  bool recursive_ = false;
};

// фабрика делает создание потока директорий коротким и читаемым.
inline auto Dir(std::filesystem::path path, bool recursive) {
  return DirFlow(std::move(path), recursive);
}
