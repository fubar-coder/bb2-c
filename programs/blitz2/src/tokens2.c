/*
 * tokens2.c - chunk 09, blitz2.s 13327-14655: built-in token handlers part 2
 * (Then, On..Goto/Gosub, Goto, Gosub, Return, Statement/Function, End ...,
 * NewType, EndIf/Wend, Stop/Cont, For/Next, Let, Dim).
 * See notes/survey-09.md.
 *
 * Remarks valid for the whole file:
 *  - asm handlers that end in `bra getchar3` / `bra reget` call it and
 *    return; the dispatcher re-reads the char with reget (lastchar).
 *  - DIFF: "garbage" longs: the asm sometimes pokes whatever is in d1 as a long
 *    placeholder that is always patched later (unless nomemleft); the C
 *    code pokes the value d1 would have had where it is obvious, else 0.
 *  - the name length after getvname (asm d2) is getvname's out parameter.
 */
#include <stddef.h>
#include <string.h>
#include <proto/exec.h>
#include "blitz2.h"
#include "exprtree.h"

/* ================================================================ data */

/* The scratch globals labcnt (13368), fortemp (14226), pcodd (14509),
   listadd (14510) and listsize (14511) are locals/parameters of their
   routines in C (doongo, dofor, dolet2, dodim2/dimwit). */
ULONG localslist;           /* blitz2.s:13488 all locals for procs (unused) */
static BOOL proctraps;      /* not in blitz2.s (#1438): the procedure being
                               compiled starts with TRAP #4, so it ends with
                               TRAP #5 and droplocals fills the longs at
                               proclocals, whatever RunErrsOn and RunErrsOff
                               in it have set */
ULONG proclocals;           /* blitz2.s:13489 for debugga!  Global: set by
                               Statement/Function (dofunc2), read by
                               droplocals at End Statement/Function, i.e.
                               in a later statement */
WORD procnum;               /* blitz2.s:13490 */
WORD procnum2;              /* blitz2.s:13491 */
UWORD prolineat;            /* blitz2.s:13492 */
UWORD forlineat;            /* blitz2.s:14225 */

/* ============================================================ templates */
/* exact bytes from build/blitz2.lst (tools/asmlisting.py) */

/* blitz2.s:13331 ongotocode..ongotocodef */
UWORD ongotocode[] = {
    0xB07C, 0x0001,                    /* +0   ongotocode cmp #1,d0 */
    0x6D00, 0x0014,                    /* +4   blt gc1skip */
    0xB07C, 0x0000,                    /* +8   cmp #0,d0  (+10 = #labels) */
    0x6E00, 0x000C,                    /* +12  bgt gc1skip */
    0xD040,                            /* +16  add d0,d0 */
    0xD040,                            /* +18  add d0,d0 */
    0x207B, 0x0004,                    /* +20  move.l gc1labs-4(pc,d0),a0 */
    0x4ED0,                            /* +24  jmp (a0) */
    0x6000, 0xFFFE,                    /* +26  gc1skip bra gc1skip (disp patched) */
};
/* blitz2.s:13343 ongosubcode..ongosubcodef */
UWORD ongosubcode[] = {
    0xB07C, 0x0001,                    /* +0   ongosubcode cmp #1,d0 */
    0x6D00, 0x0014,                    /* +4   blt gc2skip */
    0xB07C, 0x0000,                    /* +8   cmp #0,d0 */
    0x6E00, 0x000C,                    /* +12  bgt gc2skip */
    0xD040,                            /* +16  add d0,d0 */
    0xD040,                            /* +18  add d0,d0 */
    0x207B, 0x0004,                    /* +20  move.l gc2labs-4(pc,d0),a0 */
    0x4E90,                            /* +24  jsr (a0) */
    0x6000, 0xFFFE,                    /* +26  gc2skip bra gc2skip */
};
/* blitz2.s:13355 ongcode..ongcodef (debugger version of On..Gosub).
   DIFF (#1439): the entry of the list of Gosubs (gosubentry) for "gS" */
UWORD ongcode[] = {
    0xB07C, 0x0001,                    /* +0   ongcode cmp #1,d0 */
    0x6D00, 0x001C,                    /* +4   blt gc3skip */
    0xB07C, 0x0000,                    /* +8   cmp #0,d0 */
    0x6E00, 0x0014,                    /* +12  bgt gc3skip */
    0xD040,                            /* +16  add d0,d0 */
    0xD040,                            /* +18  add d0,d0 */
    0x207B, 0x000C,                    /* +20  move.l gc3labs-4(pc,d0),a0 */
    0x2F2C, 0xFFFC,                    /* +24  move.l -4(a4),-(a7) */
    0x294F, 0xFFFC,                    /* +28  move.l a7,-4(a4) */
    0x4E90,                            /* +32  jsr (a0) */
    0x6000, 0xFFFE,                    /* +34  gc3skip bra gc3skip */
};
UWORD thebra[] = { 0x6000, 0xFFFE };   /* blitz2.s:14223 bra thebra */
UWORD add1a2[] = { 0x524A };           /* blitz2.s:14508 addq #1,a2 */
UWORD setles[] = { 0x383C, 0x0000 };   /* blitz2.s:14654 move #0,d4 */

/* =========================================================== internals */

/* a template long, read word by word.  DIFF: the asm did move.l label,d1;
   a ULONG* access would break strict aliasing after the word patches. */
static ULONG tl(const UWORD *p)
{
    return ((ULONG)p[0] << 16) | p[1];
}

static void dofunc2(WORD mode, UWORD c);
static void linkput(ULONG at);
static void procfixer(void);
static struct ifnode *doendif3(UWORD kind);
static void dowend2(void);
static void mydoendif(void);
static void doendif(UWORD kind);
static void doend2(void);
static void doend3(UWORD c);
static void endstate(void);
static void normret(void);
static void stateret(UWORD c);
static void funcret(UWORD c);
static void dogoto2(struct label *lab, UWORD op);
static struct ongo *forongo(void);
static void forgoto(struct label *lab, struct ongo *on, const struct errjump *g, BOOL left);
static void forfound(UWORD what, WORD line, BOOL late);
static void donext2(struct fornode *f);
static void dodim2(UWORD c);
static void dimwit(struct var *v, struct type *t, UWORD listadd,
                   UWORD wantdims);
static void alignletpc(UWORD *pcodd);

/* =============================================================== Then */

/* blitz2.s:13327 dothen - doif2 (chunk 08) falls through into here */
void dothen(UWORD c)
{
    (void)c;
    bakup();                /* to reget last */
    lastchar = ':';
}

/* ==================================================== On Goto / Gosub */

/* blitz2.s:13370 doongo - On expression Goto/Gosub Label[,Label...] */
void doongo(UWORD c)
{
    UWORD *code = ongotocode, *codeend = ongotocodef;
    UWORD skipoff = 26;     /* gc1skip-ongotocode */
    UWORD t = T_WORD;       /* Get expression as a word. */
    ULONG start;
    UWORD labcnt;           /* asm: global labcnt (13368) */
    struct label *lab;
    struct ongo *on = NULL;

    (void)c;
    c = bakeval(&t);
    if (c == TOK_GOTO)
        on = forongo();                         /* #1440: not in blitz2.s */
    else {
        if (c != TOK_GOSUB)
            syntaxerr();
        errscope_gosub();                       /* not in blitz2.s (change defer-block-heads) */
        code = ongosubcode; codeend = ongosubcodef;
        skipoff = 26;       /* gc2skip-ongosubcode */
        if (debugga)
            chkstak();
        if (chklayout) {
            code = ongcode; codeend = ongcodef;
            skipoff = 34;   /* gc3skip-ongcode */
        }
    }
    start = pc;            /* for when we know number of labels! */
    pokecode(code, codeend);
    labcnt = 0;
    /* now, make a labels list! */
    do {
        getchar3();
        pc -= 2;            /* for makealab! (it records the ref at pc+2) */
        lab = makealab(NULL);
        pc += 2;
        if (on) {
            errscope_ongoto(lab->pc ? LABELSPOT(lab) : NULL, &on->g);
            forgoto(lab, on, NULL, FALSE);
        }
        addoff();
        pokel(lab->pc);
        labcnt++;
        c = reget();
    } while (c == ',');
    if (nomemleft)
        return;
    W_(start + 10) = labcnt;                    /* for cmp# */
    W_(start + skipoff + 2) = labcnt * 4 + 2;   /* for bra! */
}

/* ================================================= Goto / Gosub / Return */

/* blitz2.s:13429 dogosub.  DIFF (#1439): with runtime error checking the
   Gosub makes an entry in the list of active Gosubs of its invocation
   (head at -4(a4), libs/gosublib) instead of pushing "gS"; RunErrsOff
   leaves out only the stack check */
void dogosub(UWORD c)
{
    (void)c;
    if (debugga)
        chkstak();
    if (chklayout) {
        pokel(0x2f2cfffcUL);            /* move.l -4(a4),-(a7) */
        pokel(0x294ffffcUL);            /* move.l a7,-4(a4) */
    }
    errscope_gosub();                   /* not in blitz2.s (change defer-block-heads) */
    dogoto2(makealab(NULL), gosubcode[0]);
}

/* blitz2.s:13439 dogoto.  DIFF (#1466, #1477): in a program with a SetErr that counts or a
   Defer the blocks it leaves end in front of the jmp, a For with a Pop For that the source has
   not (gotoleaves) */
void dogoto(UWORD c)
{
    struct label *lab;
    struct errjump g;
    ULONG start = pc;
    uint8_t left;

    (void)c;
    lab = makealab(NULL);
    gotoleaves(errscope_goto(lab->pc ? LABELSPOT(lab) : NULL, &g, &left));
    if (!lab->pc)
        lab->refs->addr += pc - start;      /* makealab has noted the long of a jmp at start */
    dogoto2(lab, gotocode[0]);
    forgoto(lab, NULL, &g, left);               /* #1440: not in blitz2.s */
    forblockend(FALSE);
}

/* blitz2.s:13440 dogoto2, behind its makealab - d1 = opcode (jmp.l / jsr.l) */
static void dogoto2(struct label *lab, UWORD op)
{
    pokewd(op);
    addoff();
    pokel(lab->pc);
}

/* blitz2.s:13448 eos - jmp to the end of the procedure (patched in
   endstate through the firstpend list) */
void eos_(UWORD c)
{
    struct addrnode *n;

    (void)c;
    if (procmode == 0)
        badpenderr();
    forblockend(FALSE);
    pokewd(0x4ef9);
    addoff();
    n = doallocerr(8, MEMF_PUBLIC);
    n->next = firstpend;
    firstpend = n;
    n->addr = pc;
    pokel(0);               /* asm: d1 left by doallocmem - patched later */
}

/* blitz2.s:13466 stateret - Statement Return.  Fixed (#940): blitz2.s
   checks neither here nor in funcret the kind of the open procedure (in a
   string Function, Statement Return skipped the pushed length endstate
   pops; in a Statement, Function Return evaluated with type $FF).  A
   Return of the other kind is "Illegal Procedure return" (sreterr, which
   blitz2.s defines and never raises); outside a procedure it stays
   "Illegal End Procedure" (eos_). */
static void stateret(UWORD c)
{
    if (procmode > 0)                       /* inside a Function */
        sreterr();
    eos_(c);
    getchar3();
}

/* blitz2.s:13469 funcret - Function Return expr (Fixed (#940), see
   stateret; outside a procedure blitz2.s read the type of thisproc NULL) */
static void funcret(UWORD c)
{
    UWORD t;

    if (procmode == 0)
        badpenderr();
    if (procmode < 0)                       /* inside a Statement */
        sreterr();
    t = (UBYTE)thisproc->rettype;           /* type returning! */
    c = eval(&t);                           /* put return val in d0. */
    eos_(c);
}

/* blitz2.s:13477 doreturn.  DIFF (#1439): with runtime error checking the
   entry of the Gosub leaves the list (head at -4(a4)), checked by
   gosublib's gosubret (not runerrlib's retchk), which returns to the RTS
   behind its jsr; behind RunErrsOff inline.  Fixed (#1469): the original
   leaves a handler the subroutine has registered in place.  The Return
   removes those of the call and runs its Defers (#1477), where something can wait
   (callremoves): recret in place of gosubret, without runtime error checking a test in front of
   the RTS.
   recret also where a call in this text can run a SetErr or a Defer at all (errscope_tests):
   unlike gosubret it keeps a0.
   callends in front of the code where that does not do: behind RunErrsOff, and in the text
   of a For with values on the stack */
void doreturn(UWORD c)
{
    UWORD keep = errscope_keep();       /* in front of forblockend */
    BOOL tests = callremoves(), checked = chklayout && debugga;

    (void)c;
    if (errscope_returns())
        typewarn(W_SETERRRETURN);           /* #1466: not in blitz2.s */
    forblockend(FALSE);
    if (tests && (keep || (chklayout && !checked))) {
        callends(keep, checked);
        tests = checked = FALSE;
    }
    if (checked)
        tokejsr(tests || errscope_tests((UWORD)procnum) ? recret : gosubret);
    else if (chklayout) {
        pokel(0x296f0004UL);            /* move.l 4(sp),-4(a4) */
        pokewd(0xfffc);
        pokewd(0x2e9f);                 /* move.l (sp)+,(sp) */
    }
    if (tests && !checked) {
        ULONG drop = tokeaddr(recdrop);

        pokewd(0xbfed);                 /* cmpa.l GTOPP(a5),a7 */
        pokewd(REC_GTOPP);
        pokewd(0x6402);                 /* bcc.s behind the rts */
        normret();
        pokewd(0x4ef9);                 /* jmp recdrop */
        addoff();
        pokel(drop);
    } else
        normret();
}

/* blitz2.s:13483 normret - a normal return */
static void normret(void)
{
    pokewd(0x4e75);
}

/* ================================================= Statement / Function */

/* blitz2.s:13494 dostate */
void dostate(UWORD c)
{
    if (c == TOK_RETURN) {
        stateret(c);
        return;
    }
    dofunc2(-1, c);         /* statement flag */
}

/* blitz2.s:13498 dofunc */
void dofunc(UWORD c)
{
    UWORD mode;

    if (c == TOK_RETURN) {
        funcret(c);
        return;
    }
    bakup();
    mode = sizespec2();
    c = getchar3();
    dofunc2(mode, c);       /* falls through into dofunc2 */
}

/* blitz2.s:13504 dofunc2 - do some checking..... mode = procmode value (asm d1)
   (-1 statement, else the function's type) */
static void dofunc2(WORD mode, UWORD c)
{
    UWORD namelen;          /* asm d2 after getvname */
    struct node *last;
    struct proc *p;
    struct var *v;
    struct type *t;
    UBYTE *types;
    UWORD npars, nstrs, partype, len, i;
    UWORD *st;

    (void)c;
    errchx();
    if (inerr)                  /* Fixed (#1479): in a SetErr as in every other block */
        errerr7();
    prolineat = linenumat;
    procnum2++;
    procnum = procnum2;
    procmode = mode;
    errscope_proc((UWORD)procnum);      /* not in blitz2.s (change defer-block-heads) */
    /* DIFF (#1439, #1440): with runtime error checking the long at -4(a4)
       is the head of the list of active Gosubs and the one at -8(a4) the
       head of the list of open For loops, so every
       procedure has a frame */
    locvaroff = (chklayout ? -8 : 0) - dblkframe();    /* #1477: its Defer block */
    len = makename2(&c);
    if (c != '{')
        syntaxerr();
    memlibstat = memlib->flags;
    memlib->flags &= ~LIBF_USED;
    pokewd(0x4ef9);         /* make a jump around the proc */
    addoff();
    pokel(0x4ef9);          /* asm: d1 = $4ef9 - patched in endstate */
    if (findproc(len, &last))
        dupprocerr();
    p = (struct proc *)addhere(last, NAMEOFF_PROC, len);
    p->pc = pc;             /* new! */
    thisproc = p;
    pokecode2(nops8, nopsf);
    proctraps = debugga != 0;
    if (proctraps) {
        maketrap(4);
        proclocals = pc;
        pokel(0x4e44);      /* asm: d1 from maketrap - filled by droplocals */
        pokel(0x4e44);
    }
    types = p->params;
    p->rettype = (BYTE)procmode;            /* move.b procmode+1,5(a2) */
    npars = 0;
    nstrs = 0;
    c = getchar3();
    if (c != '}') {
        for (;;) {
            c = getvname(c, &namelen);
            v = fetchvar(namelen, &t, &c);
            if (t->u.code == T_STRING) {
                UWORD *sb = (UWORD *)stbuff;
                sb[nstrs * 2] = npars;
                sb[nstrs * 2 + 1] = v->offset;
                nstrs++;
                partype = T_STRING;
            } else {
                UWORD op = 0x2940;          /* move.l dN,x(a4) */
                partype = T_LONG;
                if (!(flagmask & 1)) {
                    if (t->u.code >= 256)
                        illprocperr();
                    partype = TYPE_CODE(t);
                    if (partype == 2)
                        op |= 0x1000;       /* move.w */
                    else if (partype < 2)
                        op ^= 0x3000;       /* move.b */
                }
                op |= npars;
                pokewd(op);
                pokewd(v->offset);
            }
            npars++;
            if (npars >= 7)
                toovarerr();
            *types++ = partype;
            if (c != ',')
                break;
            c = getchar3();
        }
        if (c != '}')
            syntaxerr();
    }
    p = thisproc;
    p->nparams = npars | (nstrs << 4);
    /* do all the string things */
    st = (UWORD *)stbuff;
    for (i = nstrs; i-- > 0;) {
        funcst[1] = i * 4 + 8;
        pokel(tl(funcst));
        pokewd(*st++ | movedna3[0]);
        least[1] = *st++;
        pokel(tl(least));
        tokejsr(lastring);
    }
    dblkenter();                       /* #1477: not in blitz2.s */
    getchar3();
}

/* blitz2.s:13623 linkput - poke link a4,#n + jsr clrloc at a0 */
static void linkput(ULONG at)
{
    ULONG save;

    if (nomemleft)
        return;
    save = pc;
    pc = at;
    pokel(tl(linka4));
    tokejsr2(clrloc);
    pc = save;
}

/* blitz2.s:13636 procfixer - fix up procs! (rewrites the 16 nop bytes) */
static void procfixer(void)
{
    struct proc *p = thisproc;
    ULONG at = p->pc;       /* pc of proc */
    UWORD statics;

    if (p->linksize) {
        linka4[1] = p->linksize;
        if (p->nstatics == 0) {
            /* link only */
            at += 6;
            p->pc = at;
            linkput(at);
            return;
        }
        /* link and jsr */
        linkput(at);
        at += 10;
        p = thisproc;
    } else if (p->nstatics == 0) {
        p->pc = at + 16;
        return;
    }
    /* .cont */
    if (!nomemleft) {
        ULONG save = pc;
        pc = at;
        pokewd(0x4eb9);     /* jsr */
        addoff();
        pokel(0x4eb9);      /* asm: d1 - overwritten right below */
        L_(pc - 4) = save;
        pc = save;
    }
    /* .contskip */
    statics = p->nstatics;
    if (statics & 0x8000) {
        tokejsr2(newmem);
        p = thisproc;
        statics = p->nstatics & 32767;
    }
    if (statics) {
        /* allocate statics! */
        UWORD n = p->nparams & 15;
        if (n >= 5)
            pokewd(0x2f04);             /* move.l d4,-(a7) */
        datastart(locdatast, statics);
        tokejsr2(localstat);
        if (n >= 5)
            pokewd(0x281f);             /* move.l (a7)+,d4 */
    }
    pokewd(0x4e75);
}

/* blitz2.s:14001 endstate - End Statement / End Function */
static void endstate(void)
{
    struct addrnode *pend;
    struct proc *p;
    ULONG tab, save;
    UWORD statics, n;

    /* first, fill in any FUNCTION RETURN type shit..... */
    if (procmode == 0)
        badpenderr();
    if (!nomemleft)
        for (pend = firstpend; pend; pend = pend->next)
            L_(pend->addr) = pc;
    dblkleave();                       /* #1477: not in blitz2.s */
    if (proctraps)
        maketrap(5);
    statics = calcstatic2(firstlocal, &tab);
    p = thisproc;
    p->nstatics = statics;
    locdatast = tab;
    /* BUG(orig) (#1467): the procedure gets a memory list of its own only if
       memlib was marked while it was compiled.  A Dim calls arrayslib, and
       uselib marks the libraries that one needs only at its first use: from
       the second procedure with a Dim on the array goes into the caller's
       list and is not freed here (test compiler-local-array-leak) */
    if ((WORD)memlib->flags < 0) {
        p->nstatics |= 0x8000;          /* bset #7,8(a0) */
        tokejsr2(freelast);
    } else
        memlib->flags = memlibstat;
    p = thisproc;
    save = p->pc;
    p->linksize = locvaroff & ~3;
    errscope_setframe((UWORD)-p->linksize - dblkframe());  /* #1477 */
    if (p->rettype == T_STRING)
        pokewd(getstlen[0]);    /* the length of End Function / Function
                                   Return (Fixed (#940): only those end a
                                   Function) */
    if (p->linksize) {
        uselib(64635);
        pokewd(unlinka4[0]);
    }
    /* fix the stacked string lengths! */
    p = thisproc;
    n = (UWORD)((p->nparams >> 4) << 2);      /* 4 per string parameter */
    if (n) {
        if (n == 4)
            pokewd(fix1[0]);
        else {
            UWORD size = n;
            moverts[1] = size;
            pokel(tl(moverts));
            if (size <= 8)
                pokewd(((size & 7) << 9) | fixq[0]);
            else {
                fixstack[1] = size;
                pokel(tl(fixstack));
            }
        }
    }
    normret();
    /* put in the setup stuff here! */
    procfixer();
    if (!nomemleft)
        L_(save - 4) = pc;              /* the jmp around the proc */
    procmode = 0;
    thisproc = NULL;
    procnum = 0;
    errscope_endproc();     /* not in blitz2.s (change defer-block-heads) */
    droplocals();
    freepends();
    getchar3();
}

/* blitz2.s:14104 droplocals */
void droplocals(void)
{
    struct alllocal *al = doallocmem(12, MEMF_PUBLIC);
    struct var *locals, *globs;

    if (!al) {
        /* Fixed (#369): out of memory.  The lists are freed here, so that
           err, which calls droplocals too, finds none and does not come
           back (the error of an err that called droplocals becomes out of
           memory) */
        freevars(firstlocal);
        freevars(firstglob);
        firstlocal = NULL;
        firstglob = NULL;
        nomemerr();
    }
    al->next = alllocals;
    alllocals = al;
    locals = firstlocal;
    firstlocal = NULL;
    al->locals = locals;
    globs = firstglob;
    firstglob = NULL;
    al->globs = globs;
    if (proctraps && !nomemleft) {
        L_(proclocals) = (ULONG)locals;
        L_(proclocals + 4) = (ULONG)globs;
    }
    proctraps = FALSE;
}

/* ============================================================== misc */

/* blitz2.s:13715 domwait */
void domwait(UWORD c)
{
    (void)c;
    pokecode(mwait, mwaitf);
}

/* blitz2.s:13975 dostop */
void dostop(UWORD c)
{
    (void)c;
    if (dirmode)
        baddirerr();
    if (!debugga)
        badstoperr();
    tokejsr(0xd501);
}

/* blitz2.s:13983 docont - cont not currently supported! */
void docont(UWORD c)
{
    (void)c;
    badconterr();
}

/* ============================================================= NewType */

/* blitz2.s:13719 donewtype */
void donewtype(UWORD c)
{
    struct node *last;
    struct type *t;
    UWORD len;

    if (c != '.')
        syntaxerr();
    len = makename(&c);
    if (!len)
        laberr();
    t = findtype((struct node *)&alltypes, len, &last);
    if (t) {
        if (t->u.code != TYPE_FORWARD)
            typeerr();
    } else
        t = (struct type *)addhere(last, NAMEOFF_TYPE, len);
    t->u.code = 0;
    thistype = t;
    prevtype = NULL;
    typelen = 0;
    linemode = 0;
    c = reget();
    if (!eos(c))
        typemode(c);
}

/* Fixed (#974): not in blitz2.s - the by-value fields of a type whose size
   is not known yet.  A field of a type that so far only a pointer field
   named (TYPE_FORWARD), or of a type that has such a field itself (by
   value, also over several types), is laid out with the size 0 and
   recorded here; its type (the owner) is incomplete from that field on.
   When the field's type is complete (its End NEWTYPE, or its own last
   such field resolved), the owner is laid out again with typemode's
   rules, and so on for the types that contain the owner.  struct type is
   not changed: residents store it.  Until then a use of the owner's size
   or of the offset of a field behind the recorded one is "Type not yet
   defined"; at the end of the pass a field left here is "Type Not Found"
   (pointchk). */
struct fwdfield {
    struct fwdfield *next;
    struct type *owner;     /* the type that has the field */
    struct var *field;
    struct type *dep;       /* the field's type: forward or incomplete */
    WORD line;              /* linenumat of the field */
};
static struct fwdfield *fwdfields;

/* the type has a by-value field whose size is not known yet */
static BOOL haspending(const struct type *t)
{
    const struct fwdfield *e;

    for (e = fwdfields; e; e = e->next)
        if (e->owner == t)
            return TRUE;
    return FALSE;
}

/* the size of the type is not final yet: forward or incomplete */
static BOOL notfinal(const struct type *t)
{
    return t->u.code == TYPE_FORWARD || haspending(t);
}

/* the type contains `to` by value over recorded fields */
static BOOL reaches(const struct type *from, const struct type *to)
{
    const struct fwdfield *e;

    if (from == to)
        return TRUE;
    for (e = fwdfields; e; e = e->next)
        if (e->owner == from && reaches(e->dep, to))
            return TRUE;
    return FALSE;
}

/* lay the fields of t out again, as typemode does */
static void relayout(struct type *t)
{
    struct var *f;
    ULONG len = 0, size;

    for (f = t->u.fields; f; f = f->next) {
        if (f->type != &bytetype)
            len = (len + 1) & ~1UL;
        size = (f->flags & 1) ? 4 : (UWORD)f->type->size;
        if (f->flags & 2)
            size = (ULONG)(UWORD)f->ndims * (UWORD)size;
        f->offset = len;
        len += size;
        if (len >= 32768)
            toolongerr();
    }
    t->size = (len + 1) & ~1UL;
}

/* t is complete: lay out again every type waiting for it */
static void fwdcomplete(struct type *t)
{
    struct fwdfield **pp = &fwdfields, *e;
    struct type *owner;

    while ((e = *pp)) {
        if (e->dep != t) {
            pp = &e->next;
            continue;
        }
        owner = e->owner;
        *pp = e->next;
        FreeMem(e, sizeof *e);
        if (!haspending(owner)) {
            relayout(owner);
            fwdcomplete(owner);
            pp = &fwdfields;            /* the list has changed */
        }
    }
}

void chktypesize(const struct type *t)
{
    if (notfinal(t))
        notdeferr();
}

void chkfieldoffset(const struct type *t, const struct var *f)
{
    const struct var *g;
    const struct fwdfield *e;

    if (!haspending(t))
        return;
    for (g = t->u.fields; g != f; g = g->next)
        for (e = fwdfields; e; e = e->next)
            if (e->field == g)
                notdeferr();
}

void fwdfieldchk(void)
{
    struct fwdfield *e, *at = fwdfields;

    if (!at)
        return;
    for (e = fwdfields; e; e = e->next) {
        if (e->dep->u.code == TYPE_FORWARD) {
            at = e;
            break;
        }
    }
    linenumat = at->line;
    notypeerr();
}

void freefwdfields(void)
{
    struct fwdfield *e = fwdfields, *dead;

    fwdfields = NULL;
    while (e) {
        dead = e;
        e = e->next;
        FreeMem(dead, sizeof *dead);
    }
}

/* blitz2.s:13740 typemode - one field of a NewType */
void typemode(UWORD c)
{
    struct node *last;
    struct var *f;
    struct type *ftype;
    UWORD flags, len;
    ULONG size, offset;
    BOOL pending;

    if (c == TOK_END) {
        doend2();
        return;
    }
    bakup();
    flags = 0;              /* not pointer */
    if (c == '*') {
        flags = 1;
        getchar3();
    } else if (c == '@') {
        flags = 5;
        getchar3();
    }
    flagmask = flags;
    len = makename(&c);
    if (!len)
        syntaxerr();
    if (findvar((struct node *)&thistype->u.fields, len, &last))
        dupofferr();
    f = (struct var *)addhere(last, NAMEOFF_VAR, len);
    c = reget();
    /* .skip2 */
    if (c == '.') {
        len = makename(&c);
        if (!len)
            syntaxerr();
        ftype = findtype((struct node *)&alltypes, len, &last);
        if (!ftype) {
            if (!(flagmask & 1))
                notypeerr();
            /* pointer type, gotta do something tricky! */
            ftype = (struct type *)addhere(last, NAMEOFF_TYPE, len);
            c = reget();
            ftype->size = linenumat;
            ftype->u.code = TYPE_FORWARD; /* set to pointer crap */
        }
        if (ftype != &bytetype)
            typelen = (typelen + 1) & ~1;
    } else if (c == '$') {
        ftype = &stringtype;
        c = getchar3();
        typelen = (typelen + 1) & ~1;
    } else {
        ftype = prevtype;
        if (!ftype)
            notypeerr();
        if (ftype != &bytetype)
            typelen = (typelen + 1) & ~1;
    }
    /* Fixed (#973): a field of the type being defined, not a pointer
       (x.a, or an untyped field behind *nxt.a), took the type's size
       before End NEWTYPE sets it - whatever the node's memory held.  A
       type cannot contain itself: "Illegal Type". */
    if (ftype == thistype && !(flagmask & 1))
        illtypeerr();
    /* Fixed (#974): a field of a type that so far only a pointer field
       named (TYPE_FORWARD, its size holds linenumat, the line of that
       pointer field), not a pointer itself (x.c, or an untyped field
       behind *p.c), took that line number as its size; the type defined
       later with NEWTYPE .c did not change it (pointchk only refused a
       type never defined).  Now it is recorded (fwdfields) and laid out
       when its type is complete; a type that would contain itself that
       way is "Illegal Type". */
    pending = FALSE;
    if (!(flagmask & 1) && notfinal(ftype)) {
        struct fwdfield *e, **pp;

        if (reaches(ftype, thistype))
            illtypeerr();
        e = doallocerr(sizeof *e, MEMF_PUBLIC);
        e->next = NULL;
        e->owner = thistype;
        e->field = f;
        e->dep = ftype;
        e->line = linenumat;
        for (pp = &fwdfields; *pp; pp = &(*pp)->next)
            ;
        *pp = e;
        pending = TRUE;
    }
    /* .byte */
    size = (UWORD)ftype->size;
    if (pending)
        size = 0;
    prevtype = ftype;
    f->type = ftype;
    offset = typelen;
    f->offset = offset;
    if (flagmask & 1)
        size = 4;
    if (c == '[') {
        /* get constant value! */
        /* blitz2.s:13811 tests d6 (fpconerr) after the evaluation; dead in the
           original, which refuses a literal with a point before.  A whole value
           with a point is taken, as by every constant evaluation (#1355). */
        ULONG count = evalconst2(&c);
        if (c != ']')
            syntaxerr();
        getchar3();
        /* Fixed (#1084): the count is stored as a word (ndims, the
           bound of the index check; relayout sizes the field from it
           again) and multiplied as one (MULU): the original took a
           count of 65536 or more, and a negative one, modulo 65536, and
           a.b[65540] or a.b[-65532] passed the "Type too Big" check
           below as a field of 4 bytes.  Such a count is "Type too Big"
           now, before it is stored; every other count is unchanged
           (tests compiler-newtype-field-count-word,
           compiler-newtype-field-count-negative) */
        if (count >= 65536)
            toolongerr();
        f->ndims = count;
        size = (ULONG)(UWORD)count * (UWORD)size; /* mulu d1,d3 */
        flagmask |= 2;
    }
    offset += size;
    if (offset >= 32768)
        toolongerr();
    f->flags = flagmask;
    typelen = offset;
}

/* ============================================================ End If */

/* blitz2.s:13830 doendif3 */
static struct ifnode *doendif3(UWORD kind)
{
    struct ifnode *node = firstif;

    if (!node)
        noiferr();
    if ((node->kind & 255) != kind)
        badenderr();
    doendif2(node, kind);
    return node;
}

/* blitz2.s:13837 doendif2 */
void doendif2(struct ifnode *node, UWORD kind)
{
    ULONG dist;

    if (kind == 1) {
        /* put in while bra */
        ULONG at;
        passends(&node->scope);                /* #1475 */
        pokewd(0x6000);
        at = pc;
        /* Fixed (#1365): the original wrote the branch back without a range
           check; only the branch forward (dist below) was compared with
           32768.  The branch back is longer by the code of the condition, so
           a While block whose forward branch just fit got a positive word
           here and Wend jumped about 32 KB forward; the distance back is
           compared too, with the message of the forward check. */
        if ((LONG)(node->startpc - at) < -32768)
            bigiferr();
        pokewd(node->startpc - at);
    }
    dist = pc - node->brapc + 2;
    if (dist >= 32768)
        bigiferr();
    if (!nomemleft)
        W_(node->brapc - 2) = dist;
}

/* blitz2.s:13860 dowend */
void dowend(UWORD c)
{
    (void)c;
    bakup();
    dowend2();
}

/* blitz2.s:13861 dowend2 */
static void dowend2(void)
{
    doendif(1);
}

/* blitz2.s:13863 mydoendif2 */
void mydoendif2(UWORD c)
{
    (void)c;
    bakup();
    mydoendif();
}

/* blitz2.s:13864 mydoendif */
static void mydoendif(void)
{
    doendif(0);
}

/* blitz2.s:13865 doendif */
static void doendif(UWORD kind)
{
    freetheifz(doendif3(kind));
    getchar3();
}

/* blitz2.s:13869 freetheifz */
void freetheifz(struct ifnode *node)
{
    forblockend(TRUE);
    if (node->scope.kind != SCOPE_WHILE)    /* its passes have ended them (passends) */
        scopeclear(&node->scope);   /* its handlers (change seterr-scope) */
    errscope_close(&node->scope);
    firstif = node->next;
    FreeMem(node, sizeof(struct ifnode));
}

/* ================================================================ End */

/* blitz2.s:13875 doend2 */
static void doend2(void)
{
    doend(getchar3());
}

/* blitz2.s:13876 doend */
void doend(UWORD c)
{
    if (eos(c)) {
        /* .done */
        if (dirmode)
            baddirerr();
        forblockend(FALSE);
        rundefers();
        tokejsr(endjmp);
        return;
    }
    do {
        doend3(c);
        c = reget();
    } while (!eos(c));
}

/* blitz2.s:13882 doend .doend3 */
static void doend3(UWORD c)
{
    if (c == TOK_NEWTYPE) {             /* End NewType */
        if (linemode)
            modeerr();
        typelen = (typelen + 1) & ~1;
        thistype->size = typelen;
        /* Fixed (#974): the types waiting for this one are laid out */
        if (!haspending(thistype))
            fwdcomplete(thistype);
        linemode = -1;
        getchar3();
        return;
    }
    if (c == TOK_IF) {                  /* End If */
        mydoendif();
        return;
    }
    if (c == TOK_WHILE) {               /* End While */
        dowend2();
        return;
    }
    /* Fixed (#940): blitz2.s does not check End Statement / End Function
       against the open procedure (procmode): a string Function ended with
       End Statement popped its return address as the length.  The End of
       the other kind is "Illegal End Procedure", as outside a procedure. */
    if (c == TOK_STATEMENT) {           /* End Statement */
        if (procmode > 0)               /* inside a Function */
            badpenderr();
        endstate();
        return;
    }
    if (c == TOK_FUNCTION) {            /* End Function */
        if (procmode <= 0)              /* a Statement or no procedure */
            badpenderr();
        /* Fixed (#1240): blitz2.s writes only the length 0 of a string
           Function, no string, while the caller (procresult) takes back
           the 0 that Function Return leaves behind its string: a3 ended
           one byte in front of the string base.  The empty string's 0 at
           the string base, so the caller's subq #1,a3 lands on it. */
        if (thisproc->rettype == T_STRING) {
            pokecode(geta3, geta3f);    /* move.l base,a3 */
            pokewd(0x421b);             /* clr.b (a3)+ */
        }
        pokewd(0x7000);                 /* moveq #0,d0 */
        if (thisproc->rettype == T_STRING)
            pokewd(putstlen[0]);
        endstate();
        return;
    }
    if (c == TOK_SETINT) {              /* End SetInt */
        if (procmode)
            interr3();
        if (chklayout) {                /* DIFF (#1438): as setint2 */
            maketrap(3);
            if (!nomemleft) {
                L_(intcleanat) = pc;
                tokejsr(gouse);         /* for runerrlib stack chex */
            }
        }
        if (intstring == 0)
            interr();
        if (intstring < 0) {
            pokewd(intlevel | 0x7200);  /* moveq #level,d1 */
            tokejsr(oldint);
            intlevel = 0;
        }
        intstring = 0;
        errscope_endsetint();           /* not in blitz2.s (change defer-block-heads) */
        /* the routine's root frame (setint2).  Not UNLK: a4 can be that of
           a procedure when the debugger skips the rest of the routine */
        if (chklayout && errscope_defers()) {
            tokejsr(recback);           /* #1477: setint2 */
            pokel(0x4fef0010UL);        /* lea 16(a7),a7 */
        } else if (chklayout)
            pokel(0x4fef000cUL);        /* lea 12(a7),a7 */
        pokel(tl(intfin));
        pokel(0x70004e75);
        if (!nomemleft)
            L_(intjmpat) = pc;
        getchar3();
        return;
    }
    if (c == TOK_SELECT) {              /* end select? */
        doendsel(c);
        return;
    }
    if (c == TOK_SETERR) {              /* End SetErr */
        doendseterr(c);
        return;
    }
    syntaxerr();
}

/* blitz2.s:13988 freefors */
void freefors(void)
{
    struct fornode *f = firstfor, *dead;

    firstfor = NULL;
    while (f) {
        dead = f;
        f = dead->next;
        FreeMem(dead, dead->len);
    }
}

/* ========================================================== For / Next */

/* the node of the block s */
#define SCOPENODE(s, node) ((struct node *)((UBYTE *)(s) - offsetof(struct node, scope)))

struct fornode *fornodeof(struct scope *s)
{
    return SCOPENODE(s, fornode);
}

/* the number of open blocks: If, While, Repeat, Select and SetErr */
static UWORD fordepth(void)
{
    const struct scope *s;
    UWORD n = inerr != 0;

    for (s = errscope.open; s; s = s->outer)
        if (s->kind != SCOPE_FOR)
            n++;
    return n;
}

/* no asm counterpart (Fixed (#1451, #1453)): the block a Pop For, Pop Select
   ... removes, marked as removed: the innermost open one of its kind without
   the mark, so that several Pop For in a row remove the loops from the
   inside out; NULL: none left.  The original took the innermost loop each
   time.  scopepop finds it, scopepopped marks it, when its handlers have
   been removed (stmts.c scopeclear).  The mark holds the depth of the
   block it is set in, for forblockend */
struct scope *scopepop(UBYTE kind)
{
    struct scope *s;

    for (s = errscope.open; s && (s->kind != kind || s->popped); s = s->outer)
        ;
    return s;
}

void scopepopped(struct scope *s)
{
    errscope_event('P', s->number, errscope_removal(s));
    s->popped = fordepth() + 1;
}

struct fornode *forpopped(void)
{
    struct scope *s = scopepop(SCOPE_FOR);
    struct fornode *f;

    if (!s)
        return NULL;
    f = SCOPENODE(s, fornode);
    f->popline = host_place(linenumat);
    return f;
}

struct selnode *selpopped(void)
{
    struct scope *s = scopepop(SCOPE_SELECT);

    return s ? SCOPENODE(s, selnode) : NULL;
}

/* no asm counterpart (change seterr-scope): the bytes of the block s on the
   stack here: a loop's values and with runtime error checking its entry, a
   Select's value in front of its first Case (errscope.h) */
uint16_t errscope_bytes(const struct scope *s)
{
    if (s->kind == SCOPE_FOR)
        return forsize(SCOPENODE(s, fornode)) + (chklayout ? 4 : 0);
    if (s->kind == SCOPE_SELECT) {
        const struct selnode *n = SCOPENODE(s, selnode);

        if (n->type == T_STRING)
            return n->state < SEL_BODY ? 4 : 0;
        if (n->state == SEL_PUSHED)
            return n->type == T_SELWIDE ? 8 : 4;
    }
    return 0;
}

/* no asm counterpart (#1451, #1453): the loops removed by a Pop For and the
   Selects removed by a Pop Select of the innermost open block count as open
   again: the block or its branch ends here (stays: the program goes on
   behind the Pop For, the warning popforstay, once per line), or an
   unconditional Goto, Return or End stands here */
void forblockend(BOOL stays)
{
    struct scope *s;
    WORD line = -1;
    UWORD n;

    if (!stays)
        errscope_jump();
    if (!errscope.open)
        return;
    n = fordepth() + 1;
    for (s = errscope.open; s; s = s->outer)
        if (s->popped >= n) {
            s->popped = 0;
            if (stays && s->kind == SCOPE_FOR && SCOPENODE(s, fornode)->popline != line) {
                line = SCOPENODE(s, fornode)->popline;
                forfound(W_POPFORSTAY, line, TRUE);
            }
        }
}

/* The jumps out of and into For loops (#1440, no asm counterpart;
   docs/blitz2/for-loops.md).  The Fors of the source are numbered.  A loop
   that is open now was open at an earlier place exactly when its For stands
   in front of that place, so the number of the last For there and the depth
   say how many loops end and begin between the two: a jump is judged where
   the later of it and its label stands, without the closed loops.

   A place: bits 16-31 the number of the last For, 8-15 the depth (counted
   up to 127), 1-7 how many loops, from the inside, a Goto from there leaves
   at least to leave one that no Pop For has removed and that has something
   on the stack (0: none does), bit 0 set.  1: outside every loop, at the
   start of the source. */
UWORD fornumber;
#define PLACE_NONE      1UL
#define PLACE_NUMBER(p) ((UWORD)((p) >> 16))
#define PLACE_DEPTH(p)  ((WORD)(((p) >> 8) & 127))
#define PLACE_LEAVE(p)  ((WORD)(((p) >> 1) & 127))

/* what else a jump can give than a warning (latemsg.what) */
#define JUMP_BETWEEN    32      /* forjumperr */
#define JUMP_DEPTHS     33      /* ongodeptherr */
#define JUMP_LEFT       34      /* W_FORLEAVE in a program with a SetErr that counts or a Defer */

static ULONG forplace(void)
{
    const struct fornode *f;
    UWORD depth = 0, leave = 0;

    for (f = firstfor; f && depth < 127; f = f->next) {
        depth++;
        if (!leave && !f->scope.popped && (chklayout || (f->flags & (FORF_ADDR | FORF_END | FORF_STEP))))
            leave = depth;
    }
    return ((ULONG)fornumber << 16) | (depth << 8) | (leave << 1) | 1;
}

/* a message given at the end of the pass, in the order of the lines */
static void latenote(UWORD what, WORD line, ULONG block)
{
    struct latemsg *m = doallocerr(sizeof *m, MEMF_PUBLIC), **at;

    for (at = &firstlate; *at && (*at)->line <= line; at = &(*at)->next)
        ;
    m->next = *at;
    *at = m;
    m->line = line;
    m->what = what;
    m->block = block;
}

/* no asm counterpart (#1466): a ClrErr in a block without a SetErr in front
   of it: the warning clrerrscope, unless one stands behind it in the block
   (clrerrknown, at a SetErr) */
void clrerrwarn(void)
{
    if (errscope_clrerr())
        latenote(W_CLRERRSCOPE, host_place(linenumat), errscope.open->number);
}

void clrerrknown(void)
{
    struct latemsg *m, **at = &firstlate;

    while ((m = *at) != NULL)
        if (errscope.open && m->what == W_CLRERRSCOPE && m->block == errscope.open->number) {
            *at = m->next;
            FreeMem(m, sizeof *m);
        } else
            at = &m->next;
}

/* an error or a warning of a jump or a Pop For in line line; late: it
   stands further up, so it is given at the end of the pass (forlate), in
   the order of the lines (line: of host_place) */
static void forfound(UWORD what, WORD line, BOOL late)
{
    if (late) {
        latenote(what, line, 0);
        return;
    }
    if (what == JUMP_BETWEEN)
        forjumperr();
    if (what == JUMP_DEPTHS)
        ongodeptherr();
    typewarn(what);
}

void forlate(void)
{
    const struct latemsg *m;

    for (m = firstlate; m; m = m->next)
        if (m->what == JUMP_LEFT) {
            if (errscope.any)
                latewarn(W_FORLEAVE, m->line);
        } else if (m->what >= JUMP_BETWEEN) {
            linenumat = m->line;
            forfound(m->what, 0, FALSE);
        } else
            latewarn(m->what, m->line);
    freejumps();
}

void freejumps(void)
{
    freeslist(&firstongo, sizeof(struct ongo));
    freeslist(&firstlate, sizeof(struct latemsg));
}

/* a jump between here and the earlier place then: forward from there, else
   back to it.  from: the place of the Goto (then, or of its On..Goto on).  left: a Goto that
   leaves a For without Pop For: one that has nothing on the stack is warned of too in a
   program with a SetErr that counts or a Defer, which is known at the end of the pass */
static void forjudge(ULONG then, ULONG from, struct ongo *on, WORD line, BOOL forward, BOOL left)
{
    const struct fornode *f;
    WORD ended = PLACE_DEPTH(then), begun = 0, leaves, enters, depth = ended;
    UWORD what = 0;

    for (f = firstfor; f; f = f->next)
        if (f->number <= PLACE_NUMBER(then))
            ended--;
        else
            begun++;
    leaves = forward ? ended : begun;
    enters = forward ? begun : ended;
    if (enters > 0)
        what = leaves > 0 ? JUMP_BETWEEN : W_FORENTER;
    else if (PLACE_LEAVE(from) && leaves >= PLACE_LEAVE(from))
        what = W_FORLEAVE;
    if (on) {
        if (forward)
            depth += begun - ended;
        if (on->depth < 0)
            on->depth = depth;
        else if (on->depth != depth)
            forfound(JUMP_DEPTHS, line, forward);
        if (what == on->given)
            return;             /* one warning for all its targets */
        if (what)
            on->given = what;
    }
    if (what)
        forfound(what, line, forward);
    if (left && what != W_FORLEAVE)
        latenote(JUMP_LEFT, forward ? line : host_place(linenumat), 0);
}

/* a new On..Goto */
static struct ongo *forongo(void)
{
    struct ongo *on = doallocerr(sizeof *on, MEMF_PUBLIC);

    on->next = firstongo;
    firstongo = on;
    on->place = forplace();
    on->depth = -1;
    on->given = 0;
    return on;
}

/* no asm counterpart (change seterr-scope): the reference of the Goto here
   to lab, a label further down, made a struct gotoref if the first pass has
   to judge the Goto at the label (errscope.h): PLACE_GOTO, else 0 */
static ULONG gotoref(struct label *lab, const struct errjump *jump)
{
    struct labref *r = lab->refs;
    struct gotoref *g;

    if (!errscope_judged())
        return 0;
    g = doallocerr(sizeof *g, MEMF_PUBLIC);
    g->r = *r;
    g->g = *jump;
    lab->refs = &g->r;
    FreeMem(r, sizeof *r);
    return PLACE_GOTO;
}

/* the reference is a struct gotoref */
static BOOL isgotoref(const struct labref *ref)
{
    return (ref->jump & (PLACE_GOTO | 1)) == (PLACE_GOTO | 1);
}

void freelabref(struct labref *ref)
{
    FreeMem(ref, isgotoref(ref) ? sizeof(struct gotoref) : sizeof(struct labref));
}

/* the Goto (on NULL) or On..Goto here to lab, behind makealab: judged now,
   or noted in the reference makealab has made, with g of a Goto */
static void forgoto(struct label *lab, struct ongo *on, const struct errjump *g, BOOL left)
{
    ULONG here = on ? on->place : forplace();

    if (!lab->pc) {
        if (!on)
            here |= gotoref(lab, g);       /* another node in lab->refs */
        lab->refs->jump = on ? (ULONG)on : here;
    } else
        forjudge(lab->refs ? lab->refs->jump : PLACE_NONE, here, on, linenumat, FALSE, left);
}

void forforward(const struct labref *ref, struct spot *label)
{
    struct ongo *on = ref->jump & 1 ? NULL : (struct ongo *)ref->jump;
    ULONG then = on ? on->place : ref->jump;

    BOOL left = FALSE;

    if (on || isgotoref(ref))
        left = errscope_forward(on ? &on->g : &((const struct gotoref *)ref)->g, label);
    forjudge(then, then, on, ref->line, TRUE, left);
}

void forlabel(struct label *l)
{
    struct labref *r;

    if (!firstfor)
        return;
    r = doallocerr(sizeof *r, MEMF_PUBLIC);
    r->next = NULL;
    r->jump = forplace();
    l->refs = r;
}

/* The code of a loop (#1440, no asm counterpart; docs/blitz2/for-loops.md):
   a constant end value and step
   are part of the instructions, a simple counter is addressed at a5 or a4;
   only the rest is on the stack (fornode.flags), pushed in the order
   address, end value, step.  The comparison stands behind the body and the
   addition, the For branches to it: the same code as in front of the body,
   one branch less per pass.  It finds what forload has loaded, at the For
   and in front of the addition: the counter's address in a2
   (FORF_ADDR), a Float counter in d0 and the FFP base in a6.  The
   comparisons are those of the original: no form may use the overflow of
   the addition, since a counter that passes its limit wraps and goes on.
   With runtime error checking the loop's entry in the list of open loops,
   the previous head of -8(a4), lies below these values (forentry). */

/* bytes of an end value or a step on the stack */
static UWORD forvalsize(const struct fornode *f)
{
    return f->vartype < T_LONG ? 2 : 4;
}

/* bytes the loop f has on the stack */
UWORD forsize(const struct fornode *f)
{
    UWORD n = 0;

    if (f->flags & FORF_ADDR)
        n += 4;
    if (f->flags & FORF_END)
        n += forvalsize(f);
    if (f->flags & FORF_STEP)
        n += forvalsize(f);
    return n;
}

/* no asm counterpart (#1440): the address of the entry of loop f in the list
   of open loops into a2, seen from a7 with d further bytes on top; returns
   FALSE when it is a7 itself, which stays there without code */
BOOL forentry(const struct fornode *f, UWORD d)
{
    d += forsize(f);
    if (d)
        pokel(0x45ef0000UL | d);        /* lea d(a7),a2 */
    return d != 0;
}

/* op d(a7), or op (a7) for d 0; op with (a7) as its source */
static void forsp(UWORD op, UWORD d)
{
    if (!d) {
        pokewd(op);
        return;
    }
    pokewd(op + 0x18);          /* (a7) 010 111 -> d(a7) 101 111 */
    pokewd(d);
}

/* op with the counter as its operand: d(a5), d(a4) or (a2); imm: the
   immediate operand in front of its displacement, immsize 0, 2 or 4 bytes */
static void forcounter(const struct fornode *f, UWORD op, ULONG imm, UWORD immsize)
{
    pokewd(op | (f->flags & FORF_ADDR ? 0x12 : f->flags & FORF_LOCAL ? 0x2c : 0x2d));
    if (immsize == 4)
        pokel(imm);
    else if (immsize)
        pokewd((UWORD)imm);
    if (!(f->flags & FORF_ADDR))
        pokewd(f->offset);
}

/* the size field (bits 6-7) of the counter's type */
static UWORD forsz(const struct fornode *f)
{
    return f->vartype == T_BYTE ? 0 : f->vartype == T_WORD ? 0x40 : 0x80;
}

/* the constant v as the counter's type holds it */
static LONG forsized(const struct fornode *f, ULONG v)
{
    return f->vartype == T_BYTE ? (BYTE)v : f->vartype == T_WORD ? (WORD)v : (LONG)v;
}

/* the counter into Dn, in its size */
static void forgetcounter(const struct fornode *f, UWORD n)
{
    UWORD op = f->vartype == T_BYTE ? 0x1000 : f->vartype == T_WORD ? 0x3000 : 0x2000;

    forcounter(f, op | (n << 9), 0, 0);
}

/* the constant v into Dn: moveq or move.l */
static void forconst(UWORD n, ULONG v)
{
    if ((LONG)v >= -128 && (LONG)v <= 127)
        pokewd(0x7000 | (n << 9) | (UBYTE)v);
    else {
        pokewd(0x203c | (n << 9));
        pokel(v);
    }
}

/* the end value into Dn, for a Byte its low byte */
static void forgetend(const struct fornode *f, UWORD n)
{
    if (f->flags & FORF_END)
        forsp((f->vartype < T_LONG ? 0x3017 : 0x2017) | (n << 9), f->flags & FORF_STEP ? forvalsize(f) : 0);
    else
        forconst(n, (ULONG)(f->vartype == T_FLOAT ? (LONG)f->end : forsized(f, f->end)));
}

/* what the comparison and the addition need, at the For and at Next */
static void forload(const struct fornode *f)
{
    if (f->flags & FORF_ADDR)
        forsp(0x2457, forsize(f) - 4);          /* move.l d(a7),a2 */
    if (f->vartype == T_FLOAT) {
        forgetcounter(f, 0);
        tokejsr(getffpbase);
    }
}

/* the step added to the counter in memory, behind forload */
static void foradd(const struct fornode *f)
{
    UWORD size = forsz(f);
    LONG v;

    if (f->vartype == T_FLOAT) {
        if (f->flags & FORF_STEP)
            forsp(0x2217, 0);                   /* move.l (a7),d1 */
        else
            forconst(1, f->step);
        pokel(0x4eaeffbeUL);                    /* jsr -66(a6): SPAdd */
        if (f->flags & FORF_ADDR)
            pokewd(0x2480);                     /* move.l d0,(a2) */
        else {
            pokewd(f->flags & FORF_LOCAL ? 0x2940 : 0x2b40);    /* move.l d0,d(a5) */
            pokewd(f->offset);
        }
        return;
    }
    if (f->flags & FORF_STEP) {
        forsp(f->vartype < T_LONG ? 0x3017 : 0x2017, 0);        /* move (a7),d0 */
        forcounter(f, 0xd100 | size, 0, 0);     /* add d0,counter */
        return;
    }
    v = forsized(f, f->step);
    if (size == 0x80 && !(v & 0xffff)) {
        /* a whole Quick: the high word alone changes */
        v >>= 16;
        size = 0x40;
    }
    if (!v)
        return;
    if (v >= 1 && v <= 8)
        forcounter(f, 0x5000 | size | (UWORD)((v & 7) << 9), 0, 0);     /* addq */
    else if (v >= -8 && v < 0)
        forcounter(f, 0x5100 | size | (UWORD)((-v & 7) << 9), 0, 0);    /* subq */
    else if (size == 0x80 && v >= -128 && v <= 127) {
        forconst(0, (ULONG)v);
        forcounter(f, 0xd180, 0, 0);            /* add.l d0,counter */
    } else                                      /* addi; of a Byte the low byte of a word */
        forcounter(f, 0x0600 | size, size ? (ULONG)v : (UBYTE)v, size == 0x80 ? 4 : 2);
}

/* the comparison, behind forload: returns the branch (ble.w or bge.w) that
   goes on with the loop.  A constant step fixes the direction, else its sign is
   tested: of a Byte or Word the sign of the word */
static UWORD forcompare(const struct fornode *f)
{
    UWORD size = forsz(f);
    BOOL down;
    LONG v;

    if (f->vartype == T_FLOAT) {
        forgetend(f, 1);
        if (f->flags & FORF_STEP) {
            pokel(0x4a2f0003UL);                /* tst.b 3(a7): the FFP sign */
            pokewd(0x6a02);                     /* bpl.s .up */
        }
        if ((f->flags & FORF_STEP) || (f->step & 0x80))
            pokewd(0xc141);                     /* exg d0,d1 */
        pokel(0x4eaeffd6UL);                    /* .up: jsr -42(a6): SPCmp */
        return 0x6f00;
    }
    if (f->flags & FORF_STEP) {
        forgetcounter(f, 0);
        forgetend(f, 1);
        pokewd(0x4a57);                         /* tst.w (a7) */
        pokewd(0x6a02);                         /* bpl.s .up */
        pokewd(0xc141);                         /* exg d0,d1 */
        pokewd(0xb001 | size);                  /* .up: cmp d1,d0 */
        return 0x6f00;
    }
    down = (LONG)f->step < 0;
    v = forsized(f, f->end);
    if ((f->flags & FORF_END) || (size == 0x80 && v && v >= -128 && v <= 127)) {
        forgetend(f, 0);
        forcounter(f, 0xb000 | size, 0, 0);     /* cmp counter,d0: end - counter */
        return down ? 0x6f00 : 0x6c00;
    }
    if (!v)
        forcounter(f, 0x4a00 | size, 0, 0);     /* tst counter */
    else                                        /* cmpi #end,counter */
        forcounter(f, 0x0c00 | size, size ? (ULONG)v : (UBYTE)v, size == 0x80 ? 4 : 2);
    return down ? 0x6c00 : 0x6f00;
}

/* the word displacement dist of a loop's branch at at */
static void fordist(ULONG at, LONG dist)
{
    if (dist >= 32768 || dist < -32768)
        bigforerr();
    if (!nomemleft)
        W_(at) = (UWORD)dist;
}

/* the value (the end or the step) of the For f evaluated: a constant into
   *k, its code taken back (evalctype, so the same in a pass without room
   for the code), else pushed and flag set.  A constant that does not fit
   the counter's type is computed at run time by the conversion, so it is
   pushed, but a whole number for a Byte, Word or Long counter: its low
   bits.  With overflow checking such a number is converted at run time as
   well, which raises "OverFlow Error" (overchk; its call cannot be taken
   back).  Returns the next character. */
static UWORD forvalue(struct fornode *f, ULONG *k, UBYTE flag)
{
    ULONG s_pc = pc, s_bigpc = bigpc;
    WORD s_nomemleft = nomemleft;
    UWORD t = f->vartype, c;

    c = eval(&t);
    t = f->vartype;
    if (evalconstas(t, k)) {
        pc = s_pc;
        bigpc = s_bigpc;
        nomemleft = s_nomemleft;
        return c;
    }
    pokewd(t < T_LONG ? pushd0wd[0] : pushd0l[0]);
    f->flags |= flag;
    return c;
}

/* blitz2.s:14130 donext */
void donext(UWORD c)
{
    if (dirmode)
        baddirerr();
    if (!firstfor)
        noforerr();
    c = reget();
    if (eos(c)) {
        donext2(firstfor);              /* .unknown */
        return;
    }
    /* here, we've got 'Next Var[,Var...]' */
    for (;;) {
        struct fornode *f;
        UWORD len;

        c = getvname(c, &len);
        f = firstfor;
        if ((UWORD)(f->len - (NAMEOFF_FOR + 1)) != len)
            noforerr();
        if (memcmp(namebuff, f->name, len))
            noforerr();
        donext2(f);
        c = reget();
        if (eos(c))
            return;
        if (c != ',')
            syntaxerr();
        c = getchar3();
    }
}

/* blitz2.s:14163 donext .unknown2 - close For node a2 (= firstfor).  Fixed
   (#1468): the SetErr handlers of the loop end with each pass, in front of all
   that Next does (#1475) */
static void donext2(struct fornode *f)
{
    UWORD op;
    LONG dist;

    passends(&f->scope);
    popnext(f, FALSE);      /* error checking for next. */
    forload(f);
    foradd(f);
    firstfor = f->next;
    fordist(f->brapc - 2, pc - f->brapc + 2);
    op = forcompare(f);
    dist = f->toppc - (pc + 2);
    if (dist >= -128)
        pokewd(op | (UBYTE)dist);       /* ble.s, back to the body */
    else {
        pokel((ULONG)op << 16);
        fordist(pc - 2, dist);
    }
    errscope_close(&f->scope);
    popnext3(f);            /* fix stack */
    FreeMem(f, f->len);
    reget();
}

/* blitz2.s:14228 dofor - For var = START To FINISH [Step INCREMENT] */
void dofor(UWORD c)
{
    struct node *last;
    struct fornode *f;
    UWORD vartype, namelen; /* namelen: asm global fortemp (14226) */
    WORD offset;

    if (dirmode)
        baddirerr();
    forlineat = linenumat;
    /* new stuff! */
    letstart = (ULONG)srcptr;
    c = getvname(c, &namelen);
    if (findfor(namelen, &last))
        fornexterr();
    f = (struct fornode *)addhere2((struct node *)&firstfor, NAMEOFF_FOR,
                                   namelen);
    f->number = ++fornumber;
    errscope_open(&f->scope, SCOPE_FOR);
    c = reget();
    chkstak();
    c = dolet2(c, namelen, &vartype, &offset);
    if (c != TOK_TO)
        syntaxerr();
    if (commode)
        syntaxerr();
    if ((UBYTE)vartype >= 6)
        badforerr();
    if (varmode)
        f->flags |= FORF_LOCAL;
    f->offset = offset;
    if (chklayout)
        pokel(0x2f2cfff8UL);    /* move.l -8(a4),-(a7): the loop's entry */
    if (vartype & 0x8000) {
        pokewd(pushindex[0]);   /* index lea on stack */
        f->flags |= FORF_ADDR;
    }
    vartype &= 255;
    f->vartype = vartype;
    c = forvalue(f, &f->end, FORF_END);         /* get fin */
    if (c == TOK_STEP)
        forvalue(f, &f->step, FORF_STEP);       /* get step */
    else
        f->step = vartype < T_QUICK ? 1 : vartype == T_QUICK ? 0x10000 : 0x80000041;
    if (chklayout) {
        /* the entry becomes the newest one now: a runtime error in one of
           the values finds the list as it was before the For, and the
           debugger can run the statement again */
        if (forentry(f, 0))
            pokel(0x294afff8UL);        /* move.l a2,-8(a4) */
        else
            pokel(0x294ffff8UL);        /* move.l a7,-8(a4) */
    }
    /* to the comparison, which Next writes behind the body */
    forload(f);
    pokel(tl(thebra));
    f->brapc = pc;
    f->toppc = pc;
    reget();
}

/* ================================================================ Let */

/* blitz2.s:14338 dolet */
void dolet(UWORD c)
{
    UWORD namelen;          /* asm d2 after getvname */
    letstart = (ULONG)srcptr;
    c = getvname(c, &namelen);
    dolet2(c, namelen, NULL, NULL);
}

/* blitz2.s:14468 dolet2 .code - poke the store opcode for type vartype (asm d1, d2) */
static void letcode(UWORD opcode, UWORD vartype, WORD offset, UWORD *pcodd)
{
    if ((UBYTE)vartype == 1) {
        (*pcodd)++;
        opcode ^= 0x3000;
    } else {
        alignletpc(pcodd);
        if ((UBYTE)vartype < 3)
            opcode |= 0x1000;
    }
    pokewd(opcode);
    if (!(opcode & 0x80))
        pokewd(offset);
}

/* no asm counterpart: the code of the left side's address (calcvar's path,
   built in the unit u) written with the string base as it was where the
   unit was begun (sbasegot sb, sbgot sg: the statement's start, where
   the original compiled it); regat, varmode, evaldepth, sbasegot and
   sbgot stay as they are */
static void letaddr(struct stmtunit *u, WORD sb, WORD sg)
{
    UWORD r = regat, d = evaldepth;
    WORD m = varmode, b = sbasegot, g = sbgot;

    sbasegot = sb;
    sbgot = sg;
    unitwrite(u);
    regat = r;
    varmode = m;
    evaldepth = d;
    sbasegot = b;
    sbgot = g;
}

/* Fixed (#1213), no asm counterpart; replaces blitz2.s:14371 dolet2's
   moved0a3 before the address code - the code of a string's left side's
   address u (sb, sg: letaddr) written behind the right side's string,
   which starts at the string base, a3 behind it, its length on the
   stack.  An address whose code may use the string work area or a3
   (strwork) runs with the base moved behind the string (pusha3), so its
   strings and those of the Functions it calls start there; then the base
   is set back and a3 to the string's start for lastring (pulla3, geta3).
   Any other address code is written behind a3 set to the string's start
   (moved0a3), as in the original.  The original wrote moved0a3 in every
   case: the index's strings overwrote the right side's string, a
   Function with a local string left a3 elsewhere. */
static void letaddrstr(struct stmtunit *u, WORD sb, WORD sg)
{
    if (!u->strwork) {
        pokewd(moved0a3[0]);
        letaddr(u, sb, sg);
        return;
    }
    uselib(65235);
    pokecode(pusha3, pusha3f);
    letaddr(u, sb, sg);
    pokecode(pulla3, pulla3f);
    pokecode(geta3, geta3f);
}

/* blitz2.s:14340 dolet2
   Fixed (#1212): the left side's address (calcvar's path: an array
   index, regat 1) is built first, in reading order, and its code is
   written behind the right side's, where it runs, with lasta6 as the
   right side's code left it and the string base as it was at the
   statement's start (letaddr).  The original compiled it first and moved
   its code behind the right side (pushstart, pushdo, pushput,
   blitz2.s:11022-11057) with lasta6 as the left side's code left it: a
   library function in the index whose base is passed in a6 (Abs of a
   Word: ffplib's) made the right side's call of a function with the same
   base skip its load of a6, although the right side's code runs first
   (a(Abs(-j))=Abs(-5): a wrong value or a crash; test
   compiler-let-left-a6).
   Fixed (#1213): for a string, an address whose code may use the string
   work area runs with the string base behind the right side's finished
   string (letaddrstr).  In the original the string lay at the start of
   the work area when the address code ran (a3 at its start after
   moved0a3, its length on the stack); an index that uses the work area
   (a library function with a string argument, a string comparison, a
   Function that takes, builds or returns strings) started its own
   strings at the same place and overwrote it, and a Function with a
   local string left a3 elsewhere: the element got the right length with
   the wrong characters (blitz2.s:14358-14375, .nextcom; test
   compiler-let-left-string).
   Fixed (#1214, with #1212's unit): the right side of an assignment to a
   numeric element is compiled with the string state of the statement's
   start, not the index's.  In the original the numeric path (.notstring,
   blitz2.s:14397-14416) had no setsvars: when the index used the string
   work area the right side's first string did not load the string base
   (makesbase, blitz2.s:10305, emitted only move.l a3,-(a7)) and was built
   at whatever a3 held, overwriting that memory (after Read t$ the next
   Data item; test compiler-let-left-a3). */
UWORD dolet2(UWORD c, UWORD len, UWORD *type, WORD *offset)
{
    struct var *v;
    struct type *t;
    struct stmtunit left;   /* the left side's address */
    const struct exprnode *target;  /* its node, until the address is written */
    UWORD vartype, et;
    UWORD pcodd;            /* asm: global pcodd (14509), add 1 for bytes */
    WORD voff;
    WORD sb, sg;            /* the string base at the statement's start */

    regat = 1;              /* don't disturb this reg! */
    v = fetchvar(len, &t, &c);              /* var in a3, type in a2 */
    sb = sbasegot;
    sg = sbgot;
    unitbegin(&left);
    target = varparse(v, t, &c);            /* calcvar: get offset stuff */
    vartype = target->vtype;
    voff = target->off;
    unitbuilt(&left);
    regat = 0;
    commode = 0;
    pcodd = 0;
    if (c != '=')
        srcptr = (UBYTE *)letstart - 1;     /* move char to start of var name! */

    for (;;) {              /* .nextcom */
        ULONG svoff;
        WORD svmode;
        UWORD direct;       /* the routine for the target (strletdone) */

        if ((UBYTE)vartype == T_STRING) {
            /* string get! */
            svoff = lastoffset;
            svmode = varmode;
            stmtvars();     /* !@! setsvars, the left side's unit kept */
            et = T_STRING;
            /* OpenSpec change string-direct-paths (eval.h): the code of an
               index in the target's path would need the source's register */
            if (commode || (target->reg & (EXR_STRING | EXR_INDEX)) == EXR_STRING)
                strletarm(commode ? NULL : target);
            c = eval(&et);
            direct = strletdone();
            varmode = svmode;
            lastoffset = svoff;
            if (direct) {
                if (commode)
                    pokewd(pulla2[0]);
                else
                    letaddr(&left, sb, sg);
            } else if (commode) {
                pokewd(moved0a3[0]);
                pokecode(pulla2st, pulla2stf);
            } else
                letaddrstr(&left, sb, sg);
            if (!(vartype & 0x8000)) {
                leaa5d3a2[1] = voff;
                pokela5s(tl(leaa5d3a2));
            }
            /* BUG(orig) (#1455): a target through a pointer takes the memory list of
               the variable that holds the pointer (varmode): in a procedure
               a string of a global variable is freed from the local list,
               "Unable to Free Memory", when the new one does not fit (test
               compiler-ptr-string-list) */
            if (direct)
                tokejsr(varmode ? direct : direct + 1);
            else {
                uselib(65135);
                tokejsr(varmode ? lastring : lastring + 1);  /* +1: global allocmem */
            }
            /* Fixed (#39): the type returned stays the string type; the
               asm's `move varmode,d2` (14389) returned varmode (0 for a
               global, $ffff for a local), so `For a$=..` passed dofor's
               type check for a global a$ */
            if (c != ',')
                break;
            pokewd(addq4a2[0]);
        } else {
            UWORD opcode;

            if (vartype & 0x4000)           /* pointer, ignore! */
                vartype = (vartype & 0xff00) | 3;
            else if ((UBYTE)vartype == 0)
                noleterr();                 /* tried to assign a struct - later! */
            /* let's get what is to be assigned..... */
            svmode = varmode;
            svoff = lastoffset;
            et = vartype & 0xff;
            intrinsic_let();        /* no asm counterpart (eval.h) */
            c = eval(&et);
            lastoffset = svoff;
            if (!commode)
                letaddr(&left, sb, sg);
            varmode = svmode;
            opcode = 0x2b40;                /* move.l d0,x(a5) */
            if (varmode)
                opcode &= ~0x200;
            if (!(vartype & 0x8000)) {
                letcode(opcode, vartype, voff, &pcodd);
                break;
            }
            if (commode)
                pokewd(pulla2[0]);
            opcode = 0x2480;                /* move.l d0,(a2) */
            if (c != ',') {
                letcode(opcode, vartype, voff, &pcodd);
                break;
            }
            letcode(0x24c0, vartype, voff, &pcodd); /* move.l d0,(a2)+ */
        }
        /* .nextstr */
        {
            struct var *field;
            ULONG nt;

            if (!lastoffset)
                nocomerr();
            commode = -1;
            varcodelen = 0;
            pokewd(pusha2[0]);
            field = ((struct var *)lastoffset)->next;
            if (!field)
                comerr();                   /* comma past end of struct */
            lastoffset = (ULONG)field;
            if (field->flags & 2)
                nocomerr();                 /* can't use comma on multiple entries */
            nt = field->type->u.code;
            if (field->flags & 1) {         /* pointer */
                if (nt >= 256)
                    nt = 0;
                nt |= 0x4000;
            } else if (nt >= 256)
                nocomerr();                 /* or on structs */
            vartype = nt | 0x8000;
        }
    }
    if (type)
        *type = vartype;
    if (offset)
        *offset = voff;
    return c;
}

/* blitz2.s:14498 alignletpc */
static void alignletpc(UWORD *pcodd)
{
    if (*pcodd & 1) {
        *pcodd = 0;
        pokewd(add1a2[0]);
    }
}

/* ================================================================ Dim */

/* blitz2.s:14513 dodim - dim an array */
void dodim(UWORD c)
{
    regat++;                /* get things into d1 */
    uselib(65434);          /* arrays lib! */
    dodim2(c);
}

/* blitz2.s:14520 dodim2 */
static void dodim2(UWORD c)
{
    UWORD namelen;          /* asm d2 after getvname */
    struct var *v;
    struct type *t;
    UWORD listadd;          /* asm: global listadd (14510), 8 = Dim List */
    UWORD wantdims;         /* asm: high word of temp1 (15010) */

    for (;;) {
        listadd = 0;
        if (c == TOK_LIST) {
            listadd = 8;    /* it's a list */
            uselib(65530);  /* use memlib */
            c = getchar3();
        }
        nonew = 0;
        c = getvname(c, &namelen);
        if (!(flagmask & 2))
            syntaxerr();
        v = fetchvar(namelen, &t, &c);
        if (!added) {
            /* Here, an Array is being Re-Dimmed.
               BUG(orig) (#1458): in a procedure a local array's sizes
               land one long too low (dimwit counts locvaroff down before it
               stores one), over the variable below, and the index check
               keeps the old size (test compiler-redim-local-array).
               BUG(orig) (#1459): procmode, not varmode, chooses the
               base: a Shared array's sizes and pointer are stored relative
               to a4, over the procedure's return address or the caller's
               stack (test compiler-redim-shared-array) */
            wantdims = v->ndims;          /* move 8(a3),temp1: high word */
            if (procmode == 0) {
                WORD save = varoff;
                varoff = v->offset + 4;
                dimwit(v, t, listadd, wantdims);
                varoff = save;
            } else {
                WORD save = locvaroff;
                locvaroff = v->offset - 4;
                dimwit(v, t, listadd, wantdims);
                locvaroff = save;
            }
        } else {
            /* here, we are doing a brand new dim! */
            wantdims = 0xffff;            /* no care on # dims */
            if (listadd) {
                wantdims = 0x4000;        /* yes, we do care - must be 1 coz it's a list */
                v->flags |= 0x0100;     /* set to list type of array */
            }
            dimwit(v, t, listadd, wantdims);
        }
        c = getchar3();
        if (c != ',')
            return;
        c = getchar3();
    }
}

/* blitz2.s:14571 dimwit */
static void dimwit(struct var *v, struct type *vt, UWORD listadd,
                   UWORD wantdims)
{
    UWORD size, ndims, tok, t;
    UWORD c;

    nonew = -1;
    pokewd(beginarr[0]);
    pokewd(0);
    size = 4;
    if (!(flagmask & 1)) {
        chktypesize(vt);    /* Fixed (#974) */
        size = vt->size;
    }
    size += listadd;        /* size of one element. */
    pokewd(size);
    ndims = 0;              /* # dim's got (asm: temp2) */
    for (;;) {
        ndims++;
        t = T_LONG;         /* get word */
        c = eval(&t);
        if (debugga)
            tokejsr(arrchk);
        tokejsr(arrmult);
        if (procmode) {
            locvaroff -= 4;
            putarr[1] = locvaroff;
        } else {
            putarr[1] = varoff;
            varoff += 4;
        }
        pokela5d(tl(putarr));
        if (c == ',')
            continue;
        if (c != ')')
            syntaxerr();
        break;
    }
    if ((WORD)wantdims >= 0) {
        if (wantdims & 0x4000) {
            /* is it a list? */
            if (ndims != 1)
                redimerr();
            v->ndims = ndims;
        } else {
            if (wantdims != ndims)
                redimerr();
            /* writes the assembler's extension word into
               varoff/locvaroff (harmless: the caller restores it) */
            if (procmode)
                locvaroff = extraword;
            else
                varoff = extraword;
        }
    } else
        v->ndims = ndims;       /* set # dim's */
    /* .care */
    doarr[1] = v->offset;
    doarr[3] = putarr[1];
    pokel(tl(&doarr[0]));
    pokel(tl(&doarr[2]));
    tok = newarr;
    if (procmode)
        tok++;
    if (listadd) {
        pokewd(setles[0]);      /* move #x,d4 */
        pokewd(size);           /* asm: listsize (14511) */
        tok += 3;               /* for list Tokejsr */
    }
    tokejsr(tok);
}
