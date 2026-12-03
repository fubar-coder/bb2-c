/* cmake/check-toolchain.cmake, test toolchain_varargs_broken: varargs.c
   plus a wrapper of the form of an older NDK (static __stdargs, not
   inline), which -fno-toplevel-reorder keeps although nothing calls it -
   the check must fail */
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/intuition.h>

struct Window *front(struct Screen *s) { return s->FirstWindow; }

__attribute__((unused, noinline))
static __stdargs struct Window *__OpenOld_va(ULONG tag, ...)
{
    return (struct Window *)tag;
}
