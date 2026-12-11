
#include "MarketApi.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
using json = nlohmann::json;

MarketApi::MarketApi(HttpClient& h, int app, int cur, std::string sid)
    : http_(h), appId_(app), currency_(cur), sessionId_(std::move(sid)) {}

std::vector<Listing> MarketApi::getListings(const std::string& name, int count) {
    std::string url = "https://steamcommunity.com/market/listings/" +
        std::to_string(appId_) + "/" + http_.urlEncode(name) +
        "/render/?start=0&count=" + std::to_string(count) +
        "&currency=" + std::to_string(currency_) + "&format=json";

    auto r = http_.get(url);
    if (r.status == 429) throw std::runtime_error("429: слишком часто");
    if (r.status != 200) throw std::runtime_error("HTTP " + std::to_string(r.status));

    auto j = json::parse(r.body);
    std::vector<Listing> out;
    if (!j.value("success", false) || !j.contains("listinginfo")) return out;

    for (auto& [id, info] : j["listinginfo"].items()) {
        if (!info.contains("converted_price")) continue;
        Listing l;
        l.id = id;
        l.price = info["converted_price"].get<int>();
        l.fee   = info["converted_fee"].get<int>();
        out.push_back(l);
    }
    std::sort(out.begin(), out.end(),
              [](auto& a, auto& b) { return a.total() < b.total(); });
    return out;
}

bool MarketApi::buy(const Listing& l, const std::string& name, std::string& msg) {
    std::string url = "https://steamcommunity.com/market/buylisting/" + l.id;
    std::string body =
        "sessionid=" + sessionId_ +
        "&currency=" + std::to_string(currency_) +
        "&subtotal=" + std::to_string(l.price) +
        "&fee=" + std::to_string(l.fee) +
        "&total=" + std::to_string(l.total()) +
        "&quantity=1&billing_state=&save_my_address=0";

    std::vector<std::string> headers = {
        "Referer: https://steamcommunity.com/market/listings/" +
            std::to_string(appId_) + "/" + http_.urlEncode(name),
        "Origin: https://steamcommunity.com",
        "Content-Type: application/x-www-form-urlencoded; charset=UTF-8",
        "X-Requested-With: XMLHttpRequest"
    };
    
    auto r = http_.post(url, body, headers);
    msg = r.body;
    if (r.status != 200) return false;
    auto j = json::parse(r.body, nullptr, false); 
    return !j.is_discarded() && j.contains("wallet_info");
}