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
#                               archive without ted (lha); must fail naming
#                               the file
#   release_readme(_broken)     the ReadMe: line length, no @NAME@ left, what
#                               it must name (host/test_release_readme)
#   release_no_fetched_inputs   no staged file from a fetched directory
#                               (cmake/release/pack.cmake, CHECK_ONLY)
# Without the packages each test fails with a message that names the
# target release-packages.
set(release_host ${HOST_DIR}/release-host)
set(release_env RELEASE_DIR=${CMAKE_BINARY_DIR}/release BLITZ2_DIR=${BLITZ2_DIR}
	SRC=${PROJECT_SOURCE_DIR} LHA=${LHA} VERSION=${BB2C_RELEASE_VERSION})

function(release_host_test name program)
	add_test(NAME ${name} COMMAND ${release_host}/${program} ${ARGN})
	set_tests_properties(${name} PROPERTIES LABELS release
		ENVIRONMENT "${release_env};WORK=${CMAKE_CURRENT_BINARY_DIR}/work-${name}")
endfunction()

release_host_test(release_packages test_release_packages)
release_host_test(release_packages_broken_adf test_release_packages "[broken-adf]")
release_host_test(release_packages_broken_extras test_release_packages "[broken-extras]")
release_host_test(release_packages_broken_lha test_release_packages "[broken-lha]")
set_tests_properties(release_packages_broken_adf PROPERTIES
	PASS_REGULAR_EXPRESSION "the work disk: deflibs")
set_tests_properties(release_packages_broken_extras PROPERTIES
	PASS_REGULAR_EXPRESSION "the Extras disk: blitz2-compiler missing")
set_tests_properties(release_packages_broken_lha PROPERTIES
	PASS_REGULAR_EXPRESSION "the archive: Blitz2/ted missing")
release_host_test(release_readme test_release_readme)
release_host_test(release_readme_broken test_release_readme "[broken-readme]")
set_tests_properties(release_readme_broken PROPERTIES
	PASS_REGULAR_EXPRESSION "line 2 is longer than 76 characters.*left in the text: @VERSION@")

add_test(NAME release_no_fetched_inputs COMMAND ${CMAKE_COMMAND} -DSRC=${PROJECT_SOURCE_DIR}
	-DVERSION=${BB2C_RELEASE_VERSION} -DBLITZ2_DIR=${BLITZ2_DIR} -DVARIANTS_DIR=${CMAKE_BINARY_DIR}/variants
	-DDEFAULTDBUG=${CMAKE_BINARY_DIR}/release/defaultdbug -DHDFTOOL=${HOST_TOOLS_DIR}/hdftool/hdftool
	-DLHA=${LHA} -DOUT=${CMAKE_CURRENT_BINARY_DIR}/no-fetched -DCHECK_ONLY=ON
	-P ${PROJECT_SOURCE_DIR}/cmake/release/pack.cmake)
set_tests_properties(release_no_fetched_inputs PROPERTIES LABELS release
	PASS_REGULAR_EXPRESSION "release: no input lies under a fetched directory")
