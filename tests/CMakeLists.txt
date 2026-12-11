# Юнит-тесты бота. Подключаются из корневого CMakeLists.txt:
#   enable_testing()
#   add_subdirectory(tests)
find_package(GTest REQUIRED)          # sudo apt install libgtest-dev libgmock-dev
find_package(CURL REQUIRED)
find_package(nlohmann_json REQUIRED)  # sudo apt install nlohmann-json3-dev

set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)

add_executable(bot_tests
    test_http_client.cpp
    test_market_api.cpp
    test_bot.cpp
    ${SRC}/HttpClient.cpp
    ${SRC}/MarketApi.cpp
    ${SRC}/Bot.cpp)          # main.cpp намеренно не включён

target_include_directories(bot_tests PRIVATE ${SRC})
target_compile_features(bot_tests PRIVATE cxx_std_17)
target_link_libraries(bot_tests PRIVATE
    GTest::gtest_main GTest::gmock CURL::libcurl nlohmann_json::nlohmann_json)

include(GoogleTest)
gtest_discover_tests(bot_tests)
