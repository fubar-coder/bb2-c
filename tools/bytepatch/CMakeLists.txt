# bytepatch: a checked patch of bytes at an offset of a file (README.md)
add_executable(bytepatch main.cpp)
target_link_libraries(bytepatch PRIVATE lib_cli lib_bytepatch)
set_target_properties(bytepatch PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
host_help_test(bytepatch)
host_readme_test(bytepatch README.md)

# the tool on files: a patch made, and a patch of other bytes, of a short
# file and with wrong arguments refused (OUT not written)
add_test(NAME bytepatch_tool COMMAND ${CMAKE_COMMAND} -DBYTEPATCH=$<TARGET_FILE:bytepatch>
	-DWORK=${CMAKE_CURRENT_BINARY_DIR}/tooltest -DTEST_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/tooltest.cmake
	-P ${WITH_WORKDIR})
