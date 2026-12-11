#include <gtest/gtest.h>
#include "HttpClient.hpp"

// Реальный urlEncode (libcurl), без сети.
class HttpClientEncode : public ::testing::Test {
protected:
    static void SetUpTestSuite() { curl_global_init(CURL_GLOBAL_DEFAULT); }
    static void TearDownTestSuite() { curl_global_cleanup(); }
    HttpClient http;
};

TEST_F(HttpClientEncode, SpaceBecomesPercent20NotPlus) {
    EXPECT_EQ(http.urlEncode("Stag of the Northlight"), "Stag%20of%20the%20Northlight");
}

TEST_F(HttpClientEncode, SpecialCharactersAreEscaped) {
    EXPECT_EQ(http.urlEncode("Kinetic: Gem | A'B"), "Kinetic%3A%20Gem%20%7C%20A%27B");
}

TEST_F(HttpClientEncode, PlainNameUnchanged) {
    EXPECT_EQ(http.urlEncode("Abc-123_x.y~z"), "Abc-123_x.y~z");
}

TEST_F(HttpClientEncode, EmptyString) {
    EXPECT_EQ(http.urlEncode(""), "");
}

// Регрессия: в config.json как name попала целая ссылка, из-за чего Steam отвечал 404.
// Кодирование ссылки "ломает" путь: слэши превращаются в %2F.
TEST_F(HttpClientEncode, FullUrlGetsFullyEscaped_Regression404) {
    auto e = http.urlEncode("https://steamcommunity.com/market/listings/570/X");
    EXPECT_EQ(e.find("://"), std::string::npos);
    EXPECT_NE(e.find("%2F"), std::string::npos);
}

// Кодирование дважды даёт %2520, это типичная причина 404 (имя в конфиге уже закодировано).
TEST_F(HttpClientEncode, DoubleEncodingProducesPercent25_Regression404) {
    auto once = http.urlEncode("A B");
    auto twice = http.urlEncode(once);
    EXPECT_EQ(once, "A%20B");
    EXPECT_EQ(twice, "A%2520B");
}
