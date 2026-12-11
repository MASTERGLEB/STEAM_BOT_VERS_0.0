#pragma once
#include "MarketApi.hpp"
#include <string>
#include <vector>

struct WatchItem {
    std::string hashName;
    int maxTotal=15;    
};

class Bot {
public:
    Bot(MarketApi& api, std::vector<WatchItem> items, int budget, bool dryRun);
    void run();
    void checkItem(const WatchItem& item);   // public, чтобы тестировать без бесконечного цикла
    int budgetLeft() const { return budgetLeft_; }
private:
    MarketApi& api_;
    std::vector<WatchItem> items_;
    int budgetLeft_;
    bool dryRun_;
};