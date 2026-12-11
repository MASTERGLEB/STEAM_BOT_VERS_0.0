# BOT_STEAM_VERS_0.0

Автономный бот на C++ для Steam Community Market (Dota 2, `appid 570`). Периодически проверяет лоты заданных предметов и покупает самый дешёвый, если он укладывается в лимит цены и остаток бюджета.

> Бот совершает реальные покупки за деньги кошелька Steam. Начинайте с `"dry_run": true`.

## Возможности

- Список наблюдаемых предметов с лимитом цены на каждый (`max_total`).
- Общий бюджет: бот останавливается, когда он исчерпан.
- Режим `dry_run`: ищет и логирует, но ничего не покупает.
- Случайные паузы между запросами и экспоненциальный backoff при ошибках (60 с → 900 с).

## Сборка и запуск

Зависимости (Ubuntu):

```bash
sudo apt install build-essential cmake libcurl4-openssl-dev nlohmann-json3-dev
```

```bash
cmake -S . -B build
cmake --build build
./build/BOT_STEAM_VERS_0.0 config.json    # путь к конфигу необязателен, по умолчанию ./config.json
```

Формат конфига: [docs/CONFIG.md](docs/CONFIG.md).

## Тесты

```bash
sudo apt install libgtest-dev libgmock-dev
cmake --build build && cd build && ctest --output-on-failure
```

Подробнее: [docs/TESTING.md](docs/TESTING.md).

## Структура проекта

```
src/
  main.cpp         чтение config.json, сборка объектов, запуск
  Bot.hpp/.cpp     логика: цикл, проверка предмета, бюджет
  MarketApi.hpp/.cpp   запросы к Steam Market (листинги, покупка)
  HttpClient.hpp/.cpp  обёртка над libcurl (GET/POST, cookies)
tests/             юнит-тесты (GoogleTest + GoogleMock)
docs/              документация
```

## Документация

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): классы и поток данных
- [docs/CONFIG.md](docs/CONFIG.md): поля `config.json`
- [docs/TESTING.md](docs/TESTING.md): как устроены тесты
- [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md): типичные ошибки (404, `last read: '<'`, 429)

## Безопасность

`sessionid` и `steamLoginSecure` дают полный доступ к аккаунту. Не коммитьте `config.json` (добавьте в `.gitignore`), не отправляйте его в чаты и на форумы. Если куки утекли, выйдите из аккаунта Steam на всех устройствах.
