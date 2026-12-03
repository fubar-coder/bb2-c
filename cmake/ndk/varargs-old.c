/* The broken input of ctest ndk_varargs_inline_broken (cmake/ndk-test.cmake):
   varargs.c plus a wrapper of the form of an older NDK (static __stdargs,
   noinline, not inline), which nothing calls and -fno-toplevel-reorder
   keeps: the test must report it as an unused wrapper. */
#include <intuition/intuition.h>
#include <utility/tagitem.h>
#include <proto/intuition.h>

__attribute__((unused, noinline))
static __stdargs struct Window *__OpenOld_va(ULONG tag, ...)
{
    return (struct Window *)tag;
}

struct Window *open_window(void)
{
    return OpenWindowTags(NULL, WA_Width, 100, TAG_END);
}
