# Motorola fast floating point as the ROM's mathffp.library 40.1 computes it
# (ffp.h): the test model of the FFP (the expression matrix's model, test_ffp)
# and, built for the 68000, the port's mathffp.library (tools/mathffplib).
# Not linked into blitz2-compiler.
add_library(lib_ffp STATIC ffp.c)
set_target_properties(lib_ffp PROPERTIES OUTPUT_NAME ffp)
target_include_directories(lib_ffp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
