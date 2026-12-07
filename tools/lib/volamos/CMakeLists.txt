# compiles of the tests on the host under volamos (volamos.h, README.md):
# finding it in PATH, its version, the call of a staged volume, its end, the host slots (the
# flock slots of lib_amiga_emulation in a directory of their own)
add_library(lib_volamos STATIC volamos.c)
set_target_properties(lib_volamos PROPERTIES OUTPUT_NAME volamos C_STANDARD 11 C_EXTENSIONS OFF)
target_include_directories(lib_volamos PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(lib_volamos PUBLIC lib_amiga_emulation)
# the directory of the port's mathffp.library (tools/mathffplib), which every call loads with
# --libs-dir: the m68k build hands its own to the host side; empty (a host side built alone):
# volamos is not used
set(VOLAMOS_LIBS_DIR "" CACHE PATH "the directory of the port's mathffp.library (the m68k build's)")
target_compile_definitions(lib_volamos PRIVATE "VOLAMOS_LIBS_DIR=\"${VOLAMOS_LIBS_DIR}\"")
