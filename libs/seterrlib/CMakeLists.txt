# seterrlib - the records of the SetErr handlers and Defers (OpenSpec changes
# seterr-scope, #1466, and scope-cleanup, #1477), system library 64010
# ($D800-$D80C).
# Not a file of blitz2:acidlibs:
# libs/compilerlib joins it into compilerlib.big, which the compiler embeds.
set(SETERRLIB_OBJ ${CMAKE_CURRENT_BINARY_DIR}/seterrlib.obj CACHE INTERNAL "the library of the SetErr handlers")
blitz_library(seterrlib seterrlib.c)
