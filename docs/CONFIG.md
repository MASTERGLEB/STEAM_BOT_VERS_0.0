# config.json

Путь передаётся первым аргументом, по умолчанию `./config.json`.

```json
{
  "sessionid": "<cookie sessionid>",
  "steamLoginSecure": "<cookie steamLoginSecure>",
  "currency": 1,
  "budget": 3000,
  "dry_run": true,
  "items": [
    { "name": "Stag of the Northlight", "max_total": 1500 }
  ]
}
```

| Поле | Тип | Описание |
|---|---|---|
| `sessionid` | string | cookie `sessionid` с steamcommunity.com |
| `steamLoginSecure` | string | cookie `steamLoginSecure` (JWT, имеет срок действия, при истечении обновите) |
| `currency` | int | код валюты Steam: `1` USD, `2` GBP, `3` EUR, `5` RUB. Полный список в документации Steam |
| `budget` | int | общий бюджет в **минорных единицах** (3000 = 30.00) |
| `dry_run` | bool | `true`: ничего не покупать, только логировать |
| `items[].name` | string | точный `market_hash_name` предмета |
| `items[].max_total` | int | максимальная цена лота с комиссией, в минорных единицах |

## Как получить `name`

Откройте страницу предмета на Steam Market. Адрес выглядит так:

```
https://steamcommunity.com/market/listings/570/Stag%20of%20the%20Northlight?appid=570&q=...
```

Имя это часть между `/570/` и `?`, раскодированная: `Stag of the Northlight`.

- **Не вставляйте всю ссылку.** Это даёт HTTP 404.
- **Не вставляйте закодированное имя** (`%20`): бот кодирует сам, и получится двойное кодирование.
- Регистр, пробелы и знаки препинания должны совпадать символ в символ.

## Как получить cookie

В браузере, где вы вошли в Steam: DevTools → Application/Storage → Cookies → `https://steamcommunity.com`, скопируйте значения `sessionid` и `steamLoginSecure`.

## Безопасность

Файл с cookie нельзя публиковать и коммитить:

```bash
echo config.json >> .gitignore
chmod 600 config.json
```
