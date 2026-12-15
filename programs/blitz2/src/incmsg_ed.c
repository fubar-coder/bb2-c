/*
 * incmsg_ed.c - the host program's includes, errors and warnings in the
 * editor (libcall.h, parse.h): the warnings (the editor's setting, the
 * editor's requester) and the includes (read as blitz2.s reads them: no
 * line count per include, an include of text is not tokenised).  Linked
 * by TED and tedstub-c; blitz2-compiler has those of its command line
 * (compargs.c, cliinc.c).
 */
#include "blitz2.h"

void msg_warnsets(ULONG *enabled, ULONG *errors)
{
}

BOOL msg_warning(UWORD w, const char *msg, const char *detail, WORD line, BOOL error)
{
    return FALSE;
}

void inc_open(struct include *inc)
{
}

BOOL inc_read(struct include *inc, UBYTE *dst, LONG len, LONG *got)
{
    return FALSE;
}

void inc_line(struct include *inc)
{
}

void inc_done(struct include *inc)
{
}

void msg_errpos(void)
{
}
