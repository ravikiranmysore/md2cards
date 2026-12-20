cmake_minimum_required(VERSION 3.21)
project(md2cards LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Test Widgets Widgets)

add_library(md2cards_lib STATIC
    src/CardParser.h
    src/CardParser.cpp
)
target_include_directories(md2cards_lib PUBLIC src)
target_link_libraries(md2cards_lib PUBLIC Qt6::Core)

add_executable(md2cards src/main.cpp)
target_link_libraries(md2cards PRIVATE md2cards_lib)

enable_testing()
add_executable(tst_CardParser tests/tst_CardParser.cpp)
target_link_libraries(tst_CardParser PRIVATE md2cards_lib Qt6::Test)
add_test(NAME tst_CardParser COMMAND tst_CardParser)
add_executable(md2cards_gui WIN32 src/gui_main.cpp)
target_link_libraries(md2cards_gui PRIVATE md2cards_lib Qt6::Widgets)
