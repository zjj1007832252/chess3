cmake_minimum_required(VERSION 3.20)
project(ChineseChess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

if(CMAKE_CXX_COMPILER_ID MATCHES "MSVC|Clang|Intel")
    add_compile_options(/utf-8)
else()
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

add_executable(chinese_chess
    src/main.cpp
    src/model/board.cpp
    src/model/rules.cpp
    src/model/ai.cpp
    src/view/boardwidget.cpp
    src/view/mainwindow.cpp
    src/controller/gamecontroller.cpp
)

target_link_libraries(chinese_chess PRIVATE Qt6::Widgets)

add_executable(test_integration
    src/tests/test_integration.cpp
    src/model/board.cpp
    src/model/rules.cpp
    src/model/ai.cpp
)

target_include_directories(test_integration PRIVATE src)

enable_testing()
add_test(NAME integration_tests COMMAND test_integration)
