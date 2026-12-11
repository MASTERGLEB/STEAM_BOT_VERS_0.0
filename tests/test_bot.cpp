#include <gtest/gtest.h>
#include "fakes.hpp"
#include "Bot.hpp"

using ::testing::_;
using ::testing::DoAll;
using ::testing::HasSubstr;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::SetArgReferee;
using ::testing::StrictMock;
using ::testing::Throw;

namespace {
Listing lot(const std::string& id, int price, int fee) {
    Listing l; l.id = id; l.price = price; l.fee = fee; return l;
}
}

class BotTest : public ::testing::Test {
protected:
    NiceMock<FakeHttp> http;
    StrictMock<FakeApi> api{http};
    WatchItem item{"Stag of the Northlight", 15};

    // Нужный вывод консоли проверяем через gtest.
    std::string run(Bot& bot) {
        testing::internal::CaptureStdout();
        bot.checkItem(item);
        return testing::internal::GetCapturedStdout();
    }
};

TEST_F(BotTest, NoListings_DoesNotBuy) {
    EXPECT_CALL(api, getListings("Stag of the Northlight", _)).WillOnce(Return(std::vector<Listing>{}));
    Bot bot(api, {item}, 100, false);
    auto out = run(bot);
    EXPECT_THAT(out, HasSubstr("нет лотов"));
    EXPECT_EQ(bot.budgetLeft(), 100);
}

TEST_F(BotTest, PriceAboveMaxTotal_DoesNotBuy) {
    EXPECT_CALL(api, getListings(_, _)).WillOnce(Return(std::vector<Listing>{lot("1", 14, 2)})); // 16 > 15
    Bot bot(api, {item}, 100, false);
    run(bot);
    EXPECT_EQ(bot.budgetLeft(), 100);
}

TEST_F(BotTest, PriceAboveBudget_DoesNotBuy) {
    EXPECT_CALL(api, getListings(_, _)).WillOnce(Return(std::vector<Listing>{lot("1", 8, 2)})); // 10 > 9
    Bot bot(api, {item}, 9, false);
    run(bot);
    EXPECT_EQ(bot.budgetLeft(), 9);
}

TEST_F(BotTest, PriceExactlyAtMaxTotal_Buys) {
    EXPECT_CALL(api, getListings(_, _)).WillOnce(Return(std::vector<Listing>{lot("1", 13, 2)})); // 15
    EXPECT_CALL(api, buy(_, "Stag of the Northlight", _)).WillOnce(Return(true));
    Bot bot(api, {item}, 100, false);
    run(bot);
    EXPECT_EQ(bot.budgetLeft(), 85);
}

TEST_F(BotTest, PriceExactlyAtBudget_Buys) {
    EXPECT_CALL(api, getListings(_, _)).WillOnce(Return(std::vector<Listing>{lot("1", 8, 2)})); // 10
    EXPECT_CALL(api, buy(_, _, _)).WillOnce(Return(true));
    Bot bot(api, {item}, 10, false);
    run(bot);
    EXPECT_EQ(bot.budgetLeft(), 0);
}

TEST_F(BotTest, DryRun_NeverCallsBuyAndKeepsBudget) {
    EXPECT_CALL(api, getListings(_, _)).WillOnce(Return(std::vector<Listing>{lot("42", 5, 1)}));
    EXPECT_CALL(api, buy(_, _, _)).Times(0);
    Bot bot(api, {item}, 100, true);
    auto out = run(bot);
    EXPECT_THAT(out, HasSubstr("[DRY]"));
    EXPECT_THAT(out, HasSubstr("42"));
    EXPECT_EQ(bot.budgetLeft(), 100);
}

TEST_F(BotTest, SuccessfulBuy_DecreasesBudgetByTotal) {
    EXPECT_CALL(api, getListings(_, _)).WillOnce(Return(std::vector<Listing>{lot("7", 6, 3)}));
    EXPECT_CALL(api, buy(_, _, _)).WillOnce(Return(true));
    Bot bot(api, {item}, 30, false);
    auto out = run(bot);
    EXPECT_THAT(out, HasSubstr("КУПЛЕНО"));
    EXPECT_EQ(bot.budgetLeft(), 21);
}

TEST_F(BotTest, FailedBuy_KeepsBudgetAndPrintsServerMessage) {
    EXPECT_CALL(api, getListings(_, _)).WillOnce(Return(std::vector<Listing>{lot("7", 6, 3)}));
    EXPECT_CALL(api, buy(_, _, _)).WillOnce(DoAll(SetArgReferee<2>("lot sold"), Return(false)));
    Bot bot(api, {item}, 30, false);
    auto out = run(bot);
    EXPECT_THAT(out, HasSubstr("покупка не удалась"));
    EXPECT_THAT(out, HasSubstr("lot sold"));
    EXPECT_EQ(bot.budgetLeft(), 30);
}

TEST_F(BotTest, BuysTheFirstListingFromApi_TheCheapest) {
    // MarketApi отдаёт список отсортированным, Bot берёт front().
    EXPECT_CALL(api, getListings(_, _)).WillOnce(
        Return(std::vector<Listing>{lot("cheap", 3, 1), lot("pricey", 9, 2)}));
    EXPECT_CALL(api, buy(::testing::Field(&Listing::id, "cheap"), _, _)).WillOnce(Return(true));
    Bot bot(api, {item}, 100, false);
    run(bot);
    EXPECT_EQ(bot.budgetLeft(), 96);
}

TEST_F(BotTest, ApiException_PropagatesToCaller) {
    // run() ловит исключения и делает backoff, поэтому checkItem должен их пробрасывать.
    EXPECT_CALL(api, getListings(_, _)).WillOnce(Throw(std::runtime_error("HTTP 404")));
    Bot bot(api, {item}, 100, false);
    EXPECT_THROW(bot.checkItem(item), std::runtime_error);
    EXPECT_EQ(bot.budgetLeft(), 100);
}

TEST_F(BotTest, BudgetSpentAcrossSeveralPurchases) {
    EXPECT_CALL(api, getListings(_, _)).Times(3).WillRepeatedly(
        Return(std::vector<Listing>{lot("1", 8, 2)}));          // 10 за покупку
    EXPECT_CALL(api, buy(_, _, _)).Times(2).WillRepeatedly(Return(true));
    Bot bot(api, {item}, 25, false);                            // хватит на две
    run(bot); run(bot); run(bot);
    EXPECT_EQ(bot.budgetLeft(), 5);                             // третья: 10 > 5, пропуск
}
