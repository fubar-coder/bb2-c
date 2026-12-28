/*
 * uicall.c - what a source of the compiler library must not contain: a call
 * of intuition.library, one of graphics.library and an editor's service.
 * Compiled like the library, never linked; cmake/check-core-ui.cmake has to
 * name the three references (tests blitz2_coreui_*).
 */
#include <proto/intuition.h>
#include <proto/graphics.h>

void ed_error(const char *text);
void uicall(struct RastPort *rp);

void uicall(struct RastPort *rp)
{
    DisplayBeep(NULL);
    Move(rp, 0, 0);
    ed_error("error");
}
