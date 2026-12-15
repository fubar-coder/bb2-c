/*
 * incmsg_ed.c - the host program's includes, errors and warnings in the
 * editor (libcall.h, parse.h, b2host.h): the messages (the editor's setting
 * of the warnings, the editor's requester) and the includes (read as blitz2.s reads them: no
 * line count per include, an include of text is not tokenised).  Linked
 * by TED and tedstub-c; blitz2-compiler has those of its command line
 * (compargs.c, cliinc.c).
 */
#include <string.h>
#include "blitz2.h"
#include "progmain.h"

void msg_warnsets(ULONG *enabled, ULONG *errors)
{
}

/* "Warning: text".  A function of its own: an error deep in an expression
   has no room to spare for the buffer (main.c STACKRESERVE) */
static __attribute__((noinline)) void showwarning(const char *text)
{
    char buf[96];

    strcpy(buf, "Warning: ");
    strncat(buf, text, sizeof buf - 10);
    prog_error(buf);
}

/* A warning at a place of the source (the type warnings) is not shown: a
   requester during the compile would sit under its STOP requester (a
   non-blocking display is open, TODO.md) */
void host_message(UWORD kind, const char *text, const char *detail, WORD line)
{
    if ((kind & B2MSG_KIND) != B2MSG_WARNING)
        prog_error(text);
    else if (line < 0)
        showwarning(text);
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
