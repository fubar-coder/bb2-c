add_library(lib_wbicon STATIC wbicon.c)
set_target_properties(lib_wbicon PROPERTIES OUTPUT_NAME wbicon)
target_include_directories(lib_wbicon PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
