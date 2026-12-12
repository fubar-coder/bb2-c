/*
 * glue.c - the inline assembler of TED (see glue.h): divu.w and the
 * VBlank server stub.  Plus the plain C file/memory hooks of hooks.h for
 * the Amiga (dos/exec 1:1) and the .xtra and help text callbacks into
 * the compiler (b2api.h).
 *
 * The only place with assembler (68000, MIT syntax, gcc symbols with '_').
 */
#include <proto/exec.h>
#include <proto/dos.h>
#include "ted.h"

/* ------------------------------------------------------------- DIVU.W */

/* ULONG divu_w(ULONG d0, UWORD src) (declared in core/fileio.h and glue.h):
   the 68000 instruction `divu.w src,d0` itself.  Result (remainder << 16)
   | quotient; on overflow (quotient > $FFFF) the 68000 sets V and leaves
   d0 unchanged; src = 0 raises the zero divide trap (exception vector 5 ->
   the task's tc_TrapCode, normally the "division by zero" guru) exactly
   like the DIVU instructions of ted.s.  Used for every divu of ted.s and
   for the file requester (filereq.c: fq_divu_w).  ted.s has no DIVS, MULS
   or 32 bit multiplication, so no signed variant is needed. */
__asm__(
"   .text\n"
"   .even\n"
"   .globl  _divu_w\n"
"_divu_w:\n"
"   move.l  4(sp),d0\n"
"   divu.w  10(sp),d0\n"            /* UWORD argument: low word of its long slot */
"   rts\n"
);

/* ------------------------------------------------ callbacks into blitz2 */

/* fileopen2 ted.s:710 / realsave ted.s:795: jsr (a5) with d7 = handle,
   a6 = DOSBase - the compiler's .xtra load and save (b2api.h); out of
   memory while loading: TED's alert (#369, D-040) */
void call_loadxtra(tedfh fh)
{
    if (b2_loadxtra(tedb2, fh) == B2_NOMEM)
        doalert();
}

void call_savextra(tedfh fh) { b2_savextra(tedb2, fh); }

/* help (src/mouse.c, help_title): the help text the token list leaves
   out, from the compiler (b2api.h) */
ULONG call_helptext(UWORD token, char *buf, ULONG size)
{
    return b2_helptext(tedb2, token, buf, size);
}

/* ------------------------------------------------------ VBlank server */

/* ted.s:306 myint.is_Code: a1 = is_Data, a5 = code; d0/d1/a0/a1/a5/a6 are
   scratch for a server, a4 is not -> saved.  Returns d0 = 0, Z=1 (ted.s:302
   `moveq #0,d0`): the server chain continues. */
__asm__(
"   .text\n"
"   .even\n"
"   .globl  _myint_stub\n"
"_myint_stub:\n"
"   move.l  a4,-(sp)\n"
GLUE_LOAD_A4
"   jsr     _myroutine\n"
"   move.l  (sp)+,a4\n"
"   moveq   #0,d0\n"
"   rts\n"
);

/* ------------------------------------------- file / memory hooks (C) */

APTR ted_alloc(ULONG size, ULONG flags) { return AllocMem(size, flags); }
void ted_free(APTR p, ULONG size) { FreeMem(p, size); }
tedfh ted_open(const char *name, LONG mode) { return Open((CONST_STRPTR)name, mode); }
LONG ted_read(tedfh fh, APTR buf, LONG len) { return Read(fh, buf, len); }
LONG ted_write(tedfh fh, const void *buf, LONG len) { return Write(fh, (APTR)buf, len); }
void ted_close(tedfh fh) { Close(fh); }
LONG ted_rename(const char *o, const char *n) { return Rename((CONST_STRPTR)o, (CONST_STRPTR)n); }
LONG ted_delete(const char *name) { return DeleteFile((CONST_STRPTR)name); }
tedfh ted_lock(const char *name, LONG mode) { return Lock((CONST_STRPTR)name, mode); }
void ted_unlock(tedfh lock) { UnLock(lock); }
