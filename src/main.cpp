#include "Bot.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
    try {
        std::ifstream f(argc > 1 ? argv[1] : "config.json");
        auto cfg = nlohmann::json::parse(f);

        std::string sid = cfg["sessionid"];
        std::string sls = cfg["steamLoginSecure"];
        
        HttpClient http;
        http.setCookies("sessionid=" + sid + "; steamLoginSecure=" + sls);
        MarketApi api(http, 570, cfg["currency"], sid);
        

        std::vector<WatchItem> items;
        for (auto& it : cfg["items"])
            items.push_back({it["name"], it["max_total"]});

        Bot bot(api, items, cfg["budget"], cfg["dry_run"]);
        bot.run();
    } catch (const std::exception& e) {
        std::cerr << "Фатальная ошибка: " << e.what() << "\n";
        return 1;
    }
    curl_global_cleanup();
    
}

