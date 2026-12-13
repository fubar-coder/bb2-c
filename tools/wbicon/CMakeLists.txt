# wbicon: Workbench icons (README.md); the release's icons
# (cmake/release/pack.cmake) are made with it
set(WBICON_SUBCOMMANDS make draw show)
add_executable(wbicon main.cpp)
target_link_libraries(wbicon PRIVATE lib_cli lib_wbicon)
set_target_properties(wbicon PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
host_help_test(wbicon ${WBICON_SUBCOMMANDS})
host_readme_test(wbicon README.md ${WBICON_SUBCOMMANDS})

# the tool on files: icons made from the original ReadMe icon
# (archive/sources/ted-1.1/README.info) and shown, and the broken cases (a
# cut-off icon, a file that is no icon, a missing file) refused, OUT not
# written (tooltest.cmake)
add_test(NAME wbicon_tool COMMAND ${CMAKE_COMMAND} -DWBICON=$<TARGET_FILE:wbicon>
	-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/../../archive/sources/ted-1.1/README.info
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/tooltest -DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/tooltest.cmake
	-P ${WITH_WORKDIR})
