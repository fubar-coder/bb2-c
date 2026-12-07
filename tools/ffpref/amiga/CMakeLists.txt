# The generator of the mathffp reference data (ffpgen.c, ../README.md): an
# m68k program. The reference data are made again only on demand, by hand:
# the target ffp-rom-reference runs it in the emulator (amiga_run, the a1200
# with its Kickstart's mathffp.library) and writes its text through `ffpref
# convert` into the committed tests/data/ffp-rom-reference.bin. The tests
# read only the committed file.
add_executable(ffpgen ffpgen.c)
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

# The port's mathffp.library (tools/mathffplib) against the reference data:
# ffpgen loads the library file itself (-l; the ROM's is resident, so
# OpenLibrary would give that one) and its text is compared with the committed
# file (ffpref check-library). Under volamos when it is usable (a few
# seconds), else in the emulator, and the output says which. The label
# emulator as the compile tests that may fall back to it have. The second
# registration is the check with broken input: the library file is another
# program, which the generator must refuse, and a reference with one result
# changed must make the comparison fail (test_ffpref).
set(ffplib_args --ffpgen $<TARGET_FILE:ffpgen> --reference ${PROJECT_SOURCE_DIR}/tests/data/ffp-rom-reference.bin
	--amiga-run ${AMIGA_RUN})
math(EXPR ffplib_limit "1000 + ${EMULATION_QUEUE_WAIT}")
add_test(NAME ffp_library COMMAND ${HOST_TOOLS_DIR}/ffpref/ffpref check-library ${ffplib_args}
	--library $<TARGET_FILE:mathffplib> --work ${CMAKE_CURRENT_BINARY_DIR}/ffp-library)
add_test(NAME ffp_library_broken COMMAND ${HOST_TOOLS_DIR}/ffpref/ffpref check-library ${ffplib_args}
	--library $<TARGET_FILE:ffpgen> --work ${CMAKE_CURRENT_BINARY_DIR}/ffp-library-broken)
set_tests_properties(ffp_library ffp_library_broken PROPERTIES LABELS emulator SKIP_RETURN_CODE 77
	TIMEOUT ${ffplib_limit})
set_tests_properties(ffp_library_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "has no resident tag of mathffp.library")
