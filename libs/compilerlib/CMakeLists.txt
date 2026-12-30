# compilerlib - the port's library of the routines of generated code that
# no library set has (#1178), system library 64030 ($D600-$D623).  Not a
# file of blitz2:acidlibs: a BigLib of its own (COMPILERLIB_DIR/
# compilerlib.big) that programs/blitz2 embeds and links first in its
# library list (asmlibs.c, loadlibs), in both modes.  `blitzlib numbers`
# checks that its number and tokens are free in acidlibs and deflibs.
# gosublib (libs/gosublib) and seterrlib (libs/seterrlib) are in the same
# BigLib.
set(COMPILERLIB_DIR ${CMAKE_CURRENT_BINARY_DIR} CACHE INTERNAL "the BigLib compilerlib.big")
blitz_library(compilerlib UNITS compilerlib.c)
# The coverage configuration (BLITZ2_COVERAGE) joins its coverage library
# libs/covlib into the same BigLib, so that its compiler has it too.
set(covlib)
if(BLITZ2_COVERAGE)
	set(covlib ${COVLIB_OBJ})
endif()
biglib_join(compilerlib_big ${CMAKE_CURRENT_BINARY_DIR}/compilerlib.big
	${CMAKE_CURRENT_BINARY_DIR}/compilerlib.obj ${GOSUBLIB_OBJ} ${SETERRLIB_OBJ}
	${covlib}
	CHECK ${BLITZ2_DIR}/acidlibs ${BLITZ2_DIR}/deflibs)
