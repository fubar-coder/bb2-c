# the unit table of a library built from C (lumake.h, blitzlib units) and
# the table's format and placement of shared/libunits (libunits.h),
# compiled for the host: the library of blitzlib and of the tests
# (tools/tests/test_libunits)
get_filename_component(LIBUNITS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../shared/libunits ABSOLUTE)
add_library(lib_libunits STATIC lumake.c ${LIBUNITS_DIR}/libunits.c)
set_target_properties(lib_libunits PROPERTIES OUTPUT_NAME libunits)
target_include_directories(lib_libunits PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${LIBUNITS_DIR})
target_link_libraries(lib_libunits PUBLIC lib_blitzlib)
