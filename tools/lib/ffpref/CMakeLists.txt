# the mathffp reference data (ffpref.h): the text of the generator read, the
# binary file tests/data/ffp-rom-reference.bin written and read (tools/ffpref)
add_library(lib_ffpref STATIC ffpref.c)
set_target_properties(lib_ffpref PROPERTIES OUTPUT_NAME ffpref)
target_include_directories(lib_ffpref PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
