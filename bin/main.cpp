#include <processing/aggregate_by_key.h>
#include <processing/dir.h>
#include <processing/filter.h>
#include <processing/open_files.h>
#include <processing/out.h>
#include <processing/split.h>
#include <processing/transform.h>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

/*
программа считает частоту слов, встречающихся во всех текстовых файлах
директории, и выводит итоговую статистику в консоль
*/

int main(int argc, char **argv) {
  if (argc != 2) {
    return 1;
  }

  bool recursive = false;
  // пайплайн ниже делает все шаги последовательно:
  // находит txt-файлы, открывает их, разбивает текст на слова,
  // приводит слова к нижнему регистру, считает частоты и печатает результат.
  Dir(argv[1], recursive) | Filter([](const std::filesystem::path &path) {
    return path.extension() == ".txt";
  }) | OpenFiles() |
      Split("\n ,.;") | Transform([](std::string token) {
        std::transform(token.begin(), token.end(), token.begin(),
                       [](unsigned char ch) {
                         return static_cast<char>(std::tolower(ch));
                       });
        return token;
      }) |
      AggregateByKey(
          std::size_t{0},
          [](const std::string &, std::size_t &count) { ++count; },
          [](const std::string &token) { return token; }) |
      Transform([](const std::pair<std::string, std::size_t> &stat) {
        return stat.first + " - " + std::to_string(stat.second);
      }) |
      Out(std::cout);

  return 0;
}
