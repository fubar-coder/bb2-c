/*
 * incmsg_ed.c - the messages, the warnings and the includes of b2host.h in
 * the editor: its requester, the setting of the source, and the includes as
 * blitz2.s reads them (no line count per include, an include of text is not
 * tokenised).  Linked by TED and tedstub-c; blitz2-compiler has those of its
 * command line (compargs.c, cliinc.c).
 */
#include <string.h>
#include "b2host.h"
#include "progmain.h"

void host_warnsets(ULONG *enabled, ULONG *errors)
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

WORD host_place(WORD line)
{
    return line;
}

void host_incopen(struct include *inc)
{
}

BOOL host_incread(struct include *inc, UBYTE *dst, LONG len, LONG *got)
{
    return FALSE;
}

void host_incline(struct include *inc)
{
}

void host_incdone(struct include *inc)
{
}
