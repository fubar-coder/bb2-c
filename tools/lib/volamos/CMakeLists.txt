# compiles of the tests on the host under volamos (volamos.h, README.md):
# finding it in PATH, its version, the call of a staged volume, its end
add_library(lib_volamos STATIC volamos.c)
set_target_properties(lib_volamos PROPERTIES OUTPUT_NAME volamos C_STANDARD 11 C_EXTENSIONS OFF)
target_include_directories(lib_volamos PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
