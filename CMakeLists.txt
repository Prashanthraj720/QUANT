cmake_minimum_required(VERSION 3.16)
project(QuantPortfolio CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")

include_directories(include)

add_executable(quant_portfolio
    src/main.cpp
    src/Asset.cpp
    src/Portfolio.cpp
)

target_include_directories(quant_portfolio PRIVATE include)
