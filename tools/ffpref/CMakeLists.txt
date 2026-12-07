# ffpref: the mathffp reference data, the generator's text as the binary
# file tests/data/ffp-rom-reference.bin (README.md), and the check of the port's
# mathffp.library against it (check-library: ffpgen under volamos or in the
# emulator). The generator itself
# (amiga/ffpgen.c) is an m68k program of the top-level build
# (amiga/CMakeLists.txt, the target ffp-rom-reference), not of the host side.
set(FFPREF_SUBCOMMANDS convert check-library)
add_executable(ffpref main.cpp cmd_library.cpp)
target_link_libraries(ffpref PRIVATE lib_cli lib_ffpref lib_volamos)
set_target_properties(ffpref PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
host_help_test(ffpref ${FFPREF_SUBCOMMANDS})
host_readme_test(ffpref README.md ${FFPREF_SUBCOMMANDS})
