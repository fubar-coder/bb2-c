/* cmake/check-toolchain.cmake: the NDK's varargs wrappers are static
   inline, so that a file that calls none of them, compiled with
   -fno-toplevel-reorder as the libraries are, holds none */
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/intuition.h>

struct Window *front(struct Screen *s) { return s->FirstWindow; }
