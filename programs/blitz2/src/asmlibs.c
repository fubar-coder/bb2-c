/*
 * asmlibs.c - chunk 04 (blitz2.s 5000-6739): inline assembler back end,
 * library parameter fetching, library usage / token jsrs, library loading
 * and freeing, pokedata1*.  See notes/survey-04.md and asmlibs.h.
 */
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "blitz2.h"
#include "exprtree.h"
#include "libhdr.h"
#include "libent.h"
#include "libcode.h"
#include "libunits.h"

/* ================================================================ data */

/* blitz2.s:5617 ptype move #0,-(a7) (template) */
UWORD ptype[] = {
    0x3F3C, 0x0000,                     /* +0 ptype move #0,-(a7) */
};
/* blitz2.s:5818-5820 templates */
UWORD fbase[] = {
    0x202D, 0x0000,                     /* +0 fbase    move.l 0(a5),d0 */
    0xD097,                             /* +4 pushadd  add.l (a7),d0 */
    0xD080,                             /* +6 pushlast add.l d0,d0 */
};

struct tokejsrnode *tokeslist = NULL;   /* blitz2.s:6227 */
struct node *blitzlibsat = NULL;        /* blitz2.s:6320 start of blitzlibs list! */
struct blitzlib *ffplib = NULL;         /* blitz2.s:6616 */

/* ========================================================== assembler */

/* Fixed (#997): where the text the last asmconst into namebuff kept ends
   (its 0), NULL when namebuff holds no operand of the instruction asmit
   assembles; set by copyconst (ccend) and asmconst, reset by asmit. */
static UBYTE *nbend, *ccend;

/* blitz2.s:5000 asmconst - store the text of the eval into asmfirst...
   text till '(','.'
   Fixed (#997): the source operand's text is kept in namebuff until the
   instruction is assembled; a text whose 0 lies in namebuff2 (more than
   125 characters) would be overwritten by the destination operand's flag
   word and text (blitz2.s: the expression is cut, wrong code or "Syntax
   Error"), so a destination operand behind it is "Operand too Long"
   (test compiler-copyconst-overflow). */
UWORD asmconst(void)
{
    UBYTE *buf = asmbuff;
    UWORD flag = numincs | macmask;
    UBYTE *saved;
    UWORD c, lc;

    if (buf == namebuff2 && nbend && nbend >= namebuff2)
        oplongerr();
    W_(buf) = flag;                     /* flag! */
    buf += 2;
    if (flag) {                         /* bne copyconst */
        c = copyconst(buf, &lc);
        nbend = ccend;
        return c;
    }
    /* Fixed (#1356): an operand that starts with `~expr~` begins, after
       the caller's bakup, in the constant's text in cmakebuff; the
       original kept that pointer (move.l a5,-(a7)) for asmfixer, which
       read it at the end of the pass, when cmakebuff held the last
       `~expr~` read: the operand got that one's value.  The pointer is
       the '~' in the line, asmfixer evaluates the constant there as in
       an operand with a `~` that is not its first character. */
    saved = cmakeline(srcptr);
    c = copyconst(buf, &lc);
    nbend = ccend;
    buf = asmbuff;
    if ((UWORD)asmlen2 <= 4 || lc) {
        /* .leave: flag becomes $ffff = direct text.  asm `addq #4,a7`
           only drops the saved a5. */
        W_(buf) = ~W_(buf);
        return c;
    }
    /* indirect: pointer into the (persistent) source text */
    L_(buf + 2) = (ULONG)saved;
    B_(buf + 6) = 0;
    nbend = buf + 6;
    asmlen2 = 4;                        /* pointer + 0 */
    return c;
}

/* blitz2.s:5028 copyconst
   Fixed (#997): the text is copied into asmbuff (namebuff for the source
   operand and Dc, namebuff2 for the destination; namebuff2 follows
   namebuff, and 8 bytes for a FileInfoBlock follow namebuff2, 264 bytes
   in all) behind the flag word.  blitz2.s had no length check: a text
   whose 0 did not fit into these 264 bytes (more than 261 characters in
   namebuff, more than 133 in namebuff2) overwrote the data behind them
   (optstuff).  Here the copy stops at their end, and a text that is kept
   (direct: from an include, a macro or with a local label) and does not
   fit is "Operand too Long" (tests compiler-copyconst-source, -dc,
   -dest; the longest that fit: compiler-copyconst-limit).  The text of
   an indirect operand is replaced by a pointer into the source
   (asmconst), so only its length counts.  dst is namebuff + 2 or
   namebuff2 + 2. */
UWORD copyconst(UBYTE *dst, UWORD *lc)
{
    UWORD len = 0, n = 0;
    UWORD max = (UWORD)(namebuff + sizeof namebuff - 1 - dst);
    UWORD c;

#define PUT(b) do { if (n < max) dst[n] = (UBYTE)(b); n++; } while (0)
    *lc = 0;
    for (;;) {
        len++;
        c = getchar3();
        if (eos(c))
            break;
        if (c & 0x8000) {               /* token: 2 bytes */
            PUT(c >> 8);
            PUT(c);
            len++;
            continue;
        }
        if (!quoteflag) {
            if (c == '(')
                break;
            /* ';cmp #'.',d0 / beq .done' commented out in the original */
            if (c == ',')
                break;
            if ((UBYTE)c == loclabch) {
                const char *lab = lastbiglab;
                *lc = c;
                if (!*lab)
                    nolocerr();
                while (*lab) {
                    len++;
                    PUT(*lab++);
                }
            }
        }
        PUT(c);                         /* .putbyte */
    }
#undef PUT
    if (n > max) {
        if ((numincs | macmask) || *lc)
            oplongerr();                /* Fixed (#997) */
        n = max;
    }
    dst[n] = 0;
    ccend = dst + n;
    asmlen2 = len;
    return c;
}

/* blitz2.s:5072 asmit - assemble one instruction (c = asm token) */
void asmit(UWORD c)
{
    UWORD idx;
    struct asment *e;
    UWORD sz, nib = 0;
    WORD srcreg = 0, srcmode = -1, destreg = 0, destmode = -1;
    UWORD opcode;
    ULONG at, opat;
    WORD f;
    WORD asmsize;                       /* 14917: 0/4/8 = .b/.w/.l */
    BOOL shortbra = FALSE;              /* Bcc/BRA/BSR .b/.s (#1075) */
    UBYTE *buff1, *buff2;               /* 14911/14912: src/dest text */

    alignpc();
    errscope_callable();                /* not in blitz2.s (change defer-block-heads) */
    idx = (UWORD)(c - (0x8000 + fnum)) << 2;
    e = asmpnts[idx >> 2];
    /* (move d0,temp1: the asm keeps idx in temp1 for @5141) */

    /* @5080 size */
    c = getchar3();
    if (c != '.') {
        sz = 4;                         /* .dsize: no size check */
    } else {
        /* .s is .b on every instruction (#1068, #1075) */
        c = getchar3() | 32;
        if (c == 's')
            c = 'b';
        if (c == 'w') {
            sz = 4;
            nib = e->size >> 4;
        } else if (c == 'b') {
            sz = 0;
            nib = e->size;
            shortbra = e->flag == 2;
        } else if (c == 'l') {
            sz = 8;
            nib = e->size >> 8;
        } else
            syntaxerr();
        if ((nib & 15) == 15)
            illsizeerr();
        getchar3();
    }
    asmsize = sz;

    /* @5110 operands */
    c = reget();
    if (!eos(c)) {
        UWORD m, r;
        asmbuff = namebuff;
        nbend = NULL;                   /* Fixed (#997) */
        bakup();
        c = getea(&m, &r);
        srcreg = r; srcmode = m;        /* to src */
        destreg = r;                    /* asm: d4 keeps the src reg */
        asmlen = asmlen2;
        destmode = -1;
        extraword2 = extraword;
        if (c == ',') {
            asmbuff = namebuff2;
            getea(&m, &r);              /* dest */
            destreg = r; destmode = m;
        }
    }

    /* @5129 all stuff fetched!  O.K. - Let's assemble it! */
    at = pc;
    opat = at;
    at += 2;
    opcode = e->opcode;
    if (srcmode < 0) {                  /* .none: no src/dest ea! */
        if (e->srcmask | e->destmask)
            illeaerr();
        goto putit;
    }

    /* @5141 make into movea, addi etc. if possible */
    f = e->flag;
    if (f < 0) {
        UWORD ni = 0;
        UWORD t = idx;                  /* asm: temp1 */
        if ((f & 1) && destmode == 1) {
            if (srcmode != 14)
                ni = t + 8;
        } else if ((f & 2) && srcmode == 11)
            ni = t + 4;
        if (ni) {
            e = asmpnts[ni >> 2];
            opcode = e->opcode;
        }
    }

    /* @5164 .noia */
    buff1 = namebuff;
    buff2 = namebuff2;
    if (e->chk) {
        struct asmregs r;
        WORD res;
        r.opcode = opcode; r.srcreg = srcreg; r.srcmode = srcmode; r.destreg = destreg; r.destmode = destmode;
        r.size = asmsize;
        res = e->chk(&r);
        opcode = r.opcode; srcreg = r.srcreg; srcmode = r.srcmode; destreg = r.destreg; destmode = r.destmode;
        if (res < 0) {
            if (res == -2)
                illsizeerr();
            illeaerr();
        }
        if (res > 0) {
            WORD t; UWORD w;
            t = srcreg; srcreg = destreg; destreg = t;
            t = srcmode; srcmode = destmode; destmode = t;
            w = extraword; extraword = extraword2; extraword2 = w;  /* swap d6 */
            buff1 = namebuff2;
            buff2 = namebuff;
            t = asmlen; asmlen = asmlen2; asmlen2 = t;
        }
    }

    /* @5191 .nojsr */
    asmbuff = buff1;
    f = e->flag;
    if (f <= 0)
        goto nothing;
    if (f == 1) {
        if (srcmode != 11)
            goto nothing;
        goto skipsrc;
    }
    if (f == 2) {                       /* Bcc: label -> d(pc) */
        if (srcmode != 8)
            illeaerr();
        if (shortbra) {
            /* extension (#1075): Bcc.s/.b, BRA.s/.b, BSR.s/.b are short
               branches, the displacement in the opcode's low byte */
            insasm(e, opat, 18);
            goto skipsrc2;
        }
        srcmode = 9;
        goto nothing;
    }
    if (f == 3 || f == 4)               /* moveq / trap */
        goto skipsrc;
    if (f == 5) {                       /* DBcc */
        if (destmode != 8)
            illeaerr();
        opcode |= srcreg;
        destmode = 9;
    }
    goto nothing;

skipsrc:
    insasm(e, at, srcmode);
    goto skipsrc2;

nothing:
    doea(&opcode, srcreg, srcmode, extraword2, asmsize, e->srcmask, e->srcshift, e, &at); /* do src */
skipsrc2:
    if (destmode < 0) {                 /* .one */
        if (e->destmask)
            illeaerr();
        goto putit;
    }
    asmbuff = buff2;
    asmlen = asmlen2;
    doea(&opcode, destreg, destmode, extraword, asmsize, e->destmask, e->destshift, e, &at);

putit:
    /* @5252 put in the opcode */
    if ((e->size & 0xf000) != 0xf000) {
        UWORD sh = e->size >> 12;       /* shift for size */
        UWORD v = (e->size >> asmsize) & 15;
        opcode |= v << sh;              /* size into opcode */
    }
    if (opat < libat)
        W_(opat) = opcode;
    else
        nomemleft = -1;
    pc = at;
}

/* blitz2.s:5278 asmoff - add an offset */
void asmoff(ULONG addr)
{
    ULONG save = pc;
    pc = addr;
    addoff();
    pc = save;
}

/* blitz2.s:5286 asmfixer - end of pass asm filler-inner.  No asm
   counterpart: the type warnings of the operands (decwrap, #1321) are
   reported at the operand's line the first time they are evaluated
   (typewarnasmstart; with "Make Smallest Code" a later pass than the
   first) */
void asmfixer(void)
{
    struct asmnode *node;
    UBYTE won;
    WORD line;

    if (nomemleft)
        return;
    if ((b2opts.smallest & B2OPT_ON) && !smallpass)
        return;
    node = firstasm;
    constmode = -1;
    regat = 0;
    prepstack();
    /* the type warnings of the operands (decwrap, #1321), at their lines */
    won = typewarnasmstart();
    line = linenumat;
    for (;;) {
        ULONG at;
        UWORD mode, c;
        LONG val;

        chkstop();
        if (!node)
            break;
        asmbuff = (UBYTE *)node;        /* for asmerr2 (error line) */
        linenumat = node->line;
        if (node->type)
            srcptr = node->text;
        else
            srcptr = *(UBYTE **)node->text; /* pointer to real text */
        asmtype = 0;
        constfixat(node->defs);         /* Fixed (#1362): constvalat */
        val = (LONG)evalconst3(&c);
        node = (struct asmnode *)asmbuff;
        if (!eos(c) && c != '(' && c != ',')
            syntaxerr();
        at = node->addr;
        mode = node->mode;
        switch (mode) {
        case 5:
        case 7:
            chkword(val);
            W_(at) = (UWORD)val;
            break;
        case 6:
            chkbyte(val);
            B_(at + 1) = (UBYTE)val;
            break;
        case 17:
            B_(at + 1) = (UBYTE)val;
            break;
        case 8:
        isabsl:
            if (asmtype)
                asmoff(at);
            L_(at) = val;
            break;
        case 9:
            val -= at;
            chkword(val);
            W_(at) = (UWORD)val;
            break;
        case 10:
            val -= at;
            chkbyte(val);
            B_(at + 1) = (UBYTE)val;
            break;
        case 18:                        /* short branch (#1075): at = opcode */
            val -= at + 2;
            chkbyte(val);
            if (val == 0)               /* 0 is the word branch's mark */
                illdiserr();
            B_(at + 1) = (UBYTE)val;
            break;
        default:                        /* .imm */
            switch (node->flag) {
            case 1:                     /* .tocount (addq/subq/shift) */
                if ((ULONG)val > 8)
                    illimmerr();
                if (val == 0)
                    illimmerr();
                W_(at - 2) |= (UWORD)((val & 7) << 9);
                break;
            case 3:                     /* .tomoveq */
                chkbyte(val);
                B_(at - 1) = (UBYTE)val;
                break;
            case 4:                     /* .totrap */
                if ((ULONG)val > 15)
                    illtraperr();
                B_(at - 1) |= (UBYTE)val;
                break;
            default:                    /* .noflag */
                if (mode == 11)
                    goto isabsl;
                W_(at) = (UWORD)val;    /* .word2: unchecked */
                break;
            }
            break;
        }
        node = node->next;
    }
    linenumat = line;
    typewarnasmend(won);
    constmode = 0;
}

/* blitz2.s:5386 doea - d2=reg, d3=ea, d4=extraword, d6=allowable mask,
   d7=shift data; or in bits for opcode in d1; size = asmsize */
void doea(UWORD *opcode, UWORD reg, UWORD mode, UWORD extra, WORD size,
          UWORD mask, UBYTE shifts, const struct asment *e, ULONG *at)
{
    UWORD s;

    /* btst d3,d6 (register form: bit d3 mod 32; modes are 0..15 here) */
    if (mode >= 16 || !((mask >> mode) & 1))
        illeaerr();
    if (makemode(reg, mode, extra, size, e, at))
        return;                         /* DIFF: asm addq #4,a7 in makemode */
    if (mode >= 7) {
        reg = mode - 7;
        if (reg >= 5)
            reg = 4;
        mode = 7;
    }
    s = shifts & 15;
    if (s != 15)
        *opcode |= mode << s;
    s = (shifts >> 4) & 15;
    if (s != 15)
        *opcode |= reg << s;
}

/* blitz2.s:5423 chkbyte */
void chkbyte(LONG val)
{
    if (val > 127 || val < -128)
        illdiserr();
}

/* blitz2.s:5429 chkword */
void chkword(LONG val)
{
    if (val > 32767 || val < -32768)
        illdiserr();
}

/* blitz2.s:5435 insasm - add asmbuff, asmlen, pc, ea to list */
void insasm(const struct asment *e, ULONG addr, UWORD mode)
{
    UWORD size = offsetof(struct asmnode, text) + asmlen;
    struct asmnode *n = doallocerr(size, MEMF_PUBLIC);
    UBYTE *s, *d;

    n->line = linenumat;
    n->defs = constdefs();              /* Fixed (#1362) */
    n->next = firstasm;
    firstasm = n;
    n->addr = addr;
    n->mode = mode;
    n->flag = e->flag < 0 ? 0 : e->flag;
    /* Fixed (#1): the size is a word; the original stored 16 + asmlen as a
       byte, and freeasms freed the node of a text over 239 bytes with too
       few bytes */
    n->size = size;
    s = asmbuff + 1;
    d = n->text;
    n->type = *s++;                     /* type - 0 = indirect, else direct */
    if (!n->type) {
        memcpy(d, s, 4);
    } else {
        while ((*d++ = *s++) != 0)
            ;
    }
}

/* blitz2.s:5474 makemode */
BOOL makemode(UWORD reg, UWORD mode, UWORD extra, WORD size,
              const struct asment *e, ULONG *at)
{
    if (mode < 5)
        return FALSE;
    if (mode > 11) {                    /* .done2 */
        if (mode != 15)
            return FALSE;
        /* movem register list.  DIFF: asm `addq #4,a7` returned past doea */
        if (*at < libat)
            W_(*at) = reg;
        *at += 2;
        return TRUE;
    }
    if (mode == 11) {                   /* .imm */
        if ((UWORD)size < 8) {
            insasm(e, *at, 16);
            *at += 2;
        } else {
            insasm(e, *at, 11);         /* .immlong */
            *at += 4;
        }
        return FALSE;
    }
    insasm(e, *at, mode);
    switch (mode) {
    case 5:
    case 7:
    case 9:
        *at += 2;
        break;
    case 8:
        *at += 4;
        break;
    default:                            /* 6, 10: d(..,xi) */
        if (*at < libat)
            W_(*at) = extra;
        *at += 2;
        break;
    }
    return FALSE;
}

/* ================================================== parameter fetching */

/* blitz2.s:5519 countpees - count up how many parameters are following,
   nest a-la {,(,},) */
UWORD countpees(UWORD c)
{
    UWORD count = 0, depth = 0;

    storeloc(c);
    c = getchar3();                     /* eol? */
    if (eos(c))
        goto done;
    goto skiphelp;
loop:
    c = getchar3();
    if (eos(c)) {
        if (depth)
            syntaxerr();
        goto done2;
    }
    if (quoteflag)
        goto loop;
skiphelp:
    if (c == ')') {
        if (depth == 0)
            goto done2;
        depth--;
        goto loop;
    }
    if (c == '}') {
        depth--;
        goto loop;
    }
    if (c == '(' || c == '{') {
        depth++;
        goto loop;
    }
    if (c == ',' && depth == 0)
        count++;
    goto loop;
done2:
    count++;
done:
    resloc();
    return count;
}

/* fetchpees with the type pointer advanced (asm a2).  The asm kept the
   push mode in the global pmode and saved/restored it around the loop (in
   case of recursion); C hands it down to handlep. */
static UWORD fetchpees_p(UWORD n, const UBYTE **tp, UWORD pushmode)
{
    UWORD cnt = n;
    UWORD c;

    for (;;) {
        UWORD t = *(*tp)++;
        if (!t)
            t = userp;                  /* user selected type */
        c = handlep(t, pushmode);
        if (--cnt == 0)
            break;
        if (c != ',')
            notparerr();
    }
    return c;
}

/* the arguments of a procedure call (asmlibs.h) */
UWORD fetchprocps(const struct proc *p)
{
    const UBYTE *types = p->params;

    return fetchpees_p(p->nparams & 15, &types, 0);
}

/* blitz2.s:5563 fetchlibps - fetch library parameters */
UWORD fetchlibps(UWORD spec, const UBYTE *types)
{
    UWORD first, nreps;
    UWORD c = 0;

    numreps = 0;
    if ((spec & 0xff00) == 0)
        goto noreps;
    first = spec >> 12;                 /* d0 = start of reps */
    if (first) {
        spec = (spec & 0xff00) | (UBYTE)(spec - first); /* new number to fetch */
        c = fetchpees_p(first & 15, &types, 0); /* fetch first parms */
        if (c != ',')
            syntaxerr();
    }
    /* O.K., now to fetch repeats..... */
    nreps = (spec >> 8) & 7;            /* # repeatable */
    while ((UBYTE)spec >= nreps) {
        const UBYTE *t = types;         /* a2 restored per repeat */
        spec = (spec & 0xff00) | (UBYTE)(spec - nreps);
        c = fetchpees_p(nreps & 15, &t, 1);
        numreps++;
    }
    if (numreps == 0)
        syntaxerr();
    types += nreps;
    spec &= 255;
    if (spec == 0)
        return c;
    if (c != ',')
        syntaxerr();
noreps:
    if (spec)
        return fetchpees_p(spec & 15, &types, 0);
    return 0;
}

/* blitz2.s:5653 handlep - d2=what to get.
   BIT 7 : The Address of a var - d2.b = type of var
   BIT 6 : push results that would normally go into D(regat)
   BIT 5 : We want array info.
   pmode: the asm's global pmode (5618): the low byte is the push mode of
   fetchpees, handlep writes the high byte (move.b); tested as a word. */
UWORD handlep(UWORD type, UWORD pmode)
{
    UWORD c, t;

    pmode = (pmode & 0x00ff) | (UWORD)((type & 64) << 8);   /* move.b d1,pmode */
    if (type & 0x80)
        return handlevara(type, pmode);
    if (type & 0x20)
        return handlearr(type, pmode);
    t = type;                           /* normal p get */
    c = getap(&t);
    putap(t, pmode);                    /* falls through into putap */
    return c;
}

/* blitz2.s:5675 putap - push D(regat), type in d2 */
void putap(UWORD type, UWORD pmode)
{
    if (pmode)
        pushap(type);
    else
        putapincreg();
}

/* blitz2.s:5679 pushap - push D(regat), type in d2 (the code an action:
   eval.h emitact) */
static void pushapact(struct expract *a)
{
    UWORD opcode;

    stackuse += 4;
    opcode = pushdn[0] | regat;         /* push long */
    if (a->y < 3) {
        stackuse -= 2;
        opcode |= 0x1000;               /* push word only */
    }
    pokewd(opcode);
}

void pushap(UWORD type)
{
    emitact(pushapact, NULL, 0, type);
}

/* blitz2.s:5689 putapincreg */
void putapincreg(void)
{
    regat++;
}

/* blitz2.s:5695 putalp */
void putalp(UWORD pmode)
{
    putap(T_LONG, pmode);
}

/* blitz2.s:5698 handlevara's .unp - the type word pushed: a->y */
static void ptypeact(struct expract *a)
{
    stackuse += 2;
    pokewd(ptype[0]);
    pokewd(a->y);
}

/* blitz2.s:5698 handlevara - Here, we want the address of a var type d2 */
UWORD handlevara(UWORD type, UWORD pmode)
{
    UWORD exp = type & 7;
    UWORD vtype = exp;
    UWORD c = ampersand2(&vtype);

    exprtree_readfact(EXR_CANWRITE);    /* the function can write it */
    if ((UBYTE)vtype != 7) {            /* ignore pnt to $ */
        if (vtype & 0x4000)
            vtype = (vtype & 0xff00) | 3; /* pointer to long */
        else if ((UBYTE)vtype == 0)
            vtype = (vtype & 0xff00) | 3;
    }
    if ((UBYTE)exp == 0) {              /* .unp */
        emitact(ptypeact, NULL, 0, (UBYTE)vtype);
        putalp(pmode);
        return c;
    }
    if ((UBYTE)exp != (UBYTE)vtype)
        mismatcherr();
    putalp(pmode);
    return c;
}

/* blitz2.s:5730 handlearr */
UWORD handlearr(UWORD type, UWORD pmode)
{
    struct var *v;
    struct type *t;

    exprtree_readfact(EXR_CANWRITE);    /* the function can write its elements */
    baseadd(&v, &t, pmode);
    if (type & 0x10)
        highadd(v, pmode);
    if (type & 0x08)
        sendtype(v, t);
    return getchar3();
}

/* blitz2.s:5742 sendtype - OK, type of array is gonna be put on stack */
void sendtype(struct var *v, struct type *t)
{
    UWORD opcode = (regat << 9) | 0x7000;

    if (v->flags & 1) {                 /* btst #0,7(a3): A Pointer */
        opcode = (opcode & 0xff00) | 3;
    } else {
        if (t->u.code >= 256)
            arrerr1();                  /* illegal type to send */
        opcode = (opcode & 0xff00) | B_((UBYTE *)t + 7);
    }
    emitact(pokeact, NULL, opcode, 0);  /* moveq #type,d regat */
    pushap(2);                          /* just a word. */
}

/* no asm counterpart: opcode of the load of an array's pointer or size into
   D(regat).  Fixed (#1456): from a4 for an array local to a procedure
   (varmode, of the array fetched last); the original always loaded from a5,
   so a library command got the wrong address of a local array. */
static UWORD basecode(void)
{
    UWORD opcode = (regat << 9) | fbase[0];

    if (varmode)
        opcode &= ~1;                   /* a5 -> a4 */
    return opcode;
}

/* blitz2.s:5759 baseadd - send base on stack or in reg */
void baseadd(struct var **v, struct type **t, UWORD pmode)
{
    UWORD namelen;          /* asm d2 after getvname */
    UWORD c = getchar3();

    getvname(c, &namelen);
    if (!(flagmask & 2))
        syntaxerr();
    *v = fetchvar(namelen, t, NULL);
    c = getchar3();
    if (c != ')')                       /* we just want a() or whatever */
        syntaxerr();
    if (added)
        noarrayerr();
    emitact(pokeact, NULL, ACT_TWO | basecode(), (UWORD)(*v)->offset);
    putalp(pmode);                      /* OK, we've got da base reg. */
}

/* blitz2.s:5781 highadd - send high end of array on stack: the code (the
   variable a->p, the push mode a->y; varmode as it was for this array:
   eval.h emitact).  The last size of a global array lies ndims longs above
   its pointer, that of a local one as many below it (dimwit). */
static void highaddact(struct expract *a)
{
    const struct var *v = a->p;
    WORD off;
    UWORD w;

    pokewd(basecode());
    off = v->ndims << 2;
    if (varmode)
        off = -off;
    off += v->offset;
    pokewd(off);
    w = regat << 9;
    if (a->y || regat >= 7) {
        /* we just pushed last parameter / last was d6, it must have been
           pushed too: we have to add to stack! */
        w |= pushadd[0];
    } else {
        w |= pushlast[0];
        w |= (UWORD)(regat - 1);
    }
    pokewd(w);
}

void highadd(struct var *v, UWORD pmode)
{
    emitact(highaddact, v, 0, pmode);
    pmode = (pmode & 0x00ff) | 0x100;   /* move.b #1,pmode */
    putalp(pmode);
}

/* blitz2.s:5822 getap.  An argument of unknown type is evalu2's
   maineval(1, type, -1); the push flag is 2 for the argument of an
   intrinsic (eval.h intrinsic_argpush, no asm counterpart). */
UWORD getap(UWORD *type)
{
    *type &= 7;                         /* 0-7 (unknown to string) */
    if (*type == 0)
        return maineval(intrinsic_argpush(), type, -1);
    return eval(type);
}

/* ============================================================ libraries */

/* blitz2.s:5826 resetlibs.  The relocations kept from the last pass
   freed (libforget: the copies of this pass replace them); no unit of a
   library with a unit table placed (libunitsreset, change
   compilerlib-routine-linking) */
void resetlibs(void)
{
    struct blitzlib *l;

    for (l = firstlib; l; l = l->next) {
        l->varoff = -1;
        l->flags &= ~LIBF_USED;
        libforget(l);
    }
    libunitsreset();
}

/* the lookups of findlib and looktoke kept (no asm counterpart; the comment
   at findlib) */
static struct blitzlib *varslib;        /* library allocvars, NULL: none */
static struct blitzlib *lastlib;        /* the library findlib found last */
static BOOL userblk;                    /* findlib may take a user library from tokblk */
#define TOKBLKUSED 64                   /* the libraries tokblk can name */
#define TOKBLKNONE 0xff                 /* tokblk: no library meets the block */
static FAR_BSS UBYTE tokblk[512];       /* by token >> 7: 1 + its tokused, 0: not known yet */
static FAR_BSS struct blitzlib *tokused[TOKBLKUSED];
static UWORD ntokused;

/* the kept lookups forgotten (fixlibs, freelibs: the list of the libraries
   or their ranges change) */
static void lookupsforget(void)
{
    memset(tokblk, 0, sizeof tokblk);
    ntokused = 0;
    varslib = lastlib = NULL;
    userblk = FALSE;
}

/* blitz2.s:5835 usevars.  DIFF: the library allocvars taken from the
   pointer fixlibs keeps (findlibnoerr's), not looked up for every
   variable */
struct blitzlib *usevars(void)
{
    return varslib ? uselib3(varslib, allocvars) : uselib(allocvars);
}

/* blitz2.s:5837 uselib - lib number in d1 - turn it on baby! */
struct blitzlib *uselib(UWORD libnum)
{
    return uselib3(findlib(libnum), libnum);
}

/* The relocations of a library used while an expression is built (no asm
   counterpart).  The use is made then, in the order of the source with
   the variables (exprtree.h); its relocations (addoff2) go into the list
   of the program's relocations when its code calls the library for the
   first time, so that the list has the order of the original, which added
   them in the middle of that code: they are kept per library used
   (relocpend) and moved into the list by the first uselib3 of the
   library while the code is written (relocsplice).  Relocations whose
   code is never written (the conversion a comparison drops, #1177) are
   freed at the end of the expression, as cmpownleft freed them
   (relocdrop).  Fixed (#1347): the table has no limit; an entry is made
   only for a library not used yet (LIBF_USED), so it never holds more
   entries than libraries are loaded.  The first NPENDSTATIC are static;
   a further entry moves the table into a block twice as large (pendgrow,
   "Out of Memory" if the system has none), given back by relocreset. */
#define NPENDSTATIC 32
/* a kept offset: the 8-byte node of addoff2 (blitz2.s:7006), in the
   order it was added */
struct capoff {
    struct capoff *next;
    ULONG offset;
};
struct pendreloc {
    struct blitzlib *lib;
    struct capoff *first;
};
static FAR_BSS struct pendreloc pendstatic[NPENDSTATIC];
static struct pendreloc *pendmore = NULL;   /* the grown table, or NULL */
static ULONG npendmax = NPENDSTATIC;        /* the entries the table holds */
static UWORD npendrelocs = 0;
static UWORD relocbase = 0;         /* the first entry of the unit being written */
static BOOL capturing = FALSE;
static struct capoff *capfirst, **captail;

/* the table in use */
static struct pendreloc *pendtab(void)
{
    return pendmore ? pendmore : pendstatic;
}

/* room for one more entry: a full table moved into a block twice as large */
static void pendgrow(void)
{
    struct pendreloc *t;

    if (npendrelocs < npendmax)
        return;
    t = doallocerr(npendmax * 2 * sizeof *t, MEMF_PUBLIC);
    memcpy(t, pendtab(), npendmax * sizeof *t);
    if (pendmore)
        FreeMem(pendmore, npendmax * sizeof *t);
    pendmore = t;
    npendmax *= 2;
}

/* the unit (exprtree.h) whose code is written next keeps the entries from
   here on (a constant computed while an expression is built has its own
   unit); returns the one before, for relocdrop */
UWORD relocunit(void)
{
    UWORD b = relocbase;

    relocbase = npendrelocs;
    return b;
}

/* addoff2 while a library is used for an expression being built: off kept */
BOOL reloccapture(ULONG off)
{
    struct capoff *n;

    if (!capturing)
        return FALSE;
    n = doallocerr(sizeof *n, MEMF_PUBLIC);
    n->offset = off;
    n->next = NULL;
    *captail = n;
    captail = &n->next;
    return TRUE;
}

static void relocsplice(struct blitzlib *l)
{
    struct pendreloc *t = pendtab();
    UWORD k;
    struct capoff *n;

    for (k = relocbase; k < npendrelocs && t[k].lib != l; k++)
        ;
    if (k == npendrelocs)
        return;
    /* into reloffs in their order; out of memory at a new block leaves the
       node not taken yet and those after it in the table (relocreset) */
    while ((n = t[k].first) != NULL) {
        offlist_add(&reloffs, n->offset);
        t[k].first = n->next;
        FreeMem(n, sizeof *n);
    }
    t[k] = t[--npendrelocs];
}

/* the unit's entries whose relocations were not taken freed; base: what
   relocunit returned */
void relocdrop(UWORD base)
{
    struct pendreloc *t = pendtab();
    struct capoff *n, *next;

    while (npendrelocs > relocbase) {
        for (n = t[--npendrelocs].first; n; n = next) {
            next = n->next;
            FreeMem(n, sizeof *n);
        }
    }
    relocbase = base;
}

/* no asm counterpart (asmlibs.h): the unit's entries put into the list */
void relockeep(void)
{
    while (npendrelocs > relocbase)
        relocsplice(pendtab()[relocbase].lib);
}

/* the number of entries (relocpending); the entries from the one from on
   freed (relocforget), the code that would take their relocations is not
   written: the conversion a comparison drops (#1177) */
UWORD relocpending(void)
{
    return npendrelocs;
}

void relocforget(UWORD from)
{
    struct pendreloc *t = pendtab();
    struct capoff *n, *next;

    while (npendrelocs > from) {
        for (n = t[--npendrelocs].first; n; n = next) {
            next = n->next;
            FreeMem(n, sizeof *n);
        }
    }
}

/* every entry freed (the reset of a statement, after a compile error in
   the middle of an expression), the grown table given back */
void relocreset(void)
{
    relocbase = 0;
    relocdrop(0);
    capturing = FALSE;
    if (pendmore) {
        FreeMem(pendmore, npendmax * sizeof *pendmore);
        pendmore = NULL;
        npendmax = NPENDSTATIC;
    }
}

/* The code of a library read from the file at its use (no asm
   counterpart; change acidlibs-on-demand, design D3 (a), D9).  uselib3a
   reads the code and the relocations of a library whose code is in the
   file into a temporary buffer (libtmpread), copies and relocates from it
   and frees it (libtmpfree); a use of another library inside (handlejsrs)
   may hold its own.  The buffers still held when an error ends the
   compile are freed by libsdone.  The relocations uselib3a applied to the
   copy are kept with the library (libkeep), so that libread takes a later
   read from the copy; freed when the next pass starts (resetlibs), on
   RELOAD ALL LIBS (b2_reloadlibs, which frees every library) and with the
   library (libforget). */
struct libtmp {
    struct libtmp *next;
    ULONG size;                         /* of the allocation */
    struct blitzlib *lib;
    ULONG pad;
    /* the code from the code start to the end of the hunk, then the
       file's next 12 bytes and the relocations (or the 4 bytes of
       HUNK_END) */
};
static struct libtmp *libtmps = NULL;

static void libfileread(struct blitzlib *l, ULONG off, UBYTE *buf, ULONG len);

static struct libtmp *libtmpread(struct blitzlib *l)
{
    ULONG codeoff = LIBREC(l)->codeoff;
    ULONG len = l->size - codeoff + (l->nrelocs ? 12 + (l->nrelocs << 2) : 4);
    struct libtmp *t = doallocerr(sizeof *t + len, MEMF_PUBLIC);

    t->size = sizeof *t + len;
    t->lib = l;
    t->next = libtmps;
    libtmps = t;
    libfileread(l, codeoff, (UBYTE *)(t + 1), len);
    return t;
}

static void libtmpfree(struct libtmp *t)
{
    struct libtmp **p = &libtmps;

    while (*p != t)
        p = &(*p)->next;
    *p = t->next;
    FreeMem(t, t->size);
}

/* Fixed (#1446): whether the error check area of l is left out of the
   program.  blitz2.s:5893, :5923, :6169 ask debugga, which RunErrsOff
   clears: a library first used there was copied without its checks, and a
   command of it in a checked section called its check behind the library.
   The option at the start of the compile (chklayout) decides now: a checked
   program has the area of every library; RunErrsOff and RunErrsOn still
   switch whether the checks are called. */
static BOOL noerrchk(const struct blitzlib *l, ULONG off)
{
    return l->errchkoff && !chklayout && off >= l->errchkoff;
}

/* the first n of the relocations rel of l that uselib3a applies (in the
   code, not in the error check area it leaves out) kept, and the end of
   its copy */
static void libkeep(struct blitzlib *l, const ULONG *rel, ULONG n, ULONG copyend)
{
    struct librec *rec = LIBREC(l);
    ULONG *a = NULL, i = 0;

    if (n) {
        a = doallocerr(n << 2, MEMF_PUBLIC);
        while (i < n) {
            ULONG reloc = *rel++;
            if (noerrchk(l, reloc))
                continue;
            if (reloc < rec->codeoff)
                continue;
            a[i++] = reloc;
        }
    }
    rec->applied = a;
    rec->napplied = (UWORD)n;
    rec->copyend = copyend;
}

void libforget(struct blitzlib *l)
{
    struct librec *rec = LIBREC(l);

    if (rec->applied)
        FreeMem(rec->applied, (ULONG)rec->napplied << 2);
    rec->applied = NULL;
    rec->napplied = 0;
    rec->copyend = 0;
}

static void libfilesclose(void);

void libsdone(void)
{
    while (libtmps) {
        LIBREC(libtmps->lib)->code = NULL;
        libtmpfree(libtmps);
    }
    libfilesclose();
}

static struct blitzlib *uselib3a(struct blitzlib *l, UWORD libnum);
static const UBYTE *libtoktab(const struct blitzlib *l);

/* the word at the relocation reloc of library l, which uselib3a and
   handlejsrs test for a tokejsr (bit 15).  A relocation's position is an
   offset as in the file; in a header that loadlibfile compacted (its code
   start moved: maxinfo, the end of the header in memory, is not codeoff)
   one below the code start no longer addresses its long.  That long is
   an offset (libhdr_compact refuses a header with a negative one), so its
   high word is not negative: 0 (change acidlibs-on-demand, design D5) */
static UWORD relocw(struct blitzlib *l, ULONG reloc)
{
    if (reloc < LIBREC(l)->codeoff && l->maxinfo != LIBREC(l)->codeoff)
        return 0;
    return libcodew(l, reloc);
}

/* blitz2.s:5841 uselib3 */
struct blitzlib *uselib3(struct blitzlib *l, UWORD libnum)
{
    struct blitzlib *r;

    if (exprtree_replaying()) {
        if (!cfetchmode && !(l->flags & LIBF_USED))
            internalerr();          /* not reached: used while it was built */
        relocsplice(l);
        return uselib3a(l, libnum);
    }
    if (!exprtree_building() || capturing || cfetchmode || (l->flags & LIBF_USED))
        return uselib3a(l, libnum);
    strletflush();                  /* the string libraries first (eval.h) */
    if (l->flags & LIBF_USED)
        return l;
    pendgrow();                     /* before capturing: nothing to lose */
    capturing = TRUE;
    capfirst = NULL;
    captail = &capfirst;
    r = uselib3a(l, libnum);
    capturing = FALSE;
    if (capfirst) {
        struct pendreloc *t = pendtab();

        t[npendrelocs].lib = l;
        t[npendrelocs++].first = capfirst;
    }
    return r;
}

/* The measuring pass of "make smallest code" (change acidlibs-on-demand,
   design D15): the option set and smallpass 0, the test of asmfixer.  Its
   output is discarded; it hands the next pass only the sizes alloxadj
   takes.  uselib3a reads no code of a library whose code is in the file
   then: the length from the header, and the token calls of its code
   (handlejsrs) from its tokejsr table (libtoktab), whose jsr goes to a
   scratch long instead of the copy, which is not made. */
static ULONG tjsrscratch;

static BOOL measuring(void)
{
    return (b2opts.smallest & B2OPT_ON) && !smallpass;
}

/* handlejsrs from the tokejsr table tab of a library (libent.h) */
static void handletoks(const UBYTE *tab)
{
    ULONG n = libtok_count(tab);
    const UBYTE *q = tab + 2;

    for (; n; n--, q += 4) {
        UWORD form = W_(q);
        if ((form & 0x8000) && !chklayout)  /* Fixed (#1446) */
            continue;                   /* in the error check area */
        maketjsr((ULONG)&tjsrscratch, W_(q + 2), form & 0x7fff, NULL);
    }
}

static struct blitzlib *uselib3a(struct blitzlib *l, UWORD libnum)
{
    UBYTE *p;
    ULONG from, end, len, dest, cp, napplied;
    ULONG codeoff = LIBREC(l)->codeoff;
    struct librec *rec;
    struct libtmp *tmp;
    const ULONG *relocs;
    const UBYTE *tok;

    if (cfetchmode) {
        if (!(l->flags & LIBF_CONSTOK))
            badconerr();                /* Can't use this Library! */
        return l;
    }
    if (l->flags & LIBF_USED) {         /* bset #7: already done.... */
        return l;
    }
    l->flags |= LIBF_USED;
    if (l->varoff != -1)
        return l;                       /* something already here */
    if (dirmode) {
        l->flags &= ~LIBF_USED;
        dirliberr();
    }

    /* @5866 is it a maximum type lib.... if so, create a varoff for it's
       structs..... */
    p = (UBYTE *)l + l->maxinfo;
    if (W_(p - 2)) {
        uselib(64335);
        varoff = (varoff + 1) & ~1;
        W_(p - 6) = varoff;
        varoff += 4;
        if (L_(p - 14))
            varoff += 4;
    }

    /* DIFF (change compilerlib-routine-linking, design D5): a library
       with a unit table (compilerlib) is not copied whole at its first
       use; libunitaddr places a unit with its closure at the first call
       of an entry in it.  Its use, variable slot and init/finit stay */
    if (libunitsof(l))
        goto varslot;

    /* change acidlibs-on-demand (design D3 (a)): the code and the
       relocations of a library whose code is in the file read into a
       temporary buffer, which is its code (LIBREC's code) until the
       relocations are done */
    rec = LIBREC(l);
    tmp = NULL;
    relocs = l->relocs;
    tok = NULL;
    if (!rec->code && measuring() && (tok = libtoktab(l)) != NULL
        && libtok_count(tok) == LIBTOK_NONE)
        tok = NULL;                     /* design D15: no table */
    if (!rec->code && !tok) {
        tmp = libtmpread(l);
        rec->code = (const UBYTE *)(tmp + 1);
        relocs = (const ULONG *)(rec->code + (l->size - codeoff) + 12);
    }

    /* @5885 copy the lib code: word by word from its start up to end, at
       least one word; the words from data1at on are not copied
       (nomemleft), lib passes them all the same */
    l->outaddr = lib;                   /* pc of lib */
    from = codeoff;                     /* start of lib */
    end = l->size;                      /* end of lib */
    if (l->errchkoff && !chklayout)     /* Fixed (#1446): see noerrchk */
        end = l->errchkoff;             /* copy only non-errchks */
    len = end > from ? (end - from + 1) & ~1UL : 2;
    dest = lib;
    cp = 0;
    if (dest < data1at) {
        cp = (data1at - dest + 1) & ~1UL;
        if (cp > len)
            cp = len;
        if (!tok)
            libread(l, from, (void *)dest, cp);
    }
    if (cp < len)
        nomemleft = -1;
    lib = dest + len;

    /* @5911 relocate library code! */
    napplied = 0;
    if (tok)
        handletoks(tok);                /* design D15: no copy */
    else if (l->nrelocs) {
        ULONG n = l->nrelocs;
        const ULONG *rp = relocs;
        const ULONG *first = NULL;
        ULONG jsrcount = 0;             /* no tokejsrs (yet!) */
        do {
            ULONG reloc = *rp++;
            LONG off;
            if (noerrchk(l, reloc))
                continue;               /* .next (do-while: tests --n) */
            if ((WORD)relocw(l, reloc) < 0 && jsrcount == 0) {
                first = rp;
                jsrcount = n;           /* number left to do! */
            }
            off = (LONG)(reloc - codeoff);
            if (off < 0)
                continue;
            off += l->outaddr;
            addoff2(off - pcat);
            if (nomemleft)
                continue;
            L_(off) += l->outaddr - codeoff;
            napplied++;
        } while (--n);
        if (jsrcount)
            handlejsrs(l, first - 1, jsrcount);
    }

    /* the code read from the file: the relocations applied kept, so
       that a later read of the code (tokecode, doajsr2, ajsruse, direct
       mode) takes it from the copy (libread); the buffer freed */
    if (tmp) {
        libkeep(l, relocs, napplied, from + cp);
        rec->code = NULL;
        libtmpfree(tmp);
    }

    /* @5959 var slot */
varslot:
    if (l->varkind == 0) {
        l->varoff = 0;
    } else {
        varoff = (varoff + 1) & ~1;
        l->varoff = varoff;
        if (libnum == 65235) {
            movestdn[1] = l->varoff;
            pusha3[1] = l->varoff;
            pusha32[1] = l->varoff;
            pulla3[1] = l->varoff;
            geta3[1] = l->varoff;
        }
        if (libnum == 64535) {
            dataget[1] = l->varoff;
            dataput[1] = l->varoff;
            rescode[3] = l->varoff;     /* rescode+6 */
            rescode2[1] = l->varoff;
        }
        varoff += 2;
        if (l->varkind >= 0)
            varoff += 2;
        usevars();
    }
    uselib2(l, l->initsub, libnum);
    uselib2(l, l->finitsub, libnum);
    return l;
}

/* blitz2.s:6003 fixjsrs - OK, we have to create code and fill in offsets
   for all tokejsrs done through the program.  Lists may grow while being
   processed (tokecode -> maketjsr): done in batches between sentinels.
   DIFF (#1477): in a program with a Defer Ctrl-C goes through seterrlib, which
   runs the open Defers and then jumps to ctrlcend (seterrargs, libcall.c) */
void fixjsrs(void)
{
    struct tokejsrnode *till = NULL;    /* do list till this... */
    struct tokejsrnode *node;

    while ((node = tokeslist) != till) {
        struct tokejsrnode *stop = node; /* next till... */
        do {
            struct addrnode *otill = NULL;
            struct addrnode *ofirst;
            while ((ofirst = node->offs) != otill) {
                UWORD tok = node->token == ctrlcend && errscope_defers() ? recctrlc : node->token;
                ULONG addr = tokecode(tok, node->form);
                if (!nomemleft) {
                    struct addrnode *o;
                    for (o = ofirst; o != otill; o = o->next)
                        L_(o->addr) = addr;
                }
                otill = ofirst;
            }
            node = node->next;
        } while (node != till);
        till = stop;
    }
}

/* .putcode of tokecode: generate a stub at pc */
static ULONG putcode_cute(struct blitzlib *bl, UBYTE *sub)
{
    ULONG old = pc;
    lasta6 = -1;
    cutejsr(bl, sub);
    pokewd(0x4e75);
    return old;
}

static ULONG putcode_lsub(struct blitzlib *bl, ULONG suboff)
{
    ULONG old = pc;
    lasta6 = -1;
    makelibsub(bl, suboff);
    pokewd(0x4e75);
    return old;
}

/* The error check fields of a form (before; the routine at +4, after at
   +8) that make tokecode build a stub.  Fixed (#1048): the original
   built the stub whenever a field is set, also without runtime error
   checking, where makelsub3 calls no check: the stub was only a jsr to
   the routine and an rts.  Without runtime error checking only bit 0 of
   before counts (the routine runs only in Blitz mode: makelsub3 checks
   that while compiling); the token call then goes straight to the
   routine.  An entry without a routine (only checks) keeps its stub:
   then only an rts. */
static ULONG tokechx(const UBYTE *before)
{
    ULONG chx = L_(before) | L_(before + 8);

    if (!(debugga & 0xff00) && L_(before + 4) != 0)     /* tst.b debugga */
        chx = L_(before) & 1;
    return chx;
}

/* blitz2.s:6047 tokecode - d1=token number, d2=form number!
   return d7, address to jsr! */
ULONG tokecode(UWORD tok, UWORD form)
{
    struct blitzlib *bl;
    UBYTE *sub = b2findtoke(tok, &bl);
    WORD formsleft;
    ULONG off;

    blitzmode &= ~0x8000;
    if (form & 0x4000) {
        form &= ~0x4000;
        blitzmode |= 0x8000;
    }
    formsleft = form;
    if (W_(sub) == 0)
        goto simple;
    if (B_(sub + 1) & 0x04)
        b2tokeerr();
    if (B_(sub + 1) & 0x08)
        b2tokeerr();

    /* OK, it's a complex sorta token... */
    sub += 6;                           /* skip node */
    for (;;) {
        UWORD info = W_(sub);
        sub += 2;
        if ((WORD)info < 0)
            b2tokeerr();
        sub = (UBYTE *)(((ULONG)sub + (info & 255) + 1) & ~1UL);
        if (--formsleft < 0)
            break;
        sub = skiplibreg(sub) + 12;     /* .loop2 / .skip */
    }
    if (W_(sub) != 0)
        goto go4it;                     /* libs to fetch.... */
    if (tokechx(sub + 2))
        goto go4it;                     /* error chx... (Fixed (#1048)) */
    if (B_(sub + 9) & 1)
        goto go4it;                     /* ditto... */
    off = L_(sub + 6);                  /* sub offset */
    if ((libcodew(bl, off) & 0xf000) == 0xa000)
        goto go4it;
penis:
    /* DIFF (change compilerlib-routine-linking): the address from
       libunitaddr, which places the unit of a library with a unit table
       (compilerlib) at its first call; off - codeoff + outaddr as the
       original for every other library */
    return libunitaddr(bl, off);
go4it:
    return putcode_cute(bl, sub);

simple:
    if (formsleft)
        b2tokeerr();
    if (W_(sub + 6))
        goto be4it;
    if (tokechx(sub + 8))
        goto be4it;                     /* Fixed (#1048) */
    if (B_(sub + 15) & 1)
        goto be4it;
    off = L_(sub + 12);
    if ((libcodew(bl, off) & 0xf000) != 0xa000)
        goto penis;
be4it:
    return putcode_lsub(bl, (ULONG)(sub - (UBYTE *)bl));
}

/* no asm counterpart (change seterr-scope): the address of a routine for code
   that is written now.  tokecode takes the mode from the form and leaves
   blitzmode at it, so the form is that of the source here */
ULONG tokeaddr(UWORD tok)
{
    return tokecode(tok, blitzmode < 0 ? 0x4000 : 0);
}

/* blitz2.s:6138 freetlist */
void freetlist(void)
{
    struct tokejsrnode *t = tokeslist;

    tokeslist = NULL;
    while (t) {
        struct tokejsrnode *nx;
        struct addrnode *offs = t->offs;
        while (offs) {
            struct addrnode *o = offs;
            offs = offs->next;
            FreeMem(o, 8);
        }
        nx = t->next;
        FreeMem(t, 12);
        t = nx;
    }
}

/* blitz2.s:6158 handlejsrs - a2=first, d2=how many to do. */
void handlejsrs(struct blitzlib *l, const ULONG *relocs, ULONG count)
{
    do {
        ULONG reloc = *relocs++;
        UWORD form = relocw(l, reloc);
        UWORD tok;
        if ((WORD)form >= 0)
            continue;
        if (noerrchk(l, reloc))
            continue;
        form &= 0x7fff;                 /* to offset number */
        tok = libcodew(l, reloc + 2);
        reloc = reloc - LIBREC(l)->codeoff + l->outaddr;
        maketjsr(reloc, tok, form, NULL);
    } while (--count);
}

/* blitz2.s:6189 maketjsr - d3=address to poke jsr into, d4=token number,
   d5=offset number; bit 14 of d5=1 if BLITZ type. */
UBYTE *maketjsr(ULONG addr, UWORD tok, UWORD form, struct blitzlib **libp)
{
    struct tokejsrnode *t;
    struct addrnode *o;
    struct blitzlib *l;
    UBYTE *sub;

    for (t = tokeslist; t; t = t->next)
        if (t->token == tok && t->form == form)
            break;
    if (!t) {                           /* None done yet...make one up! */
        t = doallocerr(12, MEMF_PUBLIC);
        t->next = tokeslist;
        tokeslist = t;
        t->token = tok;
        t->form = form;
        t->offs = NULL;
    }
    o = doallocerr(8, MEMF_PUBLIC);
    o->addr = addr;
    o->next = t->offs;
    t->offs = o;
    sub = b2findtoke(tok, &l);            /* use this library - NOW! */
    if (libp)
        *libp = l;
    return sub;
}

/* blitz2.s:6237 uselib2 */
void uselib2(struct blitzlib *l, ULONG off, UWORD self)
{
    if (!off)
        return;
    /* the list of a sub record in the header (acidlibs, deflibs), or in
       the code (userlibs such as RWE's: libread) */
    off += 6;
    for (;;) {
        UWORD libnum = libcodew(l, off);
        off += 2;
        if (!libnum)
            break;
        if (libnum != self)
            uselib(libnum);
        off += 2;
    }
}

/* blitz2.s:6253 findlibnoerr */
struct blitzlib *findlibnoerr(UWORD libnum)
{
    struct blitzlib *l;

    for (l = firstlib; l; l = l->next)
        if (l->libnum == (WORD)libnum)
            return l;
    return NULL;
}

/* blitz2.s:6264 findlib - find lib number d1 - return in a1.
   DIFF: the original walks the list of the libraries for every lookup
   (blitz2.s:6264-6299 findlib and findtoke take about a quarter of its
   compile time).  Here looktoke keeps per block of 128 tokens the first
   library in list order whose range meets it (tokblk, tokused, entered at
   the first lookup of a token of the block, only for the libraries used);
   a lookup then begins there instead of at firstlib.  A user library
   (number 0 to 255) has the tokens from number * 128 + 1 on (fixlibs), so
   findlib takes it from the block of its number when that names a
   library of the number: no library before it in the list has the number,
   as one would meet the block too, unless its range is empty (userblk:
   no user library has an empty range).  Another number takes the
   library found last (lastlib), allocvars the one fixlibs keeps
   (varslib, usevars).  The library, the sub and the errors are the
   walk's; the kept lookups are forgotten where the list or the ranges
   change (lookupsforget). */
static struct blitzlib *tokblklib(UWORD tok);

struct blitzlib *findlib(UWORD libnum)
{
    struct blitzlib *l = lastlib;

    if (libnum < 256 && userblk) {
        l = tokblklib(libnum << 7);
        if (l && l->libnum == (WORD)libnum)
            return l;
    } else if (l && l->libnum == (WORD)libnum)
        return l;
    for (l = firstlib; l; l = l->next)
        if (l->libnum == (WORD)libnum)
            return lastlib = l;
    noliberr(libnum);
}

/* the first library in list order whose range meets the block of 128
   tokens of tok (NULL: none), kept in tokblk */
static struct blitzlib *tokblklib(UWORD tok)
{
    UWORD b = tok >> 7, k = tokblk[b];
    struct blitzlib *l;

    if (k == TOKBLKNONE)
        return NULL;
    if (k)
        return tokused[k - 1];
    for (l = firstlib; l; l = l->next)
        if (l->firsttoken < l->lasttoken && l->firsttoken >> 7 <= b
            && (UWORD)(l->lasttoken - 1) >> 7 >= b)
            break;
    if (!l)
        tokblk[b] = TOKBLKNONE;
    else if (ntokused < TOKBLKUSED) {
        tokused[ntokused++] = l;
        tokblk[b] = (UBYTE)ntokused;
    }
    return l;
}

/* no asm counterpart; replaces blitz2.s:6277-6299 findtoke up to .found
   and 6307-6316 .userlib, .next - the lookup of the token tok: its lib
   (*libp) and its sub, without the use of the lib (.found's uselib3); the
   walk begins at the first library that meets tok's block (findlib) */
UBYTE *looktoke(UWORD tok, struct blitzlib **libp)
{
    struct blitzlib *l;
    UBYTE *sub;
    UWORD cur = tok;

    for (l = tokblklib(tok); ; l = l->next) {
        if (!l)
            notokerr(tok);
        if (cur >= l->firsttoken && cur < l->lasttoken)
            break;
    }
    /* lib found!  (system and user libs are walked the same way; the
       original's user lib variant has its token check commented out) */
    sub = l->subs;
    while (cur != l->firsttoken) {
        cur--;
        sub = *(UBYTE **)(sub + 2);
    }
    *libp = l;
    return sub;
}

/* blitz2.s:6277 findtoke - d1=token. return a2.l=lib, a3.l=sub.  The
   lookup is looktoke, .found's use of the lib is here. */
UBYTE *b2findtoke(UWORD tok, struct blitzlib **libp)
{
    struct blitzlib *l;
    UBYTE *sub = looktoke(tok, &l);

    uselib3(l, l->libnum);              /* .found: set lib# */
    if (libp)
        *libp = l;
    return sub;
}

/* the libraries of a BigLib image buf (each file: its length, then the
   hunk contents; a length 0 ends it) linked in after *tail, their
   records (structs.h, librec) in their hunk headers (part of
   blitz2.s:6322 loadlibgroup) */
static void linklibgroup(UBYTE *buf, struct node **tail, UWORD group)
{
    UBYTE *p = buf;

    for (;;) {
        ULONG filelen = L_(p);
        ULONG size;
        struct blitzlib *s;
        struct librec *rec;
        UBYTE *r;
        p += 4;
        if (!filelen)
            break;
        s = (struct blitzlib *)(p + 32);
        (*tail)->next = (struct node *)s;   /* link in. */
        *tail = (struct node *)s;
        p += filelen;
        /* fix stuff - done by loadalib */
        rec = LIBREC(s);
        size = rec->hunksize * 4;       /* number of longwords -> bytes */
        rec->code = NULL;               /* fixlibs */
        rec->filepos = 0;
        rec->codeoff = 0;
        rec->allocsize = 0;             /* the group buffer's */
        rec->group = group;
        rec->applied = NULL;
        rec->copyend = 0;
        rec->napplied = 0;
        s->size = size;
        s->nrelocs = 0;                 /* no relocs */
        r = (UBYTE *)s + size + 12;     /* reloc info. */
        if (r >= p)
            continue;                   /* is it over? */
        s->nrelocs = L_(r - 8);         /* number of relocs. */
        s->relocs = (ULONG *)r;         /* pointer to relocs. */
    }
}

/* Fixed (#1178), no asm counterpart: the compiler's own library
   compilerlib (libs/compilerlib: library 64030, the routines of a Quick
   under a Long type so far), a BigLib image in the program.  Writable:
   fixlibs and uselib3 write their links and fields into it as into a
   loaded one; linked again by every loadlibs, never freed. */
static UBYTE compilerlibs[] __attribute__((aligned(4))) = {
#embed "compilerlib.big"
    , 0, 0, 0, 0
};

/* No asm counterpart (change compilerlib-routine-linking, design D3,
   D5): compilerlib's unit table (libs/compilerlib/compilerlib.lunits,
   written by blitzlib units; shared/libunits/libunits.h), embedded beside
   it.  The build checks that it belongs to compilerlib.big (blitzlib
   unitmatch: number, code length, CRC-32, at most LIBUNITS_MAX units;
   programs/blitz2/CMakeLists.txt).  compilerlib is the only library with
   a table: libunitsof gives NULL for every other one, which is linked
   whole as before. */
static const UBYTE compilerunits[] __attribute__((aligned(4))) = {
#embed "compilerlib.lunits"
};

/* the room for the addresses of compilerlib's units (blitzlib unitmatch
   --max-units in the build) */
#define LIBUNITS_MAX 64

/* a library with a unit table: the table and the program address of each
   unit in this pass (0: not placed; libunits_place).  Kept here, not in
   struct blitzlib or struct librec (design D5 has them there): the
   structure's layout is the library file's (its sub table follows at 48)
   and a BigLib image's record fills the 32 bytes of its hunk header */
struct libunitsat {
    struct blitzlib *lib;               /* NULL: no table attached */
    struct libunits t;
    uint32_t addr[LIBUNITS_MAX];
};
static struct libunitsat compilerunitsat;

/* compilerlib's table attached to its library (fixlibs, after every
   load): only if the table reads and names the library's number and the
   length of its code.  blitz2 never computes the CRC-32 over a library's
   code (design D3: the build compares it); a table that does not match
   is ignored and the library linked whole. */
static void libunitsattach(void)
{
    struct blitzlib *l = (struct blitzlib *)(compilerlibs + 4 + 32);
    struct libunitsat *u = &compilerunitsat;

    u->lib = NULL;
    if (libunits_read(&u->t, compilerunits, sizeof compilerunits)
        || u->t.nunits > LIBUNITS_MAX
        || !libunits_match(&u->t, (uint16_t)l->libnum, l->size - LIBREC(l)->codeoff, NULL))
        return;
    u->lib = l;
    libunitsreset();
}

struct libunitsat *libunitsof(struct blitzlib *l)
{
    return compilerunitsat.lib == l && l ? &compilerunitsat : NULL;
}

void libunitsreset(void)
{
    if (compilerunitsat.lib)
        memset(compilerunitsat.addr, 0, sizeof compilerunitsat.addr);
}

/* libunits_place's work on the program (design D5): a unit copied to
   the library area by uselib3a's rule (from data1at on nothing is
   copied: nomemleft, the sizes still count), its relocated longs written
   where it was copied, a program relocation for each */
static void unitcopy(void *ctx, uint32_t off, uint32_t len, uint32_t dest)
{
    ULONG cp = 0;

    if (dest < data1at) {
        cp = (data1at - dest + 1) & ~1UL;
        if (cp > len)
            cp = len;
        libread(ctx, off, (void *)dest, cp);
    }
    if (cp < len)
        nomemleft = -1;
}

static uint32_t unitreadl(void *ctx, uint32_t off)
{
    return libcodel(ctx, off);
}

static void unitwritel(void *ctx, uint32_t dest, uint32_t value)
{
    (void)ctx;
    if (!nomemleft)
        L_(dest) = value;
}

static void unitreloc(void *ctx, uint32_t dest)
{
    (void)ctx;
    addoff2(dest - pcat);
}

/* No asm counterpart (change compilerlib-routine-linking): asmlibs.h.
   The program address of offset off of library l; places the unit of a
   library with a unit table with its closure at its first call */
ULONG libunitaddr(struct blitzlib *l, ULONG off)
{
    struct libunitsat *u = libunitsof(l);
    struct libunits_ops ops = { l, unitcopy, unitreadl, unitwritel, unitreloc };
    uint32_t n, a, at;

    if (!u)
        return off - LIBREC(l)->codeoff + l->outaddr;
    n = libunits_find(&u->t, off);
    if (n == LIBUNITS_NONE)
        internalerr();          /* not reached: the build puts every entry in a unit */
    if (dirmode) {
        /* design D6: a placed unit in the program; else the resident
           copy, where the unit has no relocation (none in its closure
           then); else as a library the program does not use */
        if (u->addr[n])
            return (u->addr[n] & ~1UL) + (off - libunits_start(&u->t, n));
        if (LIBREC(l)->code && libunits_relfirst(&u->t, n) == libunits_relend(&u->t, n))
            return libcodeaddr(l, off);
        dirliberr();
    }
    /* design D5: never placed while an expression tree is built (its code
       is written at the replay); not reached */
    if (exprtree_building() && !exprtree_replaying())
        internalerr();
    at = lib;
    a = libunits_place(&u->t, u->addr, n, &at, &ops);
    lib = at;
    return a + (off - libunits_start(&u->t, n));
}

/* The files acidlibs and deflibs (no asm counterpart; change
   acidlibs-on-demand, design D7): their names, their size and date when
   they were loaded, and the handle of a compile (or of a direct mode
   line) that reads code from the file: opened at its first read
   (libfileread), closed at its end (libsdone) */
struct libfile {
    const char *name;
    LONG size;
    struct DateStamp date;
    BPTR fh;
};
static struct libfile libfiles[2] = {
    { acidname, 0, { 0, 0, 0 }, 0 },    /* LIBG_ACID */
    { b2defname, 0, { 0, 0, 0 }, 0 },   /* LIBG_DEF */
};
#define LIBFILE(group)  (&libfiles[(group) - LIBG_ACID])
static FAR_BSS struct FileInfoBlock libfib __attribute__((aligned(4)));

/* the size and date of the file of group; FALSE if it cannot be
   examined */
static BOOL libfilestat(UWORD group, LONG *size, struct DateStamp *date)
{
    BPTR lk = Lock((CONST_STRPTR)LIBFILE(group)->name, ACCESS_READ);
    BOOL ok;

    if (!lk)
        return FALSE;
    ok = Examine(lk, &libfib) != 0;
    UnLock(lk);
    if (!ok)
        return FALSE;
    *size = libfib.fib_Size;
    *date = libfib.fib_Date;
    return TRUE;
}

/* the file of group as it was at the load (size and date): 0; 1: it
   cannot be examined (not found), 2: it has changed */
static int libfilecheck(UWORD group)
{
    const struct libfile *lf = LIBFILE(group);
    LONG size;
    struct DateStamp date;

    if (!libfilestat(group, &size, &date))
        return 1;
    if (size != lf->size || date.ds_Days != lf->date.ds_Days
        || date.ds_Minute != lf->date.ds_Minute || date.ds_Tick != lf->date.ds_Tick)
        return 2;
    return 0;
}

BOOL libkeephelp = FALSE;

/* blitz2.s:6322 loadlibgroup for acidlibs and deflibs (change
   acidlibs-on-demand, design D8): the libraries of the file of group
   (len bytes) one at a time through one temporary buffer, which grows to
   the largest library's image, linked in after *tail.  Each library gets
   its own allocation: its record, its header (the hunk up to the code
   start) and, for a library whose code stays in memory (deflibs, a
   LIBF_CONSTOK library, whose code the constant evaluation runs in
   place), the rest of its image as in the file; the code of the others
   is read at compile time from the file position in the record
   (libread).  The header is kept without its help texts (design D5:
   libhdr_compact, which maps the header's offsets; libhelptext reads a
   help text from the file), except for a LIBF_CONSTOK library (its code
   runs in place behind its header), a library libhdr_compact refuses and
   with libkeephelp.  Behind the header of a library whose code stays in
   the file its tokejsr table (design D15, libtok_build; libtoktab): the
   token calls of its code, for the measuring pass of "make smallest
   code", which reads no code (uselib3a); then its entry table (design
   D14, libent_build; libtab): the words of the code the compiler reads at
   the start of a routine, so that no read of a few bytes goes to the
   file.  A library whose image is broken
   (libhdr_split, libhdr_walk) is left out, as one that cannot be read
   (#3); out of memory leaves the library out, with the notice (#369), and
   the rest of the group when the temporary buffer or the work area of
   the compaction and the table (which grows to the largest header's
   LIBHDR_WORK) cannot grow. */
static void loadlibfile(ULONG len, UWORD group, struct node **tail)
{
    struct libfile *lf = LIBFILE(group);
    BPTR fh;
    UBYTE *buf = NULL;
    uint32_t *work = NULL;              /* libhdr_compact's and libent_build's
                                           work area */
    ULONG bufsize = 0, worksize = 0, pos = 0;

    if (!len)
        return;
    if (!libfilestat(group, &lf->size, &lf->date))
        return;
    fh = Open((CONST_STRPTR)lf->name, MODE_OLDFILE);
    if (!fh)
        return;
    for (;;) {
        ULONG filelen, hdr, rest, asize, need;
        uint32_t nent, tabsize, toksize;
        struct libhdr_file f;
        struct libhdr_info info;
        struct librec *rec;
        struct blitzlib *l;
        BOOL constok, resident;

        if (Read(fh, &filelen, 4) != 4 || !filelen)
            break;
        pos += 4;
        if (filelen > bufsize) {
            if (buf)
                FreeMem(buf, bufsize);
            bufsize = (filelen + 3) & ~3UL;
            buf = doallocmem(bufsize, MEMF_PUBLIC);
            if (!buf) {
                nomemnote();
                break;
            }
        }
        if ((ULONG)Read(fh, buf, filelen) != filelen)
            break;
        pos += filelen;
        if (libhdr_split(buf, filelen, &f) || f.hunk != 32
            || libhdr_walk(buf + 32, f.hunklen, &info))
            continue;                   /* broken: left out */
        constok = (W_(buf + 32 + 12) & LIBF_CONSTOK) != 0;
        resident = group == LIBG_DEF || constok;
        need = 0;
        if (!constok && !libkeephelp)
            need = LIBHDR_WORK(info.codestart);
        if (!resident && LIBENT_WORK(info.codestart) > need)
            need = LIBENT_WORK(info.codestart);
        if (need > worksize) {
            if (work)
                FreeMem(work, worksize * 4);
            worksize = need;
            work = doallocmem(worksize * 4, MEMF_PUBLIC);
            if (!work) {
                nomemnote();
                break;
            }
        }
        /* the header: compacted in place (the bytes from the code start
           on stay), its length the new code start; else as in the file */
        hdr = 0;
        if (!constok && !libkeephelp)
            hdr = libhdr_compact(buf + 32, f.hunklen, buf + f.relocs, f.nrelocs, 1,
                                 work, worksize);
        if (!hdr)
            hdr = info.codestart;
        /* behind it, for a library whose code stays in memory, the rest of
           the image as in the file: code, relocations, HUNK_END; for the
           others their tokejsr table and their entry table (none: their
           reads go to the file) */
        rest = resident ? filelen - 32 - info.codestart : 0;
        nent = tabsize = toksize = 0;
        if (!resident) {
            toksize = libtok_build(buf + 32, f.hunklen, hdr, info.codestart, buf + f.relocs,
                                   f.nrelocs, NULL);
            nent = libent_build(buf + 32, f.hunklen, hdr, info.codestart, work, worksize,
                                &tabsize);
        }
        asize = sizeof *rec + hdr + rest + toksize + tabsize;
        rec = doallocmem(asize, MEMF_PUBLIC);
        if (!rec) {
            nomemnote();
            continue;
        }
        l = (struct blitzlib *)(rec + 1);
        memcpy(l, buf + 32, hdr);
        memcpy((UBYTE *)l + hdr, buf + 32 + info.codestart, rest);
        if (toksize)
            libtok_build(buf + 32, f.hunklen, hdr, info.codestart, buf + f.relocs, f.nrelocs,
                         (UBYTE *)l + hdr);
        if (tabsize)
            libent_write(buf + 32, info.codestart, work, nent, (UBYTE *)l + hdr + toksize);
        rec->code = resident ? (UBYTE *)l + hdr : NULL;
        rec->filepos = pos - filelen + 32 + info.codestart;
        rec->codeoff = info.codestart;
        rec->allocsize = asize;
        rec->group = group;
        rec->applied = NULL;
        rec->copyend = 0;
        rec->napplied = 0;
        rec->hunksize = f.hunklen >> 2;
        l->size = f.hunklen;
        l->nrelocs = f.nrelocs;
        l->relocs = resident && f.nrelocs
                    ? (ULONG *)(rec->code + (f.relocs - 32 - info.codestart)) : NULL;
        (*tail)->next = (struct node *)l;   /* link in. */
        *tail = (struct node *)l;
    }
    if (work)
        FreeMem(work, worksize * 4);
    if (buf)
        FreeMem(buf, bufsize);
    Close(fh);
}

/* blitz2.s:6374 loadlibs - use libslist to load in used libs dir contents */
void loadlibs(void)
{
    struct node *tail = (struct node *)&firstlib;

    /* Fixed (#1178): compilerlib first, so that its tokens are found
       whatever library set follows */
    linklibgroup(compilerlibs, &tail, LIBG_PROG);
    /* blitz2.s:6318 deflibsat, 6319 acidlibsat: each library has an
       allocation of its own (freelibs) */
    loadlibfile(acidlibs, LIBG_ACID, &tail);
    loadlibfile(deflibs, LIBG_DEF, &tail);
    /* all libs read in, now to link 'em up. */
    tail->next = NULL;
    blitzlibsat = tail;
    loadblitzlibs();                    /* falls through */
}

/* blitz2.s:6392 loadblitzlibs - load in blitz libs only! */
void loadblitzlibs(void)
{
    UBYTE *dst = b2undobuffer;
    const char *src = libsdir;
    UBYTE *namepos;
    struct node *node = (struct node *)&libslist; /* lib names! */
    struct node *tail = blitzlibsat;

    while ((*dst++ = *src++) != 0)
        ;
    if (!libsdir[0]) {
        /* asm: a0 == undobuffer after reading undobuffer[-1] */
        dst = b2undobuffer;
    } else {
        dst -= 2;
        /* DIFF: '/' as in the compiler of the CD (2.10, docs/v2.10, #2);
           blitz2.s tests ':', and the default libsdir already ends with
           '/': "blitz2:userlibs//dir" (AmigaDOS: parent directory) */
        if (*dst++ != '/')
            *dst++ = '/';
    }
    namepos = dst;                      /* store first pos for chars */

    for (;;) {
        struct libsnode *ln;
        UBYTE *fpos;
        BPTR lk;

        node = node->next;
        if (!node) {
            tail->next = NULL;
            fixlibs();
            return;
        }
        ln = (struct libsnode *)node;
        if (!ln->used)
            continue;
        dst = namepos;                  /* add dir name to libsdir */
        src = ln->name;
        while ((*dst++ = *src++) != 0)
            ;
        fpos = dst;                     /* pointer for lib name */
        lk = Lock((STRPTR)b2undobuffer, ACCESS_READ);
        if (!lk)
            continue;                   /* .exdone2 */
        fpos[-1] = '/';
        if (Examine(lk, namebufffib)) {
            /* O.K. for exnext loop.... */
            while (ExNext(lk, namebufffib)) {
                const UBYTE *s;
                UBYTE *d;
                if (namebufffib->fib_DirEntryType >= 0)
                    continue;
                if (endininfo((char *)namebuff + 8))
                    continue;
                s = namebuff + 8;
                d = fpos;
                while ((*d++ = *s++) != 0)
                    ;
                loadalib((STRPTR)b2undobuffer, &tail);
            }
        }
        UnLock(lk);                     /* .exdone */
    }
}

/* blitz2.s:6470 loadalib - filename pointed to by d1, dos base in a6,
   lib in a3.  The library's record (structs.h, librec) starts its
   allocation. */
void loadalib(STRPTR name, struct node **tail)
{
    BPTR fh = Open(name, MODE_OLDFILE);
    ULONG size;
    struct librec *rec;
    struct blitzlib *l;
    struct node *prev, *prevnext;
    LONG got;

    if (!fh)
        return;                         /* .openerr */
    /* Fixed (#3): a header or structure that cannot be read completely
       leaves the library out (blitz2.s reads on with what the buffers
       held) */
    if (Read(fh, optstuff, 32) != 32) {
        Close(fh);
        return;
    }
    size = L_(optstuff + 28) << 2;      /* long words to read */
    /* a structure of 0 long words is left out silently, as one that
       cannot be read (blitz2.s: AllocMem of 0 bytes fails) */
    rec = size ? doallocmem(sizeof *rec + size, MEMF_PUBLIC) : NULL;
    if (!rec) {
        /* Fixed (#369): out of memory leaves the library out, with the
           notice */
        if (size)
            nomemnote();
        Close(fh);
        return;
    }
    rec->code = NULL;                   /* fixlibs */
    rec->filepos = 0;
    rec->codeoff = 0;
    rec->allocsize = sizeof *rec + size;
    rec->group = LIBG_USER;
    rec->applied = NULL;
    rec->copyend = 0;
    rec->napplied = 0;
    rec->hunksize = L_(optstuff + 28);
    l = (struct blitzlib *)(rec + 1);
    if ((ULONG)Read(fh, l, size) != size) { /* read in struct */
        FreeMem(rec, rec->allocsize);
        Close(fh);
        return;
    }
    prev = *tail;
    prevnext = prev->next;
    prev->next = (struct node *)l;
    *tail = (struct node *)l;
    l->size = size;
    l->nrelocs = 0;
    got = Read(fh, optstuff, 12);
    /* Fixed (#3): signed compare - a read error (-1) ends the reading like
       a short file (blitz2.s: cmp.l #12,d0 / bcs, unsigned) */
    if (got >= 12) {
        ULONG cnt = L_(optstuff + 4);
        ULONG rsize = cnt << 2;         /* length of reloc info */
        l->nrelocs = cnt;
        l->relocs = doallocmem(rsize, MEMF_PUBLIC); /* pointer to reloc mem */
        /* Fixed (#993): reloc data that cannot be read completely leave
           the library out, as a short header or structure (#3); blitz2.s
           does not check this Read and relocates with what the new
           allocation held.  Fixed (#369): so does out of memory, with
           the notice.  Fixed (#1175): a count of 0 is no failure (no
           relocs, nothing read, nothing freed: nrelocs 0); blitz2.s
           allocates 0 bytes through the editor's extalloc, which takes
           AllocMem's 0 as out of memory */
        if (!l->relocs && rsize) {
            nomemnote();
            prev->next = prevnext;
            *tail = prev;
            FreeMem(rec, rec->allocsize);
        } else if ((ULONG)Read(fh, l->relocs, rsize) != rsize) {
            prev->next = prevnext;
            *tail = prev;
            freelib(l);
        }
    }
    Close(fh);                          /* .closeup */
}

/* blitz2.s:6525 fixlibs - fill in blanks in lib list: tokens, links etc */
void fixlibs(void)
{
    struct node *tail = (struct node *)lasttoken;
    struct blitzlib *l;
    jmp_buf jb;
    jmp_buf *volatile olderr;

    lookupsforget();                    /* the ranges are set here */
    nummaxs = 0;
    for (l = firstlib; l; l = l->next) {
        WORD token = l->libnum;
        UBYTE *p;
        ULONG link, dummy;

        if (token >= 0) {               /* user lib */
            token = (token << 7) + 1;
            l->firsttoken = token;
        }
        /* .syslib: system libs (negative lib number) keep the token range
           stored in the lib file (e.g. memlib $c000.., see the equates at
           blitz2.s 72-250); only user libs get libnum*128+1 above */
        p = l->subs;
        link = (ULONG)&dummy;           /* dummy first link (asm: temp1) */
        for (;;) {
            UWORD kind = W_(p);
            if ((WORD)kind < 0)
                break;                  /* .next */
            L_(link) = (ULONG)p;
            link = (ULONG)p + 2;        /* last link for subs */
            p += 6;
            if (kind == 8)
                goto addtoke;
            if ((kind & 15) == 0) {
                /* skip sys sub */
                p = skiplibreg(p) + 12;
                token++;                /* in case it's a user lib */
                continue;
            }
            if (kind & 4) {             /* amiga lib */
                p += 4;
                while (!(*p++ & 0x80))
                    ;
                p = aligna1(p);
                goto addtoke;
            }
            /* process standard function or statement */
            for (;;) {
                UWORD f = W_(p);
                p += 2;
                if ((WORD)f < 0)
                    break;
                p += f & 255;
                p = aligna1(p);
                p = skiplibreg(p) + 12;
            }
        addtoke:
            tail->next = (struct node *)p;
            tail = (struct node *)p;
            p += 4;
            W_(p) = token;
            p += 2;
            while (*p++)
                ;
            while (*p++)
                ;
            p = aligna1(p);
            token++;
        }
        if (l->libnum >= 0)
            l->lasttoken = token;
        p += 2;
        if (L_(p)) {
            p += 4;
            nummaxs++;
            p += 22;
        } else
            p += 4;
        l->maxinfo = p - (UBYTE *)l;
        /* a library of a BigLib image in memory or a userlib: the
           header as in the file, the code follows the max-info block
           (loadlibfile sets them for acidlibs and deflibs) */
        if (!LIBREC(l)->codeoff) {
            LIBREC(l)->codeoff = l->maxinfo;
            LIBREC(l)->code = p;
        }
    }
    tail->next = NULL;

    /* Fixed (#960): a user library's range ends where the range of
       another loaded user library begins, if that lies inside it.
       blitz2.s counts every entry, nullsubs included, so doslib (127
       calls, then init and finit) ran to $FE81, exec's first token
       (Supervisor_), and findtoke found that token in doslib.  The
       nullsubs are reached through the header, not by token.  A library
       whose next number is free keeps its entries behind its block
       (AmiBlitz3's Mildred, library 15, and library 217 have commands
       there) */
    for (l = firstlib; l; l = l->next) {
        struct blitzlib *o;

        if (l->libnum < 0)
            continue;
        for (o = firstlib; o; o = o->next)
            if (o->libnum >= 0 && o->firsttoken > l->firsttoken
                && o->firsttoken < l->lasttoken)
                l->lasttoken = o->firsttoken;
    }
    varslib = findlibnoerr(allocvars);
    userblk = TRUE;
    for (l = firstlib; l; l = l->next)
        if (l->libnum >= 0 && l->firsttoken >= l->lasttoken)
            userblk = FALSE;

    /* change compilerlib-routine-linking: compilerlib's unit table */
    libunitsattach();

    /* asm: errstack=a7, errcont=.cont, ezerr=-1: a missing memlib/ffplib
       resumes at .cont (rts) */
    olderr = errjmp;
    errjmp = &jb;
    ezerr = -1;
    if (setjmp(jb)) {
        errjmp = olderr;
        return;                         /* .cont */
    }
    memlib = findlib(65530);            /* get address of mem lib */
    ffplib = findlib(64935);
    errjmp = olderr;                    /* DIFF: asm never restored errstack */
}

/* blitz2.s:6618 skiplibreg */
UBYTE *skiplibreg(const UBYTE *p)
{
    for (;;) {
        UWORD w = W_(p);
        p += 2;
        if (!w)
            break;
        p += 2;
    }
    return (UBYTE *)p;
}

/* blitz2.s:6629 aligna1 */
UBYTE *aligna1(const void *p)
{
    return (UBYTE *)(((ULONG)p + 1) & ~1UL);
}

/* blitz2.s:6635 freeblitzlibs */
void freeblitzlibs(void)
{
    struct blitzlib *l = (struct blitzlib *)blitzlibsat->next;

    blitzlibsat->next = NULL;
    while (l) {
        struct blitzlib *nx = l->next;
        freelib(l);
        l = nx;
    }
    frlibslist();                       /* tail: beq frlibslist */
}

void freelib(struct blitzlib *l)
{
    struct librec *rec = LIBREC(l);

    libforget(l);
    if (!rec->allocsize)
        return;
    /* a userlib's relocations have an allocation of their own; those of
       a library of acidlibs or deflibs are part of its allocation or in
       the file */
    if (rec->group == LIBG_USER && l->nrelocs)
        FreeMem(l->relocs, l->nrelocs << 2);
    FreeMem(rec, rec->allocsize);
}

/* the compile error text, then the file's name (design, Q2 (a)) */
static NORETURN void liberr(const char *text, const char *name)
{
    static char msg[sizeof "Library file not readable: " + 32];

    strcpy(msg, text);
    strncat(msg, name, sizeof msg - strlen(msg) - 1);
    err(msg);
}

/* the bytes [off, off + len) of the code of library l (from offset
   codeoff on) in the file of its group, at the record's file position
   (change acidlibs-on-demand, design D7) */
static void libfileread(struct blitzlib *l, ULONG off, UBYTE *buf, ULONG len)
{
    const struct librec *rec = LIBREC(l);
    struct libfile *lf = LIBFILE(rec->group);

    if (!lf->fh) {
        /* the first read: the file must be the one loaded (size and
           date as at the load) */
        int c = libfilecheck(rec->group);

        if (c == 1)
            liberr("Library file not found: ", lf->name);
        if (c == 2)
            liberr("Library file changed: ", lf->name);
        lf->fh = Open((CONST_STRPTR)lf->name, MODE_OLDFILE);
        if (!lf->fh)
            liberr("Library file not found: ", lf->name);
    }
    if (Seek(lf->fh, rec->filepos + (off - rec->codeoff), OFFSET_BEGINNING) == -1
        || (ULONG)Read(lf->fh, buf, len) != len)
        liberr("Library file not readable: ", lf->name);
}

ULONG libhelptext(UWORD tok, char *buf, ULONG size)
{
    struct blitzlib *l;
    const struct librec *rec;
    struct libhdr_ent e;
    ULONG p, hsize, off, len;
    uint32_t n;
    UWORD ent;
    UBYTE *h;
    BPTR fh;
    BOOL ok;

    for (l = firstlib; l; l = l->next)
        if (tok >= l->firsttoken && tok < l->lasttoken)
            break;
    if (!l || !size)
        return 0;
    rec = LIBREC(l);
    if (rec->group != LIBG_ACID && rec->group != LIBG_DEF)
        return 0;
    /* its entry: the one whose token node has the number (fixlibs), in
       the header in memory */
    p = LIBHDR_STRUCT;
    for (ent = 0; ; ent++) {
        if (libhdr_next((const uint8_t *)l, l->maxinfo, &p, &e, NULL, NULL) <= 0)
            return 0;
        if (e.node && W_((UBYTE *)l + e.node + 4) == tok)
            break;
    }
    /* the header as in the file, from the file as it was loaded */
    if (libfilecheck(rec->group))
        return 0;
    hsize = rec->codeoff;
    h = doallocmem(hsize, MEMF_PUBLIC);
    if (!h)
        return 0;
    fh = Open((CONST_STRPTR)LIBFILE(rec->group)->name, MODE_OLDFILE);
    ok = fh && Seek(fh, rec->filepos - hsize, OFFSET_BEGINNING) != -1
         && (ULONG)Read(fh, h, hsize) == hsize;
    if (fh)
        Close(fh);
    len = 0;
    if (ok && (off = libhdr_help(h, hsize, ent, &n)) != 0) {
        len = n < size - 1 ? n : size - 1;
        memcpy(buf, h + off, len);
        buf[len] = 0;
    }
    FreeMem(h, hsize);
    return len;
}

/* the handles of libfileread closed */
static void libfilesclose(void)
{
    UWORD i;

    for (i = 0; i < sizeof libfiles / sizeof libfiles[0]; i++)
        if (libfiles[i].fh) {
            Close(libfiles[i].fh);
            libfiles[i].fh = 0;
        }
}

/* the tokejsr table of library l (design D15): behind its header, for a
   library of acidlibs whose code stays in the file (loadlibfile; fixlibs'
   maxinfo is the header's length); NULL: none */
static const UBYTE *libtoktab(const struct blitzlib *l)
{
    const struct librec *rec = LIBREC(l);

    if (rec->group != LIBG_ACID || (l->flags & LIBF_CONSTOK)
        || rec->allocsize <= sizeof *rec + l->maxinfo)
        return NULL;
    return (const UBYTE *)l + l->maxinfo;
}

/* the entry table of library l (design D14): behind its tokejsr table;
   NULL: none */
static const UBYTE *libtab(const struct blitzlib *l)
{
    const UBYTE *t = libtoktab(l);

    if (!t)
        return NULL;
    t += libtok_size(t);
    if ((ULONG)(t - (const UBYTE *)LIBREC(l)) >= LIBREC(l)->allocsize)
        return NULL;
    return t;
}

/* the bytes [off, off + len) of the code of library l that are not in
   memory: from its entry table, else from the file */
static void libfileget(struct blitzlib *l, ULONG off, UBYTE *buf, ULONG len)
{
    const UBYTE *t = libtab(l);

    if (t && libent_get(t, LIBREC(l)->codeoff, off, buf, len))
        return;
    libfileread(l, off, buf, len);
}

/* libcode_read's reader of the bytes it does not have */
static int libfilecb(void *ctx, uint32_t off, uint8_t *buf, uint32_t len)
{
    libfileget(ctx, off, buf, len);
    return 0;
}

/* the bytes [off, off + len) of library l as in the file into buf:
   below the code start from its header in memory, the code from memory
   (resident, or uselib3a's buffer), from its copy in the library area,
   from its entry table (the words at a routine's start) or from the
   file */
void libread(struct blitzlib *l, ULONG off, void *buf, ULONG len)
{
    const struct librec *rec = LIBREC(l);
    UBYTE *d = buf;

    if (off < rec->codeoff) {           /* the header */
        ULONG n = rec->codeoff - off;
        if (n > len)
            n = len;
        memcpy(d, (const UBYTE *)l + off, n);
        d += n;
        off += n;
        len -= n;
    }
    if (!len)
        return;
    if (rec->code)
        memcpy(d, rec->code + (off - rec->codeoff), len);
    else if (rec->copyend) {
        /* used in this pass: from its copy in the library area, the
           relocations applied undone; what was not copied from the
           file (libcode.h) */
        struct libcode c;

        c.copy = (const uint8_t *)l->outaddr;
        c.outaddr = l->outaddr;
        c.codeoff = rec->codeoff;
        c.copyend = rec->copyend;
        c.relocs = (const uint32_t *)rec->applied;
        c.nrelocs = rec->napplied;
        c.read = libfilecb;
        c.ctx = l;
        libcode_read(&c, off, d, len);
    } else
        libfileget(l, off, d, len);
}

UWORD libcodew(struct blitzlib *l, ULONG off)
{
    UWORD w;

    libread(l, off, &w, 2);
    return w;
}

ULONG libcodel(struct blitzlib *l, ULONG off)
{
    ULONG v;

    libread(l, off, &v, 4);
    return v;
}

ULONG libcodeaddr(struct blitzlib *l, ULONG off)
{
    const struct librec *rec = LIBREC(l);

    return (ULONG)(rec->code + (LONG)(off - rec->codeoff));
}

/* blitz2.s:6653 freelibs - free up all memory used by libs */
void freelibs(void)
{
    struct blitzlib *l;

    libsdone();
    freeblitzlibs();
    /* the libraries of acidlibs and deflibs (blitz2.s: their group
       buffers deflibsat, acidlibsat) */
    l = firstlib;
    firstlib = NULL;
    while (l) {
        struct blitzlib *nx = l->next;
        freelib(l);
        l = nx;
    }
    L_(lasttoken) = 0;
    lookupsforget();
}

/* blitz2.s:6680 freemacs */
void freemacs(void)
{
    struct macro *last = lastresmac;
    struct macro *p = last->next;

    last->next = NULL;
    while (p) {
        struct macro *m = p;
        if (m->textlen)
            FreeMem(m->text, m->textlen);
        p = p->next;
        FreeMem(m, m->len);
    }
}

/* blitz2.s:6701 freeasms */
void freeasms(void)
{
    struct asmnode *p = firstasm;

    firstasm = NULL;
    while (p) {
        struct asmnode *n = p;
        p = p->next;
        FreeMem(n, n->size);
    }
}

/* ============================================================ data1 */

/* blitz2.s:6714 pokedata1b - byte into data1 */
void pokedata1b(UBYTE b)
{
    if (data1 >= data2at) {
        nomemleft = -1;
        data1 += 1;
        return;
    }
    B_(data1) = b;
    data1 += 1;
}

/* blitz2.s:6725 pokedata1l */
void pokedata1l(ULONG l)
{
    pokedata1((UWORD)(l >> 16));
    pokedata1((UWORD)l);                /* falls through into pokedata1 */
}

/* blitz2.s:6729 pokedata1 - poke word in d1 into data block */
void pokedata1(UWORD w)
{
    if (data1 >= data2at) {
        nomemleft = -1;
        data1 += 2;
        return;
    }
    W_(data1) = w;
    data1 += 2;
}
