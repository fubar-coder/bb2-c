# host programs of the release checks (tests/release; built by
# host/CMakeLists.txt, run by tests/release/CMakeLists.txt with the paths
# of the m68k build): the packages read back, the ReadMe
add_executable(test_release_packages test_release_packages.cpp)
target_link_libraries(test_release_packages PRIVATE lib_hdf lib_wbicon snitch::snitch)
add_executable(test_release_readme test_release_readme.cpp)
target_link_libraries(test_release_readme PRIVATE snitch::snitch)
foreach(t test_release_packages test_release_readme)
	target_compile_options(${t} PRIVATE -Wall -Wextra)
	own_warnings(${t})
	set_target_properties(${t} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
endforeach()
