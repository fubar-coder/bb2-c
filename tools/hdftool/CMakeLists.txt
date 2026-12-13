# hdftool: AmigaDOS hardfiles (README.md)
set(HDFTOOL_SUBCOMMANDS info list cat check edit create)
add_executable(hdftool main.cpp cmd_hdf.cpp)
target_link_libraries(hdftool PRIVATE lib_cli lib_hdf)
set_target_properties(hdftool PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
host_help_test(hdftool ${HDFTOOL_SUBCOMMANDS})
host_readme_test(hdftool README.md ${HDFTOOL_SUBCOMMANDS})

# create on files: a floppy image from two files and a directory read back
# with info, list, cat and check, the same bytes from the same operations,
# and the broken cases (too large, an existing OUT, a missing host file or
# directory) refused (createtest.cmake)
add_test(NAME hdftool_create COMMAND ${CMAKE_COMMAND} -DHDFTOOL=$<TARGET_FILE:hdftool>
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/createtest -DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/createtest.cmake
	-P ${WITH_WORKDIR})
