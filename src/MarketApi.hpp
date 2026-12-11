#pragma once
#include "HttpClient.hpp"
#include <optional>
#include <string>
#include <vector>

struct Listing {
    std::string id;
    int price = 0;   
    int fee = 0;    
    int total() const { return price + fee; }
};

class MarketApi {
public:
    MarketApi(HttpClient& http, int appId, int currency, std::string sessionId);
    virtual ~MarketApi() = default;
    virtual std::vector<Listing> getListings(const std::string& hashName, int count = 10);
    virtual bool buy(const Listing& l, const std::string& hashName, std::string& message);
private:
    HttpClient& http_;
    int appId_, currency_;
    std::string sessionId_;
};