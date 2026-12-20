# gosublib - Return and Pop Gosub with runtime error checking (#1439),
# system library 64020 ($D700-$D703).  Not a file of blitz2:acidlibs:
# libs/compilerlib joins it into compilerlib.big, which the compiler embeds.
set(GOSUBLIB_OBJ ${CMAKE_CURRENT_BINARY_DIR}/gosublib.obj CACHE INTERNAL "the library of Return and Pop Gosub")
blitz_library(gosublib gosublib.c)
