# the command line of blitz2-compiler (shared/cmdline/cmdline.h), compiled for
# the host: the library of the tests (tools/tests/test_cmdline)
get_filename_component(CMDLINE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../shared/cmdline ABSOLUTE)
add_library(lib_cmdline STATIC ${CMDLINE_DIR}/cmdline.c)
set_target_properties(lib_cmdline PROPERTIES OUTPUT_NAME cmdline C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(lib_cmdline PRIVATE -pedantic)
target_include_directories(lib_cmdline PUBLIC ${CMDLINE_DIR})
