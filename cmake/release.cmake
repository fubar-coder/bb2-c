# release.cmake - the release packages (change first-release; docs/release.md,
# tests/README.md "Release checks"): the target release-packages, not part
# of ALL, writes to build/<preset>/release/
#   bb2c-VERSION.adf         the work disk (volume BB2C)
#   bb2c-VERSION-extras.adf  the Extras disk (volume BB2C-Extras)
#   bb2c-VERSION.lha         Blitz2/: the work disk (without Disk.info),
#                            blitz2-compiler, Extras/
#   *.sha256                 the SHA-256 of each
#   icons/                   the icons, made by tools/wbicon
#   stage/                   the files of each package (cmake/release/pack.cmake)
#   defaultdbug              the debugger module (cmake/release/defaultdbug.cmake)
# VERSION is BB2C_RELEASE_VERSION (the top-level CMakeLists.txt).  The
# default build does not need lha; the target fails naming its path when
# the toolchain has none.  Included after libs/ and programs/ (it depends on
# their targets).
set(RELEASE_DIR ${CMAKE_BINARY_DIR}/release)
set(RELEASE_HDFTOOL ${HOST_TOOLS_DIR}/hdftool/hdftool)
set(RELEASE_WBICON ${HOST_TOOLS_DIR}/wbicon/wbicon)
set(release_src ${PROJECT_SOURCE_DIR}/cmake/release)
# the examples (examples/CMakeLists.txt): their names, ^-separated for pack.cmake
get_property(release_examples GLOBAL PROPERTY BB2C_EXAMPLES)
get_property(release_examples_dir GLOBAL PROPERTY BB2C_EXAMPLES_DIR)
string(REPLACE ";" "^" release_examples_arg "${release_examples}")
set(release_examples_files)
foreach(e IN LISTS release_examples)
	list(APPEND release_examples_files ${release_examples_dir}/${e}.bb2)
endforeach()
set(release_examples_args -DEXAMPLES_DIR=${release_examples_dir} -DEXAMPLES=${release_examples_arg})

# defaultdbug: archive/sources/dhandler-2.10 compiled by the port's
# blitz2-compiler (under volamos, else in Amiberry)
set(release_dbug ${RELEASE_DIR}/defaultdbug)
set(release_dbug_src ${PROJECT_SOURCE_DIR}/archive/sources/dhandler-2.10)
add_custom_command(OUTPUT ${release_dbug}
	COMMAND ${CMAKE_COMMAND} -DCOMPILER=$<TARGET_FILE:blitz2-compiler> -DLIBS=${BLITZ2_DIR}
		-DSOURCE=${release_dbug_src} -DMATHFFP_DIR=$<TARGET_FILE_DIR:mathffplib>
		-DAMIGA_RUN=${AMIGA_RUN} -DWORK=${RELEASE_DIR}/defaultdbug-work -DOUT=${release_dbug}
		-P ${release_src}/defaultdbug.cmake
	DEPENDS ${release_src}/defaultdbug.cmake ${release_dbug_src}/dhandler.bb2
		${release_dbug_src}/dhandler.bb2.xtra blitz2-compiler acidlibs deflibs mathffplib host_tools
	COMMENT "Compiling the debugger module defaultdbug (archive/sources/dhandler-2.10)"
	VERBATIM)

# the packages: written at every build of the target (the date and the
# files come from the commit and the build)
set(release_variants rwe-1999 rwe-1999-eval rwe-1999-ahi)
# the pixel grids of the icons drawn for the port (pack.cmake, "the icons")
set(release_icon_grids)
foreach(g text drawer drawer-open disk disk-extras)
	list(APPEND release_icon_grids ${release_src}/icons/${g}.txt)
endforeach()
add_custom_target(release-packages
	COMMAND ${CMAKE_COMMAND} -DSRC=${PROJECT_SOURCE_DIR} -DVERSION=${BB2C_RELEASE_VERSION}
		-DBLITZ2_DIR=${BLITZ2_DIR} -DVARIANTS_DIR=${CMAKE_BINARY_DIR}/variants
		-DDEFAULTDBUG=${release_dbug} -DHDFTOOL=${RELEASE_HDFTOOL} -DWBICON=${RELEASE_WBICON} -DLHA=${LHA}
		${release_examples_args} -DOUT=${RELEASE_DIR} -P ${release_src}/pack.cmake
	DEPENDS ${release_dbug} ${release_src}/pack.cmake ${release_src}/ReadMe.in ${release_examples_files}
		${release_src}/Install ${release_src}/Install-Shell ${release_icon_grids}
	COMMENT "Release packages ${BB2C_RELEASE_VERSION} in ${RELEASE_DIR}"
	VERBATIM)
add_dependencies(release-packages blitz2 ted blitz2-compiler acidlibs deflibs host_tools examples)
# the RWE sets of the archive's Extras/: their acidlibs, deflibs and userlibs
get_property(release_rwe_names GLOBAL PROPERTY RWE_LIB_NAMES)
foreach(v IN LISTS release_variants)
	add_dependencies(release-packages ${v}-acidlibs ${v}-deflibs)
endforeach()
foreach(name IN LISTS release_rwe_names)
	get_property(lib GLOBAL PROPERTY RWE_LIB_${name})
	string(REPLACE "|" ";" lib "${lib}")
	list(GET lib 3 v)
	if(v IN_LIST release_variants AND TARGET ${v}-${name}_obj)
		add_dependencies(release-packages ${v}-${name}_obj)
	endif()
endforeach()

# the check that no staged file comes from a fetched directory, with a
# file of the CD named as an input: must fail naming it (spec
# tooling/release-packages, "A fetched input")
add_test(NAME release_stage_fetched_broken COMMAND ${CMAKE_COMMAND} -DSRC=${PROJECT_SOURCE_DIR}
	-DVERSION=${BB2C_RELEASE_VERSION} -DBLITZ2_DIR=${BLITZ2_DIR} -DVARIANTS_DIR=${CMAKE_BINARY_DIR}/variants
	-DDEFAULTDBUG=${release_dbug} -DHDFTOOL=${RELEASE_HDFTOOL} -DWBICON=${RELEASE_WBICON} -DLHA=${LHA}
	${release_examples_args} -DOUT=${CMAKE_CURRENT_BINARY_DIR}/release-fetched-broken -DCHECK_ONLY=ON
	"-DEXTRA=work|IMPORTANT|${PROJECT_SOURCE_DIR}/archive/cd/ultimate-blitz-basic-2.1/BLITZ2/IMPORTANT"
	-P ${release_src}/pack.cmake)
set_tests_properties(release_stage_fetched_broken PROPERTIES LABELS release
	PASS_REGULAR_EXPRESSION "BLITZ2/IMPORTANT[ \n]+lies[ \n]+under[ \n]+the[ \n]+fetched[ \n]+directory")  # CMake wraps long messages
# a work disk whose files do not fit (blitz2-compiler added to it): the
# target fails naming the disk and the blocks missing, and leaves no ADF of
# it (spec "Too much for the floppy"); no lha: fails naming its path (spec
# "No lha").  Both need the inputs of the packages (label release).
set(release_broken_args -DSRC=${PROJECT_SOURCE_DIR} -DVERSION=${BB2C_RELEASE_VERSION}
	-DBLITZ2_DIR=${BLITZ2_DIR} -DVARIANTS_DIR=${CMAKE_BINARY_DIR}/variants
	-DDEFAULTDBUG=${release_dbug} -DHDFTOOL=${RELEASE_HDFTOOL} -DWBICON=${RELEASE_WBICON}
	${release_examples_args})
add_test(NAME release_floppy_full_broken COMMAND ${CMAKE_COMMAND} ${release_broken_args} -DLHA=${LHA}
	-DOUT=${CMAKE_CURRENT_BINARY_DIR}/release-full-broken
	"-DEXTRA=work|blitz2-compiler|${BLITZ2_DIR}/blitz2-compiler"
	-P ${release_src}/pack.cmake)
set_tests_properties(release_floppy_full_broken PROPERTIES LABELS release
	PASS_REGULAR_EXPRESSION "the[ \n]+work[ \n]+disk[ \n]+\\(volume[ \n]+BB2C\\)[ \n]+does[ \n]+not[ \n]+fit:[ \n]+[0-9]+[ \n]+blocks[ \n]+missing")  # CMake wraps long messages
add_test(NAME release_no_lha_broken COMMAND ${CMAKE_COMMAND} ${release_broken_args}
	-DLHA=${CMAKE_CURRENT_BINARY_DIR}/no-such-toolchain/bin/lha
	-DOUT=${CMAKE_CURRENT_BINARY_DIR}/release-no-lha-broken -P ${release_src}/pack.cmake)
set_tests_properties(release_no_lha_broken PROPERTIES LABELS release
	PASS_REGULAR_EXPRESSION "no[ \n]+lha[ \n]+at[ \n]+[^ \n]*/no-such-toolchain/bin/lha")  # CMake wraps long messages
