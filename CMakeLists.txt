cmake_minimum_required(VERSION 3.19)
project(spirt-game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets)

qt_standard_project_setup()

option(BUILD_TESTING "Build the test tree" ON)

# Единые флаги компиляции для всех целей проекта.
add_library(project_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    # -Wconversion/-Wsign-conversion отключены: Qt API возвращает qsizetype.
    target_compile_options(project_warnings INTERFACE
        -Wall -Wextra -Wpedantic
        -Wshadow -Wnon-virtual-dtor -Wcast-qual -Wunused
    )
elseif(MSVC)
    target_compile_options(project_warnings INTERFACE /W4 /permissive-)
endif()

add_subdirectory(src)
add_subdirectory(tests)

enable_testing()
