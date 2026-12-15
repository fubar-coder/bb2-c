/*
 * create.c - the COMPILER menu's CREATE EXECUTABLE (blitz2.s:1556 menu1)
 * and CREATE RESIDENT (4105 menu5): TED's file requester asks for the name,
 * the compiler writes the file.
 */
#include "ted.h"
#include "compui.h"

/* the name of the executable (the file requester's buffer), NULL for cancel.
   A function of its own: its copy of the options is off the stack before
   the compile */
static __attribute__((noinline)) char *askexe(void)
{
    struct b2options o = *b2_options(tedb2);
    char *name;

    /* the requester writes path and name into the copy at its OK (asm: into
       xpath and xname, the options themselves) */
    name = (char *)ezfreq(o.exepath, o.exename, "Name of Executable to create");
    if (name)
        b2_setoptions(tedb2, &o, 0);
    return name;
}

B2STATUS createexe(UWORD *ret)
{
    char *name = askexe();

    if (!name)
        return B2_OK;
    return b2_writeexe(tedb2, name, (struct editem *)firstitem, numlines,
                       progresscols(), &stopvar, ret);
}

B2STATUS createres(void)
{
    static FAR_BSS char respath[192], resname[192];     /* 4100, 4102 */
    UBYTE *name;

    if (!b2_hasresident(tedb2))
        return B2_OK;
    name = ezfreq(respath, resname, "Name of Resident File to Create");
    if (!name)
        return B2_OK;
    return b2_writeresident(tedb2, (const char *)name);
}
