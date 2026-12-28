# Host tests of the library test framework (libs/tests), built with the
# native compiler by host/CMakeLists.txt:
#   libs_capture_format  the case writer (capture.c, design D4/D6 of the
#                        openspec change libs-tests-capture) with files in
#                        memory: the text it writes for known cases, and its
#                        raw block file read by the judge (tools/lib/libscmp)
#   libs_qutofl          floatquicklib's qutofl: the direct conversion of a
#                        Quick to a Float against a model of the original's
#                        way through mathffp, for chosen Quick values that
#                        take every branch of both (D-059), and that model
#                        against the original's recorded values
#                        (libs/tests/expected/systest_mathstr.txt); the
#                        conversion of a 48.16 value to a Float by the same
#                        rule (exprarith_q48_ffp, programs/blitz2/src/
#                        exprarith.c): the chosen Quick values against both
#                        models, wide values against a reference of the rule
#   libs_strdirect       compilerlib's string routines ($D61C-$D621): a
#                        model of each sequence against a model of the
#                        general path through the string work area
set(LIBS_TESTS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_library(libs_capture_host STATIC ${LIBS_TESTS_DIR}/capture.c)
set_target_properties(libs_capture_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(libs_capture_host PRIVATE -Wall -Wextra -pedantic)
own_warnings(libs_capture_host)
target_include_directories(libs_capture_host PUBLIC ${LIBS_TESTS_DIR})

add_executable(test_capture_format test_capture_format.cpp)
target_link_libraries(test_capture_format PRIVATE libs_capture_host lib_libscmp snitch::snitch)
target_compile_options(test_capture_format PRIVATE -Wall -Wextra)
own_warnings(test_capture_format)
set_target_properties(test_capture_format PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME libs_capture_format COMMAND test_capture_format)

find_package(Threads REQUIRED)
set(EXPRARITH_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../programs/blitz2/src)
add_executable(test_qutofl test_qutofl.cpp ${EXPRARITH_DIR}/exprarith.c)
target_include_directories(test_qutofl PRIVATE ${EXPRARITH_DIR})
target_link_libraries(test_qutofl PRIVATE snitch::snitch Threads::Threads)
target_compile_definitions(test_qutofl PRIVATE
	QUTOFL_EXPECTED="${LIBS_TESTS_DIR}/expected/systest_mathstr.txt")
target_compile_options(test_qutofl PRIVATE -Wall -Wextra)
own_warnings(test_qutofl)
set_target_properties(test_qutofl PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME libs_qutofl COMMAND test_qutofl)

add_executable(test_strdirect test_strdirect.cpp)
target_link_libraries(test_strdirect PRIVATE snitch::snitch)
target_compile_options(test_strdirect PRIVATE -Wall -Wextra)
own_warnings(test_strdirect)
set_target_properties(test_strdirect PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME libs_strdirect COMMAND test_strdirect)
