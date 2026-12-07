# The generator of the mathffp reference data (ffpgen.c, ../README.md): an
# m68k program, not part of ALL. The reference data are made again only on
# demand, by hand: the target ffp-rom-reference builds the generator, runs it
# in the emulator (amiga_run, the a1200 with its Kickstart's mathffp.library)
# and writes its text through `ffpref convert` into the committed
# tests/data/ffp-rom-reference.bin. The tests read only the committed file.
add_executable(ffpgen EXCLUDE_FROM_ALL ffpgen.c)
target_compile_options(ffpgen PRIVATE -Wall)
own_warnings(ffpgen)
set_target_properties(ffpgen PROPERTIES SUFFIX "")
add_custom_target(ffp-rom-reference
	COMMAND ${CMAKE_COMMAND} -DAMIGA_RUN=${AMIGA_RUN} -DFFPREF=${HOST_TOOLS_DIR}/ffpref/ffpref
		-DGEN=$<TARGET_FILE:ffpgen> -DWORK=${CMAKE_CURRENT_BINARY_DIR}/ffp-rom-reference
		-DOUT=${PROJECT_SOURCE_DIR}/tests/data/ffp-rom-reference.bin
		-P ${CMAKE_CURRENT_SOURCE_DIR}/ffp-rom-reference.cmake
	DEPENDS ffpgen host_tools
	USES_TERMINAL
	COMMENT "The mathffp reference data from the emulator: tests/data/ffp-rom-reference.bin"
	VERBATIM)
