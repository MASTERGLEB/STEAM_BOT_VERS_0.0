#include "Bot.hpp"
#include <chrono>
#include <iostream>
#include <random>
#include <thread>
#include <algorithm>

Bot::Bot(MarketApi& a, std::vector<WatchItem> i, int budget, bool dry)
    : api_(a), items_(std::move(i)), budgetLeft_(budget), dryRun_(dry) {}

void Bot::checkItem(const WatchItem& item) {
    auto listings = api_.getListings(item.hashName);
    if (listings.empty()) { std::cout << "[-] нет лотов: " << item.hashName << "\n"; return; }

    const Listing& best = listings.front();
    std::cout << "[i] " << item.hashName << " лучшая цена: " << best.total() << "\n";

    if (best.total() > item.maxTotal || best.total() > budgetLeft_) return;

    if (dryRun_) {
        std::cout << "[DRY] купил бы лот " << best.id << " за " << best.total() << "\n";
        return;
    }
    std::string msg;
    if (api_.buy(best, item.hashName, msg)) {
        budgetLeft_ -= best.total();
        std::cout << "[+] КУПЛЕНО " << best.total() << ", остаток бюджета " << budgetLeft_ << "\n";
    } else {
        std::cout << "[!] покупка не удалась: " << msg << "\n";
    }
}

void Bot::run() {
    std::mt19937 rng{std::random_device{}()};
    int backoff = 0;
    while (true) {
        for (auto& item : items_) {
            try {
                checkItem(item);
                backoff = 0;
            } catch (const std::exception& e) {
                std::cerr << "[ERR] " << e.what() << "\n";
                backoff = std::min(backoff == 0 ? 60 : backoff * 2, 900);
                std::this_thread::sleep_for(std::chrono::seconds(backoff));
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100000 + rng() % 4000));
        }
        if (budgetLeft_ <= 0) { std::cout << "Бюджет исчерпан, стоп\n"; return; } 
        
    }
}
