# gosublib - the checked Return and Pop Gosub (#1439) and the check of Next
# and Pop For (#1440), system library 64020 ($D700-$D702).
# Not a file of blitz2:acidlibs:
# libs/compilerlib joins it into compilerlib.big, which the compiler embeds.
set(GOSUBLIB_OBJ ${CMAKE_CURRENT_BINARY_DIR}/gosublib.obj CACHE INTERNAL "the library of Return and Pop Gosub")
blitz_library(gosublib gosublib.c)
