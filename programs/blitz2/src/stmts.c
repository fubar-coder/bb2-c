/*
 * stmts.c - chunk 03, blitz2.s 3291-4999 ("subs"): statement handlers
 * (RunErrsOn/Off, UsePath, Exchange, Pop, Repeat, ALibJsr/BLibJsr/TokeJsr/
 * SysJsr, VWait, Blitz/Amiga/QAmiga, SetInt/ClrInt, SetErr/ClrErr/ErrFail,
 * PutReg/SetReg), direct mode (C part of the trap #15 handler, see
 * shared/progrun/directtrap.c), object buffer allocation (allox), make / load residents,
 * the asm token table and the assembler effective address parser.
 * See notes/survey-03.md.
 */
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "blitz2.h"
#include "stackcheck.h"
#ifdef BLITZ2_SIZECHECK
#include "sizecheck.h"
#endif

/* ================================================================ data */

/* blitz2.s:3304 usedpath - UsePath text, terminated by byte 2 (getchar
   returns to usedfrom when it sees the 2) */
UBYTE usedpath[128];

/* blitz2.s:3316 swapb..swaplf, pulla1 - Exchange code (20 bytes) */
UWORD swapb[] = {
    0x1012,                            /* +0   swapb move.b (a2),d0 */
    0x1491,                            /* +2   move.b (a1),(a2) */
    0x1280,                            /* +4   move.b d0,(a1) */
    0x3012,                            /* +6   swapw move (a2),d0 */
    0x3491,                            /* +8   move (a1),(a2) */
    0x3280,                            /* +10  move d0,(a1) */
    0x2012,                            /* +12  swapl move.l (a2),d0 */
    0x2491,                            /* +14  move.l (a1),(a2) */
    0x2280,                            /* +16  move.l d0,(a1) */
    0x225F,                            /* +18  pulla1 move.l (a7)+,a1 */
};

/* blitz2.s:3501 / 3502 */
struct repnode *firstrep;
UWORD replineat;

/* blitz2.s:3620 fvwait, cgoblitz, cgoamiga (12 bytes) */
UWORD fvwait[] = {
    0x5340,                            /* +0   fvwait subq #1,d0 */
    0x3B7C, 0xFFFF, 0x0000,            /* +2   cgoblitz move #-1,0(a5) */
    0x426D, 0x0000,                    /* +8   cgoamiga clr 0(a5) */
};

/* blitz2.s:3670 intstart0 / intfin (8 bytes) */
UWORD intstart0[] = {
    0x48E7, 0x3F38,                    /* +0   intstart0 movem.l d2-d7/a2-a4,-(a7) */
    0x4CDF, 0x1CFC,                    /* +4   intfin movem.l (a7)+,d2-d7/a2-a4 */
};

/* blitz2.s:3684-3686 */
UWORD inerr;            /* flag - in error trap mode */
ULONG errjmp_;          /* asm errjmp: where err jump is; 0: none */
static UWORD errplace;  /* not in blitz2.s: the place of its handler in a Defer block */
ULONG errstart;         /* not in blitz2.s: pc in front of the SetErr */

/* blitz2.s:3726 */
UWORD intlineat;

/* blitz2.s:3790-3800 */
UWORD intallox;         /* mask for allocates for interrupts (unused) */
ULONG intdata1;         /* where in data1 a5 is being kept */
ULONG intjmpat;
UWORD intline;
WORD  intstring;        /* flag 0 = no setint, >0 = setint, no st space,
                           <0 = set, st space */
UWORD intlevel;
ULONG intcleanat;

/* blitz2.s:4071 divisors */
static const ULONG divisors[10] = {
    1, 10, 100, 1000, 10000, 100000,
    1000000, 10000000, 100000000, 1000000000
};

/* blitz2.s:4212 hello - padding bytes for the resident file */
char hello[4] = "ZAP";

/* blitz2.s:837 asmpnts - ds.l tnum-fnum (defined in chunk 01's range,
   owned here) */
FAR_BSS struct asment *asmpnts[tnum - fnum];

/* popreturn's template (blitz2.s:3422) */
static UWORD sfix[] = { 0x584F };      /* .sfix addq #4,a7 */

/* asm `tst.b debugga` (see compile.h: written as 0xff00 / 0) */
#define DEBUGGA (debugga != 0)

/* ====================================================== statements */

/* blitz2.s:3294 dorunerrson - turn on runtime error checking! */
void dorunerrson(UWORD c)
{
    (void)c;
    /* sne debugga: high byte only */
    debugga = (debugga & 0x00ff) |
              ((b2opts.runerrors & B2OPT_ON) ? 0xff00 : 0);
}

/* blitz2.s:3300 dorunerrsoff */
void dorunerrsoff(UWORD c)
{
    (void)c;
    debugga &= 0x00ff;          /* sf debugga */
}

/* blitz2.s:3306 dousepath */
void dousepath(UWORD c)
{
    UBYTE *p = usedpath;

    if (eos(c))
        syntaxerr();
    do {
        if (c & 0x8000)
            syntaxerr();
        /* Fixed (#31): a path that does not fit into usedpath (127
           characters and the end byte 2) is refused; blitz2.s writes on
           into the code behind it */
        if (p == usedpath + sizeof usedpath - 1)
            pathlongerr();
        *p++ = (UBYTE)c;
        c = getchar3();
    } while (!eos(c));
    *p = 2;
}

/* blitz2.s:3363 excget - get an Exchange operand */
UWORD excget(UWORD c, UBYTE *type)
{
    UWORD namelen;          /* asm d2 after getvname */
    struct var *v;
    struct type *t;
    WORD offset = 0;
    UWORD vtype;

    c = getvname(c, &namelen);
    v = fetchvar(namelen, &t, &c);     /* asm d2 from getvname */
    vtype = calcvar(&v, &t, &c, &offset);
    if (vtype & TF_POINTER)
        vtype = (vtype & 0xff00) | 4;   /* move.b #4,d2 */
    if (!(vtype & 0xff))
        excerr();
    if (!(vtype & TF_ADDRINA2)) {
        pokewda5s(*leaamp);
        pokewd(offset);
    }
    *type = (UBYTE)vtype;
    return c;
}

/* blitz2.s:3335 doexchange - 'swap' 2 variables. */
void doexchange(UWORD c)
{
    UBYTE t, srctype;   /* srctype: asm global srctype (3333), .b at its
                           high byte */

    c = excget(c, &t);
    if (c != ',')
        syntaxerr();
    srctype = t;                        /* move.b d2,srctype */
    pokewd(*pusha2);
    c = getchar3();
    c = excget(c, &t);
    if (t != srctype)
        excerr2();
    pokewd(*pulla1);
    if (t < 2)
        pokecode(swapb, swapbf);
    else if (t == 2)
        pokecode(swapw, swapwf);
    else
        pokecode(swapl, swaplf);
}

/* blitz2.s:3379 doallocmem.  Fixed (#369): blitz2.s allocates through
   the editor's extalloc (comdata+88), which never returns 0: on failure
   TED closes its requester and jumps back into its main loop, over the
   compiler's frames (the compile is abandoned without its cleanup; before
   TED's main loop, at blitz2's start, it crashes, #1008).  The port's
   compiler allocates itself, as AmiBlitz3's does, and returns 0 on out
   of memory (D-018); TED's extalloc stays for the original compiler.
   AllocMem of 0 bytes returns 0 too: that is no failure (the callers
   test the size). */
APTR doallocmem(ULONG size, ULONG flags)
{
    return AllocMem(size, flags);
}

/* doallocmem for a site under an error frame (a compile, direct mode,
   the calculator): out of memory is the compile error nomemerr, which
   takes the compiler's own error exit (parse.h).  Fixed (#369). */
APTR doallocerr(ULONG size, ULONG flags)
{
    APTR p = doallocmem(size, flags);

    if (!p && size)
        nomemerr();
    return p;
}

/* blitz2.s:3383 dowbstartup */
void dowbstartup(UWORD c)
{
    (void)c;
    tokejsr(wbstart);
}

/* no asm counterpart (change seterr-scope): seterrlib keeps the handlers of
   the program the statement belongs to: of the one that is compiled, or
   with a line of direct mode of the one that runs.  Such a line stands in no
   block: its d and K are 0 (errscope.h), and its stack pointer is below
   that of every handler, so a ClrErr there removes none of the program's */
static BOOL hasrecords(void)
{
    const struct blitzlib *bl;

    if (!dirmode)
        return errscope_handlers();
    bl = findlibnoerr(seterrlib);
    return bl && (bl->flags & LIBF_USED);
}

/* no asm counterpart (#1469): Return and Pop Gosub end what waits in the
   call, where something can wait (errscope_waits).  A line of direct
   mode takes seterrlib's routines when the program has them: gosublib need not
   be in it then */
BOOL callremoves(void)
{
    return dirmode ? hasrecords() : errscope_waits() != 0;
}

/* no asm counterpart (#1477): the end of the running call in front of the code for it:
   at a Pop Gosub, behind RunErrsOff, and where the text of a For stands around the
   statement: that loop is the caller's, and keep are its bytes.  checked: with the check
   of recret */
void callends(UWORD keep, BOOL checked)
{
    pokewd(0x3f3c);                     /* move.w #K,-(a7) */
    pokewd(checked ? keep + 1 : keep);
    tokejsr(reccall);
    pokewd(0x548f);                     /* addq.l #2,a7 */
}

/* blitz2.s:3403 popreturn - Pop Gosub.  DIFF (#1439): with runtime error
   checking the entry leaves the list of Gosubs, checked by gosublib's
   gosubpop, behind RunErrsOff inline (the asm compares "gS" here and
   calls retchk for the error).  Fixed (#1469): the handlers of the call
   go too, and its Defers run (#1477): in recpop or in reccall in front of the
   inline code, while the call is still there */
void popreturn(void)
{
    UWORD keep = errscope_keep();
    BOOL tests = callremoves(), checked = chklayout && DEBUGGA;

    if (tests && (keep || !checked)) {
        callends(keep, checked);
        checked = FALSE;
    }
    if (checked)
        tokejsr(tests ? recpop : gosubpop);
    else if (chklayout) {
        pokel(0x296f0004UL);            /* move.l 4(sp),-4(a4) */
        pokewd(0xfffc);
        pokewd(0x508f);                 /* addq.l #8,sp */
    } else
        pokewd(*sfix);
    errscope_popgosub();        /* not in blitz2.s (change seterr-scope) */
    getchar3();
}

/* scope.popped in gotoleaves only: no depth */
#define LEFTMARK 0xffff

/* ------------------------------------------------------- the Defer blocks

   No asm counterpart (change defer-block-heads, #1477).  The Defer block of a call has a
   place for each Defer that can wait in it and for each handler: errscope.h gives
   them out, libs/seterrlib/seterrlib.c describes the blocks.  Code that no Gosub can run
   reaches them directly, at a5 or, in a procedure, at a4; all other code (errscope_bygosub)
   finds the block of its call by the stack pointer. */

/* the bytes of a handler: address, message, stack pointer, with runtime error checking the
   heads of the two lists */
UWORD dblkhandler(void)
{
    return chklayout ? 20 : 12;
}

/* the base of the main program's block, from a5: its places lie below it, its head and the
   handlers from it on */
UWORD dblkmain(void)
{
    return 0x8000 + REC_VARS + 4 * errscope_places(0);
}

/* the end of the last handler, from the base of a block */
UWORD dblkend(void)
{
    return REC_HEAD + errscope.given.handlers * dblkhandler();
}

/* the first place of the store, from a5; 0: no Gosub can run a Defer or a SetErr */
UWORD dblkstore(void)
{
    return errscope.given.storeplaces || errscope.given.storehandlers ? dblkmain() + dblkend() : 0;
}

/* a pass starts: the bytes at the start of the variable area, which the init of
   seterrlib (makeinits) fills */
void dblkvars(void)
{
    if (!errscope_handlers())
        return;
    varoff = (WORD)(dblkmain() + dblkend());
    if (dblkstore())
        varoff += REC_STORE * (4 * errscope.given.storeplaces + dblkend());
}

/* at a Defer or SetErr: the code reaches a place by a signed word from the base of its
   block and a procedure its frame by one from a4 (the rest is for its variables), and the
   blocks lie in the 64 KB of the variable area */
#define PLACESMOST 8000
static void dblkcheck(void)
{
    ULONG end = REC_HEAD + (ULONG)errscope.given.handlers * dblkhandler();
    ULONG bytes = REC_VARS + 4UL * errscope_places(0) + end;

    if (errscope.given.storeplaces || errscope.given.storehandlers)
        bytes += REC_STORE * (4UL * errscope.given.storeplaces + end);
    if (bytes > 0xffff || errscope_places(procmode ? (UWORD)procnum : 0) > PLACESMOST)
        defererr4();
}

/* behind it, when the first libraries are there: some of the code calls nothing of
   seterrlib, and a program without a variable would have no area */
void dblklibs(void)
{
    if (!errscope_handlers())
        return;
    uselib(seterrlib);
    usevars();
}

/* the bytes between a4 and the places of a procedure's block: with runtime error
   checking the heads of the two lists, then the link */
#define DBLKLINK (chklayout ? 12 : 4)

/* the bytes of the block in the frame of the procedure that is open */
UWORD dblkframe(void)
{
    UWORD n = errscope_handlers() ? errscope_places((UWORD)procnum) : 0;

    return n ? 4 * n + 4 : 0;
}

/* the place number i: from the base of a block; its displacement from DBLKREG */
#define PLACEOFF(i) ((UWORD)(-4 * ((i) + 1)))
#define DBLKREG    (procmode ? 4 : 5)
static UWORD placeat(UWORD i)
{
    return PLACEOFF(i) + (procmode ? -DBLKLINK : dblkmain());
}

/* the handler number h, from the base of a block */
static UWORD handleroff(UWORD h)
{
    return REC_HEAD + h * dblkhandler();
}

/* an errtraplib that has one handler and no sethook (the CD's) is told by seterrlib that one came
   or went; here behind code that does not go through seterrlib */
static void tellhandler(void)
{
    const struct blitzlib *bl = findlibnoerr(errtraplib);

    if (bl && !(bl->flags & LIBF_RECOVER))
        tokejsr(rectell);
}

/* a short branch op to a place further down, branchhere */
static ULONG branchon(UWORD op)
{
    pokewd(op);
    return pc;
}

static void branchhere(ULONG at)
{
    if (!nomemleft)
        ((UBYTE *)at)[-1] = (UBYTE)(pc - at);
}

/* v into the register dn */
static void loadword(UWORD n, WORD v)
{
    if (v >= -128 && v < 128)
        pokewd(0x7000 | n << 9 | (UBYTE)v);     /* moveq */
    else {
        pokewd(0x303c | n << 9);                /* move.w */
        pokewd((UWORD)v);
    }
}

/* a1 = P, the stack pointer of the call: that of its statements outside every For and
   Select with values on the stack */
static void loadp(void)
{
    UWORD keep = errscope_keep();

    if (keep) {
        pokewd(0x43ef);                 /* lea K(a7),a1 */
        pokewd(keep);
    } else
        pokewd(0x224f);                 /* movea.l a7,a1 */
}

/* K and a place, or K = -1, as a long on the stack */
static void pushplace(UWORD keep, UWORD off)
{
    pokewd(0x2f3c);                     /* move.l #K<<16|off,-(a7) */
    pokewd(keep);
    pokewd(off);
}

/* in a procedure, in code that a Gosub can run: does it run at the level of the procedure
   itself?  Then it goes on directly; returns the branch to the other code.  keepa1: a1
   stays as it is */
static ULONG proclevel(BOOL keepa1)
{
    UWORD at = errscope_keep() + errscope_frame((UWORD)procnum) + dblkframe();

    if (keepa1) {
        pokewd(0x2f09);                 /* move.l a1,-(a7) */
        at += 4;
    }
    pokewd(0x43ef);                     /* lea K+frame(a7),a1 */
    pokewd(at);
    pokewd(0xb3cc);                     /* cmpa.l a4,a1 */
    if (keepa1)
        pokewd(0x225f);                 /* movea.l (a7)+,a1: keeps the CCR */
    return branchon(0x6600);            /* bne.s */
}

/* the place number i, directly: what waits runs; keeps d0, all without a Defer */
static void runplace(UWORD i)
{
    UWORD at = placeat(i), reg = DBLKREG;
    ULONG none;

    pokewd(0x4aa8 | reg);               /* tst.l place */
    pokewd(at);
    none = branchon(0x6700);            /* beq.s */
    pokewd(0x2f00);                     /* move.l d0,-(a7) */
    pokewd(0x2068 | reg);               /* movea.l place,a0 */
    pokewd(at);
    pokewd(0x42a8 | reg);               /* clr.l place */
    pokewd(at);
    pokewd(0x4e90);                     /* jsr (a0) */
    pokewd(0x201f);                     /* move.l (a7)+,d0 */
    branchhere(none);
}

/* the places from first up to, without, end, directly: the last one first */
static void runplaces(UWORD first, UWORD end)
{
    if (end - first == 1)
        runplace(first);
    else if (end != first) {
        pokewd(0x4868 | DBLKREG);      /* pea place */
        pokewd(placeat(end - 1));
        pokewd(0x3f3c);                 /* move.w #n,-(a7) */
        pokewd(end - first);
        tokejsr(recrun);
        pokewd(0x5c8f);                 /* addq.l #6,a7 */
    }
}

/* the handler number h of the main program goes, directly */
static void clearplace(UWORD h)
{
    pokewd(0x42ad);                     /* clr.l handler(a5) */
    pokewd(dblkmain() + handleroff(h));
    tellhandler();
}

/* what ends with a block (e), by the stack pointer.  In front of the call for one
   Defer a comparison that finds most calls without a Defer block */
static void findplaces(const struct endplaces *e)
{
    UWORD keep = errscope_keep(), n = e->end - e->first;
    ULONG none = 0;

    if (e->handler != ERRSCOPE_NONE) {
        pushplace(keep, handleroff(e->handler));
        tokejsr(recclh);
        pokewd(0x588f);                 /* addq.l #4,a7 */
    }
    if (n == 1) {
        if (!keep) {
            pokewd(0xbfed);             /* cmpa.l GTOPP(a5),a7 */
            pokewd(REC_GTOPP);
            none = branchon(0x6500);    /* bcs.s */
        }
        pushplace(keep, PLACEOFF(e->first));
        tokejsr(recone);
        pokewd(0x588f);
        if (none)
            branchhere(none);
    } else if (n) {
        pokewd(0x3f3c);                 /* move.w #n,-(a7) */
        pokewd(n);
        pushplace(keep, PLACEOFF(e->end - 1));
        tokejsr(recblk);
        pokewd(0x5c8f);                 /* addq.l #6,a7 */
    }
}

/* no asm counterpart (change seterr-scope): the open block s or its branch
   ends here, and what it keeps on the stack is still there: its handler goes and then its
   Defers run, with those of the blocks inside it that were left without their end */
void scopeclear(const struct scope *s)
{
    struct endplaces e;
    ULONG found, over;

    if (!errscope_endplaces(s, &e))
        return;
    if (e.between) {
        pushplace(e.end - e.first, handleroff(e.handler));
        pushplace(errscope_bygosub() ? errscope_keep() : 0xffff, PLACEOFF(e.end - 1));
        tokejsr(recout);
        pokewd(0x508f);                 /* addq.l #8,a7 */
    } else if (!errscope_bygosub()) {
        if (e.handler != ERRSCOPE_NONE)
            clearplace(e.handler);
        runplaces(e.first, e.end);
    } else if (procmode) {
        found = proclevel(TRUE);
        runplaces(e.first, e.end);
        over = branchon(0x6000);        /* bra.s */
        branchhere(found);
        findplaces(&e);
        branchhere(over);
    } else
        findplaces(&e);
}

/* no asm counterpart (change seterr-scope): the same for all open blocks from the depth d
   on, the innermost first: a Pop leaves them; d = 0: none */
static void scopesclear(UWORD d)
{
    const struct scope *s;
    UWORD n = errscope_depth();

    if (d)
        for (s = errscope.open; s && n >= d; s = s->outer, n--)
            scopeclear(s);
}

/* no asm counterpart (change seterr-scope): the handler of the block ends here,
   in front of the end of the block: at a ClrErr and an empty SetErr.  The Defers of the
   block stay (#1477) */
static void clearhandler(void)
{
    UWORD h = errscope_handlerplace(NULL);

    if (h == ERRSCOPE_NONE)
        return;
    if (errscope_bygosub()) {
        pushplace(errscope_keep(), handleroff(h));
        tokejsr(recclh);
        pokewd(0x588f);                 /* addq.l #4,a7 */
    } else
        clearplace(h);
}

/* no asm counterpart (#1475): a pass of the loop s ends here, in front of its
   Next, its Wend, the condition of its Until or its Forever, and with it what scopeclear
   says.  At the exit of the loop nothing is left to end: the last pass has done
   it, and a loop without a pass has nothing */
void passends(const struct scope *s)
{
    struct endplaces e;

    if (!errscope_endplaces(s, &e))
        return;
    if (s->kind != SCOPE_FOR)
        forblockend(TRUE);
    scopeclear(s);
}

/* no asm counterpart (change seterr-scope): the same for a Pop, which marks
   the block s as removed, and the blocks inside it */
static void popscope(struct scope *s)
{
    scopesclear(errscope_popremoval(s));
    scopepopped(s);
}

/* no asm counterpart (#1477): the end of a procedure: what waits runs, first in its own
   subroutines that still run, and its Defer block leaves the chain.  The result is in
   d0 or, a string, in the work area up to a3 with its length on the stack; the
   string base goes behind it for the strings of the statements, and a3 is there again
   behind them */
void dblkleave(void)
{
    UWORD n = errscope_handlers() ? errscope_places((UWORD)procnum) : 0, base = 0;
    BOOL subs = errscope_bygosub() && dblkstore(), text = thisproc->rettype == T_STRING;
    ULONG none = 0;

    if (!n)
        return;
    if (text) {
        if (n == 1 && !subs) {
            pokewd(0x4aac);             /* tst.l place(a4) */
            pokewd(placeat(0));
            none = branchon(0x6700);    /* beq.s */
        }
        base = (UWORD)uselib(65235)->varoff;
        pokewd(0x2f2d);                 /* move.l base,-(a7) */
        pokewd(base);
        pokewd(savesbase2[0]);          /* move.l a3,base */
        pokewd(base);
    }
    if (subs)
        tokejsr(recproc);
    runplaces(0, n);
    if (text) {
        pokewd(geta3[0]);               /* movea.l base,a3 */
        pokewd(base);
        pokewd(0x2b5f);                 /* move.l (a7)+,base */
        pokewd(base);
        if (none)
            branchhere(none);
    }
    pokewd(0x2b6c);                     /* move.l link(a4),PTOP(a5) */
    pokewd(-DBLKLINK);
    pokewd(REC_PTOP);
}

/* no asm counterpart (#1477): the start of a procedure, behind the code for its parameters:
   its Defer block, which clrloc has cleared, enters the chain */
void dblkenter(void)
{
    UWORD n = dblkframe();

    if (!n)
        return;
    pokewd(0x296d);                     /* move.l PTOP(a5),link(a4) */
    pokewd(REC_PTOP);
    pokewd(-DBLKLINK);
    pokewd(0x41ec);                     /* lea the last place+1(a4),a0 */
    pokewd(placeat(n / 4 - 2) + 1);
    pokewd(0x2b48);                     /* move.l a0,PTOP(a5) */
    pokewd(REC_PTOP);
}

/* blitz2.s:3446 popnext.  DIFF (#1440): the check is gosublib's nextchk,
   which compares the loop's entry (a2) with the newest one of the list; the
   asm calls runerrlib's snxtchk, which looks for the word "fO".  keep: a2
   stays as it is (Next loads it anyway) */
void popnext(struct fornode *f, BOOL keep)
{
    if (!DEBUGGA)
        return;
    if (keep)
        pokewd(*pusha2);
    if (!forentry(f, keep ? 4 : 0))
        pokewd(0x244f);         /* movea.l a7,a2 */
    tokejsr(nextchk);
    if (keep)
        pokewd(*pulla2);
}

/* blitz2.s:3430 popnext3 - fix stack of a For.  DIFF (#1440): what the loop
   has on the stack (forsize), and with runtime error checking its entry
   leaves the list */
void popnext3(struct fornode *f)
{
    UWORD n = forsize(f);

    if (n > 8)
        pokel(0x4fef0000UL | n);        /* lea n(a7),a7 */
    else if (n)
        pokewd(0x504f | (UWORD)((n & 7) << 9));     /* addq.w #n,a7 */
    if (chklayout)
        pokel(0x295ffff8UL);            /* move.l (a7)+,-8(a4) */
}

/* no asm counterpart (change defer-block-heads): a Goto leaves the open blocks from the depth d
   on, d = 0: none.  From the inside out each ends as at scopeclear, and a For
   that no Pop For has removed gets the code of the missing one in front of it and behind
   it.  In the source the blocks stay open: what stands behind the Goto is still in them */
void gotoleaves(UWORD d)
{
    struct scope *s, *outer;
    UWORD n = errscope_depth();

    if (!d)
        return;
    for (s = errscope.open; s && n >= d; s = s->outer, n--) {
        struct fornode *f = s->kind == SCOPE_FOR && !s->popped ? fornodeof(s) : NULL;

        if (f)
            popnext(f, TRUE);
        scopeclear(s);
        if (f) {
            popnext3(f);
            s->popped = LEFTMARK;       /* for errscope_keep of the blocks around it */
        }
    }
    outer = s;
    for (s = errscope.open; s != outer; s = s->outer)
        if (s->popped == LEFTMARK)
            s->popped = 0;
}

/* blitz2.s:3424 popnext2 - Pop For.  Fixed (#1451): of the innermost loop
   no Pop For of this block has removed yet, "Next without For" when there
   is none left.  The asm takes the innermost one for each of several Pop
   For in a row: a7 is wrong afterwards when the loops differ in size.
   Fixed (#1468): the SetErr handlers of the loop end with it. */
void popnext2(void)
{
    struct fornode *f = forpopped();

    if (!f)
        noforerr();
    getchar3();
    popnext(f, TRUE);
    popscope(&f->scope);        /* #1468 */
    popnext3(f);        /* falls through into popnext3 */
}

/* no asm counterpart; replaces blitz2.s:3489 popselect .string - the
   address of a Select's string off the stack, the string freed */
void selfree(void)
{
    pokecode(endselstr, endselstrf);
    tokejsr(globfree);              /* $c003 global freemem */
}

/* blitz2.s:3465 popselect - fix stack on select: what the Select s has on
   the stack (its state) off it.  DIFF (#1441): in a body it has nothing */
void popselect(struct selnode *s)
{
    if (s->type == T_STRING) {
        if (s->state < SEL_BODY)
            selfree();
    } else if (s->state == SEL_PUSHED)
        pokewd(s->type == T_SELWIDE ? 0x504f : 0x584f);     /* addq #8,a7, addq #4,a7 */
}

/* blitz2.s:3460 popselect2 - Pop Select.  Fixed (#1453): of the innermost
   Select no Pop Select of this block has removed yet, "End Select without
   Select" when there is none left.  The asm takes the innermost one for
   each of several Pop Select in a row: a7 is wrong afterwards when the
   values differ in size. */
void popselect2(void)
{
    struct selnode *s = selpopped();

    if (!s)
        eselerr();
    getchar3();
    popscope(&s->scope);
    popselect(s);       /* falls through into popselect */
}

/* blitz2.s:3386 dopop */
void dopop(UWORD c)
{
    if (c == TOK_GOSUB) {
        popreturn();
        return;
    }
    if (c == TOK_FOR) {
        popnext2();
        return;
    }
    if (c == TOK_SELECT) {
        popselect2();
        return;
    }
    if (c == TOK_IF || c == TOK_WHILE || c == TOK_SYNTAX ||
        c == TOK_REPEAT) {              /* If, While, Jimi (SYNTAX), Repeat */
        if (c != TOK_SYNTAX) {          /* its handlers only (change seterr-scope) */
            struct scope *s = scopepop(c == TOK_IF ? SCOPE_IF : c == TOK_WHILE ? SCOPE_WHILE : SCOPE_REPEAT);

            if (s)
                popscope(s);
        }
        getchar3();
        return;
    }
    syntaxerr();
}

/* blitz2.s:3504 dorepeat - Repeat ... Until a=10 */
void dorepeat(UWORD c)
{
    struct repnode *r;

    (void)c;
    replineat = linenumat;
    r = doallocerr(sizeof(struct repnode), MEMF_PUBLIC);
    r->next = firstrep;
    firstrep = r;
    r->pc = pc;
    errscope_open(&r->scope, SCOPE_REPEAT);
}

/* blitz2.s:3522 endininfo - does a0 end in .info? */
BOOL endininfo(const char *name)
{
    UBYTE infochk[6] = { 0 };   /* asm global infochk (3520): 6 byte window */
    int i;

    do {
        for (i = 0; i < 5; i++)
            infochk[i] = infochk[i + 1];
        infochk[5] = (UBYTE)*name | 32; /* NUL becomes ' ' */
    } while (*name++);
    return infochk[0] == '.' && infochk[1] == 'i' && infochk[2] == 'n' &&
           infochk[3] == 'f' && infochk[4] == 'o' && infochk[5] == ' ';
}

/* blitz2.s:3541 gettokeps - toke jsr: d4=toke, d5=form */
UWORD gettokeps(UWORD c, UWORD *toke, UWORD *form)
{
    ULONG value;
    UWORD tk, fm = 0;

    if (c & 0x8000) {                   /* asm: bpl .evaltoke (N of d0) */
        if (!(c & userand))
            b2tokeerr();
        tk = c & 0x7fff;                /* got toke number */
        c = getchar3();
    } else {
        /* blitz2.s:3554 tests d6 after the evaluation (dead in the original):
           a whole value with a point is taken (#1355) */
        value = evalconst(&c);
        if (value > 65535)
            b2tokeerr();
        tk = (UWORD)value;
    }
    if (c == ',') {
        value = evalconst2(&c);
        if (value > 65535)
            b2tokeerr();
        fm = (UWORD)value;
    }
    *toke = tk;
    *form = fm;
    return c;
}

/* blitz2.s:3571 dolibjsr */
void dolibjsr(UWORD c)
{
    UWORD toke, form;

    gettokeps(c, &toke, &form);
    pokewd(0x4eb9);
    addoff();
    pokel(((ULONG)(form | 0x8000) << 16) | toke); /* Toke of Amiga type. */
}

/* blitz2.s:3582 doblibjsr */
void doblibjsr(UWORD c)
{
    UWORD toke, form;

    gettokeps(c, &toke, &form);
    pokewd(0x4eb9);
    addoff();
    pokel(((ULONG)(form | 0xc000) << 16) | toke); /* Toke of Blitz type. */
}

/* blitz2.s:3593 dosysjsr */
void dosysjsr(UWORD c)
{
    ULONG toke = evalconst(&c);

    if (toke >= 0x10000)
        b2tokeerr();
    tokejsr((UWORD)toke);
}

/* blitz2.s:3599 dotokejsr */
void dotokejsr(UWORD c)
{
    UWORD toke, form;
    ULONG at;

    gettokeps(c, &toke, &form);
    pokewd(0x4eb9);
    at = pc;
    if (blitzmode < 0)                  /* btst #7,blitzmode */
        form |= 0x4000;
    maketjsr(at, toke, form, NULL);
    addoff();
    /* DIFF: asm poked d1 as left by findtoke (low word = the lib's first
       token, high word undefined); fixjsrs overwrites the long anyway */
    pokel(0);
}

/* blitz2.s:3610 dovwait.  Fixed (#1201): a count of 0 (the DBF count
   $FFFF after fvwait's subq, 65536 frames) is a runtime error with runtime
   error checking: intlib's $C104 has the error check vwaitchk (err1),
   which tokejsr (makelsub3) emits before the call in that build only. */
void dovwait(UWORD c)
{
    UWORD type;

    if (eos(c))
        pokewd(0x7000);                 /* moveq #0,d0 */
    else {
        type = T_WORD;                  /* get a word */
        bakeval(&type);
        pokewd(*fvwait);
    }
    tokejsr(intvwait);
}

/* blitz2.s:3626 debugmode */
void debugmode(void)
{
    if (chklayout)                      /* DIFF (#1438): not debugga */
        tokejsr(0xd500);
}

/* blitz2.s:3632 doblitz - go into Blitz mode! */
void doblitz(UWORD c)
{
    (void)c;
    blitzmode |= 0x8100;        /* bset #0 / bset #7 of the high byte */
    tokejsr(goblitz);
    if (chklayout) {            /* DIFF (#1438): the mode the checks look at
                                   is kept behind RunErrsOff too */
        pokewd(*cgoblitz);
        pokewd(0xffff);
        pokewd((UWORD)getbbase());
    }
    debugmode();
}

/* blitz2.s:3658 toamode */
void toamode(UWORD tok)
{
    blitzmode = (blitzmode | 0x0100) & ~0x8000;
    tokejsr(tok);
    if (chklayout) {            /* DIFF (#1438): as doblitz */
        pokewd(*cgoamiga);
        pokewd((UWORD)getbbase());
    }
    debugmode();
}

/* blitz2.s:3649 doamiga - go into Amiga mode */
void doamiga(UWORD c)
{
    (void)c;
    toamode(goamiga);
}

/* blitz2.s:3654 doqamiga - go into quick amiga mode */
void doqamiga(UWORD c)
{
    (void)c;
    toamode(goqamiga);
}

/* blitz2.s:3674 doclrint */
void doclrint(UWORD c)
{
    ULONG level = evalconst(&c);

    if (level >= 14)
        interr4();
    pokewd(0x7000 | (UWORD)level);
    tokejsr(clrint);            /* clear the interupt */
}

/* blitz2.s:3688 doclrerr.  DIFF (#1466): in a program with a handler the
   one of its own block, or outside every block of the running call */
void doclrerr(UWORD c)
{
    (void)c;
    clrerrwarn();
    if (hasrecords())
        clearhandler();                     /* nothing in a line of direct mode */
    else
        tokejsr(clrerr);
}

/* no asm counterpart (change seterr-scope): the handler the statement stands
   in ends with those of its block, and its error is raised again */
static void recpass(void)
{
    ULONG handler = errjmp_ + 6;
    LONG d;

    pushplace(errscope_bygosub() ? errscope_keep() : 0xffff, errplace);
    d = handler - (pc + 2);
    if (d >= -32768) {
        pokewd(0x487a);                 /* pea handler(pc) */
        pokewd((UWORD)d);
    } else {
        pokewd(0x4879);                 /* pea handler */
        addoff();
        pokel(handler);
    }
    tokejsr(recend);
    pokewd(0x508f);                     /* addq.l #8,a7 */
}

/* blitz2.s:3691 doendseterr.  DIFF (#1466): a handler that comes here passes
   its error on (libs/seterrlib recend), to the handler around it or the
   debugger; the original goes on behind the End SetErr */
void doendseterr(UWORD c)
{
    (void)c;
    if (!inerr)
        errerr3();
    if (errscope_open_inside())
        errerr5();                          /* #1466: not in blitz2.s */
    if (errjmp_)
        recpass();
    forblockend(TRUE);
    inerr = 0;
    errscope_endseterr();
    if (errjmp_ && !nomemleft)
        L_(errjmp_) = pc;
    getchar3();
}

/* blitz2.s:3700 doerrfail.  DIFF (#1466, #1475): it stands only in a handler
   and does what its End SetErr does: the error goes to the handler around it.
   The original takes it everywhere, and errtraplib's ErrFail gives the last
   error to the debugger.  As at End SetErr the first pass writes nothing: the
   program is compiled again.  A procedure in the handler is not part of it,
   and a line of direct mode has no handler (doseterr) */
void doerrfail(UWORD c)
{
    (void)c;
    if (!inerr || procmode || dirmode)
        errerr6();
    if (errjmp_)
        recpass();
}

/* blitz2.s:3703 doseterr.  DIFF (#1466): the handler is registered with
   its block: its address, no message and the stack pointer, and the heads of
   the lists of Gosubs and For loops too (#1439, #1440), go into its place (libs/seterrlib),
   and in front of its code stands where the places of the blocks inside its own begin.  An
   empty SetErr registers none: ClrErr in a program with a handler, else nothing.  The
   first pass of a compile does not know yet; its code is only used when
   the program has no handler */
void doseterr(UWORD c)
{
    UWORD h, behind, at;
    ULONG lea;

    (void)c;
    if (dirmode)
        baddirerr();
    if (procmode)
        errerr1();
    if (inerr)
        errerr2();
    if (intstring)
        errerr4();                          /* #1466: not in blitz2.s */
    inerr = ~inerr;
    errscope_seterr();
    clrerrknown();
    errstart = pc;
    errjmp_ = 0;
    if (!errscope_handlers())
        return;
    if (!errscope_counts()) {
        clearhandler();
        return;
    }
    dblkcheck();
    h = errscope_handlerplace(&behind);
    errplace = handleroff(h);
    if (errscope_bygosub())
        loadp();
    pokewd(0x41fa);                         /* lea handler(pc),a0 */
    lea = pc;
    pokewd(0);
    if (errscope_bygosub()) {
        loadword(0, (WORD)errplace);
        tokejsr(recset);
    } else {
        at = dblkmain() + errplace;
        pokewd(0x2b48);                     /* move.l a0,handler(a5) */
        pokewd(at);
        pokewd(0x42ad);                     /* clr.l handler+4(a5) */
        pokewd(at + 4);
        pokewd(0x2b4f);                     /* move.l a7,handler+8(a5) */
        pokewd(at + 8);
        if (chklayout) {
            pokel(0x2b6cfffcUL);            /* move.l -4(a4),handler+12(a5) */
            pokewd(at + 12);
            pokel(0x2b6cfff8UL);            /* move.l -8(a4),handler+16(a5) */
            pokewd(at + 16);
        }
        tellhandler();
    }
    pokewd(0x4ef9);                         /* jmp behind the handler */
    errjmp_ = pc;                           /* patched by End SetErr */
    addoff();
    pokel(0x4ef9);
    pokewd(PLACEOFF(behind) + 4);           /* -4 * behind */
    if (!nomemleft)
        W_(lea) = (UWORD)(pc - lea);
}

/* no asm counterpart (#1477): the code of a Defer, whose routine comes next: its address
   goes into the place p, directly or by the stack pointer.  at: the displacement of the lea of
   the routine and that of the bra.w over it, to be patched */
static void deferplace(const struct deferplace *p, BOOL direct, ULONG at[2])
{
    WORD last = p->end - p->first - 1;

    if (!direct)
        loadp();
    pokewd(0x41fa);                     /* lea routine(pc),a0 */
    at[0] = pc;
    pokewd(0);
    if (direct && !p->search) {
        pokewd(0x2148 | DBLKREG << 9); /* move.l a0,place */
        pokewd(placeat(p->place));
    } else if (direct) {
        pokewd(0x43e8 | DBLKREG);      /* lea 4 above the first place,a1 */
        pokewd(placeat(p->first) + 4);
        loadword(1, last);
        tokejsr(recsrch);
    } else {
        loadword(0, (WORD)PLACEOFF(p->search ? p->first : p->place));
        if (p->search)
            loadword(1, last);
        tokejsr(p->search ? recfind : recadd);
    }
    pokewd(0x6000);                     /* bra.w */
    at[1] = pc;
    pokewd(0);
}

/* no asm counterpart (#1477): Defer.  Its statement, one call (deferred), is
   written out of line, as a routine that ends with an RTS; here only its address goes into
   its place.  One line of source is far shorter than the 32 KB of the branch.
   Refused where a SetErr is, in a procedure it is allowed.  The first pass does not know the
   places yet, and its code is not used */
void dodefer(UWORD c)
{
    struct deferplace p;
    ULONG at[2][2], other, routine;
    UWORD n = 0;

    if (dirmode)
        baddirerr();
    if (c == '(')
        defererr2();
    if (intstring)
        defererr3();
    bakup();
    errscope_defer((UWORD)procnum);
    if (errscope_handlers()) {
        dblkcheck();
        errscope_deferplace(&p);
        if (!errscope_bygosub())
            deferplace(&p, TRUE, at[n++]);
        else {
            if (procmode) {
                other = proclevel(FALSE);
                deferplace(&p, TRUE, at[n++]);
                branchhere(other);
            }
            deferplace(&p, FALSE, at[n++]);
        }
    }
    routine = pc;
    deferred();
    pokewd(0x4e75);                     /* rts */
    if (!nomemleft)
        while (n--) {
            W_(at[n][0]) = (UWORD)(routine - at[n][0]);
            W_(at[n][1]) = (UWORD)(pc - at[n][1]);
        }
}

/* blitz2.s:3730 setint2 - d1 = intstring value */
void setint2(WORD strflag)
{
    ULONG level, at;

    errchx();
    intstring = strflag;
    errscope_setint();                  /* not in blitz2.s (change defer-block-heads) */
    intlineat = linenumat;
    level = evalconst(NULL);            /* get constant - int level */
    if (level >= 14)
        interr4();
    intsused = (intsused & 0x00ff) | 0xff00;    /* st intsused */
    intlevel = (UWORD)level;
    pokewd(0x7000 | (UWORD)level);      /* moveq #x,d0 */
    pokewd(0x223c);                     /* move.l #x,d1 */
    addoff();
    at = pc;
    pokel(0x223c);                      /* patched below */
    tokejsr(setint);
    pokewd(0x4ef9);                     /* jmp */
    addoff();
    intjmpat = pc;
    pokel(0x4ef9);                      /* patched by End SetInt */
    if (!nomemleft)
        L_(at) = pc;
    pokel(L_(intstart0));
    if (chklayout) {
        /* DIFF (#1439): a root frame of its own, as the main program's
           (makeinits): saved a4 0, empty lists of Gosubs and loops */
        pokewd(0x99cc);                 /* suba.l a4,a4 */
        pokel(0x4e54fff8UL);            /* link a4,#-8 */
        pokel(0x42acfffcUL);            /* clr.l -4(a4) */
        pokel(0x42acfff8UL);            /* clr.l -8(a4) */
    }
    if (chklayout) {
        /* DIFF (#1438): behind RunErrsOff too: a RunErrsOn in the routine or
           a procedure it calls can bring traps and checks */
        /* debugga stuff..  Fixed (#1069): gosup comes first.  The
           libraries take the traps through the task's trap handler, which
           exec does not call in supervisor mode; gosup (disable stack
           checks) also makes the CPU's trap vectors lead to it until
           gouse at the routine's end, so the TRAP #2 needs it before.
           blitz2.s: TRAP #2, its parameter, then gosup (the skip of the
           routine jumped past it to gouse) */
        if (errscope_defers()) {
            /* #1477: an error in the routine leaves the procedures it has called without their
               ends: the chain of their Defer blocks is saved, above what gosup puts on
               the stack (libs/seterrlib recsave; End SetInt: recback) */
            pokewd(0x598f);             /* subq.l #4,a7 */
            tokejsr(recsave);
        }
        tokejsr(gosup);
        maketrap(2);
        addoff();
        intcleanat = pc;
        pokel(0x4e42);                  /* asm: d1 left from maketrap */
        pokewd(intlevel);
    }
    uselib(65235);
    tokejsr(newint);
    lasta6 = -1;
    intline = linenumat;
}

/* blitz2.s:3728 dosetint */
void dosetint(UWORD c)
{
    (void)c;
    setint2(-1);        /* type - need new string space */
}

/* Fixed (#958, intended deviation): an amigalib with a parameter in a4 or
   a5 (exec Supervisor_, graphics LockLayerRom_ ..., workbench
   AddAppIconA_).  The original pops the parameters into their registers
   before libbase (move.l off(a5),a6) and does not save a4/a5: with a5 the
   library base is read relative to the parameter (a6 garbage), and after
   the call a4/a5 hold the parameters instead of the bases of the local /
   global variables.  For such a call: movem.l a4/a5,-(a7) before the
   parameters, libbase before the pops (a5 is still the base) and
   movem.l (a7)+,a4/a5 after the jsr.  Every other call is compiled as
   before.
   amigaa4a5 - TRUE if the register list (asm a3: reg bytes, <0 end) has
   a4 or a5; it pokes the movem.l a4/a5,-(a7) then. */
BOOL amigaa4a5(const UBYTE *regs)
{
    for (; (BYTE)*regs >= 0; regs++)
        if (*regs == 0x14 || *regs == 0x15) {   /* a4, a5 */
            pokel(0x48e7000cUL);                /* movem.l a4/a5,-(a7) */
            return TRUE;
        }
    return FALSE;
}

/* blitz2.s:3879 stamigalib - an amigalib called through a statement!
   Fixed (#958): parameters in a4/a5, see amigaa4a5. */
void stamigalib(UWORD c, UBYTE *sub)
{
    struct blitzlib *bl;
    WORD libvar;
    UWORD lvo, type, w;
    UBYTE *regs, *p, reg;
    WORD npars;
    BOOL a45;

    (void)c;
    bl = uselib(W_(sub + 6));           /* get lib for base address */
    libvar = bl->varoff;                /* libbase reg */
    lvo = W_(sub + 8);                  /* get offset for lib */
    regs = sub + 10;
    a45 = amigaa4a5(regs);
    p = regs;
    /* collect longs for lib */
    npars = 0;
    for (;;) {
        if ((BYTE)*p++ < 0)
            break;
        npars++;
        type = T_LONG;
        c = peval(&type);
        if (c == ',')
            continue;
        if ((BYTE)*p >= 0)
            syntaxerr();
        break;
    }
    libjsr[1] = lvo;            /* patched in place, as the asm */
    libbase[1] = libvar;
    if (a45)
        pokel(L_(libbase));     /* Fixed (#958): a6 before a5 is popped */
    p = regs;
    if (--npars < 0)
        getchar3();     /* no pars - get : */
    else {
        while ((BYTE)*p++ >= 0)         /* go to end of params */
            ;
        p--;
        do {
            reg = *--p;
            if (reg & 0x10)
                w = (UWORD)((reg & 7) << 9) | 0x205f;   /* move.l (a7)+,An */
            else
                w = (UWORD)(reg << 9) | 0x201f;         /* move.l (a7)+,Dn */
            pokewd(w);
        } while (--npars >= 0);
    }
    if (!a45)
        pokel(L_(libbase));
    pokel(L_(libjsr));
    if (a45)
        pokel(0x4cdf3000UL);    /* Fixed (#958): movem.l (a7)+,a4/a5 */
}

/* ================================================================ allox */

/* blitz2.s:3988 makeallox - d2=pc size,d3=lib size,d4=data1,d5=data2 */
BOOL makeallox(ULONG pcsize, ULONG libsize, ULONG data1size, ULONG data2size)
{
    ULONG at, total;

    anyerrs = -1;
    freeallox();
    /* word align blocks */
    pcsize = (pcsize + 1) & ~1UL;
    libsize = (libsize + 1) & ~1UL;
    data1size = (data1size + 1) & ~1UL;
    data2size = (data2size + 1) & ~1UL;
    total = pcsize + libsize + data1size + data2size;
    at = (ULONG)doallocmem(total, MEMF_PUBLIC | MEMF_CLEAR);
    if (!at) {
        /* Fixed (#369): no buffers, and no pointer left on the freed
           block (blitz2.s cannot get here: extalloc does not return 0;
           a compile wrote into the freed block after a failed Compiler
           Options change).  The sizes stay as the user set them; the
           next compile allocates them again (compile). */
        pcat = libat = data1at = data2at = allat = 0;
        return FALSE;
    }
    objlen = total;
    maxpc = pcsize;
    maxlib = libsize;
    maxdata1 = data1size;
    maxdata2 = data2size;
    pcat = at;
    at += pcsize;
    libat = at;
    at += libsize;
    data1at = at;
    at += data1size;
    data2at = at;
    at += data2size;
    allat = at;
    return TRUE;
}

/* blitz2.s:3982 makeiallox - initial allox.  Out of memory: the notice
   (nomemnote) and FALSE. */
BOOL makeiallox(void)
{
    if (makeallox(maxpc, maxlib, maxdata1, maxdata2))  /* falls through */
        return TRUE;
    nomemnote();
    return FALSE;
}

/* blitz2.s:3969 newallox */
BOOL newallox(ULONG pcsize, ULONG libsize, ULONG data1size, ULONG data2size)
{
    if (makeallox(pcsize, libsize, data1size, data2size))
        return TRUE;
    /* Fixed (#32): falls back to the sizes before (maxpc..maxdata2, which
       makeallox sets only on success) and reports FALSE with the out of
       memory notice.  blitz2.s returns the fallback's result: the
       "+150%" button compiled again with the same sizes, overflowed
       again and showed the same requester, without a word about the
       memory (reachable since doallocmem returns 0, #369) */
    makeiallox();
    nomemnote();
    return FALSE;
}

/* blitz2.s:3936 alloxinc - increment allocs by 150% */
BOOL alloxinc(void)
{
    ULONG pcsize = (ULONG)maxpc + ((ULONG)maxpc >> 1);
    ULONG libsize = (ULONG)maxlib + ((ULONG)maxlib >> 1);
    ULONG data1size = (ULONG)maxdata1 + ((ULONG)maxdata1 >> 1);
    ULONG data2size = (ULONG)maxdata2 + ((ULONG)maxdata2 >> 1);

    return newallox(pcsize, libsize, data1size, data2size);
}

#ifdef BLITZ2_SIZECHECK
/* the size check (sizecheck.h) */
struct sizecheck sizecheck;

/* the sizes alloxadj takes from the pass that ended, word rounded */
static void sizecheck_sizes(unsigned long *s)
{
    s[0] = (bigpc - pcat + (makeexec ? 0 : 1024) + 1) & ~1UL;
    s[1] = (lib - libat + 1) & ~1UL;
    s[2] = (data1 - data1at + 1) & ~1UL;
    s[3] = (data2 - data2at + 1) & ~1UL;
}

void sizecheck_start(void)
{
    sizecheck.state = SIZECHECK_NONE;
}

void sizecheck_end(void)
{
    int i;

    sizecheck_sizes(sizecheck.got);
    sizecheck.state = SIZECHECK_OK;
    for (i = 0; i < 4; i++)
        if (sizecheck.got[i] != sizecheck.want[i])
            sizecheck.state = SIZECHECK_BAD;
}
#endif

/* blitz2.s:3956 alloxadj - ne if enough mem for allox */
BOOL alloxadj(void)
{
    ULONG pcsize = bigpc - pcat;        /* size of object buffer */

    if (!makeexec)
        pcsize += 1024;
#ifdef BLITZ2_SIZECHECK
    sizecheck_sizes(sizecheck.want);
    pcsize += sizecheck.skew;
    sizecheck.want[0] = (pcsize + 1) & ~1UL;
#endif
    return newallox(pcsize, lib - libat, data1 - data1at, data2 - data2at);
}

/* blitz2.s:3974 freeallox */
void freeallox(void)
{
    ULONG len = objlen;

    if (len) {
        objlen = 0;
        FreeMem((APTR)pcat, len);
    }
}

/* ======================================================== macro buffer */

/* Fixed (#336): the original allocates macrobuff once at its start
   (blitz2.s:1384) with the Macro Buffer of then (8192), so an .xtra or
   the Compiler Options requester changes macrolen but not the buffer.
   Called where the other option-sized buffers follow the options
   (makeiallox in loadxtra and optsdone, b2_setoptions), outside of a
   compile: no macro text is in the buffer then.  The limit of a macro's
   text (macputb) is macrolen; at least MACROMIN bytes are allocated, because doincbin's
   FileInfoBlock and the parameters of a macro call (unchecked, #4) use
   the buffer too, as with the original's fixed 8192.  If the new buffer
   cannot be allocated the old one and its limit stay, macrolen keeps the
   user's value, and the out of memory notice is made pending (fixed
   #1176: it failed silently; nomemnote, shown where blitz2 returns to the
   editor: b2_loadxtra, b2_setoptions).  The next
   change of the options tries again; at the start there is no old buffer
   and blitz2 gives up. */
#define MACROMIN 8192                   /* the Macro Buffer's default */

BOOL makemacbuff(void)
{
    ULONG len = macrolen;
    ULONG size = len < MACROMIN ? MACROMIN : len;
    UBYTE *buf;

    if (macrobuff && len == (ULONG)(macrobufff - macrobuff))
        return TRUE;
    buf = AllocMem(size, MEMF_PUBLIC);
    if (!buf) {
        nomemnote();
        return FALSE;
    }
    if (macrobuff)
        FreeMem(macrobuff, macrobuffsize);
    macrobuff = buf;
    macrobuffsize = size;
    macrobufff = buf + len;
    return TRUE;
}

/* blitz2.s:4074 makelong - put long in d2 into (a0)+ */
char *makelong(char *buf, ULONG v)
{
    int started = 0;            /* no zero printed */
    int digit;
    char ch;

    for (digit = 9; digit >= 0; digit--) {
        ch = '0';
        while (v >= divisors[digit]) {
            v -= divisors[digit];
            ch++;
        }
        if (ch != '0' || started) {
            *buf++ = ch;
            started = 1;
        }
    }
    if (!started)
        *buf++ = '0';
    *buf = 0;
    return buf;
}

/* ============================================================ residents */

/* writer state of one Make Resident (asm: d7 = file handle, d6 = offset
   from start of file), on menu5's stack.  The items are written with their
   links as offsets and get them back after the write; addoff2, which can
   run out of memory, comes before the change (b2_writeresident) */
struct reswriter {
    BPTR fh;
    ULONG pos;
};

/* blitz2.s:4241 resoff */
static void resoff(struct reswriter *w)
{
    addoff2(w->pos);
}

/* Write SIZE bytes from P and, if SIZE is odd, a 0 behind them: the
   items of a resident are word aligned.  Fixed (#970, intended deviation):
   the original writes the length rounded up to even from the item, for an
   odd one the byte behind its allocation (addhere allocates exactly the
   node length, domacro exactly the length of the text), which nothing
   set: the same source gave a different file depending on the memory. */
static void writepadded(struct reswriter *w, const void *p, ULONG size)
{
    static const UBYTE pad;

    Write(w->fh, (APTR)p, size);
    if (size & 1)
        Write(w->fh, (APTR)&pad, 1);
}

/* blitz2.s:4223 writeitem - a2 = item, d5 = offset of its length byte; the
   caller has added the offset of its next (resoff) */
static void writeitem(struct reswriter *w, struct node *item, UWORD off)
{
    ULONG size = B_((UBYTE *)item + off);
    ULONG len = (size + 1) & ~1UL;      /* word align */
    struct node *save = item->next;

    if (save)
        item->next = (struct node *)(w->pos + len);
    w->pos += len;
    writepadded(w, item, size);         /* Fixed (#970) */
    item->next = save;
}

/* blitz2.s:4214 writelist - a2=first, d5=.b len offset (unused) */
static void __attribute__((unused)) writelist(struct reswriter *w,
                                             struct node *item, UWORD off)
{
    for (; item; item = item->next) {
        if (item->next)
            resoff(w);
        writeitem(w, item, off);
    }
}

/* blitz2.s:4244 writeoffs - write the offsets (NewType fields); the type
   pointer is replaced by its index in alltypes for the write */
static void writeoffs(struct reswriter *w, struct var *field, UWORD off)
{
    struct type *t, *save;
    UWORD index;

    for (; field; field = field->next) {
        index = 0;
        for (t = alltypes; t && t != field->type; t = t->next)
            index++;
        /* the index in the high word, which fixtypes reads.  Fixed
           (intended deviation, #970): the low word is 0; the original
           replaces only the high word of the pointer (move d1,10(a2)),
           the low word of the type's address stays */
        if (field->next)
            resoff(w);
        save = field->type;
        field->type = (struct type *)((ULONG)index << 16);
        writeitem(w, (struct node *)field, off);
        field->type = save;
    }
}

/* blitz2.s:4265 countem - write the number of items of list a2 (word) */
static void countem(struct reswriter *w, struct node *item)
{
    UWORD count = 0;

    for (; item; item = item->next)
        count++;
    w->pos += 2;                /* asm: written via temp1 */
    Write(w->fh, &count, 2);
}

/* blitz2.s:4278 resmacs - put out! macros */
static void resmacs(struct reswriter *w)
{
    struct macro *m = firstmacro, *savenext;
    UBYTE *savetext;
    ULONG start, len, tlen;

    countem(w, (struct node *)m);
    for (; m; m = m->next) {
        start = w->pos;
        savenext = m->next;
        savetext = m->text;
        len = ((ULONG)m->len + 1) & ~1UL;
        w->pos += len;                  /* add len of struct */
        if (m->textlen)
            addoff2(start + 4);
        if (savenext)
            addoff2(start);
        if (m->textlen)
            m->text = (UBYTE *)w->pos;
        /* Fixed (#995): the text length rounded up to even as a long;
           blitz2.s rounds in a word (addq #1,d4), a text of 65535 bytes
           got the length 0 and was not written */
        tlen = ((ULONG)m->textlen + 1) & ~1UL;
        w->pos += tlen;
        if (savenext)
            m->next = (struct macro *)w->pos;
        writepadded(w, m, m->len);              /* Fixed (#970) */
        if (tlen)
            writepadded(w, savetext, m->textlen);
        m->text = savetext;
        m->next = savenext;
    }
}

/* blitz2.s:4324 restypes */
static void restypes(struct reswriter *w)
{
    struct type *t = firsttype, *savenext;
    ULONG start, len, save;

    countem(w, (struct node *)t);
    for (; t; t = t->next) {
        start = w->pos;
        /* no test for TYPE_FORWARD, as in the original: latent, a forward
           type cannot reach here (#33, closed as invalid: every aborted
           compilation frees the non-resident types) */
        writeoffs(w, t->u.fields, 14);
        addoff2(w->pos + 4);
        save = t->u.code;
        t->u.code = start;
        len = ((ULONG)t->len + 1) & ~1UL;
        w->pos += len;
        /* Fixed (#970, intended deviation): next is written as 0; the
           original writes the pointer to the next type in its memory
           (fixtypes links the types itself) */
        savenext = t->next;
        t->next = NULL;
        writepadded(w, t, t->len);
        t->next = savenext;
        t->u.code = save;
    }
}

/* blitz2.s:4353 resconsts */
static void resconsts(struct reswriter *w)
{
    struct label *l;
    struct label *save;
    UWORD count = 0;
    ULONG start, len, data;
    /* the labels behind lastrescon are the source's own */
    BOOL own = lastrescon == (struct label *)&firstlabel;

    for (l = firstlabel; l; l = l->next)
        if ((ULONG)l->refs == 1)
            count++;
    w->pos += 2;
    Write(w->fh, &count, 2);
    for (l = firstlabel; l; own = own || l == lastrescon, l = l->next) {
        if ((ULONG)l->refs != 1)
            continue;
        len = ((ULONG)l->len + 1) & ~1UL;      /* length */
        start = w->pos;
        w->pos += len;
        save = l->next;
        /* next := offset of the following written item (= the next
           constant).  For the last constant, if non-constant labels
           follow it, next points past the section (as in the original;
           such residents exist, AmiBlitz3's all.res too): fixconsts ends
           the list (Fixed (#34)) */
        if (l->next) {
            addoff2(start);
            l->next = (struct label *)w->pos;
        }
        /* Fixed (#1362): the data field of a constant of the source holds
           the number of its first definition (constdefine); written as 0,
           as it was before (addhere clears the node).  A resident's
           constant is written as it was loaded. */
        data = l->data;
        if (own)
            l->data = 0;
        writepadded(w, l, l->len);              /* Fixed (#970) */
        l->data = data;
        l->next = save;
    }
}

/* blitz2.s:4105 menu5 - make resident! up to the file requester: a macro, a
   type or a constant */
BOOL b2_hasresident(struct b2 *h)
{
    struct label *l;

    (void)h;
    if (firstmacro || firsttype)
        return TRUE;
    for (l = firstlabel; l; l = l->next)
        if ((ULONG)l->refs == 1)
            return TRUE;
    return FALSE;
}

/* blitz2.s:4127 menu5 - the rest; the host has asked for the name */
B2STATUS b2_writeresident(struct b2 *h, const char *name)
{
    struct offwalk w;
    uint32_t *o;
    struct reswriter wr;
    BPTR fh;
    ULONG pad, aligned, hunksize;
    jmp_buf jb, *olderr = errjmp;

    if (h->running)
        return B2_BUSY;
    /* O.K.... Now to create it */
    fh = Open((CONST_STRPTR)name, 1006);
    if (!fh)
        return B2_OK;
    wr.fh = fh;
    host_phase(B2PHASE_LOADING);        /* sleepon */
    killoffs();
    /* Fixed (#1421, a bug of the port): out of memory in addoff2 ends the
       writing, not the program */
    ezerr = -1;                 /* not reset here: compile clears it */
    errjmp = &jb;
    if (setjmp(jb)) {
        errjmp = olderr;
        killoffs();
        Close(fh);
        return nomemstatus();           /* err has ended the phase */
    }
    Write(fh, tsthead, 32);             /* header */
    wr.pos = 0;                         /* offset from start of file! */
    restypes(&wr);
    resmacs(&wr);
    resconsts(&wr);
    errjmp = olderr;
    aligned = (wr.pos + 3) & ~3UL;      /* long word align */
    pad = aligned - wr.pos;
    if (pad)
        Write(fh, hello, pad);
    *tstsize3 = reloffs.count;
    if (reloffs.count) {
        Write(fh, tstend, 12);
        /* and offsets..... */
        for (offlist_walk(&reloffs, &w); (o = offlist_next(&w)) != NULL;)
            Write(fh, o, 4);
        Write(fh, &zero, 4);
    }
    Write(fh, tstdone, 4);
    hunksize = aligned >> 2;    /* asm: temp1 */
    Seek(fh, 20, OFFSET_BEGINNING);
    Write(fh, &hunksize, 4);
    Seek(fh, 28, OFFSET_BEGINNING);
    Write(fh, &hunksize, 4);
    Close(fh);
    host_phase(B2PHASE_END);            /* pointeron */
    return nomemstatus();
}

/* blitz2.s:4483 fixconsts.
   Fixed (#34, intended deviation): the next of the last constant is set to
   0, as AmiBlitz3's fixconsts does (CLR.l (a2) ;bugfix for object,
   AmiBlitz/AmiBlitz3@ea8c25c7).  The original left it as loaded; in a
   resident whose last constant is followed by other labels (resconsts)
   it points to the end of the hunk, and every compile's freelabels (from
   lastrescon) freed what lay behind the hunk. */
UBYTE *fixconsts(UBYTE *p)
{
    UWORD count = W_(p);
    struct node *item;

    p += 2;
    if (!count)
        return p;
    ((struct node *)lastrescon)->next = (struct node *)p;
    count--;
    do {
        item = (struct node *)p;
        p = (UBYTE *)item->next;
    } while (count-- != 0);
    item->next = NULL;          /* Fixed (#34) */
    lastrescon = (struct label *)item;
    p = (UBYTE *)item;
    p += (WORD)(((UWORD)B_(p + 18) + 1) & ~1);
    return p;
}

/* blitz2.s:4500 fixmacs */
UBYTE *fixmacs(UBYTE *p)
{
    UWORD count = W_(p);
    struct node *item;
    UWORD len;
    ULONG textlen;

    p += 2;
    if (!count)
        return p;
    ((struct node *)lastresmac)->next = (struct node *)p;
    count--;
    do {
        item = (struct node *)p;
        p = (UBYTE *)item->next;
    } while (count-- != 0);
    lastresmac = (struct macro *)item;
    p = (UBYTE *)item;
    len = ((UWORD)B_(p + 12) + 1) & ~1;
    /* Fixed (#995): the text length rounded up to even as an unsigned
       long; blitz2.s adds the word rounded in a word sign-extended (add
       d1,a3): a last macro with a text of 32767 bytes or more moved p
       backwards, one of 65535 bytes not at all */
    textlen = ((ULONG)W_(p + 8) + 1) & ~1UL;
    p += (WORD)len;
    p += textlen;
    return p;
}

/* blitz2.s:4521 fixtypes - fix up all load types */
UBYTE *fixtypes(UBYTE *p)
{
    UWORD n = W_(p);            /* number of types to do */
    WORD count, index;
    struct type *last, *start, *t, *ftype;
    struct var *field;

    p += 2;
    if (!n)
        return p;
    count = n - 1;
    last = start = lastrestype;
    do {
        /* Fixed (#35): a type without fields (restypes wrote none) starts
           on the type entry, whose relocated field pointer (+4) points to
           the entry itself; a first field has +4 = offset 0 / flags.  Its
           field list becomes empty (u.code 0, as donewtype leaves it).
           blitz2.s skips the "fields" of every type: for an empty one it
           followed the type's next (the raw pointer of the creating
           session in the original's residents, 0 in this compiler's,
           #970) and took the name byte +14 as a field length. */
        if (L_(p + 4) == (ULONG)p) {
            L_(p + 4) = 0;
        } else {
            /* skip through offsets */
            while (L_(p))
                p = (UBYTE *)L_(p);
            p += (WORD)(((UWORD)B_(p + 14) + 1) & ~1);     /* a3=type */
        }
        last->next = (struct type *)p;  /* link */
        last = (struct type *)p;
        p += (WORD)(((UWORD)B_(p + 10) + 1) & ~1);     /* next offset */
    } while (count-- != 0);
    /* Now, Fix up pointers to Stuff! */
    for (t = start->next; t; t = t->next) {
        for (field = t->u.fields; field; field = field->next) {
            index = W_(&field->type);   /* number of type */
            ftype = alltypes;
            if ((UWORD)index >= 7)
                index -= rescnt;
            index--;
            if (index >= 0) {
                do
                    ftype = ftype->next;
                while (index-- != 0);
            }
            field->type = ftype;
        }
    }
    rescnt += n;
    lastrestype = last;
    return p;
}

/* blitz2.s:4441 checkclash - a3 = first item, d7 = name offset */
void checkclash(struct node *first, UWORD nameoff)
{
    struct node *item, *found;
    UBYTE *dst, *src;
    UWORD len;

    for (item = first; item; item = item->next) {
        dst = namebuff;
        src = (UBYTE *)item + nameoff;
        len = (UWORD)-1;
        do
            len++;
        while ((*dst++ = *src++));
        found = first;
        for (;;) {
            found = findlab(found, nameoff, len, NULL);
            if (!found)
                break;                  /* not found */
            if (found != item)
                clasherr();
        }
    }
}

/* blitz2.s:4473 freeres2 */
void freeres2(void)
{
    struct b2resident *res = resbuff;
    BPTR seg;
    int i;

    for (i = 0; i < MOSTRES; i++, res++) {
        seg = res->seg;
        if (seg) {
            res->seg = 0;
            UnLoadSeg(seg);
        }
    }
}

/* the constants each resident appended to firstlabel (loadres): first and
   last, NULL if none (warning resclash: the residents of a clash; #1361:
   the constants of the residents) */
static struct label *resconst[MOSTRES][2];

/* No asm counterpart (Fixed (#1361)): the value a resident's constant had
   at the start of the pass, saved by handleconst before the source
   redefines it; resconrestore gives it back.  An entry per constant, the
   first redefinition of the pass */
struct resconsaved {
    struct resconsaved *next;
    struct label *l;
    ULONG pc;
};
static struct resconsaved *resconsaves;

void resconsave(struct label *l)
{
    struct resconsaved *s;
    ULONG a = (ULONG)l;
    int i;

    for (s = resconsaves; s; s = s->next)
        if (s->l == l)
            return;                     /* saved already in this pass */
    /* a resident's constants lie in its hunk, from the first to the last
       one (fixconsts); a node of the source is allocated elsewhere */
    for (i = 0; i < MOSTRES; i++)
        if (resconst[i][0] && a >= (ULONG)resconst[i][0] && a <= (ULONG)resconst[i][1])
            break;
    if (i == MOSTRES)
        return;                         /* a constant of the source */
    s = doallocerr(sizeof *s, MEMF_PUBLIC);
    s->next = resconsaves;
    s->l = l;
    s->pc = l->pc;
    resconsaves = s;
}

/* restore = FALSE: only forget (freeres: the residents are unloaded) */
static void resconback(BOOL restore)
{
    struct resconsaved *s = resconsaves, *dead;

    resconsaves = NULL;
    while (s) {
        if (restore)
            s->l->pc = s->pc;
        dead = s;
        s = s->next;
        FreeMem(dead, sizeof *dead);
    }
}

void resconrestore(void)
{
    resconback(TRUE);
}

/* blitz2.s:4460 freeres */
void freeres(void)
{
    lastrestype = (struct type *)&firsttype;
    firsttype = NULL;
    lastresmac = (struct macro *)&firstmacro;
    firstmacro = NULL;
    lastrescon = (struct label *)&firstlabel;
    firstlabel = NULL;
    resconback(FALSE);  /* Fixed (#1361): the saved values of the residents */
    memset(resconst, 0, sizeof resconst);
    constpatclear();    /* the warning quickwrap (parse.h) */
    constredefclear();  /* Fixed (#1362) (parse.h) */
    rescnt = 0;
    freeres2();         /* falls through into freeres2 */
}

#define CLASHSHOWN 8    /* clashing names reported; then "N more" */

/* the resident (index into resbuff) whose constants hold l */
static int resof(const struct label *l)
{
    const struct label *p;
    int i;

    for (i = 0; i < MOSTRES; i++)
        for (p = resconst[i][0]; p; p = p->next) {
            if (p == l)
                return i;
            if (p == resconst[i][1])
                break;
        }
    return 0;
}

/* n in decimal at s, with its 0 */
static void dec(char *s, ULONG n)
{
    char t[12];
    int k = 0;

    do
        t[k++] = (char)('0' + n % 10);
    while ((n /= 10));
    while (k)
        *s++ = t[--k];
    *s = 0;
}

static ULONG namehash(const char *s)
{
    ULONG h = 0;

    while (*s)
        h = h * 31 + (UBYTE)*s++;
    return h;
}

/* Fixed (#36): the constants of the residents (firstlabel, name at 19,
   value in pc) for a name defined again with another value than its first
   definition: the warning resclash "Clash in Residents: #NAME" once per
   name (the first CLASHSHOWN, then one "Clash in Residents: N more"), the
   two residents as the detail for the console.  The same value again is
   the same definition included twice: no message.  The first definition
   stays the one the compiler finds.  A hash table (big residents hold
   thousands of constants), only when two or more residents have
   constants; without the memory for it, no check. */
static void checkconstclash(void)
{
    static char msg[sizeof "Clash in Residents: #" + 64];
    static char detail[2 * sizeof resbuff->name + 2];
    struct label *shown[CLASHSHOWN][2];
    struct label *l, *f, **ent;
    ULONG *bucket, *nxt;
    UBYTE *rep, *block;
    ULONG n = 0, nb = 64, size, k = 0, j, h, clashes = 0;
    int i, with = 0;

    for (i = 0; i < MOSTRES; i++)
        if (resconst[i][0])
            with++;
    if (with < 2)
        return;
    for (l = firstlabel; l; l = l->next)
        n++;
    while (nb < n)
        nb <<= 1;
    size = nb * 4 + n * 4 + n * 4 + n;
    if (!(block = AllocMem(size, MEMF_CLEAR)))
        return;
    bucket = (ULONG *)block;            /* entry index + 1, 0: empty */
    ent = (struct label **)(bucket + nb);
    nxt = (ULONG *)(ent + n);           /* the next entry + 1 of a bucket */
    rep = (UBYTE *)(nxt + n);           /* the name has been reported */
    for (l = firstlabel; l; l = l->next) {
        h = namehash(l->name) & (nb - 1);
        for (j = bucket[h]; j; j = nxt[j - 1])
            if (!strcmp(ent[j - 1]->name, l->name))
                break;
        if (!j) {                       /* the first definition */
            ent[k] = l;
            nxt[k] = bucket[h];
            bucket[h] = ++k;
            continue;
        }
        f = ent[j - 1];
        if (f->pc == l->pc || rep[j - 1])
            continue;
        rep[j - 1] = 1;
        if (clashes < CLASHSHOWN) {
            shown[clashes][0] = f;
            shown[clashes][1] = l;
        }
        clashes++;
    }
    FreeMem(block, size);
    /* the messages after the table is freed: a warning that is an error
       does not return */
    for (j = 0; j < clashes && j < CLASHSHOWN; j++) {
        strcpy(msg, "Clash in Residents: #");
        strncat(msg, shown[j][0]->name, sizeof msg - sizeof "Clash in Residents: #");
        strcpy(detail, resbuff[resof(shown[j][0])].name);
        strcat(detail, ", ");
        strcat(detail, resbuff[resof(shown[j][1])].name);
        warn(W_RESCLASH, msg, detail);
    }
    if (clashes > CLASHSHOWN) {
        strcpy(msg, "Clash in Residents: ");
        dec(msg + strlen(msg), clashes - CLASHSHOWN);
        strcat(msg, " more");
        warn(W_RESCLASH, msg, NULL);
    }
}

/* blitz2.s:4393 loadres - load in resident structs..... */
void loadres(void)
{
    jmp_buf jb, *olderr = errjmp;
    struct b2resident * volatile res;
    volatile int i;
    UBYTE *p;
    BPTR seg;
    struct label *last;

    ezerr = -1;         /* not reset here: compile clears it */
    freeemup();
    freeres();
    memset(resconst, 0, sizeof resconst);
    for (i = 0, res = resbuff; i < MOSTRES; i++, res++) {
        /* asm: errstack = a7 at entry, errcont = .next - an error (reserr)
           continues with the next entry */
        errjmp = &jb;
        if (setjmp(jb))
            continue;
        if (!res->name[0])
            continue;
        seg = LoadSeg((STRPTR)res->name);
        res->seg = seg;
        if (!seg)
            reserr();
        /* res loaded O.K. */
        p = (UBYTE *)BADDR(seg) + 4;    /* start of res */
        p = fixtypes(p);
        p = fixmacs(p);
        last = lastrescon;
        p = fixconsts(p);
        if (lastrescon != last) {       /* the constants it appended */
            resconst[i][0] = (struct label *)((struct node *)last)->next;
            resconst[i][1] = lastrescon;
        }
    }
    /* check resident clashes! (errcont = freeres) */
    errjmp = &jb;
    if (setjmp(jb)) {
        errjmp = olderr;
        freeres();
        return;
    }
    checkclash((struct node *)firsttype, NAMEOFF_TYPE);
    checkclash((struct node *)firstmacro, NAMEOFF_MACRO);
    /* Fixed (#36): the original walked firstconst here, a list nothing
       fills (the constants are labels in firstlabel, name at 19), so a
       clash of constants was never found; the constants are checked in
       firstlabel, a warning when the values differ */
    checkconstclash();
    errjmp = olderr;    /* DIFF: asm left errstack/errcont pointing here */
}

/* =========================================================== assembler */

/* blitz2.s:4609 makeasmtab - make a table of pointers to ASM data */
void makeasmtab(void)
{
    struct token *tok = &tokens;
    UBYTE *p;
    int i;

    for (i = 0; i < lnum - 1; i++)
        tok = tok->next;
    for (i = 0; i < tnum - fnum; i++) {
        p = (UBYTE *)tok->name;
        while (*p++)
            ;
        while (*p++)
            ;
        p = (UBYTE *)(((ULONG)p + 1) & ~1UL);
        asmpnts[i] = (struct asment *)p;
        tok = tok->next;
    }
}

/* blitz2.s:4631 getimm - get an immediate value */
UWORD getimm(UWORD *mode)
{
    UWORD c = asmconst();

    *mode = EA_IMM;
    return c;
}

/* blitz2.s:4638 regmovems - d4=reg#.  Returns the mask for dounmove (asm:
   global unmove, 4636) */
UWORD regmovems(UWORD reg)
{
    pokewd(0x48e7);                     /* movem.l -(a7) */
    pokewd(0xffff & ~(1 << ((15 - reg) & 15)));
    return 0xffff & ~(1 << (reg & 15));
}

/* blitz2.s:4651 dounmove */
void dounmove(UWORD unmove)
{
    pokewd(0x4cdf);
    pokewd(unmove);
}

/* blitz2.s:4665 doputreg */
void doputreg(UWORD c)
{
    UWORD namelen;          /* asm d2 after getvname */
    struct var *v;
    struct type *t;
    WORD offset = 0;
    UWORD vtype, reg, op;

    c = getreg2(c, &reg);
    if (c != ',')
        syntaxerr();
    pokel(0x48e7fffe);                  /* movem to stack */
    pokewd(reg | 0x2f00);
    c = getchar3();
    c = getvname(c, &namelen);
    v = fetchvar(namelen, &t, &c);     /* asm d2 from getvname */
    vtype = calcvar(&v, &t, &c, &offset);
    if ((vtype & TF_POINTER) || (vtype & 0xff) == 0 || (vtype & 0xff) == 7)
        vtype = (vtype & 0xff00) | 3;   /* .issa */
    if (!(vtype & TF_ADDRINA2)) {
        /* Fixed (#1202): the original emitted this with a plain pokewd
         * (blitz2.s:4689-4690), so a local variable of a procedure was
         * addressed from a5, not a4; pokewda5s switches to a4 (:8453) */
        pokewda5s(0x45ed);              /* lea x(a5),a2 (a4 for a local) */
        pokewd(offset);
    }
    pokewd(0x201f);                     /* move.l (a7)+,d0 */
    op = 0x1480;
    if ((vtype & 0xff) != 1) {
        op ^= 0x3000;
        if ((vtype & 0xff) == 2)
            op |= 0x1000;
    }
    pokewd(op);
    pokel(0x4cdf7fff);
}

/* blitz2.s:4707 dosetreg */
void dosetreg(UWORD c)
{
    UWORD reg, type, unmove;

    c = getreg2(c, &reg);
    if (c != ',')
        syntaxerr();
    unmove = regmovems(reg);
    type = T_LONG;                      /* get a long */
    eval(&type);
    if (reg) {
        if (reg < 8)
            pokewd((UWORD)(reg << 9) | 0x2000);
        else
            pokewd((UWORD)((reg - 8) << 9) | 0x2040);
    }
    dounmove(unmove);
}

/* blitz2.s:4744 getan3 */
UWORD getan3(UWORD *reg)
{
    WORD num = (WORD)(getchar3() - 48);

    if (num < 0 || num > 7)
        syntaxerr();
    *reg = num;
    return getchar3();
}

/* blitz2.s:4742 getan2 */
UWORD getan2(UWORD c, UWORD *reg)
{
    if (c != 'a')
        syntaxerr();
    return getan3(reg);
}

/* blitz2.s:4740 getan */
UWORD getan(UWORD *reg)
{
    UWORD c = getchar3() | 32;

    return getan2(c, reg);
}

/* blitz2.s:4731 getreg2 */
UWORD getreg2(UWORD c, UWORD *reg)
{
    c |= 32;
    if (c == 'd')
        return getan3(reg);
    if (c != 'a')
        syntaxerr();
    c = getan3(reg);
    *reg += 8;
    return c;
}

/* blitz2.s:4730 getreg */
UWORD getreg(UWORD *reg)
{
    return getreg2(getchar3(), reg);
}

/* blitz2.s:4954 tstend2 */
BOOL tstend2(UWORD c)
{
    return c == 0 || c == ':' || c == ',';
}

/* blitz2.s:4753 getmovem - d4 = ASCII digit of the first reg */
UWORD getmovem(UWORD c, UWORD first, UWORD *mask)
{
    ULONG bits = 0;             /* bits for reg */
    UWORD reg = first - 48, from, t;

    for (;;) {
        if (c == '-') {         /* .range */
            from = reg;         /* from */
            c = getreg(&reg);
            if (from > reg) {
                t = reg;
                reg = from;
                from = t;
            }
            do
                bits |= 1UL << (from & 31);
            while (++from <= reg);
            if (!tstend2(c))
                continue;
            break;
        }
        if (c == '/') {         /* .one */
            bits |= 1UL << (reg & 31);
            c = getreg(&reg);
            if (!tstend2(c))
                continue;
            bits |= 1UL << (reg & 31);  /* .done2 */
            break;
        }
        syntaxerr();
    }
    *mask = (UWORD)bits;        /* .done (asm also d5 = 15) */
    return c;
}

/* blitz2.s:4752 getmovem2 */
UWORD getmovem2(UWORD c, UWORD first, UWORD *mask)
{
    return getmovem(c, first + 8, mask);
}

/* blitz2.s:4961 getrest */
UWORD getrest(UWORD c, UWORD *mode)
{
    UWORD ext = 0;
    WORD num;

    if (c != ',') {             /* .dis */
        if (c != ')')
            syntaxerr();
        *mode = EA_DISP;
        return getchar3();
    }
    c = getchar3() | 32;
    if (c != 'd') {
        if (c != 'a')
            syntaxerr();
        ext |= 0x8000;
    }
    num = (WORD)(getchar3() - 48);      /* .ianxi */
    if (num < 0 || num > 7)
        syntaxerr();
    ext |= num << 12;
    c = getchar3();
    if (c == '.') {
        c = getchar3() | 32;
        if (c != 'w') {
            if (c != 'l')
                syntaxerr();
            ext |= 0x0800;
        }
        c = getchar3();         /* .ok */
    }
    if (c != ')')               /* .ok2 */
        syntaxerr();
    extraword = ext;
    *mode = EA_INDEX;
    return getchar3();
}

/* blitz2.s:4783 getea - evaluate the ea of an asm bit.
   asm d4 is in/out: paths that do not set a register leave the caller's
   value, or a character the parser put there (kept). */
UWORD getea(UWORD *mode, UWORD *reg)
{
    /* Fixed (#1356): an operand starting with `~expr~` starts in the
       line at its '~' (asmit's bakup left srcptr in cmakebuff), so that
       asmconst at .notccr keeps the operand's own constant */
    UBYTE *start = cmakeline(srcptr);
    UWORD c, first, regval = *reg;

    c = getchar3();
    if (c == '#')
        return getimm(mode);
    if (c == '(') {                     /* .ind */
        c = getan(&regval);
        if (c != ')')
            syntaxerr();
        *reg = regval;
        c = getchar3();
        if (c == '+') {                 /* .postinc */
            *mode = EA_POSTINC;
            return getchar3();
        }
        *mode = EA_IND;
        return c;
    }
    if (c == '-') {
        c = getchar3();
        if (c != '(')
            goto notccr;
        c = getan(&regval);
        if (c != ')')
            syntaxerr();
        *reg = regval;
        *mode = EA_PREDEC;
        return getchar3();
    }
    /* .more */
    c |= 32;
    first = c;                          /* first */
    c = getchar3();                     /* get second */
    if (first == 'd') {
        if (c < '0' || c > '7')
            goto notan;
        regval = c;
        c = getchar3();
        if (tstend2(c)) {               /* .dn */
            *mode = EA_DN;
            *reg = regval - 48;
            return c;
        }
        if (c == '-' || c == '/') {
            *mode = EA_REGLIST;
            return getmovem(c, regval, reg);
        }
        goto notan2;
    }
    if (first == 'a') {                 /* .notdn */
        if (c < '0' || c > '7')
            goto notan;
        regval = c;
        c = getchar3();
        if (tstend2(c)) {               /* .an */
            *mode = EA_AN;
            *reg = regval - 48;
            return c;
        }
        if (c == '-' || c == '/') {
            *mode = EA_REGLIST;
            return getmovem2(c, regval, reg);
        }
        goto notan2;
    }
notan:
    c |= 32;
    regval = c;
    c = getchar3();                     /* get third */
notan2:
    /* d1,d4,d0=chars */
    if (tstend2(c) && first == 's') {
        if (regval == 'p') {
            if (!tstend2(c))
                goto notccr;
            /* Sp */
            *reg = 7;
            *mode = EA_AN;
            return c;
        }
        if (regval != 'r' || !tstend2(c)) /* .notsp2 */
            goto notccr;
        /* Sr */
        *reg = regval;
        *mode = EA_SR;
        return c;
    }
    /* .notsx */
    c |= 32;
    if (first == 'c') {
        if (regval != 'c' || c != 'r')
            goto notccr;
        c = getchar3();
        if (!eos(c) && c != ',')
            goto notccr;
        /* ccr */
        *reg = regval;
        *mode = EA_CCR;
        return c;
    }
    if (first == 'u') {                 /* .notccr0 */
        if (regval != 's' || c != 'p')
            goto notccr;
        c = getchar3();
        if (!eos(c) && c != ',')
            goto notccr;
        *reg = regval;
        *mode = EA_USP;
        return c;
    }
notccr:
    /* not anything - must be a label or abs address of some kind */
    srcptr = start;
    c = asmconst();
    if (tstend2(c)) {                   /* .absl */
        *reg = regval;
        *mode = EA_ABSL;
        return c;
    }
    if (c == '.') {                     /* .absx */
        c = getchar3() | 32;
        *reg = regval;
        if (c == 'w') {
            *mode = EA_ABSW;
            return c;
        }
        if (c != 'l')
            syntaxerr();
        *mode = EA_ABSL;
        return c;
    }
    if (c != '(')
        syntaxerr();
    c = getchar3() | 32;
    if (c == 'p') {
        c = getchar3() | 32;
        if (c != 'c')
            syntaxerr();
        c = getchar3();
        *reg = regval;
        c = getrest(c, mode);
        *mode += 4;                     /* d(PC) / d(PC,Xn) */
        return c;
    }
    /* .notpcrel */
    c = getan2(c, &regval);
    *reg = regval;
    return getrest(c, mode);
}

/* ========================================================== direct mode */

/* blitz2.s:3819 directdo / 3871 dircont, without the parameter block of the
   trap (shared/progrun/directtrap.c): the compile of the line.  setjmp and every err of
   the line lie on the stack b2_direct chose. */
static ULONG directcompile(APTR arg)
{
    struct b2direct *d = arg;
    jmp_buf jb, *olderr = errjmp;
    ULONG oldlimit = stacklimit;

    /* Fixed (#1267, #1268): the stack check's limit is the one of the
       stack the line is compiled on (main.c stackfloor) */
    stacklimit = stackfloor(TRUE);
    errjmp = &jb;               /* asm: errcont = dircont, errstack = a7 */
    if (setjmp(jb)) {
        /* dircont: direct mode error! - d0=error text */
        d->error = errmsg;
        stacklimit = oldlimit;
        errjmp = olderr;        /* DIFF: asm never restored errcont */
        freemlines();           /* Fixed (#1203): not in blitz2.s */
        libsdone();             /* the library file (acidlibs-on-demand, D7) */
        dirmode = 0;            /* direxit */
        flushc();
        return 0;
    }
    dirmode = -1;
    blitzmode = d->blitzmode;
    firstglob = d->globals;
    firstlocal = d->locals;
    procmode = 0;
    if (firstglob || firstlocal)
        procmode = ~procmode;
    host_tokenise(d->line);                 /* tokenise line..... */
    srcptr = d->line;
    pc = dirpcat;
    nomemleft = 0;
    lasta6 = -1;
    doline();                           /* .....compile it */
    procmode = 0;
    errchx();
    pokewd(0x4ef9);                     /* JMP */
    pokel((ULONG)d->ret);               /* jmp to done */
    if (nomemleft)
        nodirmem();
    /* Fixed (#1204): not in blitz2.s.  The line is compiled; a macro
       expansion buffer (myline, myoline) of it is no longer used - the
       original left it allocated until the next expansion or the next
       compile's first nextline, and for good if blitz2 ended first */
    freemlines();
    libsdone();                 /* the library file (acidlibs-on-demand, D7) */
    stacklimit = oldlimit;
    errjmp = olderr;
    /* direxit */
    dirmode = 0;
    flushc();   /* DIFF: asm did this after restoring the registers */
    d->code = (APTR)dirpcat;            /* install code address */
    return 0;
}

/* Called in the program's task, on its stack.  Fixed (#1268, a bug of the
   port): the line is compiled on the idle part of the compiler's stack when
   that has more room (main.c dirmodestack); the generated code runs on the
   program's stack after the return. */
B2STATUS b2_direct(struct b2 *h, struct b2direct *d)
{
    struct StackSwapStruct s;

    d->code = NULL;
    d->error = NULL;
    if (!h->running) {
        d->error = "No Program Running";
        return B2_ERROR;
    }
    if (dirmodestack(h, &s))
        stackcall(directcompile, d, &s);
    else
        directcompile(d);
    return d->code ? B2_OK : B2_ERROR;
}
