/*
 * compile.c - chunk 02, blitz2.s 1912-3290: main compiler functions.
 *
 * compile / dopass driver, cleanup, nextline + racing stripe, macro
 * expansion, the test for STOP, end of pass
 * checks, debugger trap records, statement dispatch (dostatement,
 * handle*), library statement calls (handlelib, dolibtoke, sizespec).
 * See notes/survey-02.md and compile.h for the control-flow contracts
 * (passjmp, dolineabort).
 */
#include "blitz2.h"
#include "exprtree.h"
#ifdef BLITZ2_SIZECHECK
#include "sizecheck.h"
#endif
#include <string.h>
#include <exec/tasks.h>
#include <exec/ports.h>
#include <proto/exec.h>

/* the asm reads `debugga` with move.b/tst.b (= the high byte, set by sne) */
#define DEBUGON ((debugga & 0xff00) != 0)

/* ================================================================ data */

/* blitz2.s:1913 funcs - marker label, no code */

UWORD smallpass = 0;            /* blitz2.s:1915 */
UWORD riteend = 0;              /* blitz2.s:2034 right end of include strip:
                                   the host's width (main.c setsource) */
/* Fixed (#980): bmapmul (blitz2.s:2032) and botline (2033) are gone:
   the progress event of the host (host_progress, b2host.h) */
WORD  macmask = 0;              /* blitz2.s:2036 */

jmp_buf *passjmp = NULL;        /* asm passstack/passnxt, see compile.h */
WORD dolineabort = 0;           /* asm addq #4,a7 into doline, see compile.h */

/* 2394-2451 the STOP requester, stopbit, stopit, clrreq: the host's (TED:
   programs/ted/src/compui/stopreq.c) */

/* the stop variable of the compile running, the host's (b2api.h); outside a
   compile and without one of the host's (NULL) nostop, always 0 */
static const WORD nostop = 0;
static const volatile WORD *stopvar = &nostop;

UWORD intsused = 0;             /* blitz2.s:2480 */

ULONG varsizeat = 0;            /* blitz2.s:2517 */
UWORD debugga = 0;              /* blitz2.s:2518 debugger enabled? */
BOOL chklayout = FALSE;         /* the layout of a checked program: compile.h */

/* blitz2.s:2683 eopcode: moveq #3,d0 / trap #0 (template, read as a long) */
UWORD eopcode[] = {
    0x7003,                     /* +0 moveq #3,d0 */
    0x4E40,                     /* +2 trap #0 */
};

ULONG endjmpat = 0;             /* blitz2.s:2686 */

ULONG d_pc;                     /* blitz2.s:2861 */
ULONG d_bigpc;                  /* blitz2.s:2862 */
UWORD d_nomemleft;              /* blitz2.s:2863 */
ULONG cont_pc;                  /* blitz2.s:2864 */
ULONG cont_pc2;                 /* blitz2.s:2865 */
ULONG lastcontlink;             /* blitz2.s:2866 */
static ULONG skiprec, skipat;   /* skipto: the record and its target; 0: none */
static UBYTE *stmtsrc;          /* srcptr at the start of the statement */

/* ------------------------------------------------- dispatch tables */

/* `dc.l syntaxerr` entries of atokens: the handler gets a char argument */
static void syntaxerr_t(UWORD c)
{
    (void)c;
    syntaxerr();
}

/* blitz2.s:1298 atokens (index token-1), 92 entries up to atokensend; behind
   them the numbers of AmiBlitz3, unknown here, and the port's */
tokhandler *const atokens[NATOKENS] = {
    donewtype, doend, dolet, dodim, dogoto,                 /* 1 */
    dogosub, doreturn,                                      /* 6 */
    dostate, dofunc, domwait, doif, dowhile,                /* 8 */
    domacro, doselect, docase,                              /* 13 */
    dodefault, eos_,                                        /* 16 */
    doxinclude, doinclude, syntaxerr_t,                     /* 18 */
    doshared, dofor, donext, syntaxerr_t, syntaxerr_t,      /* 21 */
    dodata, b2doread,                                         /* 26 */
    /* the folowing should all be intercepted by getchar */
    syntaxerr_t, syntaxerr_t, syntaxerr_t, syntaxerr_t,     /* 28 */
    docerr, dothen, doelse, doeven4, doeven8,               /* 32 */
    dodc, dods, doeven, dodcb, dosetreg, doincbin,          /* 37 */
    dofree, douse, dostop, docont, syntaxerr_t,             /* 43 */
    dosetint, doclrint, domaxlen, dodeftype,                /* 48 */
    doblitz, doamiga, doqamiga, dovwait, dolibjsr,          /* 52 */
    dotokejsr, doblibjsr, syntaxerr_t,                      /* 57 */
    /* A break goes in here for the assembler stuff! */
    syntaxerr_t,        /* flash2 ; for list */              /* 60 */
    doseterr, doclrerr, syntaxerr_t, doerrfail,             /* 61 */
    syntaxerr_t,                                            /* 65 */
    syntaxerr_t,        /* Mod */                           /* 66 */
    syntaxerr_t,        /* Pi */                            /* 67 */
    dorepeat,                                               /* 68 */
    dountil,                                                /* 69 */
    doputreg,                                               /* 70 */
    dopop,                                                  /* 71 */
    doincdir,                                               /* 72 */
    mydoendif2,                                             /* 73 */
    dowend,                                                 /* 74 */
    dosysjsr,                                               /* 75 */
    dowbstartup,                                            /* 76 */
    syntaxerr_t,                                            /* 77 */
    doongo,                                                 /* 78 */
    syntaxerr_t,                                            /* 79 */
    doforever,                                              /* 80 */
    dorestore,                                              /* 81 */
    doexchange,                                             /* 82 */
    dousepath,                                              /* 83 */
    docloseed,                                              /* 84 */
    donocli,                                                /* 85 */
    syntaxerr_t, syntaxerr_t, syntaxerr_t, syntaxerr_t, syntaxerr_t, /* 86 */
    dorunerrson,                                            /* 91 */
    dorunerrsoff,                                           /* 92 */
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,         /* 93 */
    dodefer,                                                /* 101 */
};

/* blitz2.s:14831 modetable */
tokhandler *const modetable[] = {
    typemode,
};

/* ===================================================== compile driver */

static void compile2(void);

/* The end of a compile on every path (normal end, an error through err,
   the cancel of "Not Enough Object Memory", STOP): the library code it
   read (asmlibs.h libsdone; no asm counterpart, change
   acidlibs-on-demand, design D3 (a), D7) */
void compile(void)
{
    if (hoststop)
        stopvar = hoststop;
    compile2();
    errscope_stop();            /* not in blitz2.s (change seterr-scope) */
    stopvar = &nostop;
    libsdone();
}

/* blitz2.s:1917 compile - O.K. Here we go..... */
static void compile2(void)
{
    jmp_buf jb, *olderr = errjmp;

    /* asm: errstack = a7, errcont = freeemup */
    errjmp = &jb;
    if (setjmp(jb)) {
        /* asm: freeemup entered with a7 = errstack, its rts returns from
           compile */
        errjmp = olderr;        /* DIFF: asm never restored errstack */
        passjmp = NULL;
        freemlines();           /* Fixed (#1203): not in blitz2.s */
        freeemup();
        return;
    }
    /* Fixed (#369): without object buffers (a failed allocation at the
       start, of an .xtra or of the Compiler Options) they are allocated
       again with the sizes set; if that fails too, out of memory */
    if (!objlen && !makeiallox())
        nomemerr();
    concomsp = concomstack;
    /* racing stripe stuff...  DIFF: the asm takes riteend, the columns of
       the editor's window less 7, from mywindow2 here; the host gives it
       with the compile */
    {
        ULONG dividend = (ULONG)riteend << 16;
        UWORD q;

        /* divu numlines,d0.  DIFF: numlines==0 would trap in the asm.
           On overflow (quotient > $ffff) divu leaves d0 unchanged, whose
           low word is 0 -> -1 below, as in the asm. */
        if (b2numlines == 0 || dividend / b2numlines > 0xffff)
            q = 0;
        else
            q = (UWORD)(dividend / b2numlines);
        if (q == 0)
            q = 0xffff;
        titleadd[0] = (WORD)q;
    }
    /* Fixed (#980): blitz2.s:1939-1943 takes bmapmul (comdata+92) and the
       offset of the stripe's bottom line, 9 * bmapmul, as words, and
       nextline XORs the stripe into TED's bitmap (comdata+36), adding the
       offset as a signed word: from 3641 bytes per row (RTG screens) it
       wrote about 28 KB before the bitmap.  The stripe is the host's
       now: nextline reports its cells as events (b2host.h host_progress). */

    /* sne debugga: only the high byte is written */
    debugga = (debugga & 0x00ff) |
              ((b2opts.runerrors & B2OPT_ON) ? 0xff00 : 0);
    chklayout = debugga != 0;

    dirmode = 0;                /* direct mode flag */
    ezerr = 0;                  /* quiet error */
    thisproc = NULL;
    connest = 0;
    varmode = 0;
    procmode = 0;
    numincs = 0;
    intstring = 0;
    smallpass = 0;
#ifdef BLITZ2_SIZECHECK
    sizecheck_start();
#endif
    resconrestore();            /* Fixed (#1361): the residents' values, before fixdebugconst */
    fixdebugconst();            /* change debug-constant */
    typewarnstart();            /* the type warnings of this compile */
    errscope_start();           /* not in blitz2.s (change seterr-scope) */

l_retry:
    dopass();
    /* a program with a handler or a Defer once more with what the first pass
       has found about its blocks (errscope.h; no asm counterpart), in front of
       alloxadj, which takes the sizes of the pass before */
    if (errscope.again)
        dopass();
    if (!(b2opts.smallest & B2OPT_ON))
        goto l_nosmall;
l_makesmall:
    if (!alloxadj())
        goto l_anerr;
    smallpass++;
    dopass();
#ifdef BLITZ2_SIZECHECK
    sizecheck_end();
#endif
l_nosmall:
    if (nomemleft) {
        switch (host_buffers()) {       /* blitz2.s: the requester nomemreq */
        case B2BUFFERS_ENLARGE:         /* .inc */
            if (!alloxinc()) {
                freeemup();             /* asm: beq freeemup (tail) */
                errjmp = olderr;
                return;
            }
            goto l_retry;
        case B2BUFFERS_FIT:
            goto l_makesmall;
        default:
            goto l_anerr;
        }
    }
    /* .dosave: used to go after beq .nosave */
    qfree();
    errjmp = olderr;
    return;

l_anerr:
    anyerrs = -1;
    qfree();
    errjmp = olderr;
}

/* blitz2.s:1998 qfree - free up un-necessary stuff */
void qfree(void)
{
    freereps();
    freesels();
    freetlist();
    freepends();
    freeifs();
    freeincs();
    freexincs();
    freefors();
    errscope.open = NULL;   /* the blocks of those nodes: not in blitz2.s */
    freejumps();        /* #1440: not in blitz2.s */
    freeasms();
    freefwdfields();    /* Fixed (#974): not in blitz2.s */
    relocreset();       /* the relocations kept for an expression: not in blitz2.s */
    exprtree_reset();   /* the expression arena's further blocks: not in blitz2.s */
}

/* blitz2.s:2010 freeemup */
void freeemup(void)
{
    qfree();
    killoffs();         /* free up DOS offset table */
    frallvars();        /* free up Global vars */
    fralltypes();       /* free up all types */
    freelabels();       /* free up labels */
    freemacs();         /* free up actual macro defines. */
    freeprocs();        /* free up states/funcs */
    freeprocvs();       /* free up outstanding proc stuff */
}

/* blitz2.s:2019 fralltypes */
void fralltypes(void)
{
    struct type *last = lastrestype;
    struct type *rest = last->next;

    last->next = NULL;
    freetypes(rest);
}

/* blitz2.s:2024 frallvars */
void frallvars(void)
{
    struct var *v = firstvar;

    firstvar = NULL;
    freevars(v);
}

/* blitz2.s:2028 freeifs */
void freeifs(void)
{
    freeslist(&firstif, sizeof(struct ifnode));
}

/* ===================================================== per line */

/* blitz2.s:2038 nextline - go on to the next line of the program..... */
BOOL nextline(void)
{
    macmask = 0;
    freembuff();
    quoteflag = 0;
    if (numincs && readinc()) {
        /* do include stripe */
        UWORD inc = (UWORD)numincs;
        if (inc < 4) {
            UWORD col = (UWORD)titleadd[inc];   /* offset in line */
            if (col < riteend) {
                titleadd[inc]++;
                /* Fixed (#980): asm XORs byte col of rows inc and 9 - inc */
                host_progress(inc, col);
            }
        }
        return TRUE;            /* asm: moveq #-1,d0 */
    }
    /* .skip3: do main stripe */
    {
        ULONG newat = titleat + (UWORD)titleadd[0];
        WORD hi = (WORD)(newat >> 16);

        /* Fixed (#980): asm XORs byte hi - 1 of rows 0 and 9 */
        if ((UWORD)hi != (UWORD)(titleat >> 16))
            host_progress(0, (UWORD)(hi - 1));
        titleat = newat;
    }
    linenumat++;
    linedone = 0;
    if (--linesleft == 0)
        return FALSE;
    b2thisitem = b2thisitem->next;
    srcptr = (UBYTE *)b2thisitem + 9;     /* lea 9(a0),a5 */
    /* review: asm returns the Z flag of `move.l a0,thisitem` */
    return b2thisitem != NULL;
}

/* blitz2.s:2105 hexascii - convert d1.w to ascii at a0 */
void hexascii(UWORD val, UBYTE *buf)
{
    int i;

    for (i = 3; i >= 0; i--) {
        UWORD digit = (val & 15) + 48;
        if (digit >= 58)
            digit += 7;
        buf[i] = (UBYTE)digit;
        val >>= 4;
    }
}

/* ===================================================== macros */

/* blitz2.s:2121 expandmax - go through statement and expand macros.
   line at a5 (srcptr), check it for !'s */
void expandmax(void)
{
    if (!comflag)
        return;
    for (;;) {
        /* .loop0 */
        UBYTE *start = srcptr;  /* asm: move.l a5,-(a7) */
        UBYTE *p = srcptr;
        UBYTE ch;
        UBYTE *bang, *args, *out, *in, *end, *text, *rest, *blanks;
        struct macro *m;
        WORD narg;
        UWORD left;

        for (;;) {
            ch = *p++;
            if (!ch)
                goto l_done;
            if (ch & 0x80) {    /* token: skip 2nd byte */
                p++;
                continue;
            }
            if (ch == '"') {
                for (;;) {
                    ch = *p++;
                    if (!ch)
                        notqerr();
                    if (ch & 0x80) {
                        p++;
                        continue;
                    }
                    if (ch == '"')
                        break;
                }
                continue;
            }
            if (ch == ':' || ch == ';')
                goto l_done;
            if (ch == '!')      /* macro character! */
                break;
        }

        /* expand the macro! */
        macmask = -1;
        srcptr = p;
        bang = p;
        {
            UWORD len = makename(NULL);
            if (!len)
                syntaxerr();
            bakup();
            /* Fixed (#1354): when the blanks after the name end in a
               `~expr~`, the original's srcptr stays in the constant's text
               (cmakebuff) and the copied rest of the line was that text
               alone: a macro call behind it was not expanded, and the real
               rest was read later through cmakea5 from the line this round
               frees.  The rest is copied from the '~' in the line, the
               constant is evaluated when the statement is parsed. */
            srcptr = cmakeline(srcptr);
            m = findmac(len, NULL);
            if (!m)
                nomacerr();
        }

        /* Fixed (#1207): makename skips the blanks after the name, and the
           original copies the rest of the line from the first character
           after them: the blank between the call and what follows was
           lost, a macro text ending in a name character was glued to a
           following name or digit (!mw b with the text !mq gave !mqb).
           The blanks are kept when no parameters follow. */
        rest = srcptr;
        blanks = rest;
        while (blanks > bang && blanks[-1] == ' ')
            blanks--;

        args = srcptr;          /* start of parameters! */
        narg = 0;               /* narg=0 */
        if (*args++ == '{') {
            struct macparam *mp = (struct macparam *)macrobuff;
            UWORD t;
            /* no check against the end of macrobuff, as in the original: not
               reachable (#4, closed: >1365 parameters needed) */
            do {
                narg++;         /* another p */
                mp->start = args;
                t = findit(&args);
                mp->len = (UWORD)(args - mp->start - 1);
                mp++;
            } while (t != '}');
            srcptr = args;
        }
        numarg = narg;
        if (srcptr == rest)     /* Fixed (#1207): no parameters */
            srcptr = blanks;

        {
            /* out of memory: myline stays the buffer freembuff frees */
            UBYTE *buf = doallocerr(macrolen, MEMF_PUBLIC);     /* #369 */

            myoline = myline;
            myolinesize = mylinesize;
            myline = buf;
            mylinesize = macrolen;      /* Fixed (#1203) */
        }
        out = myline;
        end = out + macrolen;   /* end of macro buffer (asm a6) */

        in = start;             /* start of the line */
        do {
            if (out >= end)
                mbovererr();
            *out++ = *in++;
        } while (in < bang);
        out--;                  /* back over '!' */

        left = m->textlen;      /* mac len */
        if (left) {
            macnum = (WORD)m->usecnt;
            m->usecnt++;
            text = m->text;
            left--;
            do {
                /* .loop3 */
                UWORD mch = *text++;
                UWORD param;            /* parameter number (from 1) */
                ULONG hiword = 0;       /* upper word of asm d0 (moveq #0) */
                if (mch != '`') {
                    /* .oky */
                    if (out >= end)
                        mbovererr();
                    *out++ = (UBYTE)mch;
                    if (mch & 0x80) {
                        if (out >= end)
                            mbovererr();
                        *out++ = *text++;
                        left--;
                    }
                    continue;
                }
                left--;
                mch = *text++;
                if (mch == '{') {
                    /* .evalit */
                    UBYTE *savea5 = srcptr;
                    UWORD c;
                    ULONG v;

                    srcptr = text;
                    v = evalconst2(&c);
                    if (c != '}')
                        syntaxerr();
                    left -= (UWORD)(srcptr - text);
                    text = srcptr;
                    quoteflag = 0;
                    srcptr = savea5;
                    if ((LONG)v < 0)
                        ilconsterr();
                    param = (UWORD)v;
                    hiword = v & 0xffff0000UL;  /* move.l d3,d0 */
                    goto l_itsgot;
                }
                if (mch == '@') {
                    /* macro num parameter.  No buffer overflow check for
                       the digits, as in the original: not observable (#5,
                       closed: the rest of the line still ends in "Macro
                       Buffer Overflow") */
                    out = (UBYTE *)makelong((char *)out, (UWORD)macnum);
                    continue;
                }
                /* .notnum */
                param = mch | 32;
                if (param >= 'z')
                    ilconsterr();
                param -= 48;
                if (param >= 10) {
                    param -= 39;
                    if (param < 10)
                        ilconsterr();
                }
            l_itsgot:
                param--;
                if ((WORD)param < 0) {
                    /* here, we do a numarg text replace */
                    /* move numarg,d0 / divu #10,d0: only the low word is
                       replaced, so after `{expr} the upper word of the
                       value is still there (review: kept as in the asm);
                       on divu overflow d0 stays unchanged */
                    ULONG q = hiword | (UWORD)numarg;
                    if (q / 10 <= 0xffff)
                        q = ((q % 10) << 16) | (q / 10);
                    if (out >= end)
                        mbovererr();
                    *out++ = (UBYTE)(q + 48);
                    if (out >= end)
                        mbovererr();
                    *out++ = (UBYTE)((q >> 16) + 48);
                    continue;
                }
                /* .ok: ok to do parameter replacement,
                   d0 = number for parameter replacement! */
                if (param < (UWORD)numarg) {
                    struct macparam *mp = (struct macparam *)macrobuff + param;
                    UWORD n = mp->len;  /* len of replacetext */
                    if (n) {
                        UBYTE *s = mp->start;
                        do {
                            if (out >= end)
                                mbovererr();
                            *out++ = *s++;
                        } while (--n);
                    }
                }
            } while (left-- != 0);      /* dbf d1,.loop3 */
        }

        /* .loop4: rest of the line */
        do {
            if (out >= end)
                mbovererr();
        } while ((*out++ = *srcptr++) != 0);

        srcptr = myline;
        if (myoline) {
            /* Fixed (#1203): the size allocated; myoline cleared, so an
               error later in the line does not free it again.  Before the
               FreeMem: !PANIC! may remove the program's task inside it, in
               the middle of a direct-mode line, and b2_directend frees what
               is left */
            UBYTE *old = myoline;

            myoline = NULL;
            FreeMem(old, myolinesize);
        }
        /* bra .loop0 */
        continue;

    l_done:
        srcptr = start;         /* move.l (a7)+,a5 */
        return;
    }
}

/* blitz2.s:2342 freembuff.  Fixed (#1203): freed with the size it was
   allocated with; the original takes the current macrolen, which the
   Macro Buffer option may have changed since (a myline left by a direct
   mode line, by a failed compile in the original) */
void freembuff(void)
{
    UBYTE *buf = myline;

    if (buf) {
        myline = NULL;
        FreeMem(buf, mylinesize);
    }
}

/* Fixed (#1203): not in blitz2.s.  A compile error on a line that came
   from a macro expansion (Macro Buffer Overflow, or any error in the
   expanded text) left the expansion buffer myline allocated until the
   next compile's first nextline, and in a nested expansion the outer
   buffer myoline for good: the error path (err -> freeemup) frees
   neither.  Called on the error paths of compile and of direct mode. */
void freemlines(void)
{
    UBYTE *old = myoline;

    myoline = NULL;
    if (old && old != myline)
        FreeMem(old, myolinesize);
    freembuff();
}

/* blitz2.s:2351 findit - find the end of a parameter */
UWORD findit(UBYTE **pp)
{
    UBYTE *p = *pp;
    WORD nest = 0;              /* no nesting */
    UWORD c;

    for (;;) {
        c = *p++;
        if (!c)
            syntaxerr();
        if (c & 0x80) {
            p++;
            continue;
        }
        if (c == '"') {
            quoteflag = ~quoteflag;
            continue;
        }
        if (quoteflag)
            continue;
        if (c == ',') {
            if (nest == 0)
                break;
            continue;
        }
        if (isitopen(c)) {
            nest++;
            continue;
        }
        if (c == '}' && nest == 0)
            break;
        if (isitclose(c))
            nest--;
    }
    *pp = p;
    return c;
}

/* blitz2.s:2384 isitopen */
BOOL isitopen(UWORD c)
{
    return (UBYTE)c == '{' || (UBYTE)c == '(';
}

/* blitz2.s:2389 isitclose */
BOOL isitclose(UWORD c)
{
    return (UBYTE)c == '}' || (UBYTE)c == ')';
}

/* blitz2.s:2482 setcvars */
void setcvars(void)
{
    blitzoff = -1;
    intsused = 0;
    anyerrs = 0;
    blitzmode = 0;
    nomemleft = 0;
    constmode = 0;
    cmake = 0;
    cfetchmode = 0;
    evalcaseagain = FALSE;      /* #1328: a compile stopped inside a Case */
    intdata1 = 0;
    fuckpos = 0;
    procnum = 0;
    procnum2 = 0;
    fornumber = 0;              /* #1440: not in blitz2.s */
    /* (asm: dfetch = 0; C passes it as a parameter, libcall.h) */
    titleat = 0;
    usedpath[0] = 0;
    incdir[0] = 0;              /* Fixed (#342): not in blitz2.s */
    inerr = 0;
    intlevel = 0;
    cont_pc = 0;
    cont_pc2 = 0;
    lastcontlink = 0;
    skiprec = 0;

    pc = pcat;
    bigpc = pcat;
    lib = libat;
    data1 = data1at;
    data2 = data2at;

    comflag = -1;
    linemode = -1;
    oldvcodelen = 0;
    lastbiglab[0] = 0;
}

/* ===================================================== a pass */

/* no asm counterpart (#1477): End or the end of the source in a program with a
   Defer: the open ones run (libs/seterrlib), in front of the error "End of
   Program" */
void rundefers(void)
{
    if (errscope_defers())
        tokejsr(recall);
}

/* blitz2.s:2556 dopass - compile entire program based on 'pass' */
void dopass(void)
{
    jmp_buf pj;
    int i;

    host_phase(B2PHASE_PASS);   /* openstopreq, sleepon */
    setcvars();

    varoff = (WORD)0x8000;
    defaulttype = &quicktype;

    /* asm: passstack = a7 */
    b2thisitem = (struct editem *)&b2firstitem;
    linesleft = b2numlines + 1;
    linenumat = -1;

    resetlibs();
    freeemup();
    errscope_passstart();       /* not in blitz2.s (change seterr-scope) */
    dblkvars();                /* not in blitz2.s (change defer-block-heads) */
    typewarnpass();             /* only the first pass reports */

    for (i = 1; i <= 4; i++)
        titleadd[i] = 0;

    /* put in 4 nops for dummy JSR to init routines! (was 3) */
    pokecode2(nops4, nopsf);

#if BLITZ2_COVERAGE
    /* the coverage configuration (no asm counterpart; change
       coverage-ted-libs, D2): its library covlib (libs/covlib, embedded
       with compilerlib) in every program; its finit writes the gcov data
       of the program's libraries */
    uselib(covlib);
#endif

    if (DEBUGON) {
        uselib(runerrlib);
        if (!makeexec) {
            /* not executable! */
            uselib(debuglib);
            uselib(dhandlerlib);
        } else {
            /* is executable! */
            uselib(rundebuglib);
        }
    }

    dblklibs();                /* not in blitz2.s (change defer-block-heads) */

    /* the result of the first nextline is not tested (TED always has a line) */
    nextline();

    /* passloop / passnxt.  doinc2 longjmps to passnxt (asm: move.l
       passstack,a7 / jmp passnxt). */
    passjmp = &pj;
    if (setjmp(pj) == 0)
        doline();               /* passloop */
    while (nextline())          /* passnxt */
        doline();
    passjmp = NULL;

    dorunerrson(0);

    pointchk();
    linenumat = 0;
    errchx2();
    if (!errscope_passend())    /* not in blitz2.s (change seterr-scope) */
        passdifferr();

    if (DEBUGON) {
        debugstuff();
        tokejsr(finalscheck);
        rundefers();
        debugstuff();
        /* also in executables (makeexec), on purpose: a program that runs
           off its end (End jumps behind this) stops with a requester.
           Fixed (#6): rundebuglib's printerr shows "End of Program" for
           code 3, as debuglib does (the original's text was empty) */
        pokel(L_(eopcode));
        if (lastcontlink)
            W_(lastcontlink + 6) = 0;
    } else
        rundefers();

    /* end of whole program! */
    /* Fixed (#979): pc is rounded up to even (a pad byte 0, like #969)
       before endop is taken.  blitz2.s does not: an IncBin (or Dc.b) of
       odd length as the last statement left endop, where End jumps, on
       an odd address (an address error).  With an even pc nothing
       changes; with an odd one the following code was aligned anyway. */
    alignpc();
    endop = pc;               /* where end goes... */

    /* DIFF (#1439): End can come from a procedure: the root frame's a4 */
    if (chklayout)
        pokel(0x49ef0008UL);    /* lea 8(a7),a4 */

    if (blitzmode)
        doamiga(0);             /* back to amiga if in blitz! */

    if (intsused)
        tokejsr2(intcleanup);   /* $c105: interupts off! */

    numstatic = (WORD)calcstatic(&staticdata);

    if (tokeslist) {
        pokewd(gotocode[0]);    /* jmp! */
        endjmpat = pc;
        addoff();
        /* DIFF: the asm poked whatever d1 held; the long is overwritten
           below unless nomemleft */
        pokel(0);
        fixjsrs();              /* has to be done before finits! */
        /* misc finish-ups */
        if (!nomemleft)
            L_(endjmpat) = pc;
    }
    /* Fixed (#335): calcmaxs comes after fixjsrs.  blitz2.s calls it
       before fixjsrs: an object library only reached from the code of
       another library (BLibJsr or token calls resolved by fixjsrs, e.g.
       shapeslib through blitzoslib) got no array (base 0), but
       makefinits still freed its objects at End, from address 0.  The
       memlib calcmaxs links has no token calls, so nothing is left for
       fixjsrs. */
    calcmaxs();
    makefinits();
    if (chklayout)
        pokewd(unlinka4[0]);
    pokel(0x70004e75);          /* moveq #0,d0 / rts */
    makeinits();
    asmfixer();

    host_phase(B2PHASE_END);    /* endstop, pointeron */
}

/* blitz2.s:2688 pointchk */
void pointchk(void)
{
    struct type *t;

    /* Fixed (#974): a by-value field of a type that was never completed */
    fwdfieldchk();
    for (t = firsttype; t; t = t->next) {
        if (t->u.code == TYPE_FORWARD) {
            linenumat = t->size;
            notypeerr();
        }
    }
}

/* blitz2.s:2700 errchx2 - Make sure all the labels have been resolved */
void errchx2(void)
{
    struct label *l;

    for (l = firstlabel; l; l = l->next) {
        if ((ULONG)l->refs & 1)
            continue;
        if (l->pc) {
            /* its place among the For loops (forlabel; #1440): the jumps
               are judged */
            if (l->refs) {
                FreeMem(l->refs, sizeof(struct labref));
                l->refs = NULL;
            }
            continue;
        }
        linenumat = l->procnum;         /* line of the first reference */
        nolaberr();
    }
    if (concomsp != concomstack)
        chxerr4();
    if (connest)
        chxerr4();
    errchx();
    if (inerr) {                /* Fixed (#1479): errchx does not look for it */
        linenumat = errlineat;
        errerr8();
    }
    forlate();                  /* #1440: not in blitz2.s */
}

/* blitz2.s:2719 errchx */
void errchx(void)
{
    if (firstsel) {
        linenumat = sellineat;
        selerrz();
    }
    if (firstrep) {
        linenumat = replineat;
        unterr3();
    }
    if (intstring) {
        linenumat = intlineat;
        interr2();
    }
    if (firstif) {
        linenumat = iflineat;
        noenderr();
    }
    if (procmode) {
        linenumat = prolineat;
        nopenderr();
    }
    if (firstfor) {
        linenumat = forlineat;
        nonexterr();
    }
}

/* blitz2.s:2747 chxerr4 */
void chxerr4(void)
{
    linenumat = ciflineat;
    nocenderr();
}

/* blitz2.s:2750 calcmaxs - How many max's used in prog? */
void calcmaxs(void)
{
    struct blitzlib *bl;
    WORD count = 0;

    maxsat = data1;
    for (bl = firstlib; bl; bl = bl->next) {
        UWORD unit;

        if (!(bl->flags & LIBF_USED))
            continue;
        if (!LIBMAX_SHIFT(bl))
            continue;
        count++;
        pokedata1((UWORD)LIBMAX_VAROFF(bl));
        unit = (UWORD)(1 << (LIBMAX_SHIFT(bl) & 63));   /* lsl d2,d1 (word) */
        pokedata1l((ULONG)unit * (UWORD)LIBMAX_COUNT(bl)); /* mulu */
    }
    maxsused = count;
    if (count)
        uselib(65530);          /* use memlib */
}

/* ===================================================== statements */

/* blitz2.s:2780 doline */
void doline(void)
{
    UWORD c;

    for (;;) {
        dostatement();
        if (dolineabort) {      /* asm: handler dropped the return here */
            dolineabort = 0;
            return;
        }
        c = reget();
        if (!eos(c))
            illeolerr();
        if (c == TOK_ELSE) {
            doelse2(c);
            continue;
        }
        if (c)
            continue;
        break;
    }
    /* here we do any 'un-thens' */
    for (;;) {
        struct ifnode *ifn = firstif;
        UWORD kind;

        if (!ifn)
            break;
        kind = ifn->kind;
        if (!(kind & 0x8000))
            break;
        /* an If...Then... found! */
        kind &= 0x7fff;
        doendif2(ifn, kind);
        freetheifz(ifn);
    }
}

/* blitz2.s:2807 createlab - loclabch fetched, make a big label! */
UWORD createlab(void)
{
    const char *src = lastbiglab;
    char *dst = (char *)namebuff;
    UWORD prelen = 0;
    UWORD len;

    if (!*src)
        nolocerr();
    do {
        prelen++;
    } while ((*dst++ = *src++) != 0);
    dst[-1] = loclabch;
    len = makename4(dst, prelen, NULL);
    if (len == prelen)
        syntaxerr();
    return len;
}

/* blitz2.s:2824 prepstack (the precedence stack: the nodes of an
   expression, exprtree.h) */
void prepstack(void)
{
    exprtree_reset();
    exprbuildreset();
    relocreset();
}

/* blitz2.s:2847 chkstop */
void chkstop(void)
{
    if (!*stopvar)
        return;
    if (!host_stopped())        /* chkrealstop (2828) */
        return;
    gostop();                   /* falls through into gostop */
}

/* blitz2.s:2853 gostop */
void gostop(void)
{
    host_phase(B2PHASE_END);    /* endstop, pointeron */
    /* asm: a7 = errstack, jmp (errcont) */
    anyerrs = -1;
    longjmp(*errjmp, 1);
}

/* blitz2.s:2868 maketrap */
void maketrap(UWORD n)
{
    pokewd(n | 0x4e40);
}

/* blitz2.s:2871 debugstuff */
void debugstuff(void)
{
    ULONG here, prev;

    if (!DEBUGON)
        return;
    if (macmask)
        return;                 /* no debugging of Macros! */
    if (dirmode)
        return;                 /* or while in direct mode... */

    d_pc = pc;
    d_bigpc = bigpc;
    d_nomemleft = (UWORD)nomemleft;

    maketrap(1);

    /* hook up cont address... */
    here = pc;
    prev = cont_pc;
    cont_pc = here;
    cont_pc2 = prev;
    if (prev && !nomemleft) {
        W_(prev + 6) = (UWORD)((prev == skiprec ? skipat + 2 : here) - prev);
        lastcontlink = prev;
    }
    pokel((ULONG)b2thisitem);
    pokewd((UWORD)(srcptr - (UBYTE *)b2thisitem));
    pokewd(0);                  /* next cont goes here! */
}

/* blitz2.s:2915 undodebug */
void undodebug(void)
{
    if (!DEBUGON)
        return;
    if (macmask)
        return;
    /* Fixed (#1270): not in blitz2.s.  debugstuff writes no record in
       direct mode, so d_pc is still the program's last record (in front
       of the "End of Program" code): the original moved pc there, and an
       empty statement, a label or an assembler line of a direct-mode line
       had the rest of the line and its JMP written over the program's end
       while the direct-mode buffer ran with its old content */
    if (dirmode)
        return;
    nomemleft = (WORD)d_nomemleft;
    bigpc = d_bigpc;
    pc = d_pc;
    cont_pc = cont_pc2;
}

/* the last record's Skip goes on at pc */
static void skiplink(void)
{
    skiprec = cont_pc;
    skipat = (pc + 1) & ~1UL;
}

void skipto(void)
{
    if (DEBUGON && !macmask && !dirmode)    /* the statement has a record */
        skiplink();
}

/* blitz2.s:2927 setsvars - set statement vars... */
void setsvars(void)
{
    prepstack();
    stmtvars();
}

/* blitz2.s:2930-2935 setsvars after its prepstack - the statement's
   variables set, the units being built kept (dolet2's left side) */
void stmtvars(void)
{
    regat = 0;
    nonew = 0;
    sbasegot = 0;
    oldvcodelen = varcodelen;
    varcodelen = 0;
    lasta6 = -1;
}

/* blitz2.s:2939 smode - special mode...
   DIFF: the asm drops the return into handlechar (addq #4,a7) and jumps
   to the mode handler; here smode returns TRUE and handlechar returns. */
static BOOL smode(void)
{
    UWORD c;

    if (linemode < 0)
        return FALSE;
    undodebug();
    c = reget();
    modetable[linemode](c);
    return TRUE;
}

/* no asm counterpart (#1441): the statement that begins with c is a Case,
   Default or End Select */
static BOOL selpart(UWORD c)
{
    const UBYTE *p = srcptr;

    if (c != TOK_END)
        return c == TOK_CASE || c == TOK_DEFAULT;
    while (*p == ' ')
        p++;
    return ((UWORD)p[0] << 8 | p[1]) == TOK_SELECT;
}

/* no asm counterpart (#1441): no code runs in the statement that begins with c, a directive */
static BOOL directive(UWORD c)
{
    switch (c) {
    case '#':
    case TOK_NEWTYPE:
    case TOK_MACRO:
    case TOK_INCLUDE:
    case TOK_XINCLUDE:
    case TOK_INCDIR:
    case TOK_USEPATH:
    case TOK_DEFTYPE:
    case TOK_RUNERRSON:
    case TOK_RUNERRSOFF:
        return TRUE;
    }
    return FALSE;
}

/* no asm counterpart (#1441): the number of the innermost Select, which is
   in d0 up to its first Case, pushed in front of the first statement
   behind the Select that is no part of it, taken back in front of its first
   Case, Default or End Select.  The code belongs to the Select: it
   stands in front of the statement's record (Skip of the statement
   before goes there) and of a label.  The handler and the Defers of that part end
   in front of the taking back, with the stack pointer of their statements
   (#1477; tokens1.c selends) */
static void selbefore(UWORD c)
{
    struct selnode *s = firstsel;
    UBYTE *at = srcptr;
    BOOL part;

    if (!s || s->type == T_STRING || s->state >= SEL_BODY)
        return;
    part = selpart(c);
    if (s->state == SEL_VALUE ? part || directive(c) : !part)
        return;
    undodebug();
    skiplink();
    if (part) {
        forblockend(TRUE);
        scopeclear(&s->scope);
        selpull(s->type);
        s->state = SEL_VALUE;
    } else {
        selpush(s->type);
        s->state = SEL_PUSHED;
    }
    srcptr = stmtsrc;
    debugstuff();
    srcptr = at;
}

static void handlechar(void);
static void handleascii(UWORD c);
static void handleeol(UWORD c);
static void handlelocal(void);
static void handlemouse(void);
static void handlelabel(UWORD len);
static void handlelab2(UWORD len);
static void handleconst(void);
static void handleproc(UWORD len);
static void handletoken(UWORD c);
static void handlelib(UWORD tok);
static void sizespec(UBYTE *sub);

/* blitz2.s:2953 dostatement - process individual statement */
void dostatement(void)
{
    chkstop();
    expandmax();
    stmtsrc = srcptr;
    debugstuff();
    handlechar();               /* falls through into handlechar */
}

/* blitz2.s:2961 handlechar - Handle the first character in statement */
static void handlechar(void)
{
    UWORD c = getchar3();

    if (eos(c)) {
        handleeol(c);
        return;
    }
    errscope_statement();       /* not in blitz2.s (change seterr-scope) */
    setsvars();
    if (smode())
        return;
    selbefore(c);
    if (c == '.') {
        handlemouse();
        return;
    }
    if (c == '#') {
        handleconst();
        return;
    }
    if (c == loclabch) {
        handlelocal();
        return;
    }
    if (c & 0x8000) {
        handletoken(c);
        return;
    }
    handleascii(c);             /* falls through into handleascii */
}

/* blitz2.s:2977 handleascii */
static void handleascii(UWORD c)
{
    UWORD len;

    letstart = (ULONG)srcptr;
    getvname(c, &len);
    c = reget();
    if (eos(c)) {
        handlelabel(len);
        return;
    }
    if (c == '{') {
        handleproc(len);
        return;
    }
    dolet2(c, len, NULL, NULL);
}

/* blitz2.s:2986 handleeol */
static void handleeol(UWORD c)
{
    if (c == TOK_ELSE) {
        handletoken(c);
        return;
    }
    undodebug();                /* !*!*! */
}

/* blitz2.s:2991 handlelocal */
static void handlelocal(void)
{
    UWORD len;

    undodebug();                /* !***! */
    len = createlab();
    handlelab2(len);
}

/* blitz2.s:2996 handlemouse */
static void handlemouse(void)
{
    UWORD c = getchar3();
    UWORD len;

    if (eos(c)) {
        handleeol(c);           /* syntaxerr */
        return;
    }
    if (c == loclabch) {
        handlelocal();
        return;
    }
    len = makename2(&c);
    if (!len)                   /* Fixed (#30): Z not tested in the asm */
        syntaxerr();
    handlelabel(len);           /* falls through into handlelabel */
}

/* blitz2.s:3002 handlelabel - an ordinary label */
static void handlelabel(UWORD len)
{
    undodebug();                /* !***! */
    strcpy(lastbiglab, (char *)namebuff);
    handlelab2(len);            /* falls through into handlelab2 */
}

/* blitz2.s:3011 handlelab2 */
static void handlelab2(UWORD len)
{
    struct node *last;
    struct label *l = findadd(len, &last);
    struct labref *ref;

    if (!l) {
        l = labelnode(last, len);
        errscope_label(LABELSPOT(l));
        goto l_done;
    }
    /* .found */
    if ((ULONG)l->refs & 1)
        illlaberr();
    if (l->pc)
        duplaberr();
    errscope_label(LABELSPOT(l));   /* not in blitz2.s (change seterr-scope) */
    l->procnum = procnum;

    /* now, we have to fill in blanks in the Bloody past code.... */
    ref = l->refs;              /* start of refs list */
    while (ref) {
        struct labref *next;

        if (ref->procnum != l->procnum) {
            /* Bad Reference */
            linenumat = ref->line;
            referr();
        }
        if (!nomemleft) {
            if (ref->addr & 1)
                /* OK it's a 'Restore' references */
                L_(ref->addr - 1) = data2;
            else
                L_(ref->addr) = pc;     /* .pcref */
        }
        /* .isaskip */
        if (ref->jump)
            forforward(ref, LABELSPOT(l));  /* #1440: not in blitz2.s */
        next = ref->next;
        l->refs = next;         /* new first. */
        freelabref(ref);
        ref = next;
    }
l_done:
    l->refs = NULL;             /* no refs */
    l->pc = pc;                 /* pc of label. */
    l->data = data2;            /* pc for data statements */
    l->procnum = procnum;
    forlabel(l);                /* #1440: not in blitz2.s */
}

/* blitz2.s:3065 handleconst */
static void handleconst(void)
{
    struct node *last;
    struct label *l;
    UWORD len, c;
    BOOL created = FALSE;

    prepstack();                /* forth stax */
    len = makename(NULL);
    /* Fixed (#7): "#=5", a constant without a name, is a syntax error; the
       original did not test makename's result and created a constant with
       an empty name */
    if (!len)
        syntaxerr();
    l = findadd(len, &last);
    if (!l) {
        l = (struct label *)addhere(last, NAMEOFF_LABEL, len);
        l->refs = (struct labref *)1;
        created = TRUE;
        constdefine(l, TRUE);   /* Fixed (#1362): its first definition */
    } else if ((ULONG)l->refs != 1) {
        illconerr();
    }
    c = reget();
    /* without '=' (a line "#c") a new constant is 0: the node is cleared
       (addhere, #970); in the original it holds what the memory held
       (Fixed (#972, intended deviation; AmiBlitz3 gives 0 as well)).
       A later "#c" for a constant with a value keeps the value. */
    if (c == '=') {
        ULONG value = evalconst2(NULL); /* .asscon */

        /* Fixed (#1361): a resident's constant gets its value back at the
           start of the next pass (freelabels) and compile; the original
           wrote the value into the resident for good */
        resconsave(l);
        /* Fixed (#1362): a redefinition keeps the value before it for the
           asm operands and Dc elements of the lines before (constvalat);
           the original's asmfixer gave them the last value */
        if (!created)
            constdefine(l, FALSE);
        l->pc = value;
        setconstpattern(l, evalconstpat);     /* a pattern: one $ or % number in it (Q20) */
    }
}

/* blitz2.s:3083 handleproc - a procedure! - eg gameover{score.l,player} */
static void handleproc(UWORD len)
{
    struct proc *p = findproc(len, NULL);
    ULONG ppc;
    UWORD c;

    if (!p)
        noprocerr();
    if (p->rettype >= 0)    /* tst.b 5(a2) / bpl */
        illprocerr();
    ppc = p->pc;                /* pc of proc. */
    if (p->nparams)
        c = fetchprocps(p);                             /* var desc list */
    else
        c = getchar3();
    if (c != '}')
        syntaxerr();
    chkstak();
    makefjsr(ppc);
    stackuse -= (UWORD)((p->nparams >> 4) << 2); /* removed by the procedure (4 per string) */
    getchar3();
}

/* blitz2.s:3105 handletoken - process a token in d0 */
static void handletoken(UWORD c)
{
    UWORD tok, idx;

    if (c >= 0x8000 + fnum && c < 0x8000 + tnum) {
        if (!(b2opts.asmcheck & B2OPT_ON))
            undodebug();
        asmit(c);               /* assemble the bastard */
        return;
    }
    /* .nono: check if asm type things.... if so, no line remembering etc! */
    tok = c & 0x7fff;
    if (tok & 0x7f00) {
        handlelib(tok);
        return;
    }
    if (tok >= tnum) {
        tok -= tnum - fnum;
        if (tok == TOKNUM(TOK_SYSJSR) - (tnum - fnum) ||
            tok == TOKNUM(TOK_PUTREG) - (tnum - fnum))
            undodebug();
    } else if (tok == TOKNUM(TOK_ALIBJSR) || tok == TOKNUM(TOK_TOKEJSR) ||
               tok == TOKNUM(TOK_MACRO) || tok == TOKNUM(TOK_XINCLUDE) ||
               tok == TOKNUM(TOK_INCLUDE) || tok == TOKNUM(TOK_DATA) ||
               (tok <= TOKNUM(TOK_INCBIN) && tok >= TOKNUM(TOK_EVEN4))) {
        /* things which don't want error checking... */
        undodebug();
    }
    /* .doerr */
    idx = (UWORD)((tok - 1) << 2);
    if (idx >= NATOKENS * 4 || !atokens[idx >> 2]) {
        /* Freaked out Token! */
        b2flash();
        return;
    }
    /* asm: push handler, bra getchar3 */
    atokens[idx >> 2](getchar3());
}

/* blitz2.s:3169 handlelib - a token from a library! */
static void handlelib(UWORD tok)
{
    struct blitzlib *blib;
    UBYTE *sub = b2findtoke(tok, &blib);  /* toke stuff in a3 */
    UWORD n;

    if (sub[1] & 4) {
        stamigalib(tok, sub);
        return;
    }
    if (!(sub[1] & 1))
        syntaxerr();            /* check it's a statement */
    sizespec(sub);              /* does it need a size specifier? */
    /* Fixed (#1357): sizespec2 backs up over the first character of a
       first parameter `~expr~` straight behind the token, srcptr stays in
       its text (cmakebuff); countpees stores that place and returns to it
       after its scan has put a later `~expr~` into cmakebuff, and the
       parameters were read from that one's text (Poke~0~+&r,~7~: "Not
       Enough Parameters" in blitz2.s:3178-3179 too).  The scan starts at
       the '~' in the line, as #1354's expandmax does. */
    srcptr = cmakeline(srcptr);
    /* DIFF: asm d0 here is whatever findtoke/sizespec left; countpees only
       stores it (storeloc) and restores it into lastchar, which the
       following getchar overwrites */
    n = countpees(lastchar);
    dolibtoke(n, blib, sub);    /* falls through into dolibtoke */
}

/* no asm counterpart; replaces blitz2.s:3189-3216 dolibtoke's lea
   6(a3),a1, .loop and .next - the form of the library entry sub with
   nparams parameters: one with as many, or one whose repeats make up
   the rest; "Syntax Error" if none */
UBYTE *libform(UWORD nparams, UBYTE *sub)
{
    UBYTE *form = sub + 6;

    /* now to find a form with d1 parameters in it..... */
    for (;;) {
        WORD w = (WORD)W_(form);
        UWORD fparams, nrep;

        if (w < 0)
            syntaxerr();
        fparams = (UWORD)w & 255;
        if (nparams == fparams)
            return form;
        if (nparams > fparams) {
            nrep = form[0] & 7;
            if (nrep) {
                UWORD fixed = fparams - nrep;
                ULONG extra = (UWORD)(nparams - fixed);
                if (extra % nrep == 0)  /* divu / swap / tst */
                    return form;
            }
        }
        /* .next */
        form += 2 + fparams;
        form = aligna1(form);
        form = skiplibreg(form);
        form += 12;
    }
}

/* no asm counterpart: the stack use 0 for the parameters (an action:
   eval.h emitact) */
static void stackzero(struct expract *a)
{
    (void)a;
    stackuse = 0;
}

/* no asm counterpart; replaces blitz2.s:3217-3228 dolibtoke's .found and
   .nopees - the nparams parameters of the form (fetchlibps: each into its
   register or pushed as it is read, stackuse the bytes pushed, numreps
   the repeats), or the char after a call without them */
void libparams(UWORD nparams, UBYTE *form)
{
    UWORD pspec = nparams | (UWORD)form[0] << 8;  /* + repeat info, see fetchlibps */

    /* Got it! */
    stateact(stackzero, NULL, 0, 0);
    if (pspec)
        fetchlibps(pspec, form + 2);
    else
        getchar3();
}

/* no asm counterpart; replaces blitz2.s:3229-3254 dolibtoke's .skip up
   to .skip4 - the call of the form of blib after its parameters: a2
   above the ones pushed (preplibst), the repeats into d7 (movenumrep),
   the jsr (or an intrinsic's code, eval.h), the stack back */
void libjsrcode(struct blitzlib *blib, UBYTE *form)
{
    if (stackuse) {
        preplibst[1] = (UWORD)stackuse;         /* move d1,preplibst+2 */
        pokel(L_(preplibst));
        movenumrep[1] = (UWORD)numreps;         /* move numreps,movenumrep+2 */
        if (numreps)
            pokel(L_(movenumrep));
    }
    if (!intrinsic_code())      /* not compiled inline (eval.h) */
        userjsr(blib, form);    /* .skip2: make the JSR */
    if (stackuse) {
        UWORD s = (UWORD)stackuse;
        if (s <= 8) {
            pokewd((UWORD)(((s & 7) << 9) | 0x504f));   /* addq #x,a7 */
        } else {
            fixlibst[1] = s;                            /* .skip4 */
            pokel(L_(fixlibst));
        }
    }
}

/* blitz2.s:3181 dolibtoke - number of parameters in d1....
   a2=lib base, a3=sub for this toke.  The form (libform), its
   parameters (libparams) and the call (libjsrcode), between the save of
   the globals a nested call changes and their restore (.skip3). */
UWORD dolibtoke(UWORD nparams, struct blitzlib *blib, UBYTE *sub)
{
    WORD s_numreps = numreps;   /* recurs. */
    WORD s_userp = userp;
    WORD s_stackuse = stackuse;
    UBYTE *form;

    userp = usertype;
    form = libform(nparams, sub);
    libparams(nparams, form);
    libjsrcode(blib, form);
    stackuse = s_stackuse;      /* .skip3 */
    userp = s_userp;
    numreps = s_numreps;
    return reget();
}

/* no asm counterpart (#1477): the library token tok behind Defer: a command or a
   call of the operating system as at every other place, a function as an
   expression of this one call, whose result is dropped: a string has left its
   length on the stack, and the next statement starts at the string base again */
static void deferlib(UWORD tok)
{
    struct blitzlib *blib;
    UWORD t = 0;

    if (looktoke(tok, &blib)[1] & (1 | 4)) {
        handlelib(tok);
        return;
    }
    bakup();                    /* to read the token again */
    evalone = TRUE;
    evalu(&t);
    evalone = FALSE;
    if (t == T_STRING) {
        pokewd(0x588f);         /* addq.l #4,a7 */
        stackuse -= 4;
    }
    if (!eos(reget()))
        defererr1();
}

/* no asm counterpart (#1477): what a Defer holds, its code written at pc: a
   call, compiled as dostatement does; nothing else is allowed, so a label, a
   block and all that acts when it is compiled are refused in one place.  A
   macro in it is expanded already, with the statement Defer.  Its record is
   no part of the chain of records: its Skip goes behind it, where the caller
   puts the end of the routine, and that of the Defer to the next statement */
void deferred(void)
{
    ULONG rec = cont_pc;
    UWORD c, len;

    stmtsrc = srcptr;
    debugstuff();
    c = getchar3();
    if (eos(c))
        syntaxerr();
    setsvars();
    if (c == TOK_FREE)
        dofree(getchar3());
    else if (c & 0x8000) {
        if (!(c & 0x7f00))
            defererr1();
        deferlib(c & 0x7fff);
    } else {
        if (c == '.' || c == '#' || c == loclabch)
            defererr1();
        getvname(c, &len);
        if (reget() != '{')
            defererr1();
        handleproc(len);
    }
    if (cont_pc != rec) {
        if (!nomemleft)
            W_(cont_pc + 6) = (UWORD)(pc + 2 - cont_pc);
        cont_pc = rec;
    }
}

/* blitz2.s:3260 sizespec2 */
UWORD sizespec2(void)
{
    struct type *t;
    UWORD c, code;

    prevloc = srcptr;
    c = getchar_();
    if (c == '.') {
        /* .ok1 */
        UWORD len = makename(NULL);
        if (!len)
            syntaxerr();
        t = findtype((struct node *)&alltypes, len, NULL);
        if (!t)
            notypeerr();
    } else {
        t = defaulttype;
        if (c == '$') {
            code = 7;
            usertype = code;
            return code;
        }
    }
    /* .none */
    bakup();
    if (t->u.code >= 256)
        illtypeerr();
    code = TYPE_CODE(t);
    usertype = code;
    return code;
}

/* blitz2.s:3283 sizespec */
static void sizespec(UBYTE *sub)
{
    UWORD code;

    if (!(sub[1] & 8))
        return;
    code = sizespec2();
    pokewd(code | 0x7000);      /* moveq #type,d0 */
    regat++;
}
