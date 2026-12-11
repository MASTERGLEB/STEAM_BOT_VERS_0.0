#pragma once
// Подменные реализации для тестов: ни один тест не ходит в сеть.
#include <gmock/gmock.h>
#include "HttpClient.hpp"
#include "MarketApi.hpp"

// Подмена HTTP-клиента. Реальный конструктор только вызывает curl_easy_init(), сеть не нужна.
class FakeHttp : public HttpClient {
public:
    MOCK_METHOD(HttpResponse, get,
                (const std::string&, const std::vector<std::string>&), (override));
    MOCK_METHOD(HttpResponse, post,
                (const std::string&, const std::string&, const std::vector<std::string>&),
                (override));
    // Простое предсказуемое "кодирование", чтобы проверять, что оно вызвано.
    std::string urlEncode(const std::string& s) override { return "ENC[" + s + "]"; }
};

// Подмена MarketApi для тестов Bot.
class FakeApi : public MarketApi {
public:
    explicit FakeApi(HttpClient& h) : MarketApi(h, 570, 1, "sid") {}
    MOCK_METHOD(std::vector<Listing>, getListings, (const std::string&, int), (override));
    MOCK_METHOD(bool, buy, (const Listing&, const std::string&, std::string&), (override));
};

inline HttpResponse resp(long status, std::string body) {
    HttpResponse r; r.status = status; r.body = std::move(body); return r;
}
