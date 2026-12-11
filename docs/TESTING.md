# Тестирование

Используются GoogleTest и GoogleMock. Тесты **не ходят в сеть** и не требуют cookie.

## Установка и запуск

```bash
sudo apt install libgtest-dev libgmock-dev
```

В корневой `CMakeLists.txt` добавьте:

```cmake
enable_testing()
add_subdirectory(tests)
```

```bash
cmake -S . -B build
cmake --build build
cd build && ctest --output-on-failure      # или ./tests/bot_tests
./tests/bot_tests --gtest_filter='MarketApi*'   # только часть тестов
```

## Что покрыто

| Файл | Что проверяет |
|---|---|
| `test_http_client.cpp` | реальный `urlEncode` (пробел → `%20`, спецсимволы), регрессии: полная ссылка в `name`, двойное кодирование |
| `test_market_api.cpp` | формирование URL, парсинг и сортировка лотов, пропуск лотов без цены, `success=false`, 404/429/500, HTML вместо JSON; `buy`: URL, поля формы, заголовки, успех, не-200, невалидный JSON, нет `wallet_info` |
| `test_bot.cpp` | нет лотов, цена выше `max_total` или бюджета, граничные значения, `dry_run`, успешная и неудачная покупка, покупка самого дешёвого, проброс исключений, расход бюджета на нескольких покупках |

## Как это устроено

- `fakes.hpp`: `FakeHttp` (подмена `HttpClient`) и `FakeApi` (подмена `MarketApi`) на GoogleMock.
- Для подмены в заголовках методы `HttpClient` и `MarketApi` объявлены `virtual`. `Bot::checkItem` сделан публичным, а `Bot::budgetLeft()` добавлен для проверок.
- `Bot::run()` юнит-тестами не покрыт: это бесконечный цикл с `sleep` на десятки секунд. Если понадобится, вынесите паузу в параметр или интерфейс «часов» и передайте в тесте нулевую паузу.
- `main.cpp` в тесты не входит (чтение конфига и сборка объектов).

## Как добавить тест

1. Для нового поведения `MarketApi` добавьте `TEST_F(MarketApiTest, ...)` и задайте ответ через `EXPECT_CALL(http, get(_, _)).WillOnce(Return(resp(200, "...")))`.
2. Для логики `Bot` используйте `FakeApi` и `EXPECT_CALL(api, getListings(...))`.
3. `StrictMock` падает на любом неожиданном вызове, это защищает от случайных реальных покупок в тестах.
