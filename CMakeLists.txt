cmake_minimum_required(VERSION 3.19)
project(spirt-game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets)

qt_standard_project_setup()

# Общий код игры: логика, окна, хранилище прогресса.
add_library(game_core STATIC
    src/puzzlelogic.cpp
    src/puzzlewindow.cpp
    src/profiledialog.cpp
    src/progressstore.cpp
    src/profilecommands.cpp
    src/gamelogic.cpp
    src/gamestate.cpp
    src/colortab.cpp
    src/homewidget.cpp
    src/mainwindow.cpp
    src/scoremanager.cpp
)
target_include_directories(game_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(game_core PUBLIC Qt::Core Qt::Gui Qt::Widgets)

qt_add_executable(spirt-game WIN32 MACOSX_BUNDLE src/main.cpp)
target_link_libraries(spirt-game PRIVATE game_core)

install(TARGETS spirt-game
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET spirt-game
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

include(CTest)
if(BUILD_TESTING)
    set(TEST_SOURCES
        puzzlelogic_test
        puzzlesafety_test
        puzzlewindow_test
        progressstore_test
        progressrecords_test
        profilecommands_test
        gamestate_test
        gamelogic_test
    )
    set(TEST_NAMES
        puzzle_levels_solvable
        puzzle_moves_preserve_solution
        puzzle_grid_stays_fixed
        puzzle_progress_roundtrip
        puzzle_records_top10
        profile_commands_validation
        game_state_validation
        game_logic_flow
    )
    foreach(test_source test_name IN ZIP_LISTS TEST_SOURCES TEST_NAMES)
        add_executable(${test_source} tests/${test_source}.cpp)
        target_link_libraries(${test_source} PRIVATE game_core)
        add_test(NAME ${test_name} COMMAND ${test_source})
    endforeach()
    set_tests_properties(puzzle_grid_stays_fixed PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
endif()
