cmake_minimum_required(VERSION 3.16)
project(tasks_api CXX)
find_package(Drogon 1.9 REQUIRED)  # pin: code uses the 1.9 API surface
add_executable(tasks_api src/main.cc src/TaskController.cc)
target_compile_features(tasks_api PRIVATE cxx_std_17)
target_compile_options(tasks_api PRIVATE -Wall -Wextra)
target_link_libraries(tasks_api PRIVATE Drogon::Drogon)
