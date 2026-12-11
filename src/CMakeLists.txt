# Общий код игры: логика, окна, хранилище прогресса.
add_library(game_core STATIC
    puzzlelogic.cpp
    puzzlewindow.cpp
    profiledialog.cpp
    progressstore.cpp
    profilecommands.cpp
)
target_include_directories(game_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(game_core
    PUBLIC
        Qt::Core
        Qt::Gui
        Qt::Widgets
    PRIVATE
        project_warnings
)

qt_add_executable(spirt-game WIN32 MACOSX_BUNDLE main.cpp)
target_link_libraries(spirt-game PRIVATE game_core project_warnings)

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
