/*
 * ext_bb2ed.c - the warnings of BB2 mode in the editor (extension points
 * of ext.h, ext_bb2.c's other two): the editor's setting, the editor's
 * requester.  Linked by blitz2, tedstub-c (and TED); blitz2-compiler has
 * those of its command line (compargs.c).
 */
#include "blitz2.h"

void ext_warnsets(ULONG *enabled, ULONG *errors)
{
}

BOOL ext_warning(UWORD w, const char *msg, const char *detail, WORD line, BOOL error)
{
    return FALSE;
}
