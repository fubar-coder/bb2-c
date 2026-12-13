add_library(lib_rpcheck STATIC rpcheck.c)
set_target_properties(lib_rpcheck PROPERTIES OUTPUT_NAME rpcheck)
target_include_directories(lib_rpcheck PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
