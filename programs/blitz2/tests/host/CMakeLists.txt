# Host tests of the compiler's pure code (programs/blitz2/src, no AmigaOS
# call), built with the native compiler by host/CMakeLists.txt: one snitch
# program per test file.
#   ab3date  dos.library's day number as a date (src/ab3date.c, the
#            escapes \\__DATE__ and \\__DATE_GER__ of blitz2-ab3; only
#            with BLITZ2_AB3)
set(BLITZ2_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../../src)

if(BLITZ2_AB3)
	add_library(blitz2_ab3date_host STATIC ${BLITZ2_SRC}/ab3date.c)
	set_target_properties(blitz2_ab3date_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
	target_compile_options(blitz2_ab3date_host PRIVATE -Wall -Wextra -pedantic)
	own_warnings(blitz2_ab3date_host)
	target_include_directories(blitz2_ab3date_host PUBLIC ${BLITZ2_SRC})

	add_executable(test_ab3date test_ab3date.cpp)
	target_link_libraries(test_ab3date PRIVATE blitz2_ab3date_host snitch::snitch)
	target_compile_options(test_ab3date PRIVATE -Wall -Wextra)
	own_warnings(test_ab3date)
	set_target_properties(test_ab3date PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
	add_test(NAME blitz2_ab3date COMMAND test_ab3date)
endif()

#   exprtype the type decisions of an expression (src/exprtype.c, issue
#            #1180, change expr-tree-1-typing): every decision against the
#            committed table exprtype.tsv, a changed row of it, and the
#            two-operand cells of the expression matrix against its model
#            (tools/lib/exprmatrix).  EXPRTYPE_TSV_WRITE=FILE writes the
#            table instead of reading it (the generator mode).
add_library(blitz2_exprtype_host STATIC ${BLITZ2_SRC}/exprtype.c)
set_target_properties(blitz2_exprtype_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(blitz2_exprtype_host PRIVATE -Wall -Wextra -pedantic)
own_warnings(blitz2_exprtype_host)
target_include_directories(blitz2_exprtype_host PUBLIC ${BLITZ2_SRC})

get_filename_component(exprtype_repo ${CMAKE_CURRENT_SOURCE_DIR}/../../../.. ABSOLUTE)
add_executable(test_exprtype test_exprtype.cpp)
target_link_libraries(test_exprtype PRIVATE blitz2_exprtype_host lib_exprmatrix snitch::snitch)
target_compile_definitions(test_exprtype PRIVATE
	EXPRTYPE_TSV="${CMAKE_CURRENT_SOURCE_DIR}/exprtype.tsv"
	EXPRMATRIX_TXT="${exprtype_repo}/tests/corpus/tests-exprmatrix/matrix.txt")
target_compile_options(test_exprtype PRIVATE -Wall -Wextra)
own_warnings(test_exprtype)
set_target_properties(test_exprtype PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME blitz2_exprtype COMMAND test_exprtype)

#   exprtree the nodes of an expression and the walk over them
#            (src/exprtree.c, issue #1180, change expr-tree-2-operators):
#            the order of the emission, the limit of the counted nodes,
#            the bound of the arena, and a chain of 100 000 operators of
#            one precedence on a stack that does not grow.  The hooks of
#            the walk are the test's own small evaluator.
add_library(blitz2_exprtree_host STATIC ${BLITZ2_SRC}/exprtree.c)
set_target_properties(blitz2_exprtree_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(blitz2_exprtree_host PRIVATE -Wall -Wextra -pedantic)
own_warnings(blitz2_exprtree_host)
target_include_directories(blitz2_exprtree_host PUBLIC ${BLITZ2_SRC})

add_executable(test_exprtree test_exprtree.cpp)
target_link_libraries(test_exprtree PRIVATE blitz2_exprtree_host snitch::snitch)
target_compile_options(test_exprtree PRIVATE -Wall -Wextra)
own_warnings(test_exprtree)
set_target_properties(test_exprtree PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME blitz2_exprtree COMMAND test_exprtree)

#   exprarith the arithmetic of the formats blitz2 computes in
#            (src/exprarith.c): whole numbers, 16.16 and 48.16 bit for bit
#            against the values of the expression matrix's model
#            (tools/lib/exprmatrix), by the rules of type-system-rework
#            (EM_RULES_TSR) and the port's before it (EM_RULES_PORTNOW).
add_library(blitz2_exprarith_host STATIC ${BLITZ2_SRC}/exprarith.c)
set_target_properties(blitz2_exprarith_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(blitz2_exprarith_host PRIVATE -Wall -Wextra -pedantic)
own_warnings(blitz2_exprarith_host)
target_include_directories(blitz2_exprarith_host PUBLIC ${BLITZ2_SRC})

add_executable(test_exprarith test_exprarith.cpp)
target_link_libraries(test_exprarith PRIVATE blitz2_exprarith_host lib_exprmatrix snitch::snitch)
# compilerlib's routine bodies as text (the check of its no-save entries)
target_include_directories(test_exprarith PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../libs/compilerlib)
target_compile_options(test_exprarith PRIVATE -Wall -Wextra)
own_warnings(test_exprarith)
set_target_properties(test_exprarith PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME blitz2_exprarith COMMAND test_exprarith)

#   exprtyping the typing pass (src/exprtyping.c): the classes of the rules
#            of type-system-rework against the expression matrix's model
#            (EM_RULES_TSR) for every cell of the matrix and the chains of
#            the analysis, the decisions of the code by those classes, the
#            fold of constants to their variable form, and the fast path of
#            a 48.16 operation by src/exprarith.c.
add_library(blitz2_exprtyping_host STATIC ${BLITZ2_SRC}/exprtyping.c)
set_target_properties(blitz2_exprtyping_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(blitz2_exprtyping_host PRIVATE -Wall -Wextra -pedantic)
own_warnings(blitz2_exprtyping_host)
target_include_directories(blitz2_exprtyping_host PUBLIC ${BLITZ2_SRC})
target_link_libraries(blitz2_exprtyping_host PUBLIC blitz2_exprarith_host blitz2_exprtype_host)

add_executable(test_exprtyping test_exprtyping.cpp)
target_link_libraries(test_exprtyping PRIVATE blitz2_exprtyping_host blitz2_exprarith_host lib_exprmatrix
	snitch::snitch)
target_compile_definitions(test_exprtyping PRIVATE
	EXPRMATRIX_TXT="${exprtype_repo}/tests/corpus/tests-exprmatrix/matrix.txt")
target_compile_options(test_exprtyping PRIVATE -Wall -Wextra)
own_warnings(test_exprtyping)
set_target_properties(test_exprtyping PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME blitz2_exprtyping COMMAND test_exprtyping)

#   div64    the 64-bit division (src/div64.c, in place of libgcc's
#            __divdi3, __udivdi3, __moddi3, __umoddi3) against the host's
#            native arithmetic: edge values, every bit length, random pairs.
add_library(blitz2_div64_host STATIC ${BLITZ2_SRC}/div64.c)
set_target_properties(blitz2_div64_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(blitz2_div64_host PRIVATE -Wall -Wextra -pedantic)
own_warnings(blitz2_div64_host)
target_include_directories(blitz2_div64_host PUBLIC ${BLITZ2_SRC})

add_executable(test_div64 test_div64.cpp)
target_link_libraries(test_div64 PRIVATE blitz2_div64_host snitch::snitch)
target_compile_options(test_div64 PRIVATE -Wall -Wextra)
own_warnings(test_div64)
set_target_properties(test_div64 PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME blitz2_div64 COMMAND test_div64)

#   libhdr   the header of a library (src/libhdr.c, change acidlibs-on-
#            demand, design D4 and D5): the walk, the compaction without
#            help texts, the help lookup.  Here a synthetic library and its
#            broken forms ("~[files]"); the built library files ("[files]",
#            LIBHDR_FILES) in blitz2_libhdr_files, which
#            programs/blitz2/CMakeLists.txt registers with the files.
#            libhdr_ref.c: the compaction before task 6.6 (design D13),
#            which the test compares the linear one with.
add_library(blitz2_libhdr_host STATIC ${BLITZ2_SRC}/libhdr.c)
set_target_properties(blitz2_libhdr_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(blitz2_libhdr_host PRIVATE -Wall -Wextra -pedantic)
own_warnings(blitz2_libhdr_host)
target_include_directories(blitz2_libhdr_host PUBLIC ${BLITZ2_SRC})

add_executable(test_libhdr test_libhdr.cpp libhdr_ref.c)
target_link_libraries(test_libhdr PRIVATE blitz2_libhdr_host snitch::snitch)
target_compile_options(test_libhdr PRIVATE -Wall -Wextra)
own_warnings(test_libhdr)
set_target_properties(test_libhdr PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME blitz2_libhdr COMMAND test_libhdr "~[files]")

#   libcode  a library's code read back from its copy in the library area
#            (src/libcode.c, design D3 (a)): a synthetic copy here
#            ("~[files]"); every library of the built acidlibs ("[files]",
#            LIBCODE_FILES) in blitz2_libcode_files, which
#            programs/blitz2/CMakeLists.txt registers with the file.
add_library(blitz2_libcode_host STATIC ${BLITZ2_SRC}/libcode.c)
set_target_properties(blitz2_libcode_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(blitz2_libcode_host PRIVATE -Wall -Wextra -pedantic)
own_warnings(blitz2_libcode_host)
target_include_directories(blitz2_libcode_host PUBLIC ${BLITZ2_SRC})

add_executable(test_libcode test_libcode.cpp)
target_link_libraries(test_libcode PRIVATE blitz2_libcode_host blitz2_libhdr_host snitch::snitch)
target_compile_options(test_libcode PRIVATE -Wall -Wextra)
own_warnings(test_libcode)
set_target_properties(test_libcode PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME blitz2_libcode COMMAND test_libcode "~[files]")

#   libent   the entry table of a library (src/libent.c, change
#            acidlibs-on-demand, design D14): a synthetic library here
#            ("~[files]"); the built acidlibs and deflibs ("[files]",
#            LIBENT_FILES) in blitz2_libent_files, which
#            programs/blitz2/CMakeLists.txt registers with the files.
add_library(blitz2_libent_host STATIC ${BLITZ2_SRC}/libent.c)
set_target_properties(blitz2_libent_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(blitz2_libent_host PRIVATE -Wall -Wextra -pedantic)
own_warnings(blitz2_libent_host)
target_include_directories(blitz2_libent_host PUBLIC ${BLITZ2_SRC})
target_link_libraries(blitz2_libent_host PUBLIC blitz2_libhdr_host)

add_executable(test_libent test_libent.cpp)
target_link_libraries(test_libent PRIVATE blitz2_libent_host snitch::snitch)
target_compile_options(test_libent PRIVATE -Wall -Wextra)
own_warnings(test_libent)
set_target_properties(test_libent PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME blitz2_libent COMMAND test_libent "~[files]")

#   offlist  the relocation offsets of a compile in chained blocks of
#            4-byte entries (src/offlist.c, change acidlibs-on-demand,
#            design D12): thousands of entries across block boundaries in
#            the original's order, marks and the cut after them, killing,
#            out of memory at a new block.
add_library(blitz2_offlist_host STATIC ${BLITZ2_SRC}/offlist.c)
set_target_properties(blitz2_offlist_host PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
target_compile_options(blitz2_offlist_host PRIVATE -Wall -Wextra -pedantic)
own_warnings(blitz2_offlist_host)
target_include_directories(blitz2_offlist_host PUBLIC ${BLITZ2_SRC})

add_executable(test_offlist test_offlist.cpp)
target_link_libraries(test_offlist PRIVATE blitz2_offlist_host snitch::snitch)
target_compile_options(test_offlist PRIVATE -Wall -Wextra)
own_warnings(test_offlist)
set_target_properties(test_offlist PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
add_test(NAME blitz2_offlist COMMAND test_offlist)
