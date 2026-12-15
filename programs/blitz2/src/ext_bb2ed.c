/*
 * ext_bb2ed.c - the host program's includes, errors and warnings in the
 * editor (libcall.h, parse.h): the warnings (the editor's setting, the
 * editor's requester) and the includes (read as blitz2.s reads them: no
 * line count per include, an include of text is not tokenised).  Linked
 * by TED and tedstub-c; blitz2-compiler has those of its command line
 * (compargs.c, cliinc.c).
 */
#include "blitz2.h"

void ext_warnsets(ULONG *enabled, ULONG *errors)
{
}

BOOL ext_warning(UWORD w, const char *msg, const char *detail, WORD line, BOOL error)
{
    return FALSE;
}

void ext_incopen(struct include *inc)
{
}

BOOL ext_readinc(struct include *inc, UBYTE *dst, LONG len, LONG *got)
{
    return FALSE;
}

void ext_incline(struct include *inc)
{
}

void ext_incdone(struct include *inc)
{
}

void ext_errpos(void)
{
}
