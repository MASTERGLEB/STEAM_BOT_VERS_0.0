#include <gtest/gtest.h>
#include "fakes.hpp"

using ::testing::_;
using ::testing::HasSubstr;
using ::testing::Return;
using ::testing::StrictMock;

namespace {
const char* kTwoListings = R"({
  "success": true,
  "listinginfo": {
    "111": {"converted_price": 10, "converted_fee": 5},
    "222": {"converted_price": 6,  "converted_fee": 3}
  }})";
}

class MarketApiTest : public ::testing::Test {
protected:
    StrictMock<FakeHttp> http;
    MarketApi api{http, 570, 2, "SESSION"};
};

// ---------- getListings ----------

TEST_F(MarketApiTest, GetListings_BuildsExpectedUrl) {
    std::string url;
    EXPECT_CALL(http, get(_, _)).WillOnce([&](const std::string& u, const std::vector<std::string>&) {
        url = u; return resp(200, R"({"success":true,"listinginfo":{}})");
    });
    api.getListings("Stag of the Northlight", 7);

    EXPECT_THAT(url, HasSubstr("https://steamcommunity.com/market/listings/570/"));
    EXPECT_THAT(url, HasSubstr("ENC[Stag of the Northlight]"));   // имя прошло через urlEncode
    EXPECT_THAT(url, HasSubstr("/render/?start=0&count=7"));
    EXPECT_THAT(url, HasSubstr("&currency=2"));
    EXPECT_THAT(url, HasSubstr("&format=json"));
}

TEST_F(MarketApiTest, GetListings_DefaultCountIs10) {
    std::string url;
    EXPECT_CALL(http, get(_, _)).WillOnce([&](const std::string& u, const std::vector<std::string>&) {
        url = u; return resp(200, R"({"success":true})");
    });
    api.getListings("X");
    EXPECT_THAT(url, HasSubstr("count=10"));
}

TEST_F(MarketApiTest, GetListings_ParsesAndSortsByTotalAscending) {
    EXPECT_CALL(http, get(_, _)).WillOnce(Return(resp(200, kTwoListings)));
    auto out = api.getListings("X");
    ASSERT_EQ(out.size(), 2u);
    EXPECT_EQ(out[0].id, "222");
    EXPECT_EQ(out[0].price, 6);
    EXPECT_EQ(out[0].fee, 3);
    EXPECT_EQ(out[0].total(), 9);
    EXPECT_EQ(out[1].id, "111");
    EXPECT_EQ(out[1].total(), 15);
}

TEST_F(MarketApiTest, GetListings_SkipsEntriesWithoutConvertedPrice) {
    EXPECT_CALL(http, get(_, _)).WillOnce(Return(resp(200, R"({
      "success": true,
      "listinginfo": {
        "1": {"price": 10},
        "2": {"converted_price": 4, "converted_fee": 1}
      }})")));
    auto out = api.getListings("X");
    ASSERT_EQ(out.size(), 1u);
    EXPECT_EQ(out[0].id, "2");
}

TEST_F(MarketApiTest, GetListings_SuccessFalse_ReturnsEmpty) {
    EXPECT_CALL(http, get(_, _)).WillOnce(Return(resp(200, R"({"success":false})")));
    EXPECT_TRUE(api.getListings("X").empty());
}

TEST_F(MarketApiTest, GetListings_NoListingInfo_ReturnsEmpty) {
    EXPECT_CALL(http, get(_, _)).WillOnce(Return(resp(200, R"({"success":true})")));
    EXPECT_TRUE(api.getListings("X").empty());
}

TEST_F(MarketApiTest, GetListings_EmptyListingInfo_ReturnsEmpty) {
    EXPECT_CALL(http, get(_, _)).WillOnce(Return(resp(200, R"({"success":true,"listinginfo":{}})")));
    EXPECT_TRUE(api.getListings("X").empty());
}

TEST_F(MarketApiTest, GetListings_Http429_ThrowsRateLimit) {
    EXPECT_CALL(http, get(_, _)).WillOnce(Return(resp(429, "")));
    try { api.getListings("X"); FAIL() << "ожидалось исключение"; }
    catch (const std::runtime_error& e) { EXPECT_THAT(e.what(), HasSubstr("429")); }
}

TEST_F(MarketApiTest, GetListings_Http404_ThrowsWithStatus) {
    EXPECT_CALL(http, get(_, _)).WillOnce(Return(resp(404, "")));
    try { api.getListings("X"); FAIL() << "ожидалось исключение"; }
    catch (const std::runtime_error& e) { EXPECT_STREQ(e.what(), "HTTP 404"); }
}

TEST_F(MarketApiTest, GetListings_Http500_Throws) {
    EXPECT_CALL(http, get(_, _)).WillOnce(Return(resp(500, "")));
    EXPECT_THROW(api.getListings("X"), std::runtime_error);
}

// Регрессия: Steam вернул HTML вместо JSON (ошибка "invalid literal; last read: '<'").
TEST_F(MarketApiTest, GetListings_HtmlBodyWith200_Throws_Regression) {
    EXPECT_CALL(http, get(_, _)).WillOnce(Return(resp(200, "<!DOCTYPE html><html></html>")));
    EXPECT_THROW(api.getListings("X"), std::exception);
}

// ---------- buy ----------

class MarketApiBuyTest : public MarketApiTest {
protected:
    Listing lot() { Listing l; l.id = "999"; l.price = 10; l.fee = 5; return l; }
};

TEST_F(MarketApiBuyTest, Buy_PostsToBuylistingUrlWithLotId) {
    std::string url;
    EXPECT_CALL(http, post(_, _, _)).WillOnce(
        [&](const std::string& u, const std::string&, const std::vector<std::string>&) {
            url = u; return resp(200, R"({"wallet_info":{}})"); });
    std::string msg;
    api.buy(lot(), "Item", msg);
    EXPECT_EQ(url, "https://steamcommunity.com/market/buylisting/999");
}

TEST_F(MarketApiBuyTest, Buy_BodyContainsAllFormFields) {
    std::string body;
    EXPECT_CALL(http, post(_, _, _)).WillOnce(
        [&](const std::string&, const std::string& b, const std::vector<std::string>&) {
            body = b; return resp(200, R"({"wallet_info":{}})"); });
    std::string msg;
    api.buy(lot(), "Item", msg);

    EXPECT_THAT(body, HasSubstr("sessionid=SESSION"));
    EXPECT_THAT(body, HasSubstr("&currency=2"));
    EXPECT_THAT(body, HasSubstr("&subtotal=10"));
    EXPECT_THAT(body, HasSubstr("&fee=5"));
    EXPECT_THAT(body, HasSubstr("&total=15"));
    EXPECT_THAT(body, HasSubstr("&quantity=1"));
}

TEST_F(MarketApiBuyTest, Buy_SendsRequiredHeaders) {
    std::vector<std::string> headers;
    EXPECT_CALL(http, post(_, _, _)).WillOnce(
        [&](const std::string&, const std::string&, const std::vector<std::string>& h) {
            headers = h; return resp(200, R"({"wallet_info":{}})"); });
    std::string msg;
    api.buy(lot(), "Item", msg);

    auto has = [&](const std::string& s) {
        for (auto& h : headers) if (h.find(s) != std::string::npos) return true;
        return false;
    };
    EXPECT_TRUE(has("Referer: https://steamcommunity.com/market/listings/570/ENC[Item]"));
    EXPECT_TRUE(has("Origin: https://steamcommunity.com"));
    EXPECT_TRUE(has("Content-Type: application/x-www-form-urlencoded"));
    EXPECT_TRUE(has("X-Requested-With: XMLHttpRequest"));
}

TEST_F(MarketApiBuyTest, Buy_Success_ReturnsTrueAndFillsMessage) {
    EXPECT_CALL(http, post(_, _, _)).WillOnce(Return(resp(200, R"({"wallet_info":{"success":1}})")));
    std::string msg;
    EXPECT_TRUE(api.buy(lot(), "Item", msg));
    EXPECT_THAT(msg, HasSubstr("wallet_info"));
}

TEST_F(MarketApiBuyTest, Buy_NonOkStatus_ReturnsFalse) {
    EXPECT_CALL(http, post(_, _, _)).WillOnce(Return(resp(502, "bad gateway")));
    std::string msg;
    EXPECT_FALSE(api.buy(lot(), "Item", msg));
    EXPECT_EQ(msg, "bad gateway");
}

TEST_F(MarketApiBuyTest, Buy_InvalidJson_ReturnsFalseWithoutThrowing) {
    EXPECT_CALL(http, post(_, _, _)).WillOnce(Return(resp(200, "<html>")));
    std::string msg;
    EXPECT_FALSE(api.buy(lot(), "Item", msg));
}

TEST_F(MarketApiBuyTest, Buy_JsonWithoutWalletInfo_ReturnsFalse) {
    EXPECT_CALL(http, post(_, _, _)).WillOnce(
        Return(resp(200, R"({"message":"You cannot afford this item"})")));
    std::string msg;
    EXPECT_FALSE(api.buy(lot(), "Item", msg));
    EXPECT_THAT(msg, HasSubstr("cannot afford"));
}
