# Dataflow Adapters

Библиотека ленивых dataflow-адаптеров для C++, позволяющая строить пайплайны обработки контейнеров, файлов и потоков в стиле ranges.

## Что реализовано

- Источники данных: `Dir`, `OpenFiles`, `AsDataFlow`.
- Преобразования: `Transform`, `Filter`, `Split`, `DropNullopt`, `SplitExpected`.
- Сбор и вывод: `AsVector`, `Out`, `Write`.
- Операции над ключами: `KV`, `Join`, `JoinResult`, `AggregateByKey`.
- Ленивое вычисление для большинства адаптеров с константным потреблением памяти.
- Тесты для IO-адаптеров, join, aggregation, split, transform и метапрограммирования.

## Технические акценты

Проект демонстрирует проектирование composable API поверх итераторов, range-based for, type erasure, callable objects и аккуратного владения данными. `AggregateByKey` и `Join` осознанно материализуют состояние, остальные адаптеры рассчитаны на потоковую обработку.

## Структура

- `lib/` - header-only/шаблонная реализация адаптеров.
- `bin/main.cpp` - демонстрационный executable.
- `tests/` - GoogleTest-набор для поведения адаптеров.
- `tests/coverage.cmake` - локальный coverage target.

## Сборка

```bash
cmake -S . -B build
cmake --build build
```

## Тесты

```bash
ctest --test-dir build --output-on-failure
```

Или напрямую:

```bash
./build/tests/processing-lib-tests
```

## Пример идеи пайплайна

```cpp
Dir(path, recursive)
    | Filter([](std::filesystem::path& p) { return p.extension() == ".txt"; })
    | OpenFiles()
    | Split("
 ,.;")
    | Transform(normalize)
    | AggregateByKey(0uz, count_token, token_key)
    | Out(std::cout);
```
