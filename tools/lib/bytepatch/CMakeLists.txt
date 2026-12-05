add_library(lib_bytepatch STATIC bytepatch.c)
set_target_properties(lib_bytepatch PROPERTIES OUTPUT_NAME bytepatch)
target_include_directories(lib_bytepatch PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
