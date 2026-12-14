# covlib - the coverage configuration's library (BLITZ2_COVERAGE, preset
# amiga-cov; openspec change coverage-ted-libs, D2): system library
# 65531, no tokens, a finit that writes the gcov data of every library of
# the program to TEST:cov (covlib.c, shared/cov/gcovw.h).  Not a file of
# blitz2:acidlibs: libs/compilerlib joins it into compilerlib.big, which
# the compiler embeds, and the compiler uses it in every program
# (programs/blitz2/src/compile.c).  The writer (shared/cov/gcovw.c) is
# not instrumented; libgcov's stream code (__gcov_info_to_gcda) is linked
# from the toolchain.  libgcov takes its arguments on the stack, so the
# writer, which it calls back, and covlibc.c (strlen, abort for libgcov)
# are compiled with -mregparm=0 (gcovw.h GCOVW_CALL)
set(COVLIB_OBJ ${CMAKE_CURRENT_BINARY_DIR}/covlib.obj CACHE INTERNAL "the coverage library")
blitz_library(covlib covlib.c covlibc.c ${PROJECT_SOURCE_DIR}/shared/cov/gcovw.c LINK gcov)
target_include_directories(covlib PRIVATE ${PROJECT_SOURCE_DIR}/shared/cov)
gcov_exclude_options(excl)
set_source_files_properties(${PROJECT_SOURCE_DIR}/shared/cov/gcovw.c covlibc.c
	PROPERTIES COMPILE_OPTIONS "${excl};-mregparm=0")
