/* The test of the shadow headers' poison of a varargs form
   (cmake/ndk-test.cmake, ctest ndk_poisoned_va_call): AddAppIcon is the
   varargs form of AddAppIconA (lock in a3, diskobj in a4).  AddAppIconA
   has a safe form, but the NDK's wrapper __AddAppIcon_va expanded the
   NDK's own __AddAppIconA_base at its definition, so a library may not
   call it; with the shadow headers this does not compile. */
#include <exec/ports.h>
#include <workbench/workbench.h>
#include <utility/tagitem.h>
#include <proto/wb.h>

struct AppIcon *add_icon(struct MsgPort *port, struct DiskObject *dob)
{
    return AddAppIcon(0, 0, (CONST_STRPTR)"x", port, 0, dob, TAG_END);
}
