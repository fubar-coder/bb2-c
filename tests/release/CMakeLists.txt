# The release checks (change first-release, spec testing/release-checks;
# tests/README.md, "Release checks"): label release, run by the preset
# release after the target release-packages (cmake/release.cmake), outside
# the presets host, emulator and all, which do not build the packages.
#   release_packages            the ADFs and the LHA read back and compared
#                               with the staged files, the build and the
#                               icons' sources (host/test_release_packages)
#   release_packages_broken_*   the same on a damaged copy: a byte of
#                               deflibs on the work disk (adf), an Extras
#                               disk without blitz2-compiler (extras), an
#                               archive without ted (lha), the original
#                               ReadMe icon on the work disk (icon), a
#                               drawer icon without its open image (drawer),
#                               another example as Examples/hello.bb2
#                               (example); must
#                               fail naming the file
#   release_readme(_broken)     the ReadMe: line length, no @NAME@ left, what
#                               it must name (host/test_release_readme)
#   release_no_fetched_inputs   no staged file from a fetched directory
#                               (cmake/release/pack.cmake, CHECK_ONLY)
# Without the packages each test fails with a message that names the
# target release-packages.
set(release_host ${HOST_DIR}/release-host)
set(release_env RELEASE_DIR=${CMAKE_BINARY_DIR}/release BLITZ2_DIR=${BLITZ2_DIR}
	SRC=${PROJECT_SOURCE_DIR} LHA=${LHA} VERSION=${BB2C_RELEASE_VERSION}
	EXAMPLES_DIR=${release_examples_dir})

function(release_host_test name program)
	add_test(NAME ${name} COMMAND ${release_host}/${program} ${ARGN})
	set_tests_properties(${name} PROPERTIES LABELS release
		ENVIRONMENT "${release_env};WORK=${CMAKE_CURRENT_BINARY_DIR}/work-${name}")
endfunction()

release_host_test(release_packages test_release_packages)
release_host_test(release_packages_broken_adf test_release_packages "[broken-adf]")
release_host_test(release_packages_broken_extras test_release_packages "[broken-extras]")
release_host_test(release_packages_broken_lha test_release_packages "[broken-lha]")
release_host_test(release_packages_broken_icon test_release_packages "[broken-icon]")
release_host_test(release_packages_broken_drawer test_release_packages "[broken-drawer]")
release_host_test(release_packages_broken_example test_release_packages "[broken-example]")
set_tests_properties(release_packages_broken_drawer PROPERTIES
	PASS_REGULAR_EXPRESSION "the work disk: Examples.info: not the image drawn in drawer.txt and drawer-open.txt \\(the selected image\\)")
set_tests_properties(release_packages_broken_example PROPERTIES
	PASS_REGULAR_EXPRESSION "the work disk: Examples/hello.bb2 differs from")
set_tests_properties(release_packages_broken_adf PROPERTIES
	PASS_REGULAR_EXPRESSION "the work disk: deflibs")
set_tests_properties(release_packages_broken_extras PROPERTIES
	PASS_REGULAR_EXPRESSION "the Extras disk: blitz2-compiler missing")
set_tests_properties(release_packages_broken_lha PROPERTIES
	PASS_REGULAR_EXPRESSION "the archive: Blitz2/ted missing")
set_tests_properties(release_packages_broken_icon PROPERTIES
	PASS_REGULAR_EXPRESSION "the work disk: ReadMe.info: default tool \"blitz2:blitz2\", not \"SYS:Utilities/More\"")
release_host_test(release_readme test_release_readme)
release_host_test(release_readme_broken test_release_readme "[broken-readme]")
set_tests_properties(release_readme_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "line 2 is longer than 76 characters.*left in the text: @VERSION@")

add_test(NAME release_no_fetched_inputs COMMAND ${CMAKE_COMMAND} -DSRC=${PROJECT_SOURCE_DIR}
	-DVERSION=${BB2C_RELEASE_VERSION} -DBLITZ2_DIR=${BLITZ2_DIR} -DVARIANTS_DIR=${CMAKE_BINARY_DIR}/variants
	-DDEFAULTDBUG=$<TARGET_FILE:defaultdbug> -DHDFTOOL=${HOST_TOOLS_DIR}/hdftool/hdftool
	-DWBICON=${HOST_TOOLS_DIR}/wbicon/wbicon
	-DLHA=${LHA} ${release_examples_args} -DOUT=${CMAKE_CURRENT_BINARY_DIR}/no-fetched -DCHECK_ONLY=ON
	-P ${PROJECT_SOURCE_DIR}/cmake/release/pack.cmake)
set_tests_properties(release_no_fetched_inputs PROPERTIES LABELS release
	PASS_REGULAR_EXPRESSION "release: no input lies under a fetched directory")

# The emulator checks (label release and emulator; tests/release/emulator.cmake):
#   release_start_a500, release_start_a1200     blitz2 and TED from the work
#       disk in DF0:, a program typed, compiled and run, a runtime error
#       shown by defaultdbug's window, blitz2-compiler from the Extras disk
#       in DF1:; time limits of design D10 (LIMIT_START, LIMIT_COMPILE,
#       RELEASE_TIMEOUT)
#   release_start_broken                        a work disk without acidlibs
#   release_start_nodebugger_broken             a work disk without
#       defaultdbug: the program ends silently at its error, no window
#   release_install_a500, release_install_a1200 the icons of both disks read
#       by icon.library; Install-Shell from the work disk into TEST:, twice:
#       in a CLI and from its icon (IconX); S: a copy in TEST:
#   release_install_broken                      an Install-Shell without Search
#   release_install_icon_broken                 a work disk with the original
#       ReadMe icon (default tool blitz2:blitz2)
#   release_installer_a1200                     Install from its icon with the
#       Installer of Workbench 3.1 into TEST:, up to the startup step (the
#       Installer writes the boot volume's S:User-Startup, read-only here)
#   release_installer_broken                    an Install without makeassign
# hello.bb2: the source of the command-line compile, tokenised as TED saves it
set(release_hello ${CMAKE_CURRENT_BINARY_DIR}/hello.bb2)
add_custom_command(OUTPUT ${release_hello}
	COMMAND ${TEDSRC} tok ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt
		${CMAKE_CURRENT_SOURCE_DIR}/hello.bas ${release_hello}
	DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/hello.bas ${PROJECT_SOURCE_DIR}/tests/data/ted-tokens.txt
		${TEDSRC} host_tools
	COMMENT "Tokenising tests/release/hello.bas"
	VERBATIM)
add_custom_target(release_hello ALL DEPENDS ${release_hello})

set(RELEASE_TIMEOUT 400 CACHE STRING "release_start_*, release_install_*: time limit of one emulator session (seconds, design D10)")
math(EXPR release_limit "${RELEASE_TIMEOUT} + 60 + ${EMULATION_QUEUE_WAIT}")
# dhandler_bb2_compile: the port's blitz2-compiler still compiles
# archive/sources/dhandler-2.10/dhandler.bb2 (the debugger module the
# release shipped before programs/defaultdbug; cmake/release/
# dhandler-compile.cmake, under volamos or in the emulator); its twin
# dhandler_bb2_compile_broken compiles the .xtra file instead
foreach(t dhandler_bb2_compile dhandler_bb2_compile_broken)
	set(arg)
	if(t MATCHES "_broken$")
		set(arg -DBROKEN=ON)
	endif()
	add_test(NAME ${t} COMMAND ${CMAKE_COMMAND} -DCOMPILER=$<TARGET_FILE:blitz2-compiler>
		-DLIBS=${BLITZ2_DIR} -DSOURCE=${PROJECT_SOURCE_DIR}/archive/sources/dhandler-2.10
		-DMATHFFP_DIR=$<TARGET_FILE_DIR:mathffplib> -DAMIGA_RUN=${AMIGA_RUN}
		-DWORK=${CMAKE_CURRENT_BINARY_DIR}/${t} -DOUT=${CMAKE_CURRENT_BINARY_DIR}/${t}.out ${arg}
		-P ${PROJECT_SOURCE_DIR}/cmake/release/dhandler-compile.cmake)
	set_tests_properties(${t} PROPERTIES LABELS release SKIP_RETURN_CODE 77
		TIMEOUT ${release_limit})
endforeach()
set_tests_properties(dhandler_bb2_compile_broken PROPERTIES PASS_REGULAR_EXPRESSION
	"the compile of[ \n]+archive/sources/dhandler-2.10/dhandler.bb2[ \n]+failed")  # CMake wraps long messages

set(release_emu_args -DAMIGA_RUN=${AMIGA_RUN} -DMEMDRV=$<TARGET_FILE:memdrv>
	-DHDFTOOL=${HOST_TOOLS_DIR}/hdftool/hdftool -DWBICON=${HOST_TOOLS_DIR}/wbicon/wbicon
	-DSRC=${PROJECT_SOURCE_DIR} -DRELEASE_DIR=${CMAKE_BINARY_DIR}/release
	-DVERSION=${BB2C_RELEASE_VERSION} -DHELLO=${release_hello} -DTIMEOUT=${RELEASE_TIMEOUT}
	-DLIMIT_START=145 -DLIMIT_COMPILE=200)
function(release_emulator_test name mode machine)
	add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} -DMODE=${mode} -DMACHINE=${machine}
		${release_emu_args} -DWORK=${CMAKE_CURRENT_BINARY_DIR}/${name} ${ARGN}
		-DREPORT=${CMAKE_CURRENT_BINARY_DIR}/${name}.txt
		-P ${CMAKE_CURRENT_SOURCE_DIR}/emulator.cmake)
	set_tests_properties(${name} PROPERTIES LABELS "release;emulator" SKIP_RETURN_CODE 77
		TIMEOUT ${release_limit})
endfunction()
foreach(m a500 a1200)
	release_emulator_test(release_start_${m} start ${m})
	release_emulator_test(release_install_${m} install ${m})
endforeach()
release_emulator_test(release_start_broken start a1200 -DBROKEN=noacidlibs)
release_emulator_test(release_start_nodebugger_broken start a1200 -DBROKEN=nodefaultdbug)
release_emulator_test(release_install_broken install a1200 -DBROKEN=nosearch)
release_emulator_test(release_install_icon_broken install a1200 -DBROKEN=readmeicon)
release_emulator_test(release_installer_a1200 installer a1200)
release_emulator_test(release_installer_broken installer a1200 -DBROKEN=nomakeassign)
set_tests_properties(release_start_broken PROPERTIES PASS_REGULAR_EXPRESSION "FAILED:")
set_tests_properties(release_start_nodebugger_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "no window \"Blitz Debugger\" at the runtime error")
set_tests_properties(release_install_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "S:User-Startup holds 0 \"Assign Blitz2:\" lines")
set_tests_properties(release_install_icon_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "icon.library reads BB2C:ReadMe.info as \"icon BB2C:ReadMe 4 blitz2:blitz2\"")
set_tests_properties(release_installer_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "Install: Blitz2: is not assigned to TEST:Blitz2")

# The launcher's assign (#1376, an extension of the port;
# tests/release/autoassign.cmake): blitz2 started from the work disk in
# DF0: without Blitz2: - from a CLI, through the path (A1200) and from its
# icon - assigns Blitz2: to BB2C:; an existing Blitz2: is left as it is; on
# 1.3 a start through the path names Blitz2:ted with a hint.  The twin:
# Blitz2: assigned before the starts (must fail).
set(RELEASE_AUTOASSIGN_TIMEOUT 600 CACHE STRING "release_autoassign_*: time limit of one emulator session (seconds)")
math(EXPR release_autoassign_limit "${RELEASE_AUTOASSIGN_TIMEOUT} + 60 + ${EMULATION_QUEUE_WAIT}")
function(release_autoassign_test name machine)
	add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} -DMACHINE=${machine} -DAMIGA_RUN=${AMIGA_RUN}
		-DMEMDRV=$<TARGET_FILE:memdrv> -DRELEASE_DIR=${CMAKE_BINARY_DIR}/release
		-DVERSION=${BB2C_RELEASE_VERSION} -DTIMEOUT=${RELEASE_AUTOASSIGN_TIMEOUT}
		-DWORK=${CMAKE_CURRENT_BINARY_DIR}/${name} -DREPORT=${CMAKE_CURRENT_BINARY_DIR}/${name}.txt ${ARGN}
		-P ${CMAKE_CURRENT_SOURCE_DIR}/autoassign.cmake)
	set_tests_properties(${name} PROPERTIES LABELS "release;emulator" SKIP_RETURN_CODE 77
		TIMEOUT ${release_autoassign_limit})
endfunction()
release_autoassign_test(release_autoassign_a500 a500)
release_autoassign_test(release_autoassign_a1200 a1200)
release_autoassign_test(release_autoassign_broken a500 -DBROKEN=preassigned)
set_tests_properties(release_autoassign_broken PROPERTIES PASS_REGULAR_EXPRESSION
	"the start cli: Blitz2: is not assigned to BB2C:.*the start hint: the console says")
