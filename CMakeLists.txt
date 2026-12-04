cmake_minimum_required(VERSION 3.19)
project(spirt-game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(spirt-game
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    homewidget.h homewidget.cpp
    colortab.h colortab.cpp
    gamelogic.h gamelogic.cpp
    gamestate.h gamestate.cpp
    scoremanager.h scoremanager.cpp
    puzzlelogic.h puzzlelogic.cpp
    puzzlewindow.h puzzlewindow.cpp
    progressstore.h progressstore.cpp
    profilecommands.h profilecommands.cpp
    profiledialog.h profiledialog.cpp
)

target_link_libraries(spirt-game
    PRIVATE
        Qt::Core
        Qt::Widgets
)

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
    add_executable(puzzlelogic_test puzzlelogic_test.cpp puzzlelogic.cpp puzzlelogic.h)
    target_link_libraries(puzzlelogic_test PRIVATE Qt::Core)
    add_test(NAME puzzle_levels_solvable COMMAND puzzlelogic_test)
    add_executable(progressstore_test progressstore_test.cpp progressstore.cpp progressstore.h profilecommands.cpp)
    target_link_libraries(progressstore_test PRIVATE Qt::Core)
    add_test(NAME puzzle_progress_roundtrip COMMAND progressstore_test)
    add_executable(puzzlewindow_test puzzlewindow_test.cpp puzzlewindow.cpp puzzlewindow.h puzzlelogic.cpp progressstore.cpp profiledialog.cpp profiledialog.h profilecommands.cpp)
    target_link_libraries(puzzlewindow_test PRIVATE Qt::Widgets)
    add_test(NAME puzzle_grid_stays_fixed COMMAND puzzlewindow_test -platform offscreen)
    add_executable(puzzlesafety_test puzzlesafety_test.cpp puzzlelogic.cpp puzzlelogic.h)
    target_link_libraries(puzzlesafety_test PRIVATE Qt::Core)
    add_test(NAME puzzle_moves_preserve_solution COMMAND puzzlesafety_test)
    add_executable(profilecommands_test profilecommands_test.cpp profilecommands.cpp profilecommands.h)
    target_link_libraries(profilecommands_test PRIVATE Qt::Core)
    add_test(NAME profile_commands_validation COMMAND profilecommands_test)
endif()
