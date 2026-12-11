cmake_minimum_required(VERSION 3.16)
project(BOT_STEAM_VERS_0.0 CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(CURL REQUIRED)
find_package(nlohmann_json REQUIRED)

add_executable(BOT_STEAM_VERS_0.0
 src/main.cpp src/HttpClient.cpp src/MarketApi.cpp src/Bot.cpp)
target_link_libraries(BOT_STEAM_VERS_0.0 PRIVATE CURL::libcurl nlohmann_json::nlohmann_json)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON) 
  enable_testing()
add_subdirectory(tests)
  

  