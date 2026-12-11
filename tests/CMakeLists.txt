include(CTest)

set(TEST_SOURCES
    puzzlelogic_test
    puzzlesafety_test
    puzzlewindow_test
    progressstore_test
    progressrecords_test
    profilecommands_test
)
set(TEST_NAMES
    puzzle_levels_solvable
    puzzle_moves_preserve_solution
    puzzle_grid_stays_fixed
    puzzle_progress_roundtrip
    puzzle_records_top10
    profile_commands_validation
)

foreach(test_source test_name IN ZIP_LISTS TEST_SOURCES TEST_NAMES)
    add_executable(${test_source} ${test_source}.cpp)
    target_link_libraries(${test_source} PRIVATE game_core project_warnings)
    add_test(NAME ${test_name} COMMAND ${test_source})
    set_tests_properties(${test_name} PROPERTIES
        ENVIRONMENT QT_QPA_PLATFORM=offscreen)
endforeach()
