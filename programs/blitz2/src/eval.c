/*
 * eval.c - chunk 06, blitz2.s 8451-10683: poking object code, type
 * conversion, the expression evaluator (precedence climbing with
 * compile-time constant folding), operator code generators and the
 * expression elements (numbers, variables, functions, strings ...).
 * See notes/survey-06.md and eval.h.
 *
 * Register mapping used throughout:
 *   asm d0 (current char)   -> return value UWORD c
 *   asm d2 (type, in/out)   -> UWORD *type
 *   asm d3 (offset/value)   -> parameters
 *   asm d1 (opcode)         -> local `opcode`
 *   regat                   -> global (D register of the result)
 */
#include "blitz2.h"
#include "exprtype.h"
#include "exprtree.h"
#include "exprarith.h"
#ifdef BLITZ2_SIZECHECK
#include "sizecheck.h"
#endif
#include "exprtyping.h"
#include "stackcheck.h"
#include <proto/exec.h>
#include <string.h>

/* exprtype.c's types are those of structs.h */
_Static_assert((int)ET_BYTE == (int)T_BYTE && (int)ET_WORD == (int)T_WORD && (int)ET_LONG == (int)T_LONG
               && (int)ET_QUICK == (int)T_QUICK && (int)ET_FLOAT == (int)T_FLOAT
               && (int)ET_ADDR == (int)T_ADDR && (int)ET_STRING == (int)T_STRING,
               "exprtype.h: the types of structs.h");

/* ======================================================= local templates */
/* Code copied into the generated program; bytes from build/blitz2.lst
   (tools/asmlisting.py), checked against the shipped binary. */

/* blitz2.s:8600 overchk .code1/.code2/.code3 */
static UWORD overchk_code[] = {
    0x2F00,                            /* .code1 move.l d0,-(a7) */
    0x201F,                            /* .code2 move.l (a7)+,d0 */
    0x2000,                            /* .code3 move.l d0,d0 */
};

/* blitz2.s:8767 ceos */
static UWORD ceos[] = {
    0x421B,                            /* ceos clr.b (a3)+ */
};

/* blitz2.s:8803 somecode..codeisok (16 bytes) */
static UWORD somecode[] = {
    0x0C80, 0x0001, 0x0000,            /* +0  somecode cmpi.l #65536,d0 */
    0x6500, 0x0008,                    /* +6  somecode2 bcs.w codeisok */
    0x4EB9, 0x0000, 0x0000,            /* +10 jsr 0 */
};
#define somecode2 (&somecode[3])

/* blitz2.s:8964 ststfix / 8966 pushut */
static UWORD ststfix[] = {
    0x584F,                            /* ststfix addq.w #4,a7 */
    0x3F00,                            /* pushut move d0,-(a7) */
};
#define pushut (&ststfix[1])

/* blitz2.s:9178 mseq..cmp2 */
static UWORD mseq[] = {
    0x57C0,                            /* +0  mseq seq d0 */
    0x56C0,                            /* +2  msne sne d0 */
    0x5DC0,                            /* +4  mslt slt d0 */
    0x5FC0,                            /* +6  msle sle d0 */
    0x5EC0,                            /* +8  msgt sgt d0 */
    0x5CC0,                            /* +10 msge sge d0 */
    0xB000,                            /* +12 cmp0 cmp.b d0,d0 */
    0xB040,                            /* +14 cmp1 cmp d0,d0 */
    0xB080,                            /* +16 cmp2 cmp.l d0,d0 */
};
#define msne (&mseq[1])
#define mslt (&mseq[2])
#define msle (&mseq[3])
#define msgt (&mseq[4])
#define msge (&mseq[5])
#define cmp0 (&mseq[6])
#define cmp1 (&mseq[7])
#define cmp2_ (&mseq[8])

/* blitz2.s:9947 addrcode..addrcodef (8 bytes, patched in place by doaddr) */
static UWORD addrcode[] = {
    0x206D, 0x0000,                    /* +0 addrcode move.l 0(a5),a0 */
    0xD0C0,                            /* +4 add d0,a0 (add.l: Fixed (#939)) */
    0x2008,                            /* +6 move.l a0,d0 */
};
#define addrcodef (&addrcode[4])

/* blitz2.s:9966 usedcode..usedfix (40 bytes, patched in place by doused) */
static UWORD usedcode[] = {
    0x202D, 0x0000,                    /* +0  usedcode move.l 0(a5),d0 */
    0x6604,                            /* +4  bne.s ucodeskip */
    0x70FF,                            /* +6  moveq #-1,d0 */
    0x6006,                            /* +8  bra.s usedcodef */
    0x90AD, 0x0000,                    /* +10 ucodeskip sub.l 0(a5),d0 */
    0xE048,                            /* +14 ucodediv lsr #8,d0 */
    0x202D, 0x0000,                    /* +16 usedcode2 move.l 0(a5),d0 */
    0x6604,                            /* +20 bne.s ucodeskip2 */
    0x70FF,                            /* +22 moveq #-1,d0 */
    0x6008,                            /* +24 bra.s usedcodef2 */
    0x90AD, 0x0000,                    /* +26 ucodeskip2 sub.l 0(a5),d0 */
    0xE048,                            /* +30 lsr #8,d0 */
    0xE048,                            /* +32 ucodediv2 lsr #8,d0 */
    0x2F00,                            /* +34 usedprep move.l d0,-(a7) */
    0x201F,                            /* +36 useddone move.l (a7)+,d0 */
    0x2000,                            /* +38 usedfix move.l d0,d0 */
};
#define ucodeskip  (&usedcode[5])
#define ucodediv   (&usedcode[7])
#define usedcodef  (&usedcode[8])
#define usedcode2  (&usedcode[8])
#define ucodeskip2 (&usedcode[13])
#define ucodediv2  (&usedcode[16])
#define usedcodef2 (&usedcode[17])
#define usedprep   (&usedcode[17])
#define useddone   (&usedcode[18])
#define usedfix    (&usedcode[19])

/* blitz2.s:10615 deca3 */
static UWORD deca3[] = {
    0x534B,                            /* deca3 subq #1,a3 */
};

/* ============================================================== globals */

ULONG bigpc = 0;            /* 8512 */
UBYTE *usedfrom = 0;        /* 8707 */
WORD unknown = 0;           /* 8801 */
/* 8962: stack use at the start of the current maineval2 (dynamic scope:
   sbtolong reads it, reached through convtable handlers that take no
   parameters; saved/restored by maineval2 like the asm) */
static WORD thisstuse = 0;
WORD fuckpos = 0;           /* 10303 */
UWORD evaldepth = 0;        /* no asm counterpart (eval.h) */
/* Fixed (#1178), no asm counterpart: D(regat) holds a raw Quick (16.16)
   while the type so far is Long.  varcont sets it instead of cutting the
   Quick to a whole number at fetch; every consumer of the value takes
   the Quick with its fraction (operate, mixedop) or rounds it down where
   the original's value stays (rawcut: shifts, logic operators, Mod, Not,
   the end of the expression) */
static BOOL rawq = FALSE;
/* Fixed (#1182), no asm counterpart: the type of D(regat) was lowered by
   a comparison: the value is a comparison's boolean (a Word, as cpoke
   leaves it), or computed from one, in a type below the type so far.
   compareop's result sets it; getelement2 clears it; a bracket, Not and
   a minus keep the one of their operand; any other operator gives it to
   its result if one of its operands has it (operate), a nested evaluation
   (maineval2: a function argument, an array index) starts and ends
   without it */
static BOOL cmpres = FALSE;
/* Fixed (#1179), no asm counterpart: the next maineval2 evaluates a later
   array index (idxnext, set by arrevalchk), the current one does
   (laterindex, saved by maineval2: a nested evaluation, a function
   argument or the index of an index, starts without it), and the
   operator doop runs has two Word values (wordop, set by doop: both
   forthent.wordval): dotimesl and dodivl compute it inline */
static BOOL idxnext = FALSE;
static BOOL laterindex = FALSE;
static BOOL wordop = FALSE;
/* the intrinsics (no asm counterpart, see intrinsics[]): the number of
   elements getelement2 has begun, and where the right side of the last
   assignment began (intrinsic_let: its evaldepth and the number of its
   first element) */
static ULONG elemcount = 0;
static UWORD letdepth = 0;
static ULONG letelem = 0;
/* the state of the armed intrinsic (intrcur): INTR_ARMED until getap
   takes its argument, INTR_ARG while maineval2 compiles it, INTR_QUICK
   when maineval2 accepted it (no type word), INTR_DONE when
   intrinsic_code emitted the code.  Nested calls in the argument save and
   restore it (libfunction). */
enum { INTR_IDLE, INTR_ARMED, INTR_ARG, INTR_QUICK, INTR_DONE };
static const struct intrinsic *intrcur = NULL;
static UWORD intrstate = INTR_IDLE;
/* the accepted argument is a 48.16 value whose result p5exit writes
   (intrinsic_q48): set while the argument is built until libcallnode
   takes it, and while libexit emits the call */
static BOOL intrwide = FALSE;
/* Fixed (#1070): the element getelement2 fetches next is negated (an odd
   number of '-' in front of it); it hands a literal's sign on as litneg */
static BOOL negnext;

/* ============================================ the build and the emission
   No asm counterpart.  An expression is built before its code is written:
   it is read, typed, its variables and labels made and its libraries used
   in the order of the source, and each part of its code is an action
   (exprtree.h, struct expract), recorded in the order the original wrote
   that code.  The evaluation that began the unit (maineval2 outside one)
   runs the actions when the whole expression is built.  An action writes
   its code from its node and the emitter's state (pc, lasta6, sbgot,
   stackuse, the facts of the code before it...), with regat, varmode and
   evaldepth as they were where its part was read (ctx).  What the build
   decides from the code the original had written by then, it decides from
   what it has read and recorded: the records below. */

/* the elements pending at once: the entries of the original's forthstack
   (blitz2.s:9715); the next one is "Expression too Complex" (element0).
   The typing pass's stack and its nested evaluations are bounded by it
   (P5STACK, P5MARKS) */
#define EVALPENDING 32

/* the forthstack (blitz2.s:9715) as the build has it: per pending element
   whether it is a constant (constgot 0) and a Byte or Word value (#1179) */
static struct {
    UWORD constgot;
    UBYTE wordval;
} bforth[EVALPENDING];
static UWORD nbforth = 0;

/* the actions recorded (their number), the last one that writes code;
   the action of the last conversion a value's code ends in (#1177: the
   conversion a comparison drops), the last literal made a whole number and
   the minus signs after it (#1186: fraclitfloat), and whether a string
   base is got (sbasegot, set by makesbase's code); whether the code
   built may use the string work area or a3 (bstrwork, a unit's strwork) */
static ULONG actseq = 0, codeseq = 0, prevcodeseq = 0;
static struct {
    ULONG seq;
    UWORD from, to, depth, relocs;
    struct exprnode *leaf;
} bconv;
static struct {
    ULONG seq, before, last;
    struct exprnode *leaf, *neg;     /* the literal, its last run of minus signs */
    UWORD negs;                      /* the minus signs */
} blit;
static BOOL bsbase = FALSE, bstrwork = FALSE;
/* the action of the last value whose code ends in a byte's ext.w, of the
   last integer constant (the code before it, its leaf), for #978; and the
   runs of minus signs right after that constant (the action of the last
   one, the last run), for cmpconst */
static ULONG bbyte = 0;
/* what the element read last is: its leaf, the BINOP of a bracket around
   an operator, NULL behind a minus sign or NOT (exprtree_strleaf) */
static struct exprnode *elemnode = NULL;
static struct {
    ULONG seq, before, last;
    struct exprnode *leaf, *neg;
} bcst;

/* the string elements whose uses of the string library are held back
   (strletflush) */
static UWORD strpend = 0;
/* the right side of a string assignment (eval.h strletarm): its evaldepth,
   the decision */
static struct {
    BOOL armed;
    UWORD depth, direct;
    const struct exprnode *target;
} slet;

/* no asm counterpart (#1441): the Case being read (selcase) is tried with
   the value of its Select kept below its registers; regfull: they do not
   suffice, so its code is not written and it is read again with d0 free */
static BOOL regtry = FALSE, regfull = FALSE;

/* no asm counterpart: the expression needs a register beyond d7 */
static void regsout(void)
{
    if (!regtry)
        conmemerr();                /* "Expression too Complex" */
    regfull = TRUE;
}

/* no asm counterpart: the state of the build reset (prepstack).
   Fixed (#1215): also the states a compile error inside an expression
   leaves set (the next index, the next element's minus sign, the armed
   intrinsic), so that they do not reach the next statement or compile. */
static void p5reset(void);
/* the unit being built has code of the typing pass (#1216, unitwrite), or
   may use a library without a call of it (strmark) */
static BOOL p5unit = FALSE;

void exprbuildreset(void)
{
    nbforth = 0;
    bconv.seq = blit.seq = bcst.seq = bbyte = 0;
    elemnode = NULL;
    slet.armed = FALSE;
    slet.direct = 0;
    strpend = 0;
    p5reset();
    idxnext = FALSE;
    negnext = FALSE;
    intrcur = NULL;
    intrstate = INTR_IDLE;
    intrwide = FALSE;
}

/* no asm counterpart: the state an action is written in, recorded where
   it is read */
static void actctx(struct expract *a)
{
    a->ctx[0] = regat;
    a->ctx[1] = (UWORD)varmode;
    a->ctx[2] = evaldepth;
}

/* no asm counterpart (exprtree.h): the action a run, in the state it was
   recorded in */
void exprtree_runact(struct expract *a)
{
    regat = a->ctx[0];
    varmode = (WORD)a->ctx[1];
    evaldepth = a->ctx[2];
    a->fn(a);
}

/* no asm counterpart (eval.h): the action fn with p, x and y, recorded
   when an expression is built, else run at once; nocode: it writes no
   code (it records a position or a state) */
static void negemit(struct expract *a);
static void convprep(UWORD from, UWORD to);
static void overuse(UWORD token);

static struct expract *recordact(exprtree_actfn *fn, void *p, ULONG x, UWORD y, BOOL nocode)
{
    struct expract *a;

    if (!exprtree_building()) {
        /* outside an expression the code is written at once (the action
           kept in the arena until the statement ends, as one recorded) */
        a = exprtree_alloc(sizeof *a);
        exprtree_memset(a, 0, sizeof *a);
        a->fn = fn;
        a->p = p;
        a->x = x;
        a->y = y;
        actctx(a);
        fn(a);
        return a;
    }
    a = exprtree_act(fn);
    a->p = p;
    a->x = x;
    a->y = y;
    actctx(a);
    actseq++;
    if (!nocode) {
        prevcodeseq = codeseq;
        codeseq = actseq;
        /* #1186: only the minus signs of a Byte or Word may follow the
           literal */
        if (blit.seq) {
            if (fn == negemit && y < T_LONG) {
                blit.last = codeseq;
                ((struct exprnode *)p)->left = blit.neg;
                blit.neg = p;
                blit.negs += ((struct exprnode *)p)->op;
            } else
                blit.seq = 0;
        }
        /* cmpconst: the minus signs right after the integer constant */
        if (bcst.seq && bcst.last == prevcodeseq && fn == negemit) {
            bcst.last = codeseq;
            ((struct exprnode *)p)->left = bcst.neg;
            bcst.neg = p;
        }
    }
    return a;
}

struct expract *emitact(exprtree_actfn *fn, void *p, ULONG x, UWORD y)
{
    return recordact(fn, p, x, y, FALSE);
}

struct expract *stateact(exprtree_actfn *fn, void *p, ULONG x, UWORD y)
{
    return recordact(fn, p, x, y, TRUE);
}

/* no asm counterpart: a library used while the expression is read (a
   function's lookup, Used, Addr, Maximum, an OS library): the use now,
   and an action where its code is written that takes the library's
   relocations into the program's list there (uselib3, asmlibs.c) */
static void useact(struct expract *a)
{
    uselib3((struct blitzlib *)a->p, (UWORD)a->x);
}

UBYTE *findtokeact(UWORD tok, struct blitzlib **libp)
{
    UBYTE *sub = b2findtoke(tok, libp);

    stateact(useact, *libp, (*libp)->libnum, 0);
    return sub;
}

struct blitzlib *uselibact(UWORD libnum)
{
    struct blitzlib *bl = uselib(libnum);

    stateact(useact, bl, libnum, 0);
    return bl;
}

/* no asm counterpart: actions of a few words of code (x: the first word,
   y: the second; one word without ACT_TWO) */
void pokeact(struct expract *a)
{
    pokewd((UWORD)a->x);
    if (a->x & 0x10000UL)
        pokewd(a->y);
}

/* forward declarations of the internal routines */
static void fdo2(WORD lvo);
static void bytetof2(void);
static void qtof2(UWORD tok);
static void floattolong2(void);
static void wordtoquick_(void);
static void quicktob2(void);
static UWORD eval3(UWORD *type);
static UWORD eval4(UWORD *type, unsigned kind);
static UWORD element(UWORD c, UWORD *type);
static BOOL intrinsic_quick(UWORD type);
static UWORD intrinsic_q48(void);
static UWORD eval2(UWORD *type, UWORD *c, unsigned *op);
static UWORD doop(struct opentry *op, UWORD type, BOOL words);
static void mixedop(struct opentry *op, const struct exprtype_bin *d);
static void doplus2(UWORD opcode);
static UWORD getelement(UWORD *type);
static UWORD getelement2(UWORD *type);
static void domylib(UWORD tok);
static void domylibns(UWORD tok, UWORD nosave);
static void doflib(WORD lvo);
static void makesbase(void);
static UWORD variable(UWORD c, UWORD *type);
static UWORD function(UWORD c, UWORD *type);
static UWORD afunction(UWORD oldtype, UWORD *type, UWORD namelen);
static void dopusha3(void);
static void dopulla3(void);
/* the typing pass (the end of this file) */
struct p5node;
enum { P5L_CONT = 1, P5L_CONST, P5L_OTHER };     /* the kinds of leaf */
static void p5reset(void);
static void p5begin(void);
static __attribute__((noinline)) BOOL p5end(UWORD asked, WORD unk, UWORD *type, struct exprnode *e, WORD push, BOOL cond, BOOL wide);
static BOOL p5caseok;        /* the Case evaluated is a constant (selcasefits) */
static BOOL p5casefold;      /* an operation of constants, of the whole value p5caseq from 128 to 65535 (#1302) */
static BOOL p5casebits;      /* selcasefits took it as the byte or word it stands for (#1302) */
static void p5leaf(struct exprnode *l, unsigned kind);
static void p5pileaf(struct exprnode *l);
static void p5elemdone(struct expract *prev);
static void p5wrap(unsigned kind, struct exprnode *x, struct expract *prev, struct expract *act);
static void p5binop(struct exprnode *n, struct expract *act);
static void p5divzero(const struct exprnode *n, const struct exprtype_bin *d);
static BOOL p5relaxbin(const struct exprnode *n, struct exprtype_bin *d);
static void p5constfloatbin(const struct exprnode *n);
static BOOL p5relaxnot(UWORD t);
static BOOL p5active(void);
static void p5exit(struct exprnode *e, WORD push);
static void p5check(const struct expract *a);


/* ============================================ Poking to Object code stuff */

/* blitz2.s:8453 pokewda5s */
void pokewda5s(UWORD w)
{
    if (varmode)
        w &= ~1;                    /* bclr #0,d1: source reg a5 -> a4 */
    pokewd(w);
}

/* blitz2.s:8463 pokela5d */
void pokela5d(ULONG l)
{
    if (procmode)                   /* sic: procmode, not varmode */
        l &= ~(1UL << 25);
    pokel(l);
}

/* blitz2.s:8468 pokela5s - falls through into pokel */
void pokela5s(ULONG l)
{
    if (varmode)
        l &= ~(1UL << 16);
    pokel(l);
}

/* blitz2.s:8472 pokel */
void pokel(ULONG l)
{
    pokewd((UWORD)(l >> 16));
    pokelc(l);                      /* falls through into pokelc */
}

/* blitz2.s:8474 pokelc */
void pokelc(ULONG l)
{
    pokewd((UWORD)l);               /* falls through into pokewd */
}

/* blitz2.s:8476 pokewd - poke d1.w into pc - not an opcode; Fixed (#969):
   the pad byte of the alignment is written as 0 (the original skips it) */
void pokewd(UWORD w)
{
    ULONG at;

    zeropc((pc + 1) & ~1UL);        /* addq.l #1,pc / bclr #0,pc+3 */
    at = pc;
    if (at >= libat) {
        nomemleft = -1;             /* .over */
        at += 2;
    } else {
        W_(at) = w;
        at += 2;
    }
    pc = at;                        /* .ms */
    if (at > bigpc && !cfetchmode)
        bigpc = at;
}

/* blitz2.s:8496 pokebyte */
void pokebyte(UBYTE b)
{
    ULONG at = pc;

    if (at >= libat) {
        nomemleft = -1;
        at += 1;
    } else {
        B_(at) = b;
        at += 1;
    }
    pc = at;
    if (at > bigpc && !cfetchmode)
        bigpc = at;
}

/* blitz2.s:8514 pokecode - a0=start of code to poke, a1=end */
void pokecode(const UWORD *start, const UWORD *end)
{
    do
        pokewd(*start++);
    while (start < end);
}

/* blitz2.s:8525 pokecode2 */
void pokecode2(const UWORD *start, const UWORD *end)
{
    do
        pokewd(*start++);
    while (start < end);
}

/* ======================================================== type conversion */

/* blitz2.s:8533 bytetoword - nothing (bytes are ext.w'd when fetched,
   see varcont) */
void bytetoword(void)
{
    /* Below should ALWAYS be done when something is fetched
       (move #$4880,d1 / or regat,d1 / bra pokewd - commented out) */
}

/* blitz2.s:8541 bytetolong - falls through into wordtolong */
void bytetolong(void)
{
    bytetoword();
    wordtolong();
}

/* blitz2.s:8543 wordtolong - ext.l Dn */
void wordtolong(void)
{
    pokewd(0x48c0 | regat);
}

/* blitz2.s:8546 bytetoquick - falls through into wordtoquick */
void bytetoquick(void)
{
    bytetoword();
    wordtoquick_();
}

/* blitz2.s:8548 wordtoquick - swap Dn / clr.w Dn */
void wordtoquick(void)
{
    wordtoquick_();
}

static void wordtoquick_(void)
{
    pokewd(0x4840 | regat);
    pokewd(0x4240 | regat);
}

/* blitz2.s:8554 bytetofloat - falls through into bytetof2 */
void bytetofloat(void)
{
    bytetolong();
    bytetof2();
}

/* blitz2.s:8556 bytetof2 - SPFlt; falls through into fdo2 */
static void bytetof2(void)
{
    fdo2(-36);
}

/* blitz2.s:8557 fdo2 - call FFP routine lvo on D(regat) */
static void fdo2(WORD lvo)
{
    ULONG push, pull;

    libjsr[1] = (UWORD)lvo;         /* move d1,libjsr+2 */
    savereg(&push, &pull);
    pokemovem(push);
    tokejsr(getffpbase);
    ritetod0();
    pokel(L_(libjsr));
    ritefromd0();
    pokemovem(pull);
}

/* blitz2.s:8570 wordtobyte - falls through into overchk */
void wordtobyte(void)
{
    overchk(wtobover);
}

/* blitz2.s:8573 overchk - d1=overflow check routine. */
void overchk(UWORD token)
{
    if (!(debugga >> 8))                            /* tst.b debugga */
        return;
    if (!(b2opts.ovfcheck & B2OPT_ON))       /* overflow checking? */
        return;
    if (cfetchmode)
        return;
    if (regat) {
        pokewd(overchk_code[0]);                    /* move.l d0,-(a7) */
        pokewd(regat | overchk_code[2]);            /* move.l Dn,d0 */
        tokejsr(token);                             /* bsr .isok */
        pokewd(overchk_code[1]);                    /* move.l (a7)+,d0 */
        return;
    }
    /* .isok: movem.l d0-d7/a0-a6 around tokejsr (nothing to save in C) */
    tokejsr(token);
}

/* blitz2.s:8604 wordtofloat */
void wordtofloat(void)
{
    wordtolong();
    bytetof2();
}

/* blitz2.s:8607 longtobyte */
void longtobyte(void)
{
    overchk(ltobover);
}

/* blitz2.s:8610 longtoword */
void longtoword(void)
{
    overchk(ltowover);
}

/* blitz2.s:8613 longtoquick */
void longtoquick(void)
{
    overchk(ltowover);
    wordtoquick_();
}

/* blitz2.s:8617 longtofloat */
void longtofloat(void)
{
    bytetof2();
}

/* blitz2.s:8620 quicktobyte - falls through into quicktob2 */
void quicktobyte(void)
{
    overchk(qtobover);
    quicktob2();
}

/* blitz2.s:8624 quicktob2 - clr.w Dn / swap Dn */
static void quicktob2(void)
{
    pokewd(0x4240 | regat);
    pokewd(0x4840 | regat);
}

/* blitz2.s:8630 quicktoword */
void quicktoword(void)
{
    quicktob2();
}

/* blitz2.s:8632 quicktolong */
void quicktolong(void)
{
    quicktob2();
    wordtolong();
}

/* blitz2.s:8635 quicktofloat - put my own routine here; falls into qtof2 */
void quicktofloat(void)
{
    qtof2(qutofl);
}

/* blitz2.s:8639 qtof2 - call Blitz lib routine tok on D(regat) */
static void qtof2(UWORD tok)
{
    ULONG push, pull;

    savereg(&push, &pull);
    pokemovem(push);
    ritetod0();
    tokejsr(tok);
    ritefromd0();
    pokemovem(pull);
}

/* blitz2.s:8652 floattobyte */
void floattobyte(void)
{
    overchk(ftobover);
    floattolong2();
    longtobyte();
}

/* blitz2.s:8659 floattoword */
void floattoword(void)
{
    overchk(ftowover);
    floattolong2();
    longtoword();
}

/* blitz2.s:8666 floattolong - falls through into floattolong2 */
void floattolong(void)
{
    overchk(ftolover);
    floattolong2();
}

/* compilerlib's conversions of type-system-rework (task 4.3) */
#define f2l 0xd613
#define f2q 0xd614
#define q48tof 0xd61b              /* a 48.16 value to a Float (q48-to-float) */

/* blitz2.s:8669 floattolong2 - SPFix.  The f2l step of type-system-rework
   (spec delta compiler/expression-types, "The conversion to a whole
   destination rounds down and wraps"; I8 A+C): the Float is cut towards
   zero by compilerlib's f2l, which wraps a value beyond the Long range to
   its low 32 bits where the original's SPFix saturates ($7FFFFFFF above,
   $80000000 below: r.l=f with f=1e10 gave 2147483647, now 1410065408).
   In the Long range f2l gives SPFix's value (libtest_q48).  A Byte and a
   Word keep the low bits of the Long (floattobyte, floattoword); the
   overflow checks of runtime error checking stay before it. */
static void floattolong2(void)
{
    qtof2(f2l);
}

/* blitz2.s:8673 floattoquick - do my own routine here */
void floattoquick(void)
{
    overchk(ftowover);
    qtof2(fltoqu);
}

/* No asm counterpart (type-system-rework task 4.2; spec delta
   compiler/expression-types, "The conversion to a Quick saturates" and "The conversion of a whole value to a Quick wraps"): the
   conversion of a whole number or a Float of type from in D(regat) to a
   Quick at a destination or a parameter (evalexit): a Float by
   compilerlib's f2q (cut towards zero to 1/65536, saturated); a Byte, Word or
   Long as convtype converts it, wrapped as the original does (the decision
   of 2026-11-29, Q12: the whole number modulo 65536 as the integer part;
   longtoquick's overflow check of runtime error checking stays).  The
   overflow check of floattoquick stays before f2q.  prep: the libraries
   used while the expression is built (convprep's part). */
static void quicksat(UWORD from, BOOL prep)
{
    if (from == T_FLOAT) {
        if (prep) {
            overuse(ftowover);
            tokuse(f2q);
            return;
        }
        overchk(ftowover);
        qtof2(f2q);
        return;
    }
    if (prep)
        convprep(from, T_QUICK);
    else
        convtype(from, T_QUICK);
}

/* blitz2.s:8681 stringtolong */
void stringtolong(void)
{
    pokewd(*stol);                  /* addq #4,a7 - lose string len */
    sbtolong();
}

/* blitz2.s:8686 convtypef - as below, but regat+1 should be saved! */
void convtypef(UWORD from, UWORD to)
{
    fuckpos++;
    convtype(from, to);
    fuckpos--;
}

/* blitz2.s:8693 convtype - convert type d3 to d2 */
void convtype(UWORD from, UWORD to)
{
    WORD idx = (WORD)((from - 1) * 7 + to - 1);
    convhandler *h;

    /* DIFF: the asm indexes convtable without a range check (from/to are
       always 1..7 here); out of range does nothing in C */
    if (idx < 0 || idx >= 49)
        return;
    h = convtable[idx];
    if (h)
        h();                        /* jmp (a0) */
}

/* blitz2.s:14693 routines for type conversion */
convhandler *const convtable[49] = {
    0, bytetoword, bytetolong, bytetoquick, bytetofloat, bytetolong, noconerr,
    wordtobyte, 0, wordtolong, wordtoquick, wordtofloat, wordtolong, noconerr,
    longtobyte, longtoword, 0, longtoquick, longtofloat, 0, noconerr,
    quicktobyte, quicktoword, quicktolong, 0, quicktofloat, quicktolong, noconerr,
    floattobyte, floattoword, floattolong, floattoquick, 0, floattolong, noconerr,
    longtobyte, longtoword, 0, longtoquick, longtofloat, 0, noconerr,
    noconerr, noconerr, stringtolong, noconerr, noconerr, stringtolong, 0,
};

/* ============================================================ var names */

/* blitz2.s:8709 getvname - transfer chars to namebuff. set flagmask
   according to array/pointer etc status */
UWORD getvname(UWORD c, UWORD *namelen)
{
    UWORD len, next;

    if (c == '\\') {
        usedfrom = srcptr - 1;      /* subq #1,a5 */
        srcptr = usedpath;
        c = getchar3();
    }
    flagmask = 0;                   /* .skip0 */
    if (c == '*') {
        flagmask = 1;
        len = makename(&c);         /* .more2 */
    } else if (c == '@') {          /* .skip */
        flagmask = 5;
        len = makename(&c);
    } else {
        len = makename2(&c);        /* .skip2 */
    }
    *namelen = len;
    if (!len)                       /* .more */
        syntaxerr();
    if (c == '(') {
        flagmask |= 2;
        return c;
    }
    if (c == '.') {                 /* .morem */
        storeloc(c);
        if (!makename3((char *)namebuff2, &c))
            syntaxerr();
    } else if (c == '$') {
        flagmask |= 8;
        storeloc(c);
        c = getchar3();
    } else
        return c;                   /* .done */
    next = c;                       /* .morez */
    c = resloc();
    if (next == '(')
        flagmask |= 2;              /* .setmask */
    return c;
}

/* blitz2.s:8755 dopusha3 */
static void dopusha3(void)
{
    uselib(65235);
    pokecode(pusha3, pusha3f);
}

/* blitz2.s:8761 dopulla3 */
static void dopulla3(void)
{
    uselib(65235);
    pokecode(pulla3, pulla3f);
}

/* blitz2.s:8769 sbtolong - make sbase into a long */
void sbtolong(void)
{
    UWORD regfield;

    pokewd(ceos[0]);                /* clr.b (a3)+ */
    regfield = regat << 9;
    if ((UWORD)sbgot >= 2) {
        WORD used = stackuse - thisstuse;
        if (used == 6) {
            pokewd(regfield | *movestst2);
            pokecode2(movestst2 + 1, movestst2f);
            return;
        }
        pokewd(regfield | *movea7dn); /* .lenonly */
        pokel(L_(movea7dn + 1));
        return;
    }
    pokewd(regfield | *movestdn);   /* .skip2 */
    pokewd(uselib(65235)->varoff);
}

/* =================================================== array index eval */

/* blitz2.s:8809 arrevalchk - falls through into arrszchk
   Fixed (#1179): a later index (the second and every further one,
   calcvar) is evaluated as a Long with and without runtime error
   checking, as the first index.  The original evaluated it as a Word
   without the checking (sharreval): with a Quick operand the two builds
   computed differently (y=200: g(1,y*200/2) read element 52768 unchecked,
   20000 checked; q=1.5: b(1,q ASL 4) 24 against 16), so the checked build
   did not report the element the unchecked build used, and q AND 1.5 was
   refused only by the checked build ("Illegal Operator for Type").  A
   Word * or / of two Word values is computed inline (laterindex: dotimesl,
   dodivl), in both builds.
   The size check (arrszchk) stays the checked build's.  Without it only
   the low word of a later index is read (makelmul, parse.c: mulu.w), so
   the upper word is not built (p5idxnarrow, decided when the index is
   built): a constant index is loaded with move.w, and the final ext.l of
   an index that is one Byte, Word or Quick element (its conversion to
   Long at the index's evaldepth) is left out - the code of a(i,j),
   b(i,j,k), a(5,7) stays the original's byte for byte.  A change of
   makelmul that reads the whole Long (indexes above 65535) must drop
   this narrowing. */
static void szchkact(struct expract *a)
{
    (void)a;
    arrszchk();
}

UWORD arrevalchk(void)
{
    UWORD c;

    idxnext = TRUE;
    c = arreval();
    if (debugga >> 8) {
        tokuse(arrerr);
        emitact(szchkact, NULL, 0, 0);
    }
    return c;
}

/* blitz2.s:8812 arrszchk - cmpi.l #65536,Dn / bcs.w +8 / jsr arrerr */
void arrszchk(void)
{
    pokewd(somecode[0] | regat);
    pokel(0x10000);
    pokel(L_(somecode2));
    tokejsr(arrerr);
}

/* blitz2.s:8828 arreval - getlong, no push and convert */
UWORD arreval(void)
{
    UWORD t = T_LONG;
    return maineval2(0, &t, 0);
}

/* ============================================================ eval entries */

/* blitz2.s:8841 peval */
UWORD peval(UWORD *type)
{
    return maineval(-1, type, 0);
}

/* blitz2.s:8845 bakevalu - falls through into evalu */
UWORD bakevalu(UWORD *type)
{
    bakup();
    return evalu(type);
}

/* blitz2.s:8847 evalu */
UWORD evalu(UWORD *type)
{
    return maineval(0, type, -1);
}

/* blitz2.s:8855 bakeval - falls through into eval */
UWORD bakeval(UWORD *type)
{
    bakup();
    return eval(type);
}

/* blitz2.s:8857 eval - no push; falls through into maineval */
UWORD eval(UWORD *type)
{
    return maineval(0, type, 0);
}

/* blitz2.s:8860 maineval - Big Evaluation routine.....
   d2 = type to collect - 0 if unknown
   d3 = 0 if conv to original type
   d1 = push result flag, 0 = no push, < 0 = push result
        > 0 = push type when known
   result will be pushed anyway if using reg d6+
   if getting a string, then strings len is on stack (a long), and a3
   points at arse end of string while D(regat) points to start of string */
UWORD maineval(WORD push, UWORD *type, WORD unk)
{
    if (regat >= 6) {
        if (regtry)
            regfull = TRUE;         /* #1441: the Case as it is with d0 free */
        push = -1;
        regat = 6;                  /* not restored (setsvars resets it) */
    }
    return maineval2(push, type, unk);
}


/* no asm counterpart; replaces blitz2.s:8879-8886 maineval2's saves - the
   enter action of the evaluation e (EVAL): the stack use at its start,
   the push flag a->y, no string base pushed for it yet; what they were in
   e (value, aux, off) */
static void evalenter(struct expract *a)
{
    struct exprnode *e = a->p;

    e->value = (UWORD)thisstuse;
    e->aux = (UWORD)pushflag;
    e->off = sbgot;
    thisstuse = stackuse;
    pushflag = (WORD)a->y;
    sbgot = 0;                      /* not pushed yet */
}

/* no asm counterpart; replaces blitz2.s:8893-8962 maineval2 after eval3
   (the conversion, .hi1, .skipme, .notst, .skip) - the exit action of the
   evaluation e: the value converted from e->tbefore to e->tafter
   (EVF_CONV), the push flag a->y (as the argument of an intrinsic
   decided), the type pushed, a string ended, the result pushed; the
   state of the enter action back */
static void evalexit(struct expract *a)
{
    struct exprnode *e = a->p;
    UWORD t = e->tafter;

    if (e->lflags & EVF_P5)
        p5exit(e, (WORD)a->y);      /* the pass's consumer (#1216) */
    if ((e->lflags & EVF_CONV) && t == T_QUICK && !(e->lflags & EVF_QWRAP))
        quicksat(e->tbefore, FALSE);    /* type-system-rework */
    else if (e->lflags & EVF_CONV)
        convtype(e->tbefore, t);    /* exg d2,d3 / convtype */
    pushflag = (WORD)a->y;
    if (t != T_STRING && (UWORD)sbgot >= 2) {
        /* Fixed (#1272): the string work pointer a comparison left on the
           stack (makesbase) goes before the type word is pushed; the
           original removes it after (.notst, blitz2.s:8940-8944), so its
           type word is lost and the library reads the pointer's low word */
        pokewd(ststfix[0]);
        sbgot = 0;
    }
    if (pushflag > 0) {
        /* push the type got. */
        UWORD regfield = regat << 9;
        if (t == T_STRING)
            pokewd(regfield | *getstlen);
        stackuse += 2;                              /* .hi1 */
        if (!(e->lflags & EVF_FIT))     /* set by p5exit at run time */
            pokewd(((regfield | 0x7000) + 0x0200) | t); /* moveq #x,dREGAT+1 */
        pokewd((*pushut | regat) + 1);
        if (t == T_STRING)
            pokewd(*putstlen | regat);
    }
    if (e->lflags & EVF_DIRECT)
        ;                       /* the string stayed in its own memory */
    else if (t == T_STRING) {                       /* .skipme */
        stackuse += 4;      /* a length on da stack..... */
        sbtolong();
    } else if ((UWORD)sbgot >= 2)                   /* .notst */
        pokewd(ststfix[0]);
    sbgot = e->off;                                 /* .notst2 */
    if (pushflag < 0) {
        UWORD opcode = *pushd0wd;
        stackuse += 2;
        if (t >= 3) {
            stackuse += 2;
            opcode = *pushd0l;
        }
        pokewd(opcode | regat);
    }
    pushflag = (WORD)e->aux;                        /* .skip */
    thisstuse = (WORD)e->value;
}

/* no asm counterpart; replaces blitz2.s:8879-8962 maineval2's control -
   the evaluation built: its node (EVAL) with its enter action, the
   expression (eval3), its exit action.  The type asked for (unk: none)
   and the push flag are decided here; *type is the type got. */
static __attribute__((noinline)) void strletdecide(struct exprnode *e);
static void strjoinemit(const struct exprnode *n);
static UWORD evalbuild(WORD push, UWORD *type, WORD unk)
{
    struct exprnode *e = exprtree_new(EXN_EVAL);
    UWORD asked = *type, t = asked, c;
    BOOL s_rawq = rawq;
    BOOL s_cmpres = cmpres;
    BOOL s_laterindex = laterindex;
    BOOL cond = evalcond, wide = evalwide;  /* #1216: for this evaluation only */

    stackcheck();
    evalcond = evalwide = FALSE;
    if (wide)
        p5wide = p5caseok = p5casefold = p5casebits = FALSE;
    laterindex = idxnext;           /* Fixed (#1179) */
    idxnext = FALSE;
    stateact(evalenter, e, 0, (UWORD)push);
    evaldepth++;
    rawq = FALSE;
    p5begin();
    e->reg = (UBYTE)exprtree_readbegin();
    c = eval3(&t);
    e->reg = (UBYTE)exprtree_readend(e->reg);
    e->right = elemnode;            /* what the expression is */
    if (slet.armed && evaldepth == slet.depth)
        strletdecide(e);
    if (t == T_STRING && !(e->lflags & EVF_DIRECT))
        strletflush();              /* it ends in the work area */
    /* the typing pass (#1216, #1183): its decisions written into the
       actions, t the type it gives, or the code as built (strings, the
       assembler's operands: neither has a raw Quick, #1178, nor a later
       index, #1179) */
    if (!p5end(asked, unk, &t, e, push, cond, wide) && rawq)
        internalerr();           /* not reached */
    rawq = s_rawq;
    cmpres = s_cmpres;              /* Fixed (#1182) */
    evaldepth--;
    e->tbefore = t;
    if (asked && !unk) {            /* type asked for */
        if (asked == T_QUICK && !(e->lflags & EVF_QWRAP))
            quicksat(t, TRUE);
        else
            convprep(t, asked);
        e->lflags |= EVF_CONV;
        t = asked;
    }
    if (push == 2) {                /* the argument of an intrinsic */
        push = intrinsic_quick(t) ? 0 : 1;
        if ((e->lflags & EVF_FIT) && !push)
            e->lflags |= intrinsic_q48();   /* its 48.16 form inline (task 4.5) */
        else if (e->lflags & EVF_FIT)
            tokuse(q48tof);         /* the call: p5fit's Float form */
    }
    e->tafter = t;
    emitact(evalexit, e, 0, (UWORD)push);
    laterindex = s_laterindex;
    *type = t;
    return c;
}

static UWORD evalunit(WORD push, UWORD *type, WORD unk, void (*before)(UWORD type));
static void unitdrop(struct stmtunit *u);

/* blitz2.s:8879 maineval2 - d2=type to get, d1=push flag.  Outside an
   expression it begins the unit (exprtree.h): the expression is built,
   then its actions write its code; inside one (a parameter, an index) it
   is built as a part of it. */
UWORD maineval2(WORD push, UWORD *type, WORD unk)
{
    if (exprtree_building())
        return evalbuild(push, type, unk);
    return evalunit(push, type, unk, NULL);
}

/* no asm counterpart; replaces blitz2.s:8879 maineval2 outside an
   expression - the unit of an expression: built, the code of before (the
   type got; NULL: none), then the expression's code */
static UWORD evalunit(WORD push, UWORD *type, WORD unk, void (*before)(UWORD type))
{
    struct stmtunit u;
    UWORD c;

    unitbegin(&u);
    c = evalbuild(push, type, unk);
    unitbuilt(&u);
    if (before)
        before(*type);
    if (cfetchmode || constmode) {
        /* a constant's value: no code (tasks 4.4, 5.4); one the pass does
           not know cannot be computed */
        if (!constknown)
            badconerr();
        unitdrop(&u);
    } else {
        regtry = FALSE;
        if (regfull)
            unitdrop(&u);           /* #1441: selcase reads it again */
        else
            unitwrite(&u);
    }
    return c;
}

/* no asm counterpart: the unit ended without its code (unitwrite's end):
   the value of a constant evaluation the pass knows (constknown) */
static void unitdrop(struct stmtunit *u)
{
    p5unit = u->p5;
    relocdrop(u->rb);
    exprtree_unwind(u->m);
    actseq = u->actseq;
    codeseq = u->codeseq;
    bsbase = u->bsbase;
}

/* no asm counterpart (eval.h): a unit of a statement begun - the arena's
   place, the build's records and the libraries' relocations of the unit
   from here on */
void unitbegin(struct stmtunit *u)
{
    u->m = exprtree_mark();
    u->at = pc;
    u->actseq = actseq;
    u->codeseq = codeseq;
    u->bsbase = bsbase;
    bsbase = sbasegot != 0;
    u->strwork = bstrwork;
    bstrwork = FALSE;
    bconv.seq = blit.seq = bcst.seq = bbyte = 0;
    u->rb = relocunit();
    u->p5 = p5unit;
    p5unit = FALSE;
    exprtree_begin(&u->outer);
}

/* no asm counterpart (eval.h): the unit built, its actions kept, whether
   its code may use the string work area or a3 noted (strwork) */
void unitbuilt(struct stmtunit *u)
{
    BOOL sw = bstrwork;

    if (pc != u->at)
        internalerr();           /* not reached: no code while it is built */
    u->acts = exprtree_end(&u->outer);
    if (p5unit)
        p5check(u->acts);           /* #1185: the typing pass's register pairs */
    bstrwork = sw || u->strwork;    /* for a build around the unit */
    u->strwork = sw;
}

/* no asm counterpart (eval.h): the unit's code written, the unit ended */
void unitwrite(struct stmtunit *u)
{
    exprtree_run(u->acts);
    /* the typing pass's code (#1216) may call no routine of a library the
       build used: its relocations into the list all the same (the
       library is in the program, its calls of other libraries too) */
    if (p5unit)
        relockeep();
    p5unit = u->p5;
    relocdrop(u->rb);
    exprtree_unwind(u->m);
    actseq = u->actseq;
    codeseq = u->codeseq;
    bsbase = u->bsbase;
}

/* no asm counterpart (eval.h): bakevalu with code before the
   expression's (doselect) */
UWORD bakevalubefore(UWORD *type, void (*before)(UWORD type))
{
    WORD push = 0;

    bakup();
    if (exprtree_building())
        internalerr();             /* not reached: a statement's expression */
    if (regat >= 6) {               /* maineval */
        push = -1;
        regat = 6;
    }
    return evalunit(push, type, -1, before);
}

/* no asm counterpart (eval.h): a constant computed in the middle of an
   expression (evalconst2: a ~ constant, CNIF) is a unit of its own, the
   expression being built is set aside meanwhile; the build's records of
   the last elements start again behind it */
void exprsuspend(struct exprunit *s)
{
    exprtree_suspend(s);
}

void exprresume(struct exprunit *s)
{
    exprtree_end(s);
    elemnode = NULL;                /* the constant's leaf is gone */
    if (!exprtree_building())
        return;
    bconv.seq = blit.seq = bcst.seq = bbyte = 0;
}

/* Fixed (#1178), no asm counterpart: the raw Quick in D(reg) rounded
   down to a Long (quicktolong, the code varcont emitted for the cut) */
static void rawcut(UWORD reg)
{
    UWORD s = regat;

    regat = reg;
    quicktolong();
    regat = s;
}

/* no asm counterpart: the operator op as exprtype.h numbers it (its index
   in operators[]; NULL, the end or the sentinel: ETO_END) */
static unsigned opindex(const struct opentry *op)
{
    return op ? (unsigned)(op - operators) : ETO_END;
}

/* no asm counterpart; replaces blitz2.s:8995-9000 (eval5 after .higher's
   right operand: convtypef, .skip's popprec, doop): the code of the
   operator n on its left operand (n->left, of type n->tbefore) in
   D(regat) and the right one, whose evaluation ended with the type so far
   n->vtype, in D(regat+1) (n->left->start, n->start: where their code
   begins; the facts of the build in n->lflags, those of the code before
   it in n->flags and the emitter's state).  exprtype_binop decides, this
   emits what it returns.  Returns the type so far. */
static void p5modpow2(UWORD r, UWORD t, LONG m);

/* perf-fastpaths design decision 3 in the build's code (a Mod of whole
   numbers is the handler's, domodb/domodw/domodl): binopbuild notes in
   the Mod's node (off; a BINOP has no other use for it) that its right
   operand is one integer constant +-2^k (k 0..30), as cmpconst finds the
   constant (EXF_INTCONST, its leaf and the minus signs after it):
   (k + 1), negated for a negative constant; 0 for any other.  Decided at
   the build, so every pass writes the same code. */
static WORD modpow2note(struct exprnode *r)
{
    struct exprnode *k, *n;
    UWORD i;
    LONG v, a;
    WORD e = 0;

    if (!r || r->kind != EXN_LEAF || !(r->flags & EXF_INTCONST) || r->right != bcst.leaf
        || bcst.last != codeseq)
        return 0;
    k = r->right;
    if (k->lflags & (ELF_POINT | ELF_SIGNEXT | ELF_FFP | ELF_NARROW))
        return 0;
    switch (k->tafter) {
    case T_BYTE:
    case T_WORD: v = (WORD)k->value; break;
    case T_LONG: v = (LONG)k->value; break;
    default: return 0;
    }
    for (n = bcst.neg; n; n = n->left) {
        if (n->tafter != k->tafter)
            return 0;
        for (i = n->op; i; i--)
            v = k->tafter < T_LONG ? (WORD)-v : (LONG)(0 - (ULONG)v);    /* neg.w, neg.l */
    }
    if (!v || v == (LONG)0x80000000UL)
        return 0;
    a = v < 0 ? -v : v;
    if (a & (a - 1))
        return 0;
    while (a > 1) {
        a >>= 1;
        e++;
    }
    return v < 0 ? (WORD)-(e + 1) : (WORD)(e + 1);
}

/* the Mod's constant of modpow2note (note) in the range of the handler's
   type t: a Byte 2^0 to 2^6 and -2^0 to -2^7, a Word up to 2^14 and down
   to -2^15 but not -1 (domodword's DIVS.W overflows at -32768 and leaves
   -1), a Long up to 2^30 either sign; *m its value. */
static BOOL modpow2right(WORD note, UWORD t, LONG *m)
{
    LONG a, v;
    UWORD k = (UWORD)(note < 0 ? -note : note) - 1;

    if (!note || t < T_BYTE || t > T_LONG)
        return FALSE;
    a = (LONG)1 << k;
    v = note < 0 ? -a : a;
    if ((t == T_BYTE && (v > 64 || v < -128)) || (t == T_WORD && (v > 16384 || v < -32768 || v == -1)))
        return FALSE;
    *m = v;
    return TRUE;
}

/* blitz2.s:9001 eval5's operator: the operator n of two strings (+) as
   doop writes it; the result type of the decision.  Every numeric operator
   is written by the typing pass (p5binopact) */
static UWORD operate(struct exprnode *n)
{
    struct exprtype_binfacts f;
    struct exprtype_bin d;

    /* only the + of strings; their comparison's code is strcmpemit's,
       every numeric operator's is the typing pass's (p5binopact), every
       folded constant its value */
    memset(&f, 0, sizeof f);
    d = exprtype_binop(n->op, n->tbefore, n->vtype, &f);
    if (d.handler != T_STRING)
        internalerr();           /* not reached: the pass writes it */
    doop(&operators[n->op], T_STRING, FALSE);
    return d.result;
}

/* no asm counterpart; replaces blitz2.s:9001-9083 eval5 after doop - the
   code of the operator n.  DIFF: the
   original folded two constants here by running their code
   (blitz2.s:9007-9083); the typing pass writes every folded constant of
   an expression it takes (p5constapply); one it refuses (a string in it)
   has none */
static void strcmpemit(const struct exprnode *n);
static void binopact(struct expract *a)
{
    struct exprnode *n = a->p;

    if (n->lflags & BNF_DIRECT)
        strjoinemit(n);
    else if (exprtype_iscompare(n->op))
        strcmpemit(n);
    else if (operate(n) != n->tafter)
        internalerr();           /* not reached: typed when it was built */
}

/* no asm counterpart: what the code of a conversion from -> to needs
   while the expression is built: "Can't Convert Types" where convtable
   has none, the libraries its routines use (convtable's handlers:
   overchk's routines with runtime error and overflow checking, the FFP
   base, floatquicklib) */
static void overuse(UWORD token)
{
    if ((debugga >> 8) && (b2opts.ovfcheck & B2OPT_ON) && !cfetchmode)
        tokuse(token);
}

static void convprep(UWORD from, UWORD to)
{
    WORD idx = (WORD)((from - 1) * 7 + to - 1);

    if (idx < 0 || idx >= 49)
        return;
    if (convtable[idx] == noconerr)
        noconerr();
    if (from == T_ADDR)
        from = T_LONG;
    if (to == T_ADDR)
        to = T_LONG;
    switch (from) {
    case T_BYTE:
        if (to == T_FLOAT)
            tokuse(getffpbase);
        break;
    case T_WORD:
        if (to == T_BYTE)
            overuse(wtobover);
        else if (to == T_FLOAT)
            tokuse(getffpbase);
        break;
    case T_LONG:
        if (to == T_BYTE)
            overuse(ltobover);
        else if (to == T_WORD || to == T_QUICK)
            overuse(ltowover);
        else if (to == T_FLOAT)
            tokuse(getffpbase);
        break;
    case T_QUICK:
        if (to == T_BYTE)
            overuse(qtobover);
        else if (to == T_FLOAT)
            tokuse(qutofl);
        break;
    case T_FLOAT:
        if (to == T_BYTE) {
            overuse(ftobover);
            tokuse(f2l);
            overuse(ltobover);
        } else if (to == T_WORD) {
            overuse(ftowover);
            tokuse(f2l);
            overuse(ltowover);
        } else if (to == T_LONG) {
            overuse(ftolover);
            tokuse(f2l);
        } else if (to == T_QUICK) {
            overuse(ftowover);
            tokuse(fltoqu);
        }
        break;
    }
}

/* no asm counterpart: what doop's handler for op and type t needs while
   the expression is built: "Illegal Operator for Type" where it has none,
   the libraries of its routines (wordop: #1179's inline Word * and /).
   Fixed (#1349): / in Quick and Mod in Quick or Float name no library:
   the typing pass writes their code (q48div*, q48mod, q16mod, p5qmod,
   p5fmod) and operators[] has no handler for them (#1341), so ldivlib's
   quickdiv and modlib's modquick and modfloat were linked but never
   called */
static void opprep(unsigned op, UWORD t, BOOL words)
{
    if (!exprtype_optype(op, t))
        illoperr();
    switch (op) {
    case ETO_ADD:
    case ETO_SUB:
        if (t == T_FLOAT)
            tokuse(getffpbase);
        break;
    case ETO_MUL:
        if (t == T_QUICK)
            tokuse(quickmult);
        else if (t == T_LONG && !words)
            tokuse(longmult);
        else if (t == T_FLOAT)
            tokuse(getffpbase);
        break;
    case ETO_DIV:
        if (t == T_LONG && !words)
            tokuse(longdiv);
        else if (t == T_FLOAT)
            tokuse(getffpbase);
        break;
    case ETO_MOD:
        if (t == T_BYTE || t == T_WORD || t == T_LONG)
            tokuse(t == T_BYTE ? modbyte : t == T_WORD ? modword : modlong);
        break;
    case ETO_POW:                   /* dopow */
        convprep(t, T_FLOAT);
        convprep(t, T_FLOAT);
        tokuse(mathq * 128 + 1);
        break;
    case ETO_EQ: case ETO_NE: case ETO_LT: case ETO_LE: case ETO_GT: case ETO_GE:
        if (t == T_FLOAT)
            tokuse(getffpbase);
        else if (t == T_STRING) {
            strletflush();          /* both in the work area */
            tokuse(strcomp);
        }
        break;
    case ETO_LSL: case ETO_ASL: case ETO_LSR: case ETO_ASR:     /* shpoke */
        convprep(t, T_WORD);
        if (t != T_QUICK)
            convprep(t, T_LONG);
        break;
    case ETO_BITTST: case ETO_BITSET: case ETO_BITCLR: case ETO_BITCHG: /* dothebit */
        convprep(t, T_LONG);
        convprep(t, T_BYTE);
        break;
    }
}

/* no asm counterpart: what operate's code for the decision d of op needs
   while the expression is built, in operate's order: the errors and the
   libraries of its conversions and its handler */
static void binopprep(unsigned op, const struct exprtype_bin *d, BOOL modand)
{
    if (d->path != ETP_COMPARE && d->rup_from)
        convprep(d->rup_from, d->rup_to);
    if (d->path == ETP_CMPLQ)
        return;
    if (d->path == ETP_COMPARE) {
        if (d->rup_from)
            convprep(d->rup_from, d->rup_to);
        if (d->lconv_from)
            convprep(d->lconv_from, d->lconv_to);
        opprep(op, d->handler, FALSE);
        return;
    }
    if (d->path == ETP_MIXED && !d->handler) {
        if (op == ETO_MUL)
            tokuse(d->lq && d->rq ? qqmult : mixmult);
        else if (op == ETO_DIV)
            tokuse(d->rq && !d->lq ? lqdiv : longdiv);
        return;
    }
    if (d->lconv_from)
        convprep(d->lconv_from, d->lconv_to);
    if (d->path == ETP_MIXED && d->rconv_from)
        convprep(d->rconv_from, d->rconv_to);
    if (modand) {
        /* a Mod by +-2^k written as andi (operate): modlib is not called,
           so it is not named here either (named and not called, a Long
           Mod's modlib made a later modlong crash: expr-modpow2, case
           long; perf-fastpaths design.md, findings of 2.3) */
        if (!exprtype_optype(op, d->handler))
            illoperr();
        return;
    }
    opprep(op, d->handler, d->path == ETP_PLAIN && d->wordop);
}

/* no asm counterpart; replaces blitz2.s:8995-9083 eval5 after the right
   operand, the decisions - the operator n built: typed (exprtype_binop
   with the facts of its operands; the left operand is marked EXF_CMP when
   the result is lowered by a comparison, #1182), its errors raised and
   its libraries used, the fold decided by the forthstack (bforth: the
   pairwise rule, the nocando of ^, a Long or Float Mod and a raw Quick's
   * and /), its code recorded.  right: the type so far after the right
   operand. */
static UWORD binopbuild(struct exprnode *n, UWORD right);

/* no asm counterpart (type-system-rework, review 2 option A): the right
   operand r of a comparison is one integer constant, with the minus signs
   after it, of a type below the compared type to (a Quick or a Float):
   its leaf takes the value in that type, the minus signs in it, so that
   its code is the constant of the compared type (a Quick's move.l
   #k<<16, a Float's move.l of its FFP value, SPFlt's at compile time) and
   neither the minus signs nor compareop write code (the build converted
   the Word or Long up at run time each pass: ext.l and SPFlt, or swap
   and clr.w).  The value is the same: the minus signs negate in the
   constant's type (neg.w, neg.l) before the conversion.  FALSE: r is no
   such constant (its code stays) */
static BOOL cmpconst(struct exprnode *r, UWORD to)
{
    struct exprnode *k, *n;
    UWORD i;
    LONG v;

    if (!r || r->kind != EXN_LEAF || !(r->flags & EXF_INTCONST) || r->right != bcst.leaf
        || bcst.last != codeseq)
        return FALSE;
    k = r->right;
    if (k->lflags & (ELF_POINT | ELF_SIGNEXT | ELF_FFP | ELF_NARROW))
        return FALSE;
    switch (k->tafter) {
    case T_BYTE:                    /* its word, as a byte is held (bytetoword) */
    case T_WORD: v = (WORD)k->value; break;
    case T_LONG: v = (LONG)k->value; break;
    default: return FALSE;
    }
    for (n = bcst.neg; n; n = n->left) {
        if (n->tafter != k->tafter)
            return FALSE;
        for (i = n->op; i; i--)
            v = k->tafter < T_LONG ? (WORD)-v : (LONG)(0 - (ULONG)v);    /* neg.w, neg.l */
    }
    if (to == T_QUICK && k->tafter < T_LONG) {
        k->value = (ULONG)v << 16;
        k->tafter = T_QUICK;
    } else if (to == T_FLOAT) {
        k->aux = ffpcall(-36, (ULONG)v, 0, NULL);  /* SPFlt */
        k->lflags |= ELF_FFP;
    } else
        return FALSE;
    for (n = bcst.neg; n; n = n->left)
        n->flags |= EXF_ABSORBED;
    return TRUE;
}

static BOOL strnolib(void);
static void strmark(struct exprnode *l, UWORD op);

/* no asm counterpart: the operator n of two strings is built: whether its
   operands are read in their own memory (OpenSpec change
   string-direct-paths, design decisions 2a and 2d), each operand of a
   comparison on its own.  A left one is copied as before when the right
   one holds a call that can write a variable.  FALSE: the code of the work
   area for both. */
static __attribute__((noinline)) BOOL strbuild(struct exprnode *n)
{
    struct exprnode *l = NULL, *r = NULL;

    if (exprtype_iscompare(n->op) && !cfetchmode && !constmode) {
        l = (struct exprnode *)exprtree_direct(n->left);
        r = (struct exprnode *)exprtree_direct(n->right);
        if (l && exprtree_canwrite(n->right))
            l = NULL;
        if (strnolib())
            l = r = NULL;
    }
    if (!l && !r)
        return FALSE;
    if (!l || !r)
        strletflush();
    if (l) {
        strmark(l, 0);
        if (!r)
            l->lflags |= ELF_BASE;
        if (l->op != ELK_STRING && (l->vtype & TF_ADDRINA2)
            && (!r || (r->op != ELK_STRING && (r->vtype & TF_ADDRINA2))))
            l->lflags |= ELF_KEEP;
    }
    if (r)
        strmark(r, 0);
    tokuse(n->op <= ETO_NE ? streqh : strcmph);
    return TRUE;
}

static UWORD binopbuild(struct exprnode *n, UWORD right)
{
    struct exprnode *l = n->left, *r = n->right;
    struct exprtype_binfacts f;
    struct exprtype_bin d;

    memset(&f, 0, sizeof f);
    f.lraw = (l->flags & EXF_RAW) != 0;
    f.rraw = rawq;
    rawq = FALSE;
    f.rcmp = cmpres;
    /* Fixed (#1179): a later index, both operands Word values */
    f.words = laterindex && bforth[nbforth - 2].wordval && bforth[nbforth - 1].wordval;
    /* Fixed (#978): an equality comparison of one byte value with one
       constant from 128 to 255 (exprtree_left's facts) */
    if (l->kind == EXN_LEAF) {
        f.lbyte = (l->flags & EXF_BYTEVAL) != 0;
        f.lconst = (l->flags & EXF_BYTECONST) != 0;
    }
    if (r && r->kind == EXN_LEAF) {
        f.rbyte = (r->flags & EXF_BYTEVAL) != 0;
        f.rconst = (r->flags & EXF_BYTECONST) != 0;
    }
    d = exprtype_binop(n->op, n->tbefore, right, &f);
    if (d.path == ETP_COMPARE && d.rup_from && cmpconst(r, d.rup_to)) {
        right = d.rup_to;           /* the constant is of the compared type */
        d = exprtype_binop(n->op, n->tbefore, right, &f);
    }
    n->vtype = right;
    /* perf-fastpaths: a Mod by +-2^k in the handler's type, not folded:
       andi (operate), decided here for the prep and the code alike */
    n->off = 0;
    if (n->op == ETO_MOD && d.path == ETP_PLAIN
        && (bforth[nbforth - 2].constgot | bforth[nbforth - 1].constgot)) {
        LONG m;

        n->off = modpow2note(r);
        if (!modpow2right(n->off, d.handler, &m))
            n->off = 0;
    }
    /* the constant takes the byte it stands for, sign-extended as varcont
       extends the byte: "a.b=$90 : If a=$90" matches */
    if (d.byteext == ETB_RIGHT)
        r->right->lflags |= ELF_SIGNEXT;
    else if (d.byteext == ETB_LEFT)
        l->right->lflags |= ELF_SIGNEXT;
    if (f.lraw)
        n->lflags |= BNF_LRAW;
    if (f.rraw)
        n->lflags |= BNF_RRAW;
    if (f.rcmp)
        n->lflags |= BNF_RCMP;
    if (f.words)
        n->lflags |= BNF_WORDS;
    /* the typing pass takes a fraction under AND, OR and EOR
       and a shifted constant with a point (#1216): no error here, the
       pass decides (p5end) */
    p5constfloatbin(n);
    if (p5relaxbin(n, &d))
        n->lflags |= BNF_P5 | BNF_NOFOLD;
    else if (n->tbefore != T_STRING || right != T_STRING || !strbuild(n))
        binopprep(n->op, &d, n->off != 0);
    if (!(bforth[nbforth - 2].constgot | bforth[nbforth - 1].constgot))
        n->lflags |= BNF_FOLD;
    if ((n->lflags & (BNF_FOLD | BNF_P5)) == BNF_FOLD)
        p5divzero(n, &d);          /* "Division by Zero" before the next element */
    if (n->op == ETO_POW || (d.path == ETP_MIXED && !d.handler && (n->op == ETO_MUL || n->op == ETO_DIV))
        || (n->lflags & BNF_P5)) {
        n->lflags |= BNF_NOFOLD;    /* nocando */
        bforth[nbforth - 1].constgot = 0xffff;
    }
    bforth[nbforth - 2].constgot |= bforth[nbforth - 1].constgot;
    bforth[nbforth - 2].wordval = 0;    /* Fixed (#1179): a result */
    nbforth--;
    n->tafter = d.result;
    emitact(binopact, n, 0, 0);
    if (d.cmpres)
        l->flags |= EXF_CMP;        /* Fixed (#1182) */
    return d.result;
}

/* The hooks of the walk (exprtree.h, exprtree_climb: eval5's control),
   blitz2.s:8983 eval5.  The context of one expression (eval4): the type
   so far (asm d2), the current char (d0). */
struct evalctx {
    UWORD *type;
    UWORD c;
};

/* no asm counterpart: the marks of an operand's code (its start and end
   in the leaf of the walk; the start keeps the relocations and lasta6 of
   that place in its action) */
static void startmark(struct expract *a)
{
    ((struct exprnode *)a->p)->start = pc;
    a->x = reloffs.count;              /* for the fold of a constant from here (offlist_cut) */
    a->y = (UWORD)lasta6;
}

static void endmark(struct expract *a)
{
    ((struct exprnode *)a->p)->end = pc;
}

/* the cut of a raw Quick (#1178) as the build records it: a tag, which
   the typing pass replaces by its own code (p5end: p5nop) */
static void cutact(struct expract *a)
{
    (void)a;
    internalerr();                 /* not reached: the pass writes it */
}

/* no asm counterpart; replaces blitz2.s:8983 eval5's bsr eval2 - the
   operand l and the operator after it (l->aux: the code recorded before
   it, for exprtree_pre) */
unsigned exprtree_operand(void *x, struct exprnode *l, unsigned *op)
{
    struct evalctx *e = x;

    stackcheck();
    l->aux = codeseq;
    l->value = (ULONG)stateact(startmark, l, 0, 0);
    return eval2(e->type, &e->c, op);
}

/* no asm counterpart: the constant leaf l is a Byte or Word one from 128 to
   255 as its code holds it (isbyteconst: a move.w's word); a Long or Quick
   leaf is never one (constemit sign-extends only the word) */
static BOOL byteconst(const struct exprnode *l)
{
    ULONG v = l->value;

    if (l->tafter >= T_LONG)
        return FALSE;
    v = (UWORD)v;
    return v >= 128 && v <= 255;
}

/* no asm counterpart; replaces blitz2.s:8983 eval5 after its bsr eval2 -
   the operand read is the leaf l (its code from its start mark to its
   end mark) */
void exprtree_left(void *x, struct exprnode *l, unsigned consumer)
{
    struct evalctx *e = x;

    stateact(endmark, l, 0, 0);
    l->left = elemnode;             /* exprtree_strleaf */
    l->tbefore = *e->type;
    if (rawq)                       /* Fixed (#1178): the left operand raw */
        l->flags |= EXF_RAW;
    if (cmpres)                     /* Fixed (#1182): the left one lowered */
        l->flags |= EXF_CMP;
    /* Fixed (#978): the operand is one byte value (its code ends in the
       byte's ext.w), or one integer constant from 128 to 255 (its code
       is the constant's, l->right its leaf); any one integer constant,
       with the minus signs after it, for the right operand of a
       comparison (cmpconst) */
    if (bbyte && bbyte == codeseq && bbyte > l->aux)
        l->flags |= EXF_BYTEVAL;
    if (bcst.seq && bcst.last == codeseq && bcst.before == l->aux) {
        l->flags |= EXF_INTCONST;   /* for cmpconst */
        l->right = bcst.leaf;
        if (bcst.seq == codeseq && byteconst(bcst.leaf))
            l->flags |= EXF_BYTECONST;
    }
    /* Fixed (#1178): a raw Quick whose consumer (the next operator if it
       binds tighter than the pending one, else the pending one) is a
       shift, a logic operator, Mod or a bit operator is rounded down here,
       where varcont cut it: today's value and code (exprtype_cutsraw) */
    if ((l->flags & EXF_RAW) && exprtype_cutsraw(consumer)) {
        emitact(cutact, NULL, 0, 0);
        l->flags &= ~EXF_RAW;
    }
}

/* no asm counterpart; replaces blitz2.s:8987 eval5 .more's rts - the
   level ends with its left operand l */
void exprtree_done(void *x, struct exprnode *l)
{
    (void)x;
    elemnode = l->left;             /* a bracket is what is in it */
    rawq = (l->flags & EXF_RAW) != 0;
    cmpres = (l->flags & EXF_CMP) != 0;
}

/* no asm counterpart; replaces blitz2.s:8989 eval5 .higher's left operand
   of a comparison - does the comparison's left operand l (an element's
   leaf) get its own type back (#1177; decided from the actions recorded
   since l began, l->aux: the code before it)?  A literal made a whole
   number (#1186) that is the operand, with only its minus signs after
   it, is the Float it is: its code the FFP value with the signs in it
   (ELF_FFP), the minus signs' code none (EXF_ABSORBED).  A value whose
   code ends in the conversion contemit makes gets the type it had
   before it (exprtype_ownleft): the conversion is not written
   (ELF_DROP), the relocations of the libraries its routine used first
   are freed, the libraries stay.  Byte/Word to Long is exact and stays.
   Fixed (#1183): a compound left operand (q*2) and a Long constant under
   a Float context were evaluated in the wanted type before the
   comparison operator is read, so a Quick inside was cut (`r.l=(q*2>2.5)`
   with q=1.5 gave 0); the typing pass (exprtyping.c, p5end)
   types the left subtree by its own operands and rewrites its code.
   *type is the type the operand has then. */
static BOOL ownleft(const struct exprnode *l, UWORD *type)
{
    struct exprnode *n;

    if (blit.seq && blit.before == l->aux && blit.last == codeseq) {
        if ((blit.negs & 1) && blit.leaf->aux)
            blit.leaf->aux ^= 0x80;             /* the FFP sign bit */
        blit.leaf->lflags |= ELF_FFP;
        for (n = blit.neg; n; n = n->left)
            n->flags |= EXF_ABSORBED;
        *type = T_FLOAT;
        blit.seq = bcst.seq = 0;
        return TRUE;
    }
    if (bconv.seq && bconv.seq == codeseq && bconv.seq > l->aux && bconv.depth == evaldepth
        && exprtype_ownleft(bconv.from, bconv.to)) {
        bconv.leaf->lflags |= ELF_DROP;
        relocforget(bconv.relocs);
        *type = bconv.from;
        bconv.seq = 0;
        return TRUE;
    }
    return FALSE;
}

/* no asm counterpart; replaces blitz2.s:8989 eval5 .higher before its bsr
   pushprec - the operator n on its left operand */
void exprtree_pre(void *x, struct exprnode *n)
{
    struct evalctx *e = x;
    struct exprnode *l = n->left;
    struct exprtype_left pre;

    /* Fixed (#1185): the right operand of an operator whose left operand
       is in d7 would need a register beyond d7 (the 7th and later
       arguments of a statement are evaluated in d6, so Cmd a1,..,a6,x+y*z
       is enough, or eight nested levels).  The original fetched it into
       d7 over the left operand and took the operand from "d8", a register
       field that reads a0 or changes the opcode: a wrong value, a crash
       of the program, or of the compiler when constant folding ran that
       code.  The expression stack's error instead, before any code of the
       operator or its right operand. */
    if (regat >= 7)
        regsout();
    /* Fixed (#1177): the operands of a comparison are compared with their
       own values, not in the type the expression is wanted in (the
       original handed that type to both, and varcont cut a Quick under a
       Long: r.l=(q>1) was 0 for q=1.5).  A left operand of one element
       gets its own type back (ownleft), the right operand
       starts at type 0, compareop compares the two (exprtype_leftop). */
    pre = exprtype_leftop(n->op, *e->type, (l->flags & EXF_RAW) != 0);
    *e->type = pre.left;            /* Fixed (#1178): a raw left is a Quick */
    if (pre.lraw)
        l->flags |= EXF_RAW;
    else
        l->flags &= ~EXF_RAW;
    if (pre.ownleft && l->kind == EXN_LEAF && ownleft(l, e->type))
        n->lflags |= BNF_OWNLEFT;
    /* Fixed (#978): an equality comparison (= or <>) of a byte value with
       a constant from 128 to 255 (each operand one element) takes the
       constant as the byte it stands for, sign-extended as varcont
       extends the byte: "a.b=$90 : If a=$90" matches.  The ordering
       comparisons stay mathematical (a<200 is true for every byte).  The
       facts are the operands' (exprtree_left), the rule exprtype_binop's
       (binopbuild). */
    if (pre.compare)
        n->flags |= EXF_COMPARE;
}

/* no asm counterpart; replaces blitz2.s:8990-8992 eval5 .higher after
   pushprec (move d2,-(a7), addq #1,regat) - the right operand of n is read
   next */
void exprtree_enter(void *x, struct exprnode *n)
{
    struct evalctx *e = x;

    n->tbefore = *e->type;
    n->reg = (UBYTE)regat;
    regat++;
    if (n->flags & EXF_COMPARE)
        *e->type = 0;               /* Fixed (#1177) */
}

/* no asm counterpart; replaces blitz2.s:8993-9083 eval5 after the right
   operand (subq #1,regat, the operation, the constant fold, reget) - n
   built (binopbuild) */
void exprtree_emit(void *x, struct exprnode *n)
{
    struct evalctx *e = x;

    regat--;
    *e->type = binopbuild(n, *e->type);
    p5binop(n, exprtree_lastact()); /* the typing pass's node (#1216) */
    e->c = reget();
}

/* no asm counterpart: the walk's errors (exprtree.h) */
void exprtree_overflow(void)
{
    pserr();
}

/* no asm counterpart: no memory for a further block of the arena; the
   compile error of every allocation the compiler cannot get (#369) */
void exprtree_nomem(void)
{
    nomemerr();
}

/* no asm counterpart: the further blocks of the arena (exprtree.h) */
void *exprtree_getblock(void)
{
    return AllocMem(EXPRTREE_BLOCK, MEMF_PUBLIC);
}

void exprtree_freeblock(void *block)
{
    FreeMem(block, EXPRTREE_BLOCK);
}

/* blitz2.s:8972 eval4 - an expression up to the first char that is no
   operator: its node (kind: EXN_EXPR, EXN_BRACKET, EXN_NOT) counted as
   the asm's pushprec of precedence 1, then the walk.  The node stays
   pending: the caller releases it (eval4end) once it has built what
   belongs to it (asm: subq.l #6,precsp here; nothing is counted in
   between). */
static UWORD eval4(UWORD *type, unsigned kind)
{
    struct evalctx e;
    struct exprnode *last;
    unsigned op;

    e.type = type;
    /* asm: a0 is whatever it was (garbage) for the sentinel */
    exprtree_push(exprtree_new(kind), ETO_END, 1);
    if (exprtree_climb(&e, &op, &last))
        syntaxerr();
    return e.c;
}

/* no asm counterpart: eval4's node released */
static void eval4end(void)
{
    exprtree_release(exprtree_top());
}

/* blitz2.s:8968 eval3 (its sub.l #18,forthsp: the build's forthstack) */
static UWORD eval3(UWORD *type)
{
    UWORD c = eval4(type, EXN_EXPR);

    eval4end();
    nbforth--;
    return c;
}

/* blitz2.s:9085 eval2 - get 1 element and operator.
   Returns op prec (asm d1, 0 if .done), *op = the operator (its index in
   operators[]; asm a0: its address; ETO_END if .done). */
static UWORD eval2(UWORD *type, UWORD *c, unsigned *op)
{
    struct opentry *ent;
    UWORD ch;

    ch = *c = getelement(type);
    if (!(evalone && evaldepth == 1))   /* #1477: not in blitz2.s */
        for (ent = operators; ent->op; ent++)
            if (ent->op == ch)
                goto found;
    *op = ETO_END;
    return 0;                       /* .done */
found:
    if (ch == '<') {
        ch = *c = getchar3();
        if (ch == '=') {
            ent = ople;
            goto found2;
        }
        if (ch != '>')              /* .notlteq */
            goto found3;
        goto isne;
    }
    if (ch == '>') {                /* .notlt */
        ch = *c = getchar3();
        if (ch == '=') {
            ent = opge;
            goto found2;
        }
        if (ch == '<')              /* .notgteq */
            goto isne;
        goto found3;
    }
    if (ch != '=')                  /* .notgt */
        goto found2;
    ch = *c = getchar3();
    if (ch == '>') {
        ent = opge;
        goto found2;
    }
    if (ch != '<')                  /* .noteqgt */
        goto found3;
    /* Fixed (#9): "=<" is less-or-equal, as "<="; the original fell
       through into .isne and compiled it as "<>" */
    ent = ople;
    goto found2;
isne:
    ent = opne;
    goto found2;
found3:
    bakup();
found2:
    /* We've found the operator. */
    *op = opindex(ent);
    return ent->prec;
}

/* blitz2.s:9142 doop - a0=operator,d2=type.  Whether op has a type is
   exprtype_optype's (exprtype.c).  operators[] has a handler for the types
   the pass reaches here with; Mod in Quick or Float and / in Quick have
   none (the pass takes them elsewhere: the exact Mod, the 48.16 division),
   so no handler there is an internal error.  words: the operands are two
   Word values in a later index (wordop, set for the handler only).
   Returns the type. */
static UWORD doop(struct opentry *op, UWORD type, BOOL words)
{
    ophandler *h;
    UWORD t = exprtype_optype(opindex(op), type);

    if (!t)
        illoperr();
    h = op->h[type - 1];
    if (!h)
        internalerr();             /* not reached */
    wordop = words;
    h(type);                        /* jmp (a0) */
    wordop = FALSE;
    return t;
}

/* Fixed (#1178), no asm counterpart: the operator op on D(regat) (left)
   and D(regat+1) (right) when one of them is a raw Quick (lq, rq) under a
   Long type so far, or the left one a Quick that a Long right operand
   (a constant beyond the Quick range, &var, ?label) made Long, under * or
   / (lq with left T_QUICK).  The original cut the Quick to a whole number
   when it fetched it (varcont, blitz2.s:10491-10498) or after the right
   operand (convtypef, the late cut): r.l=q*2 with q=1.5 gave 2.  Here the
   operation takes the fraction and gives a Long, rounded at the operator
   (quick-long-arithmetic, design decision 3): + - * down, / towards zero
   as BB2's divisions.  A Float type so far (the right side made it one)
   takes the Quick with its fraction (quicktofloat), ^ both operands with
   theirs; the other operators take the Quick rounded down, as the original does.
   d: exprtype_binop's decision (ETP_MIXED); the operation computes in
   d->result. */
static __attribute__((noinline))
void mixedop(struct opentry *op, const struct exprtype_bin *d)
{
    UWORD r = regat;
    BOOL lq = d->lq, rq = d->rq;

    switch (op->op) {
    case '+':
        if (lq && rq) {
            /* floor(q+p) = floor(q) + floor(p) + the carry of the
               fractions, without a 32 bit raw sum (20000.0+20000.0) */
            doplus2(0xd040);                    /* add.w Dp,Dq: X = carry */
            pokewd(0x4840 | r);                 /* swap Dq */
            pokewd(0x4840 | (r + 1));           /* swap Dp */
            pokewd(0x48c0 | r);                 /* ext.l Dq */
            pokewd(0x48c0 | (r + 1));           /* ext.l Dp */
            doplus2(0xd180);                    /* addx.l Dp,Dq */
            return;
        }
        /* l+q, q+l: floor(l+q) = l + floor(q) */
        rawcut(lq ? r : r + 1);
        doplus2(0xd080);                        /* add.l */
        return;
    case '-':
        if (lq && rq) {
            /* floor(q-p) = floor(q) - floor(p) - the borrow of the
               fractions */
            doplus2(0x9040);                    /* sub.w Dp,Dq: X = borrow */
            pokewd(0x4840 | r);
            pokewd(0x4840 | (r + 1));
            pokewd(0x48c0 | r);
            pokewd(0x48c0 | (r + 1));
            doplus2(0x9180);                    /* subx.l Dp,Dq */
            return;
        }
        if (rq) {
            /* l-q: floor(l-q) = l - ceil(q) = l - floor(q) - (frac <> 0),
               as cmplq takes it (exact also for -32768.0) */
            pokewd(0x4440 | (r + 1));           /* neg.w Dq: X = frac<>0 */
            pokewd(0x4840 | (r + 1));           /* swap Dq */
            pokewd(0x48c0 | (r + 1));           /* ext.l Dq: floor(q) */
            doplus2(0x9180);                    /* subx.l Dq,Dl */
            return;
        }
        rawcut(r);                              /* q-l: floor(q) - l */
        doplus2(0x9080);                        /* sub.l */
        return;
    case '*':
        /* floor(l*q): bits 16..47 of the 64 bit product; floor(q*p): bits
           32..63 (lmullib, the port's entries) */
        if (lq && rq)
            domylibns(qqmult, qqmultns);
        else
            domylib(mixmult);
        return;
    case '/':
        if (rq && !lq) {
            domylib(lqdiv);                     /* trunc((l<<16)/q) */
            return;
        }
        domylib(longdiv);      /* q/h: trunc(qraw/hraw); q/l: qraw/l */
        if (!rq) {
            /* q/l: the raw quotient (towards zero) to a whole number
               towards zero */
            pokewd(0x4a80 | r);                 /* tst.l Dn */
            pokewd(0x6a06);                     /* bpl.s *+8 */
            pokewd(0x0680 | r);                 /* addi.l #$FFFF,Dn */
            pokel(0x0000ffff);
            pokewd(0x4840 | r);                 /* swap Dn */
            pokewd(0x48c0 | r);                 /* ext.l Dn */
        }
        return;
    }
    /* not reached: exprtype_binop gives every other operator a handler
       (Mod with a whole-number divisor, a shift or a logic operator: the
       Quick rounded down, as the original does; exprtype_cutsraw cut a left operand
       at fetch already) */
}


/* ============================================ PLUS / compare operators */

/* blitz2.s:9292 cmpit - cmp.x D(regat+1),D(regat) */
static void cmpit(UWORD opcode)
{
    UWORD reg = regat;
    opcode |= reg;
    opcode |= reg << 9;
    opcode += 1;
    pokewd(opcode);
}

/* blitz2.s:9322 cpoke - Scc Dn / ext.w Dn; type now WORD! */
static UWORD cpoke(UWORD opcode)
{
    pokewd(opcode | regat);
    pokewd(0x4880 | regat);         /* ext.w D regat */
    if (!regat)                     /* DIFF: the end recorded for doif2's branch */
        condcmpmark(opcode);
    return T_WORD;
}

/* blitz2.s:9301..9321 doXXcmp / doXXcmp2 */
static UWORD doeqcmp(void) { return cpoke(*mseq); }
static UWORD donecmp(void) { return cpoke(*msne); }
static UWORD doltcmp(void) { return cpoke(*mslt); }
static UWORD dolecmp(void) { return cpoke(*msle); }
static UWORD dogtcmp(void) { return cpoke(*msgt); }
static UWORD dogecmp(void) { return cpoke(*msge); }
static UWORD doeqcmp2(UWORD opcode) { cmpit(opcode); return doeqcmp(); }
static UWORD donecmp2(UWORD opcode) { cmpit(opcode); return donecmp(); }
static UWORD doltcmp2(UWORD opcode) { cmpit(opcode); return doltcmp(); }
static UWORD dolecmp2(UWORD opcode) { cmpit(opcode); return dolecmp(); }
static UWORD dogtcmp2(UWORD opcode) { cmpit(opcode); return dogtcmp(); }
static UWORD dogecmp2(UWORD opcode) { cmpit(opcode); return dogecmp(); }

/* Fixed (#1177), no asm counterpart: D(regat) OP D(regat+1), one a Long,
   the other a Quick (raw 16.16), compared exactly: the Long against
   floor(q) (the high word, sign-extended), the fraction (the low word)
   deciding on equality - (l:0) against (floor(q):frac) as 48 bits.  The
   original converted the Long to Quick (its low word only) or cut the
   Quick.  The Quick's register is used up; the boolean in D(regat) as a
   Word, as cpoke leaves it. */
static UWORD cmplq(struct opentry *op, UWORD left)
{
    UWORD rl = regat + 1, rq = regat, sc;

    if (left == T_LONG) {
        rl = regat;
        rq = regat + 1;
    } else if (op == oplt)          /* q OP l is l OP' q */
        op = opgt;
    else if (op == opgt)
        op = oplt;
    else if (op == ople)
        op = opge;
    else if (op == opge)
        op = ople;
    if (op == oplt || op == opge) {
        pokewd(0x4440 | rq);                    /* neg.w Dq: X = frac<>0 */
        pokewd(0x4840 | rq);                    /* swap Dq */
        pokewd(0x48c0 | rq);                    /* ext.l Dq: floor(q) */
        pokewd(0x9180 | (rl << 9) | rq);        /* subx.l Dq,Dl: N^V = l<q */
        sc = op == oplt ? *mslt : *msge;
    } else if (op == opgt || op == ople) {
        pokewd(0x4840 | rq);                    /* swap Dq */
        pokewd(0x48c0 | rq);                    /* ext.l Dq */
        pokewd(0xb080 | (rl << 9) | rq);        /* cmp.l Dq,Dl */
        sc = op == opgt ? *msgt : *msle;
    } else {
        pokewd(0x4a40 | rq);                    /* tst.w Dq: a fraction */
        pokewd(0x6606);                         /* bne.s Scc: not equal */
        pokewd(0x4840 | rq);                    /* swap Dq */
        pokewd(0x48c0 | rq);                    /* ext.l Dq */
        pokewd(0xb080 | (rl << 9) | rq);        /* cmp.l Dq,Dl */
        sc = op == opeq ? *mseq : *msne;
    }
    return cpoke(sc);
}

/* blitz2.s:9189-9226 byte/word/long compares */
UWORD doeqb(UWORD t) { (void)t; return doeqcmp2(*cmp0); }
UWORD doneb(UWORD t) { (void)t; return donecmp2(*cmp0); }
UWORD doltb(UWORD t) { (void)t; return doltcmp2(*cmp0); }
UWORD doleb(UWORD t) { (void)t; return dolecmp2(*cmp0); }
UWORD dogtb(UWORD t) { (void)t; return dogtcmp2(*cmp0); }
UWORD dogeb(UWORD t) { (void)t; return dogecmp2(*cmp0); }
UWORD doeqw(UWORD t) { (void)t; return doeqcmp2(*cmp1); }
UWORD b2donew(UWORD t) { (void)t; return donecmp2(*cmp1); }
UWORD doltw(UWORD t) { (void)t; return doltcmp2(*cmp1); }
UWORD dolew(UWORD t) { (void)t; return dolecmp2(*cmp1); }
UWORD dogtw(UWORD t) { (void)t; return dogtcmp2(*cmp1); }
UWORD dogew(UWORD t) { (void)t; return dogecmp2(*cmp1); }
UWORD doeql(UWORD t) { (void)t; return doeqcmp2(*cmp2_); }
UWORD donel(UWORD t) { (void)t; return donecmp2(*cmp2_); }
UWORD doltl(UWORD t) { (void)t; return doltcmp2(*cmp2_); }
UWORD dolel(UWORD t) { (void)t; return dolecmp2(*cmp2_); }
UWORD dogtl(UWORD t) { (void)t; return dogtcmp2(*cmp2_); }
UWORD dogel(UWORD t) { (void)t; return dogecmp2(*cmp2_); }

/* blitz2.s:9229 docflib - FFP lib call whose CCR result is used: the Scc
   goes to d0 (regat=0), docflib2 moves it back.  asm keeps d5 (pull
   mask) in the register across the Scc code and regat in cfregat
   (blitz2.s:9228); C hands both to docflib2 in a struct cfstate. */
struct cfstate {
    ULONG pull;                     /* asm d5 */
    UWORD regat;                    /* asm cfregat */
};
static void docflib(WORD lvo, struct cfstate *s)
{
    ULONG push;

    libjsr[1] = (UWORD)lvo;
    savereg(&push, &s->pull);
    pokemovem(push);
    tokejsr(getffpbase);
    ritetod0();
    pokel(L_(libjsr));
    s->regat = regat;
    regat = 0;
}

/* blitz2.s:9242 docflib2 */
static void docflib2(const struct cfstate *s)
{
    regat = s->regat;
    ritefromd0();
    pokemovem(s->pull);
}

/* blitz2.s:9248-9271 float compares (SPCmp): docflib, Scc, docflib2 */
static UWORD dofcmp(UWORD (*cmp)(void))
{
    struct cfstate s;
    UWORD t;

    docflib(-42, &s);
    t = cmp();
    docflib2(&s);
    return t;
}
UWORD doeqf(UWORD t) { (void)t; return dofcmp(doeqcmp); }
UWORD donef(UWORD t) { (void)t; return dofcmp(donecmp); }
UWORD doltf(UWORD t) { (void)t; return dofcmp(doltcmp); }
UWORD dolef(UWORD t) { (void)t; return dofcmp(dolecmp); }
UWORD dogtf(UWORD t) { (void)t; return dofcmp(dogtcmp); }
UWORD dogef(UWORD t) { (void)t; return dofcmp(dogecmp); }

/* blitz2.s:9343 doplus2 - op.x D(regat+1),D(regat) */
static void doplus2(UWORD opcode)
{
    UWORD reg = regat;
    opcode |= reg;
    opcode += 1;
    opcode |= reg << 9;
    pokewd(opcode);
}

/* blitz2.s:9334 doplusb - now a word */
UWORD doplusb(UWORD t)
{
    (void)t;
    doplus2(0xd040);
    return T_WORD;
}

/* blitz2.s:9337 doplusw - now a long */
UWORD doplusw(UWORD t)
{
    (void)t;
    doplus2(0xd040);
    wordtolong();
    return T_LONG;
}

/* blitz2.s:9341 doplusl - add regat+1 to regat */
UWORD doplusl(UWORD t)
{
    doplus2(0xd080);
    return t;
}

/* blitz2.s:9351 doplusf - ffp add; falls through into doflib */
UWORD doplusf(UWORD t)
{
    doflib(-66);
    return t;
}

/* blitz2.s:9355 doflib - same code as fdo2 */
static void doflib(WORD lvo)
{
    ULONG push, pull;

    libjsr[1] = (UWORD)lvo;
    savereg(&push, &pull);
    pokemovem(push);
    tokejsr(getffpbase);
    ritetod0();
    pokel(L_(libjsr));
    ritefromd0();
    pokemovem(pull);
}

/* blitz2.s:9368 addstrings - add the lengths on the stack.
   Fixed (#971): at regat 6 (an argument from the 7th on, or an addition
   nested that deep) the right string was read by getelement's spill:
   move.l d6,-(a7) before it, move.l (a7)+,d6 after it, which pops the
   right length instead of the saved d6, so blitz2's move.l (a7)+,d6 here
   popped the saved d6 and added it to the left length.  The saved d6 is
   removed instead, as AmiBlitz3 does (AmiBlitz3.ab3:14334 add_strings:
   addq.l #4,a7); the right length is in d6 then. */
UWORD addstrings(UWORD t)
{
    UWORD regfield = regat << 9;
    if (regat == 6)
        pokewd(0x588f);                     /* addq.l #4,a7 */
    else
        pokewd(regfield | addcode[0]);      /* move.l (a7)+,Dn */
    pokewd(regfield | addcode[1]);          /* add.l Dn,(a7) */
    return t;
}

/* ---------------------------------------------------------------- MINUS */

/* blitz2.s:9380 dominusb ("moveq #2,d2 ;now a word!" commented out) */
UWORD dominusb(UWORD t) { doplus2(0x9040); return t; }
/* blitz2.s:9383 dominusw */
UWORD dominusw(UWORD t) { doplus2(0x9040); return t; }
/* blitz2.s:9386 dominusl */
UWORD dominusl(UWORD t) { doplus2(0x9080); return t; }
/* blitz2.s:9388 dominusf */
UWORD dominusf(UWORD t) { doflib(-72); return t; }

/* ---------------------------------------------------------------- TIMES */

/* blitz2.s:9402 dotimesb - muls.w, now a word */
UWORD dotimesb(UWORD t)
{
    (void)t;
    doplus2(0xc1c0);
    return T_WORD;
}

/* blitz2.s:9406 dotimesw - now a long. */
UWORD dotimesw(UWORD t)
{
    (void)t;
    doplus2(0xc1c0);
    return T_LONG;
}

/* blitz2.s:9410 dotimesq */
UWORD dotimesq(UWORD t)
{
    domylib(quickmult);
    return t;
}

/* blitz2.s:9413 dotimesl - falls through into domylib */
UWORD dotimesl(UWORD t)
{
    /* Fixed (#1179): two Word values in a later index (wordop, doop):
       muls.w D(regat+1),D(regat), the exact 32-bit product, instead of
       lmullib */
    if (wordop) {
        doplus2(0xc1c0);
        return t;
    }
    domylib(longmult);
    return t;
}

/* blitz2.s:9414 domylib - call Blitz lib routine on D(regat),D(regat+1) */
static void domylib(UWORD tok)
{
    ULONG push, pull;

    savereg(&push, &pull);
    pokemovem(push);
    ritetod0();
    tokejsr(tok);
    ritefromd0();
    pokemovem(pull);
}

/* domylib of a compilerlib routine that has an entry without its register
   save (qmx, qmw, qqmult, q16mod; OpenSpec change perf-fastpaths, design
   decision 1): that entry, which may change d0-d5, where nothing above
   D(regat+1) is live, which holds for regat <= 2 (the operands in D(regat)
   and D(regat+1), the pending values below them in d0 and d1, saved by
   savereg; reports/nosave-liveness.md), else the existing token tok (d0
   and d1 changed).  Chosen here, where the code is written: a prep pass
   (tokuse of tok) does not know the final regat (p5shift raises it). */
static void domylibns(UWORD tok, UWORD nosave)
{
    domylib(regat <= 2 ? nosave : tok);
}

/* blitz2.s:9425 dotimesf */
UWORD dotimesf(UWORD t)
{
    doflib(-78);
    return t;
}

/* blitz2.s:9428 dopow - both to float, then the math lib.
   Fixed (#1189) in the library: the original's call is the inline
   mathtrans SPPow (mathtranslib dopow, jsr -90(a6)), which drops the sign
   of a negative base: (-2.5)^3 gave 15.625, also for a whole-number odd
   exponent.  mathtranslib's dopow is now a routine that keeps the sign of
   a whole odd power; the compiler's code is the same (a call of the
   library entry with a6 loaded). */
UWORD dopow(UWORD t)
{
    convtypef(t, T_FLOAT);          /* now a float */
    regat++;
    convtype(t, T_FLOAT);
    regat--;
    domylib(mathq * 128 + 1);
    return T_FLOAT;
}

/* ------------------------------------------------------------------ MOD */

/* blitz2.s:9449 domodb */
UWORD domodb(UWORD t) { domylib(modbyte); return t; }
/* blitz2.s:9452 domodw */
UWORD domodw(UWORD t) { domylib(modword); return t; }

/* blitz2.s:9455 domodl - modlib uses an alibjsr here!  A divisor 0 gives
   the dividend (domodlong, as the original) */
UWORD domodl(UWORD t)
{
    domylib(modlong);
    return t;
}

/* --------------------------------------------------------------- DIVIDE */

/* blitz2.s:9472 dodivb - ext.l both; falls through into dodivw */
UWORD dodivb(UWORD t)
{
    UWORD opcode = 0x48c0 | regat;
    pokewd(opcode);
    pokewd(opcode + 1);
    return dodivw(t);
}

/* blitz2.s:9478 dodivw - ext.l Dn / divs.w D(regat+1),Dn */
UWORD dodivw(UWORD t)
{
    pokewd(0x48c0 | regat);
    doplus2(0x81c0);
    return t;
}

/* blitz2.s:9483 dodivl */
UWORD dodivl(UWORD t)
{
    /* Fixed (#1179): two Word values in a later index (wordop, doop):
       divs.w instead of ldivlib.  The quotient of two sign-extended Words
       fits in a Word except -32768 / -1 (V set, the dividend unchanged),
       whose Long quotient 32768 is the dividend negated:
       divs.w D(regat+1),D(regat) / bvc.s +4 / neg.l D(regat) / bra.s +2 /
       ext.l D(regat).  A divisor 0 traps in the CPU as the Word division
       does (with the debugger "Division by Zero", as ldivlib's divchk). */
    if (wordop) {
        doplus2(0x81c0);
        pokewd(0x6804);
        pokewd(0x4480 | regat);
        pokewd(0x6002);
        pokewd(0x48c0 | regat);
        return t;
    }
    domylib(longdiv);
    return t;
}
/* blitz2.s:9487 dodivf */
UWORD dodivf(UWORD t) { doflib(-84); return t; }

/* ----------------------------------------------------------- AND / OR */

/* Fixed (#1209), no asm counterpart: AND, OR and EOR (also & and |) and
   Not under a Quick type so far work on the whole parts of their Quick
   operands, the 16 fraction bits dropped (rounded down, -1.5 is -2, as
   quicktoword); the result stays a Quick.  The operation on the 16.16
   values followed by clr.w Dn is bit for bit "the operands to Word, the
   operation, back to Quick": its integer part is the operation of the
   integer parts, its fraction 0.  The original operated on the 16.16
   values (the Long handlers in the Quick column of operators[], not.l in
   notit): Not of a whole number had the fraction $FFFF (h=True : h=NOT h
   gave 0.99998, true; NOT 3 -3.0000153), AND, OR and EOR combined the
   fractions (1.5 OR 2.5 gave 3.5).  The shifts keep the 16.16 value, as
   the original does on purpose (blitz2.s:9555).  Under a Long type so far
   a raw Quick is rounded down before these operators already (#1178). */
static void quickwhole(UWORD t)
{
    if (t == T_QUICK)
        pokewd(0x4240 | regat);     /* clr.w Dn */
}

/* blitz2.s:9492-9506; doandl and doorl are the Long and the Quick
   handler (Fixed (#1209): quickwhole for a Quick).
   Fixed (#1218, #1217): doandb, doorb and doeorb write the Word opcodes
   (and.w, or.w, eor.w; blitz2.s:9492, :9501, :9510 write and.b, or.b,
   eor.b, the same size).  A Byte lies in a register as a sign-extended
   Word, and the byte operation keeps bits 8-15 of the left operand
   (-2 AND 0 is $FF00, 3 OR -2 is $00FF); a widening writes no ext.w
   (bytetoword), so it took that stale upper byte as part of the value.
   Two sign-extended words combined bitwise give a sign-extended word
   with the same low byte. */
UWORD doandb(UWORD t) { doplus2(0xc040); return t; }
UWORD doandw(UWORD t) { doplus2(0xc040); return t; }
UWORD doandl(UWORD t) { doplus2(0xc080); quickwhole(t); return t; }
UWORD doorb(UWORD t) { doplus2(0x8040); return t; }
UWORD doorw(UWORD t) { doplus2(0x8040); return t; }
UWORD doorl(UWORD t) { doplus2(0x8080); quickwhole(t); return t; }

/* ------------------------------------------------------------------ EOR */

/* blitz2.s:9512 doeor2 - eor.x D(regat+1),D(regat) (EOR: source Dn in
   bits 9-11, destination in the ea field) */
static void doeor2(UWORD opcode)
{
    opcode |= regat;
    opcode |= (regat + 1) << 9;
    pokewd(opcode);
}

/* blitz2.s:9510 doeorb - falls through into doeor2; the Word opcode: Fixed (#1218, #1217), see doandb */
UWORD doeorb(UWORD t) { doeor2(0xb140); return t; }
/* blitz2.s:9519 doeorw */
UWORD doeorw(UWORD t) { doeor2(0xb140); return t; }
/* blitz2.s:9521 doeorl - the Long and the Quick handler (Fixed (#1209):
   quickwhole for a Quick) */
UWORD doeorl(UWORD t) { doeor2(0xb180); quickwhole(t); return t; }

/* -------------------------------------------------------------- shifts */

/* blitz2.s:9547 shpoke - lsx.l D(regat+1),D(regat) */
static UWORD shpoke(UWORD opcode, UWORD t)
{
    regat++;                        /* make second a word! */
    convtype(t, T_WORD);
    regat--;
    if (t != T_QUICK) {             /* don't fuck with quix */
        convtypef(t, T_LONG);       /* make first (and current) a long */
        t = T_LONG;                 /* review: asm moveq #3,d2 before
                                       convtypef - the result is a long */
    }
    opcode |= regat;                /* .skip */
    opcode |= (regat + 1) << 9;
    pokewd(opcode);
    return t;
}

/* blitz2.s:9526-9528 dolslb/dolslw/dolsll (one routine) */
UWORD dolslb(UWORD t) { return shpoke(0xe1a8, t); }
UWORD dolslw(UWORD t) { return shpoke(0xe1a8, t); }
UWORD dolsll(UWORD t) { return shpoke(0xe1a8, t); }
/* blitz2.s:9533-9535 dolsrb/dolsrw/dolsrl (andi.l commented out) */
UWORD dolsrb(UWORD t) { return shpoke(0xe0a8, t); }
UWORD dolsrw(UWORD t) { return shpoke(0xe0a8, t); }
UWORD dolsrl(UWORD t) { return shpoke(0xe0a8, t); }
/* blitz2.s:9540-9542 doasrb/doasrw/doasrl */
UWORD doasrb(UWORD t) { return shpoke(0xe0a0, t); }
UWORD doasrw(UWORD t) { return shpoke(0xe0a0, t); }
UWORD doasrl(UWORD t) { return shpoke(0xe0a0, t); }

/* --------------------------------------------------------------- bittst */

/* blitz2.s:9599 dothebit - bxxx D(regat+1),D(regat) */
static void dothebit(UWORD op, UWORD t)
{
    convtypef(t, T_LONG);           /* first to long! */
    regat++;
    convtype(t, T_BYTE);            /* second to byte! */
    regat--;
    pokewd(op | regat | (regat + 1) << 9);  /* btst regat+1,regat */
}

/* blitz2.s:9572 bittst */
UWORD bittst(UWORD t)
{
    dothebit(0x100, t);
    pokewd(regat | 0x56c0);         /* sne regat */
    pokewd(regat | 0x4880);         /* ext.w D regat */
    return T_WORD;                  /* type now WORD! */
}

/* blitz2.s:9586 bitset - falls through into dobitmip */
UWORD bitset(UWORD t)
{
    dothebit(0x1c0, t);             /* dobitmip */
    return T_LONG;                  /* type now LONG! */
}

/* blitz2.s:9593 bitclr */
UWORD bitclr(UWORD t)
{
    dothebit(0x180, t);
    return T_LONG;
}

/* blitz2.s:9596 bitchg */
UWORD bitchg(UWORD t)
{
    dothebit(0x140, t);
    return T_LONG;
}

/* blitz2.s:14704 operators
   dc operator ascii / dc.l ..b,.w,.l,.q,.f,.a,.s / dc precedence */
struct opentry operators[] = {
    { '+', { doplusb, doplusw, doplusl, doplusl, doplusf, 0, addstrings }, 3000 },
    { '-', { dominusb, dominusw, dominusl, dominusl, dominusf, 0, 0 }, 3000 },
    { '*', { dotimesb, dotimesw, dotimesl, dotimesq, dotimesf, 0, 0 }, 4000 },
    { '/', { dodivb, dodivw, dodivl, 0, dodivf, 0, 0 }, 4000 },
    { '&', { doandb, doandw, doandl, doandl, 0, 0, 0 }, 5000 },       /* AND */
    { '|', { doorb, doorw, doorl, doorl, 0, 0, 0 }, 5000 },           /* OR */
    { TOK_ASM_AND, { doandb, doandw, doandl, doandl, 0, 0, 0 }, 1000 }, /* AND */
    { TOK_ASM_OR, { doorb, doorw, doorl, doorl, 0, 0, 0 }, 1000 },      /* OR */
    { TOK_ASM_EOR, { doeorb, doeorw, doeorl, doeorl, 0, 0, 0 }, 1000 }, /* EOR */
    { TOK_ASM_LSL, { dolslb, dolslw, dolsll, dolsll, 0, 0, 0 }, 6000 }, /* LSL */
    { TOK_ASM_ASL, { dolslb, dolslw, dolsll, dolsll, 0, 0, 0 }, 6000 }, /* ASL */
    { TOK_ASM_LSR, { dolsrb, dolsrw, dolsrl, dolsrl, 0, 0, 0 }, 6000 }, /* LSR */
    { TOK_ASM_ASR, { doasrb, doasrw, doasrl, doasrl, 0, 0, 0 }, 6000 }, /* ASR */
    { TOK_MOD, { domodb, domodw, domodl, 0, 0, 0, 0 }, 5000 },
    { '^', { dopow, dopow, dopow, dopow, dopow, 0, 0 }, 7000 },
    /* [15] opeq */ { '=', { doeqb, doeqw, doeql, doeql, doeqf, doeql, 0 }, 2000 },
    /* [16] opne */ { 0x3c3e, { doneb, b2donew, donel, donel, donef, donel, 0 }, 2000 },
    /* [17] oplt */ { '<', { doltb, doltw, doltl, doltl, doltf, doltl, 0 }, 2000 },
    /* [18] ople */ { 0x3c3d, { doleb, dolew, dolel, dolel, dolef, dolel, 0 }, 2000 },
    /* [19] opgt */ { '>', { dogtb, dogtw, dogtl, dogtl, dogtf, dogtl, 0 }, 2000 },
    /* [20] opge */ { 0x3e3d, { dogeb, dogew, dogel, dogel, dogef, dogel, 0 }, 2000 },
    { TOK_BITTST, { bittst, bittst, bittst, bittst, 0, 0, 0 }, 8000 },
    { TOK_BITSET, { bitset, bitset, bitset, bitset, 0, 0, 0 }, 8000 },
    { TOK_BITCLR, { bitclr, bitclr, bitclr, bitclr, 0, 0, 0 }, 8000 },
    { TOK_BITCHG, { bitchg, bitchg, bitchg, bitchg, 0, 0, 0 }, 8000 },
    { 0, { 0 }, 0 },
};
/* exprtype.h numbers the entries (enum exprtype_op) */
_Static_assert(sizeof operators / sizeof operators[0] == ETO_COUNT + 1, "exprtype.h: the entries of operators[]");
_Static_assert(ETO_DIV == 3 && ETO_MOD == 13 && ETO_EQ == 15 && ETO_NE == 16 && ETO_LT == 17 && ETO_LE == 18
               && ETO_GT == 19 && ETO_GE == 20, "exprtype.h: the entries eval.h names");

/* ========================================================= register moves */

/* blitz2.s:9623 ritetod0 - put regat to d0 (and regat+1 to d1) */
void ritetod0(void)
{
    UWORD opcode;

    if (!regat)
        return;
    opcode = regat | 0x2000;
    pokewd(opcode);                 /* move.l Dn,d0 */
    opcode += 0x201;
    pokewd(opcode);                 /* move.l D(n+1),d1 */
}

/* blitz2.s:9633 ritefromd0 - get regat from d0 */
void ritefromd0(void)
{
    if (!regat)
        return;
    pokewd((regat << 9) | 0x2000);
}

/* ============================================================== elements */

/* no asm counterpart: pokeact for getelement's code around an element in
   d6: the push of d6 (x: its opcode), the move to d7 and the pull (x with
   ACT_TWO, y) */
static void spillact(struct expract *a)
{
    pokeact(a);
}

/* blitz2.s:9643 getelement - out of registers (regat >= 7): use d6 and
   keep the old d6 on the stack.  Only regat 7 comes here: exprtree_pre refuses an
   operand beyond d7 (Fixed (#1185)). */
static UWORD getelement(UWORD *type)
{
    UWORD opcode, c;

    if (regat < 7)
        return getelement2(type);
    /* Fixed (#1177): no wanted type yet (the right operand of a
       comparison) saves the long; the element may be a Long or Quick and
       a move.w would bring back only the low word of the old d6 */
    opcode = *type && *type < 3 ? 0x3f06 : 0x2f06;  /* move.x d6,-(a7) */
    emitact(spillact, NULL, opcode, 0);
    regat--;
    c = getelement2(type);
    regat++;
    emitact(spillact, NULL, ACT_TWO | (*type < 3 ? 0x3e06 : 0x2e06), /* move.x d6,d7 */
            (opcode & 0xf000) | 0x0c1f);                         /* move.x (a7)+,d6 */
    return c;
}

/* no asm counterpart; replaces blitz2.s:9667 negate's .doneg - the run
   of minus signs n (op: how many) on a value of type a->y as the build
   records it: a tag (recordact), which the typing pass replaces by its own
   code (p5negact) */
static void negemit(struct expract *a)
{
    (void)a;
    internalerr();                 /* not reached: the pass writes it */
}

/* no asm counterpart; replaces blitz2.s:9667 negate and its recursion
   through getelement2 for each further minus sign - a run of minus signs
   (the first one read by getelement2) and the element after it, then one
   neg (or SPNeg) per minus sign, innermost first, as the original's
   recursion emitted them.  The run is a node (EXN_NEG, op: how many) and
   a loop: each further minus sign does what getelement2 did before its
   '-' (Fixed (#1070): negnext flips with each one; the flags of #1177,
   #1178 and #1182 are cleared; the intrinsics count it as an element),
   so a run of any length needs no stack of its own. */
static UWORD negate(UWORD *type)
{
    struct exprnode *n = exprtree_new(EXN_NEG);
    struct expract *prev = exprtree_building() ? exprtree_lastact() : NULL;
    UWORD c;

    n->op = 1;
    n->reg = (UBYTE)regat;
    while ((c = getchar3()) == '-') {
        negnext = !negnext;
        rawq = FALSE;
        cmpres = FALSE;
        bconv.seq = 0;
        elemcount++;
        n->op++;
    }
    c = element(c, type);
    n->tbefore = n->tafter = *type;
    if (*type >= 6)
        illoperr();
    /* Fixed (#1296): not in a constant evaluation (cfetchmode), whose
       code is never written (evalunit: unitdrop) and whose value is the
       pass's (p5constresult): there ffplib's SPNeg refused every minus
       sign before a Float ("Illegal Constant Expression", uselib3a), so
       #c=-2.0 was refused though #c=2.0 is 2 (#1297).  A whole value is
       taken (#c=-2.0 is -2, #c=-1.5 LSL 1 -3); one that is not whole
       (#c=-1.5) is still refused (p5constwhole) */
    if (*type >= 5 && !cfetchmode)
        tokuse(getffpbase);
    emitact(negemit, n, 0, *type);
    p5wrap(ETN_NEG, n, prev, exprtree_lastact());   /* the typing pass (#1216) */
    exprtree_release(n);
    return c;
}

/* blitz2.s:9681 bracket */
static UWORD bracket(UWORD *type)
{
    UWORD c = eval4(type, EXN_BRACKET);

    eval4end();
    if (c != ')' && c != '}')
        syntaxerr();
    return getchar3();
}

/* no asm counterpart; replaces blitz2.s:9688-9697 notit's code - Not of
   a value of type a->y as the build records it, which the typing pass
   replaces by its own code (p5notact) */
static void notemit(struct expract *a)
{
    (void)a;
    internalerr();                 /* not reached: the pass writes it */
}

/* blitz2.s:9688 notit - do NOT. (applies to the whole rest of the
   expression: eval4, whose node is the NOT's) */
static UWORD notit(UWORD *type)
{
    struct expract *prev = exprtree_building() ? exprtree_lastact() : NULL;
    UWORD c = eval4(type, EXN_NOT);

    if (rawq) {                     /* Fixed (#1178): Not of floor(q) */
        emitact(cutact, NULL, 0, 0);
        rawq = FALSE;
    }
    /* Not of a constant with a point: the typing pass decides
       (#1216: its whole part) */
    if (p5relaxnot(*type))
        *type = T_LONG;
    if (*type >= 5)
        illoperr();
    emitact(notemit, NULL, 0, *type);
    p5wrap(ETN_NOT, NULL, prev, exprtree_lastact());    /* the typing pass */
    eval4end();
    return c;
}

/* The elements as leaves.  The parse part of an element reads it and makes
   its leaf (exprtree.h: kind LEAF, op its ELK_*), with the type so far it
   was read under, its own type, the type so far after it and its facts;
   its code is an action (the emit part), which writes it from the leaf
   and the emitter's state (regat, lasta6, ...) only, when the expression
   is built.  What each one changes besides the code, and when:
   docs/blitz2/expression-tree.md. */

/* no asm counterpart: a new leaf of the element kind kind, read under the
   type so far tsf */
static struct exprnode *newleaf(unsigned kind, UWORD tsf)
{
    struct exprnode *l = exprtree_new(EXN_LEAF);

    l->op = (UWORD)kind;
    l->tbefore = tsf;
    p5leaf(l, P5L_OTHER);           /* the typing pass (#1216) */
    return l;
}

/* no asm counterpart: the leaf l built (its code recorded); *type is the
   type so far after it */
static void leafdone(struct exprnode *l, UWORD *type)
{
    *type = l->tafter;
    exprtree_release(l);
}

#define P5_PI 0xc90fda42UL          /* Pi as FFP */

/* no asm counterpart; replaces blitz2.s:9700 fetchpi's code - Pi as the
   build records it, which the typing pass replaces by its own code
   (p5constact) or drops (p5nopall) */
static void piemit(struct expract *a)
{
    (void)a;
    internalerr();                 /* not reached: the pass writes it */
}

/* blitz2.s:9700 fetchpi - return Pi.f (a Float whatever the type so
   far: no conversion here) */
static UWORD fetchpi(UWORD *type)
{
    struct exprnode *l = newleaf(ELK_PI, *type);

    l->own = l->tafter = T_FLOAT;
    emitact(piemit, l, 0, 0);
    p5pileaf(l);                    /* the typing pass: a constant */
    leafdone(l, type);
    return getchar3();
}

/* --------------------------------------------- forward decls of elements */
static UWORD fetchsize(UWORD *type);
static UWORD fetchon(UWORD *type);
static UWORD fetchoff(UWORD *type);
static UWORD fetchconst(UWORD *type);
static UWORD fetchasm(UWORD *type);
static UWORD fetchqasm(UWORD *type);
static UWORD litstring(UWORD *type);
static UWORD ampersand(UWORD *type);
static UWORD qmark(UWORD *type);

/* blitz2.s:9718 getelement2 - recursive stuff first..... */
static UWORD getelement2(UWORD *type)
{
    return element(getchar3(), type);
}

/* no asm counterpart: the element that begins with c (element0) and, for
   the typing pass (#1216), its node: a leaf (a value, a
   constant); a bracket, a minus and Not make theirs themselves */
static UWORD element0(UWORD c, UWORD *type);

static UWORD element(UWORD c, UWORD *type)
{
    BOOL sub = c == '(' || c == '{' || c == '-' || c == TOK_ASM_NOT;
    struct expract *prev = NULL;
    UWORD r;

    stackcheck();
    if (!sub && p5active())
        prev = exprtree_lastact();
    if (!sub)
        p5leaf(NULL, 0);
    r = element0(c, type);
    if (!sub)
        p5elemdone(prev);
    return r;
}

/* blitz2.s:9719 getelement2 after its bsr getchar3 - the element that
   begins with c (negate reads a run of minus signs itself) */
static UWORD element0(UWORD c, UWORD *type)
{
    BOOL neg = negnext;             /* Fixed (#1070) */
    UWORD k;

    negnext = FALSE;
    rawq = FALSE;                   /* Fixed (#1178): not a raw Quick yet */
    cmpres = FALSE;                 /* Fixed (#1182): not lowered yet */
    bconv.seq = 0;                  /* Fixed (#1177): no conversion yet */
    elemcount++;                    /* for the intrinsics */
    if (c == '(' || c == '{')
        return bracket(type);
    if (c == '-') {
        negnext = !neg;
        c = negate(type);
        elemnode = NULL;
        bforth[nbforth - 1].wordval = 0;    /* Fixed (#1179): -(-32768) */
        return c;
    }
    if (c == TOK_ASM_NOT) {
        c = notit(type);
        elemnode = NULL;
        bforth[nbforth - 1].wordval = 0;    /* Fixed (#1179): a result */
        return c;
    }

    if (nbforth >= EVALPENDING)     /* cmp.l #forthsp,a1 */
        conmemerr();
    k = nbforth++;
    bforth[k].constgot = 0;
    bforth[k].wordval = 0;

    /* First, we have stuff which won't fuck constgot */
    litneg = neg;
    /* Fixed (#1179): an integer literal or #constant 0..32767 is a Word
       value (iswordconst: constword) */
    if (tstnum(c)) {
        c = (UWORD)fetchnum(c, type, FALSE);
        bforth[k].wordval = constword;
        return c;
    }
    if (c == '.')
        return (UWORD)fetchfrac(c, type, FALSE);
    litneg = FALSE;
    if (c == '#' || c == '$' || c == '%') {
        if (c == '#')
            c = fetchconst(type);
        else if (c == '$')
            c = (UWORD)fetchhex(type, FALSE);
        else
            c = (UWORD)fetchbin(type, FALSE);
        bforth[k].wordval = constword;
        return c;
    }
    if (c == TOK_SIZEOF)
        return fetchsize(type);
    if (c == TOK_PI)
        return fetchpi(type);
    if (c == TOK_ON)
        return fetchon(type);
    if (c == TOK_OFF)
        return fetchoff(type);

    if (constmode) {
        if (tstalpha(c) || c == '_')
            return fetchasm(type);
        if (c == '"')
            return fetchqasm(type);
        syntaxerr();
    }
    if (cfetchmode)                 /* .noasm */
        badconerr();                /* we're trying to get a const here! */
    bforth[k].constgot = 0xffff;    /* .asmok: not -(a1) - non-const */

    /* Here, we have stuff which will fuck it! */
    if (tstalpha(c) || c == '*' || c == '\\')
        return variable(c, type);
    if (c == '"')
        return litstring(type);
    if (c & 0x8000)
        return function(c, type);
    if (c == '&')
        return ampersand(type);
    if (c == '?')
        return qmark(type);
    syntaxerr();
}

/* no asm counterpart: the element being built is a constant (fetchnum3:
   ELF_FOLD) */
BOOL elemconst(void)
{
    return nbforth && !bforth[nbforth - 1].constgot;
}

/* no asm counterpart: the constant l, whose code is the last action
   recorded, built: an integer one is the last constant (#978: isbyteconst
   of its code), a literal made a whole number the last such literal
   (#1186: fraclitfloat), each with the code before it, for
   exprtree_left and ownleft */
void constrec(struct exprnode *l)
{
    if (!exprtree_building())
        return;
    bcst.seq = 0;
    if (!(l->lflags & ELF_POINT) && l->tafter != T_FLOAT) {
        bcst.seq = bcst.last = codeseq;
        bcst.before = prevcodeseq;
        bcst.leaf = l;
        bcst.neg = NULL;
    }
    if (l->lflags & ELF_CUT) {
        blit.seq = blit.last = codeseq;
        blit.before = prevcodeseq;
        blit.leaf = l;
        blit.neg = NULL;
        blit.negs = 0;
    }
}

/* blitz2.s:9801 fetchsize - SizeOf */
static UWORD fetchsize(UWORD *type)
{
    UWORD c = getchar3();
    UWORD saved, len;
    ULONG value;

    if (c == '.') {
        struct type *t;                             /* .sizeobj */
        saved = *type;
        len = makename(&c);
        if (!len)
            syntaxerr();
        t = findtype((struct node *)&alltypes, len, NULL);
        if (!t)
            notypeerr();
        value = 0;
        c = reget();                                /* d0 after findtype */
        /* Fixed (#974): the size of a type, or the offset of a field, that
           is not final yet is "Type not yet defined"; blitz2.s gave the
           line number held by a forward type (and searched its fields
           at address $ff) or the layout before the forward field */
        if (c == '\\') {
            struct var *v;
            len = makename(&c);
            if (!len)
                syntaxerr();
            if (t->u.code == TYPE_FORWARD)
                notdeferr();
            v = findvar((struct node *)&t->u.fields, len, NULL);
            if (!v)
                noofferr();
            chkfieldoffset(t, v);
            value = (UWORD)v->offset;
        } else {
            chktypesize(t);
            value = (UWORD)t->size;                 /* .jty */
        }
        *type = saved;                              /* .jty2 */
        return (UWORD)fetchnum2(value, type, FALSE);
    }
    /* find size of a var! */
    {
        struct var *v;
        bakup();
        saved = *type;
        len = makename(&c);
        if (!len)
            syntaxerr();
        v = findvar((struct node *)&firstvar, len, NULL);
        if (!v)
            notypeerr();                            /* ! */
        value = (ULONG)(LONG)v->offset;             /* .found: 4(a2), ext.l */
        *type = saved;
        return (UWORD)fetchnum2(value, type, FALSE);
    }
}

/* blitz2.s:9839 fetchon */
static UWORD fetchon(UWORD *type)
{
    getchar3();
    return (UWORD)fetchnum2(0xffffffffUL, type, FALSE);
}

/* blitz2.s:9843 fetchoff */
static UWORD fetchoff(UWORD *type)
{
    getchar3();
    return (UWORD)fetchnum2(0, type, FALSE);
}

/* blitz2.s:9847 chkhex - is d0 a hex number?  asm: Z=1 yes.
   Side effect kept: anything above '9' is upper cased in *c. */
static BOOL chkhex(UWORD *c)
{
    if (*c < '0')
        return FALSE;
    if (*c <= '9')
        return TRUE;
    *c &= 0xffdf;
    if (*c > 'F')
        return FALSE;
    if (*c < 'A')
        return FALSE;
    return TRUE;
}

/* blitz2.s:9861 chkbin - asm: Z=1 if '0' or '1' */
static BOOL chkbin(UWORD c)
{
    return c == '1' || c == '0';
}

/* blitz2.s:9866 fetchhex */
ULONG fetchhex(UWORD *type, BOOL data)
{
    UWORD c = getchar3();
    ULONG value;

    if (!chkhex(&c))
        syntaxerr();
    value = 0;
    do {
        UWORD digit;
        if (value >= 0x10000000UL)
            overerr();
        value <<= 4;
        digit = c - 48;
        if (digit > 9)
            digit -= 7;
        value |= digit;             /* or d0,d3 (word) */
        c = getchar3();
    } while (chkhex(&c));
    litpattern = TRUE;              /* the warning quickwrap */
    return fetchnum2(value, type, data);
}

/* blitz2.s:9883 fetchbin */
ULONG fetchbin(UWORD *type, BOOL data)
{
    UWORD c = getchar3();
    ULONG value;

    if (!chkbin(c))
        syntaxerr();
    value = 0;
    do {
        if (value & 0x80000000UL)   /* lsl.l #1,d3 / bcs overerr */
            overerr();
        value <<= 1;
        value |= (UWORD)(c - 48);
        c = getchar3();
    } while (chkbin(c));
    litpattern = TRUE;              /* the warning quickwrap */
    return fetchnum2(value, type, data);
}

/* #__debug, predefined (change debug-constant, AmiBlitz3's name and
   values): -1 when the program is compiled with runtime error
   checking (the option, as AmiBlitz3's debugmode at the start of the
   compile; RunErrsOff does not change it), else 0.  Only for a name the
   source has not defined: AmiBlitz3 adds it to its constant list before
   the source, so a source's own #__debug=... replaces it there, as here;
   a resident's #__debug gets the value at the start of the compile
   (fixdebugconst).  An extension of blitz2: the original says "Constant
   Not Found". */
static ULONG debugvalue(void)
{
    return (b2opts.runerrors & B2OPT_ON) ? 0xffffffffUL : 0;
}

static BOOL debugconst(UWORD len, ULONG *value)
{
    if (len != 7 || memcmp(namebuff, "__debug", 7))
        return FALSE;
    *value = debugvalue();
    return TRUE;
}

void fixdebugconst(void)
{
    struct label *l;

    if (lastrescon == (struct label *)&firstlabel)
        return;                     /* no resident constants */
    for (l = firstlabel; l; l = l->next) {
        if (l->len == 19 + 7 + 1 && (ULONG)l->refs == 1 && !memcmp(l->name, "__debug", 7))
            l->pc = debugvalue();
        if (l == lastrescon)
            break;
    }
}

/* blitz2.s:9896 fetchconst - #name */
static UWORD fetchconst(UWORD *type)
{
    UWORD saved = *type, c, len;
    struct label *l = NULL;
    ULONG value;
    BOOL pattern = FALSE;

    len = makename(&c);
    if (!len)                       /* Fixed (#30): Z not tested in the asm */
        syntaxerr();
    l = findadd(len, NULL);
    if (!l && debugconst(len, &value)) {
        pattern = TRUE;             /* the debugger's */
        goto have;
    }
    if (!l)
        cnferr();
    if ((ULONG)l->refs != 1)
        cnferr();
    value = constvalat(l);          /* Fixed (#1362): at the asm line */
    pattern = isrescon(l) || constpattern(l);
have:
    *type = saved;
    /* the warning quickwrap and the notation (#1321): a #constant whose
       definition has a $ or % number is a pattern (Q20 of
       decimal-constant-intent; parse.h constpattern), one of a resident and
       of the debugger too (Q16 of round tree) */
    litpattern = pattern;
    return (UWORD)fetchnum2(value, type, FALSE);  /* to right type. */
}

/* blitz2.s:9906 ampersand */
static UWORD ampersand(UWORD *type)
{
    UWORD c = ampersand2(type);
    *type = T_LONG;
    return c;
}

/* no asm counterpart; replaces blitz2.s:9915-9939 ampersand2 after its
   bsr calcvar - the code of its address into D(regat): a string's from its pointer, a
   simple variable's lea x(a5); an address calcvar left in a2 as it is */
static void addrofemit(struct expract *a)
{
    struct exprnode *l = a->p;
    UWORD vartype = l->vtype;

    l->start = pc;
    varmode = (l->lflags & ELF_LOCAL) ? -1 : 0;   /* pokela5s: a4 or a5 */
    if ((vartype & 0xff) == T_STRING) {
        if (vartype & 0x8000) {                     /* .algot2 */
            pokewd((regat << 9) | *stamp);          /* move.l (a2),Dn */
            l->end = pc;
            return;
        }
        stamp2[1] = l->off;                         /* move d3,stamp2+2 */
        pokela5s(L_(stamp2));                       /* move.l x(a5),a2 */
    } else if (!(vartype & 0x8000)) {               /* .notst */
        leaamp[1] = l->off;
        pokela5s(L_(leaamp));                       /* lea x(a5),a2 */
    }
    pokewd((regat << 9) | *leaamp2);                /* .algot: move.l a2,Dn */
    l->end = pc;
}

/* no asm counterpart - the variable node l (varparse: calcvar's parse
   part, which emitted the code of its path) made the leaf of kind kind
   read under the type so far tsf: value the type's code, aux the
   flagmask; vtype, off and ELF_LOCAL stay */
static void varleaf(struct exprnode *l, unsigned kind, UWORD tsf)
{
    const struct type *t = (const struct type *)l->aux;

    l->kind = EXN_LEAF;
    l->op = (UWORD)kind;
    l->tbefore = tsf;
    l->value = t ? t->u.code : 0;
    l->aux = flagmask;
    p5leaf(l, P5L_OTHER);           /* the typing pass (#1216) */
}

/* blitz2.s:9910 ampersand2.  The parse part finds the variable (fetchvar
   makes it at first sight) and reads its path (varparse: an array's
   indexes, a pointer's or a path's address code recorded as they are
   read); its variable node becomes the leaf, with calcvar's type, the
   offset and the type's code.  The leaf's value, the address,
   is a Long (ampersand's d2 = 3); *type is calcvar's type (with its
   flags), which handlevara checks. */
UWORD ampersand2(UWORD *type)
{
    UWORD namelen;          /* asm d2 after getvname */
    UWORD c;
    UWORD vtype;
    struct var *v;
    struct type *t;
    struct exprnode *l;

    c = getchar3();
    c = getvname(c, &namelen);
    v = fetchvar(namelen, &t, &c);
    l = varparse(v, t, &c);
    varleaf(l, ELK_ADDROF, *type);
    vtype = l->vtype;
    l->own = l->tafter = T_LONG;    /* Fixed (#1271): not the variable's type */
    emitact(addrofemit, l, 0, 0);
    leafdone(l, type);
    *type = vtype;
    return c;
}

/* blitz2.s:9941 doern - read err number.
   NB(orig): no getchar; the current char stays the token. */
/* no asm counterpart; replaces blitz2.s:9941 doern's tokejsr ern - the
   code of ErrNum's leaf (a->p): the call */
static void errnumemit(struct expract *a)
{
    struct exprnode *l = a->p;

    l->start = pc;
    tokejsr(ern);
    l->end = pc;
}

static UWORD doern(UWORD c, UWORD *type)
{
    struct exprnode *l = newleaf(ELK_ERRNUM, *type);

    l->own = l->tafter = T_LONG;
    tokuse(ern);                    /* the library used here */
    emitact(errnumemit, l, 0, 0);
    leafdone(l, type);
    return c;
}

/* blitz2.s:9952 fetchit - token of an object lib; returns the lib
   (asm a2, d0 = offset of its max info) */
static struct blitzlib *fetchit(void)
{
    UWORD c = getchar3();
    struct blitzlib *bl;

    if (!(c & 0x8000))
        syntaxerr();
    findtokeact(c & 0x7fff, &bl);
    if (!LIBMAX_SHIFT(bl))          /* tst -2(a2,d0.l) */
        freeerr();
    return bl;
}

/* blitz2.s:10169/10585 .loopsw: bit-reverse a movem mask (lsl #1,d3 / roxr #1,d1 x16) */
static UWORD revmask(UWORD mask)
{
    UWORD rev = 0;
    int i;

    for (i = 0; i < 16; i++) {
        rev = (rev >> 1) | (mask & 0x8000);
        mask <<= 1;
    }
    return rev;
}

static void usedemit(struct expract *a);

/* blitz2.s:9989 doused - return 'used' object.  The parse part is fetchit
   (the object's library: its leaf's value), the code usedemit's. */
static UWORD doused(UWORD *type)
{
    struct exprnode *l;
    struct blitzlib *bl = fetchit();

    l = newleaf(ELK_USED, *type);
    l->value = (ULONG)bl;
    l->own = l->tafter = T_WORD;    /* .skip4: moveq #2,d2 */
    emitact(usedemit, l, 0, 0);
    leafdone(l, type);
    return getchar3();
}

/* no asm counterpart; replaces blitz2.s:9993-10037 doused after its bsr
   fetchit - the code of Used: usedcode (or usedcode2) patched for the
   library's shift and its used pointer, with d0 saved around it when
   regat > 0.
   Fixed (#998): the number is (used pointer - table base) >> shift; the
   asm shifts with lsr.w (also both shifts of usedcode2), so from
   n << shift = $10000 on the high word of the difference was lost (Used
   BitMap after Use BitMap 1025 gave 1).  Where objlong (tokens1.c) says
   the object offset is a long, the shifts are lsr.l; with smaller maxima
   (all defaults) the code is unchanged. */
static void usedemit(struct expract *a)
{
    struct exprnode *l = a->p;
    struct blitzlib *bl = (struct blitzlib *)l->value;
    UWORD shift = LIBMAX_SHIFT(bl);
    UWORD *start, *end, maxoff;
    UWORD lsr = objlong(LIBMAX_E(bl)) ? 0xE088 : 0xE048; /* lsr.l / lsr.w #8,d0 */

    if (shift < 9) {
        /* shift 1-8 */
        start = usedcode;
        end = usedcodef;
        *ucodediv = lsr | (UWORD)((shift & 7) << 9);
    } else {
        /* .skip: shift 9+: lsr #8 and lsr #shift-8 (a count of 8 is
           encoded as 0; objlong is true from shift 16 on, so the word
           form has counts up to 7).  A shift above 16 would need a third
           shift; the libraries of this repository have shifts up to 7. */
        start = usedcode2;
        end = usedcodef2;
        ucodediv2[-1] = lsr;
        *ucodediv2 = lsr | (UWORD)(((shift - 8) & 7) << 9);
    }
    maxoff = LIBMAX_VAROFF(bl);     /* .skip2 */
    start[(ucodeskip - usedcode) + 1] = maxoff;
    start[1] = maxoff + 4;
    l->start = pc;
    if (regat)
        pokewd(*usedprep);
    pokecode(start, end);           /* .skip3 */
    if (regat) {
        pokewd((regat << 9) | *usedfix);
        pokewd(*useddone);
    }
    l->end = pc;
}

/* blitz2.s:10042 domaximum - number of maximums, eg a=Maximum Shape */
static UWORD domaximum(UWORD *type)
{
    struct blitzlib *bl = fetchit();
    ULONG count = (UWORD)LIBMAX_COUNT(bl);

    getchar3();
    return (UWORD)fetchnum2(count, type, FALSE);
}

/* no asm counterpart; replaces blitz2.s:10069-10083 doaddr's code -
   addrcode patched for the object table's offset and regat: the table
   plus the object's offset (in D(regat), from the index) into D(regat).
   Fixed (#939): the offset is added as a long where objlong (tokens1.c)
   says so; Addr Shape(1025) was 32 KB before the shape table. */
static void addremit(struct expract *a)
{
    struct exprnode *l = a->p;
    UBYTE *e = (UBYTE *)l->value;

    l->start = pc;
    addrcode[1] = *(UWORD *)(e - 6);                    /* x(a5) */
    addrcode[2] = (objlong(e) ? 0xD1C0 : 0xD0C0) | regat; /* add(.l) Dregat,a0 */
    addrcode[3] = (addrcode[3] & 0xf1ff) | (regat << 9);/* move.l a0,Dregat */
    pokecode(addrcode, addrcodef);
    l->end = pc;
}

/* blitz2.s:10053 doaddr - address of something, eg a.l=Addr Window(0).
   The parse part reads the object's token and its index, whose code
   getmaxel emits (the index times the object size, before the element's
   own code: its child); the leaf holds the object's maximum entry. */
static UWORD doaddr(UWORD *type)
{
    struct exprnode *l;
    UWORD tok, c;
    UBYTE *e;

    tok = getchar3();               /* get the token */
    c = getchar3();                 /* and the bracket? */
    if (c != '(')
        syntaxerr();
    e = getmaxel(tok);
    c = reget();
    if (c != ')')
        syntaxerr();
    /* OK, now a2=lib it's from */
    l = newleaf(ELK_ADDR, *type);
    l->value = (ULONG)e;
    l->own = l->tafter = T_LONG;    /* now a long */
    emitact(addremit, l, 0, 0);
    leafdone(l, type);
    return getchar3();
}

/* blitz2.s:10260 tstbras - chk that d1 (first bra char) and d0 (last) are
   consistent with d3 (number of parameters); also, skip last if nec. */
static UWORD tstbras(UWORD first, UWORD c, UWORD n)
{
    if (n) {
        if (first != '(')
            syntaxerr();
        if (c != ')')
            syntaxerr();
        return getchar3();
    }
    if (first == '(') {             /* .nopars */
        c = getchar3();
        if (c != ')')
            syntaxerr();
        return getchar3();
    }
    return c;                       /* .skip */
}

/* Fixed (intended deviation, #344): an amigalib in an expression saves
   the parameter registers that hold a value of the expression.  The
   original saves only d0/d1 (savereg) before the parameters and adds a
   data register below regat to the masks only while it pops the
   parameters, after the movem was poked: a parameter in d2-d5 overwrote
   an intermediate value (a+(b+(c+Write_(...))): c in d2 is buf), and a
   parameter in a3 the end of the string being built (sbasegot, as
   afunction pushes a3 for it).  amigasave adds those registers to the
   movem masks before they are poked; a call whose parameters are all
   above regat (and not a3 in a string expression) is compiled as
   before.  The OS itself keeps d2-d7/a2-a6. */
static void amigasave(const UBYTE *regs, ULONG *push, ULONG *pull)
{
    for (; (BYTE)*regs >= 0; regs++) {
        UWORD reg = *regs;
        if (reg & 0x10) {
            if (reg == 0x13 && sbasegot) {  /* a3 */
                *push |= 1UL << 4;
                *pull |= 1UL << 11;
            }
        } else if (reg < regat) {
            *push |= 1UL << (15 - reg);
            *pull |= 1UL << reg;
        }
    }
}

/* The calls as nodes.
   A procedure call (afunction) or an OS call (amigalib) in an expression
   is a node (exprtree.h: kind CALL, op CLK_PROC or CLK_OS), made when the
   call has been looked up.  It lives while its parameters are read: each
   one is an expression of its own (its node EXPR), its code into its
   register or its push recorded as it is read, with the push protocol of
   the original (fetchprocps, peval): the node's children.  Its code has
   two parts: the enter action before the parameters (the registers saved,
   the string base) and the exit action after them (the call, the result
   into D(regat), the registers restored), each where the original wrote
   it; a leaf of the call's value follows the node
   (callcont: varcont's facts and code).  What each one changes besides
   the code, and when: docs/blitz2/expression-tree.md. */

static void contleaf(struct exprnode *l);
static void contrecord(struct exprnode *l, exprtree_actfn *fn);
static void contemit(struct expract *a);

/* no asm counterpart: a new call node of kind kind, read under the type
   so far tsf */
static struct exprnode *callnode(unsigned kind, UWORD tsf)
{
    struct exprnode *n = exprtree_new(EXN_CALL);

    n->op = (UWORD)kind;
    n->tbefore = tsf;
    /* a library function: handlevara notes the variable it can write; an
       OS call is made one behind this (function) */
    exprtree_readfact(kind == CLK_PROC ? EXR_CALL | EXR_CANWRITE : EXR_CALL);
    return n;
}

/* no asm counterpart; replaces blitz2.s:10479 varcont after a call - the
   leaf of the value (of type n->own) of the call n (its exit action
   recorded) under the type so far n->tbefore: its facts and its code (as
   varcont) */
static UWORD callcont(struct exprnode *n, UWORD *type)
{
    struct exprnode *l = newleaf(0, n->tbefore);

    l->own = n->own;
    l->reg = EXR_CALL | EXR_CANWRITE;   /* the most it can be; exactly: its operand */
    contleaf(l);
    contrecord(l, contemit);
    leafdone(l, type);
    return reget();                 /* .done */
}

/* no asm counterpart; replaces blitz2.s:10185-10188 amigalib's bsr
   savereg and bsr pokemovem - the enter action of the OS call n: d0/d1
   and the parameter registers that hold a value of the expression saved
   (#344), a4/a5 (#958) */
static void osenter(struct expract *a)
{
    struct exprnode *n = a->p;
    const UBYTE *regs = (const UBYTE *)n->value + 10;
    ULONG push, pull;

    savereg(&push, &pull);
    amigasave(regs, &push, &pull);  /* fixed (#344) */
    pokemovem(push);
    if (amigaa4a5(regs))            /* fixed (#958): movem.l a4/a5,-(a7) */
        n->lflags |= CLF_A45;
    n->aux = pull;
}

/* no asm counterpart; replaces blitz2.s:10214-10255 amigalib's .toend up
   to .nofin's bsr pokemovem - the exit action of the OS call n: the
   parameters popped into their registers, the library base into a6, the
   jsr, the result into D(regat), the registers restored */
static void osexit(struct expract *a)
{
    struct exprnode *n = a->p;
    const UBYTE *sub = (const UBYTE *)n->value, *p;
    BOOL a45 = (n->lflags & CLF_A45) != 0;
    WORD i;

    libjsr[1] = W_(sub + 8);        /* the offset for the lib */
    libbase[1] = (UWORD)n->off;     /* the libbase reg */
    if (a45)
        pokel(L_(libbase));         /* fixed (#958): a6 before a5 is popped */
    p = sub + 10;
    i = (WORD)n->reg - 1;
    if (i >= 0) {
        while ((BYTE)*p++ >= 0)     /* .toend: go to end of params */
            ;
        p--;
        do {                        /* .loop2 */
            UWORD reg = *--p, opcode;
            if (reg & 0x10)
                opcode = ((reg & 7) << 9) | 0x205f; /* .addreg: move.l (a7)+,An */
            else
                opcode = (reg << 9) | 0x201f;       /* .nomovem: move.l (a7)+,Dn;
                                                       fixed (#344): saved by
                                                       amigasave */
            pokewd(opcode);                         /* .gotit */
        } while (--i >= 0);
    }
    if (!a45)                       /* .nopars */
        pokel(L_(libbase));
    /* Fixed (#1211): a6 now holds the OS library's base, so lasta6 is
       unknown: an FFP call or a library function with a base in a6 after
       this one in the same expression loads its base again (the original
       left lasta6 as it was: Abs(-2)+FindTask_(0) jumped through exec's
       base; test compiler-amigalib-lasta6). */
    lasta6 = -1;
    pokel(L_(libjsr));
    if (a45)
        pokel(0x4cdf3000UL);        /* fixed (#958): movem.l (a7)+,a4/a5 */
    if (regat)
        pokewd((regat << 9) | 0x2000);
    pokemovem(n->aux);              /* .nofin */
}

/* no asm counterpart: the stack use adjusted by a->x (signed) */
static void stackact(struct expract *a)
{
    stackuse += (WORD)a->x;
}

/* blitz2.s:10183 amigalib - Amiga OS library function call.  The parse
   part: the OS library looked up (uselib: used from here on), the
   parameters (each pushed by peval as it is read), the brackets; the
   code: the enter action of the call node n (function: its token's
   library used; osenter) before the parameters, its exit action
   (osexit) after them.
   Fixed (intended deviation, #958): parameters in a4/a5 no longer
   clobber the variable bases, as in stamigalib (see amigaa4a5).
   Fixed (#344): parameter registers holding intermediates are saved,
   see amigasave. */
static UWORD amigalib(struct exprnode *n, UWORD *type)
{
    const UBYTE *sub = (const UBYTE *)n->value;
    struct blitzlib *ol;
    UWORD first, c, k;
    const UBYTE *p;

    ol = uselibact(W_(sub + 6));    /* get lib for base address */
    n->off = (WORD)ol->varoff;      /* libbase reg */
    n->own = T_LONG;
    emitact(osenter, n, 0, 0);
    c = first = getchar3();         /* remember first bracket.... */
    /* collect longs for lib */
    k = 0;
    p = sub + 10;
    for (;;) {
        UWORD t;
        if ((BYTE)*p < 0)
            break;                  /* .done */
        if (*p++ == 0x13)
            bstrwork = TRUE;        /* a parameter in a3 */
        t = T_LONG;
        k++;
        c = peval(&t);
        stateact(stackact, NULL, (ULONG)-4, 0); /* readjust stack! it's coming off later! */
        if (c == ',')
            continue;
        if ((BYTE)*p >= 0)
            syntaxerr();
        break;
    }
    c = tstbras(first, c, k);       /* .done */
    n->reg = (UBYTE)k;
    emitact(osexit, n, 0, 0);
    reget();
    (void)c;
    return callcont(n, type);
}


/* Fixed (#46): does a form of the library function sub load a3 (a
   register spec $13xx in its !libs list, toreg in libcall.c: an object
   like the Shape of BlitColl or the Sound of PeekSound)?  The forms as
   dolibtoke walks them: the parameter word and bytes, the !libs pairs
   (0 terminated), the three routine longs. */
static BOOL liba3(const UBYTE *sub)
{
    const UBYTE *form = sub + 6;

    for (;;) {
        WORD w = (WORD)W_(form);
        const UBYTE *p;

        if (w < 0)
            return FALSE;
        p = aligna1(form + 2 + ((UWORD)w & 255));
        for (;;) {
            UWORD libnum = W_(p), regspec;

            p += 2;
            if (!libnum)
                break;
            regspec = W_(p);
            p += 2;
            if (regspec < 0xff00)
                regspec &= 0x3fff;  /* the Blitz/Amiga mode bits */
            if ((regspec >> 8) == 0x13)
                return TRUE;
        }
        form = p + 12;
    }
}

/* ================================================================ intrinsics
   No asm counterpart (change compiler-intrinsics; the requirements:
   openspec/specs/compiler/intrinsics, the list: docs/blitz2/extensions.md).
   A library function whose argument is a Quick, or a string variable,
   element or field, is compiled as inline code instead of the call when its
   entry in intrinsics[] says so; the value, the registers the compiler
   relies on and the error behaviour equal the call, only the executable
   differs.  An entry is keyed by its library token (library number << 7
   + the function's number + 1, the identity findtoke resolves), and used
   only if the library's form is the one the entry was written for (one
   parameter of unknown type: the compiler pushes the type word, the
   routine reads it at -2(a2); or one string parameter), so a library of
   another form (the original vallib's Frac takes a Float) is called as
   before.  A string entry does not take the way below: libfunction asks
   intrstrvar before libcallnode, which compiles the argument and the call
   as the original does unless it is a string in memory (a variable, an
   element, a field).

   The way through the shared code: libfunction arms the entry (its
   call node holds it) before libcallnode; libparams compiles the
   argument as for the call, getap asks intrinsic_argpush for the push flag of the
   argument (2 instead of evalu2's 1), and maineval2, when the argument's
   type is known, asks intrinsic_quick: for a Quick the entry accepts it
   pushes no type word, so stackuse stays 0 and libjsrcode sets up no a2;
   libjsrcode then asks intrinsic_code instead of making the JSR (userjsr,
   with the error check routine of the runtime error checking mode), and
   the entry's code works on d0, the argument (libfunction's regat = 0).
   Everything before (libenter's movem of the registers below regat)
   and after (libresult's move.l d0,D(regat), the movem back, callcont) is the
   call's.  For every other type the argument and the call are compiled
   exactly as the original does.  Not in constant evaluation (cfetchmode: the code
   runs in the compiler, with the library's constant rules) and not in
   direct mode (dirmode). */
struct intrinsic {
    UWORD token;                    /* the library token, 0 = end */
    UWORD argtype;                  /* the parameter of the library's first
                                       form: 8 (BL_UNKNOWN, the type word
                                       pushed: the argument a Quick) or
                                       T_STRING (the argument a string
                                       in memory, intrstrvar) */
    UWORD restype;                  /* the type of the inline result */
    BOOL (*here)(UWORD oldtype);    /* used here? (before the argument;
                                       NULL = always) */
    BOOL (*accept)(void);           /* the argument is a Quick: inline?
                                       (after the argument, srcptr behind
                                       its closing parenthesis; NULL =
                                       always) */
    void (*emit)(void);             /* the code: d0 the Quick argument (a
                                       string: the long of its variable,
                                       element or field, the address of
                                       the characters or 0, the flags
                                       set by its move), the result in
                                       d0; changes nothing else
                                       but the flags (a string: and a0) */
};

/* Int(Quick) (vallib doint): the integer part truncated towards zero, as
   the library's Quick case (Int(-1.75) = -1), as a Long.  A negative value
   gets $FFFF added before the shift, which rounds the integer part up
   (towards zero) unless the fraction is 0: q + 65535 has no overflow for
   q < 0, and its upper word is then the integer part of q truncated
   (-32768.0 = $80000000 gives $8000FFFF, -32768).  The library's intchk
   (runtime error checking) only refuses a string: no check for a Quick. */
static void intquick(void)
{
    pokewd(0x4a80);                 /* tst.l d0 */
    pokewd(0x6a06);                 /* bpl.s 1f */
    pokewd(0x0680);                 /* addi.l #$FFFF,d0 */
    pokel(0x0000ffffUL);
    pokewd(0x4840);                 /* 1: swap d0 */
    pokewd(0x48c0);                 /* ext.l d0 */
}

/* Frac(Quick) as a Quick (vallib doffrac): only where the Float result
   would be converted to a Quick at once and unchanged - the call is the
   whole right side of an assignment to a Quick (dolet2: the first element
   of the right side's evaluation, asked for a Quick; see intrinsic_let)
   and the statement ends behind its closing parenthesis (fracend).  The
   library's Float is the exact fraction (#1064), which the assignment's
   fltoqu converts back exactly, so the Quick here is the same: the low
   word of the magnitude with the sign of the argument (0 when it is 0:
   Frac(-3.0) = 0, Frac(-1.25) = -0.25 = $FFFFC000).  In every other
   context Frac stays the library's Float. */
static BOOL frachere(UWORD oldtype)
{
    return oldtype == T_QUICK && evaldepth == letdepth && elemcount == letelem;
}

/* the statement ends behind the closing parenthesis: a 0 (end of line),
   ':' or a comment after spaces.  Read from srcptr without getchar_, so
   that nothing of the source (a CNIF, a ~constant~, a UsePath end) is
   acted on; another byte (also 1 and 2, those markers) does not end it */
static BOOL fracend(void)
{
    const UBYTE *p = srcptr;

    while (*p == ' ')
        p++;
    return *p == 0 || *p == ':' || *p == ';';
}

static void fracquick(void)
{
    pokewd(0x4a80);                 /* tst.l d0 */
    pokewd(0x6a0c);                 /* bpl.s 1f */
    pokewd(0x4480);                 /* neg.l d0 (the magnitude) */
    pokewd(0x4840);                 /* swap d0 */
    pokewd(0x4240);                 /* clr.w d0 */
    pokewd(0x4840);                 /* swap d0 (its fraction word) */
    pokewd(0x4480);                 /* neg.l d0 */
    pokewd(0x6006);                 /* bra.s 2f */
    pokewd(0x4840);                 /* 1: swap d0 */
    pokewd(0x4240);                 /* clr.w d0 */
    pokewd(0x4840);                 /* swap d0 */
}                                   /* 2: */

/* Len of a string in memory (stringfunclib lenstring): the length
   from the header in front of the characters (-4, struct bb_strmem,
   libs/include/blitzobj.h), 0 for a variable without memory
   (its long is 0) - the length the call gets, which the compiler pushes
   from -4 too (stvarget2) before it copies the characters.  No string
   is copied: the work area, a3 and sbasegot stay as they were.  The
   original's library call sets a3 to the start of its copy: inside a
   string expression (sbasegot set) that is where a3 was; as the
   statement's first string use the original first loads the string base
   (makesbase, blitz2.s:10305), so a3 is the string base afterwards,
   where the inline code leaves a3 as the previous statement left it.
   No BASIC program sees that, since every statement starts its string
   use at the string base (setsvars, blitz2.s:2927); only inline
   assembler reading a3 between statements does.  a0 changes, as with
   the copy (copstring). */
static void lenvar(void)
{
    pokewd(0x6706);                 /* beq.s 1f (no memory: 0) */
    pokewd(0x2040);                 /* move.l d0,a0 */
    pokewd(0x2028);                 /* move.l -4(a0),d0 */
    pokewd(0xfffc);
}                                   /* 1: */

/* Asc of a string in memory (stringfunclib ascii): the first character
   zero-extended, -1 for the length 0 and for a variable without
   memory - the library's long; a3 (untouched, unlike the original's
   call, see lenvar) and a0 as Len's */
static void ascvar(void)
{
    pokewd(0x670e);                 /* beq.s 2f (no memory) */
    pokewd(0x2040);                 /* move.l d0,a0 */
    pokewd(0x4aa8);                 /* tst.l -4(a0) */
    pokewd(0xfffc);
    pokewd(0x6706);                 /* beq.s 2f (the length 0) */
    pokewd(0x7000);                 /* moveq #0,d0 */
    pokewd(0x1010);                 /* move.b (a0),d0 */
    pokewd(0x6002);                 /* bra.s 3f */
    pokewd(0x70ff);                 /* 2: moveq #-1,d0 */
}                                   /* 3: */

/* the library tokens: vallib (libs/variants/bb2-2.10/libnums.h LIB_vallib
   120), stringfunclib (LIB_stringfunclib 185) */
static const struct intrinsic intrinsics[] = {
    { (120 << 7) + 2, 8, T_LONG, NULL, NULL, intquick },       /* Int */
    { (120 << 7) + 4, 8, T_QUICK, frachere, fracend, fracquick }, /* Frac */
    { (185 << 7) + 15, T_STRING, T_LONG, NULL, NULL, lenvar },  /* Len */
    { (185 << 7) + 7, T_STRING, T_WORD, NULL, NULL, ascvar },   /* Asc */
    { 0, 0, 0, NULL, NULL, NULL }
};

/* the entry of intrinsics[] for the library function token tok (its sub
   from looktoke, called with np parameters), if it may be used here */
static const struct intrinsic *intrfind(UWORD tok, const UBYTE *sub, UWORD np,
                                        UWORD oldtype)
{
    const struct intrinsic *in;
    const UBYTE *form = sub + 6;

    if (cfetchmode || dirmode || np != 1)
        return NULL;
    /* the first form: no repeats, one parameter, of the entry's type (8,
       blitzlib.h BL_UNKNOWN: handlep takes it to getap's evalu2; or a
       string) */
    if (W_(form) != 1)
        return NULL;
    for (in = intrinsics; in->token; in++)
        if (in->token == tok)
            return form[2] == in->argtype && (!in->here || in->here(oldtype))
                   ? in : NULL;
    return NULL;
}

/* no asm counterpart: the code of a string intrinsic on a string in memory
   (the intrinsic a->p, calcvar's type a->y): the string's long into d0,
   from the address in a2 the path left (TF_ADDRINA2) or from the plain
   variable's offset a->x; then the entry's code */
static void strvaremit(struct expract *a)
{
    if (a->y & TF_ADDRINA2)
        pokewd(*movea2dn);          /* move.l (a2),d0 */
    else {
        pokewda5s(0x202d);          /* move.l off(a5),d0 (a local: a4) */
        pokewd((UWORD)a->x);
    }
    ((const struct intrinsic *)a->p)->emit();
}

/* p behind the bracket that closes the one before p; NULL: the line ends
   before it, or a byte that getchar_ acts on (a CNIF, CSIF, CELSE or CEND,
   the markers 1 and 2) is in between */
static const UBYTE *strpathclose(const UBYTE *p)
{
    UWORD depth = 1, c;
    BOOL quoted = FALSE;

    while ((c = *p++) > 2) {
        if (c & 0x80) {
            c = (c << 8) | *p++;
            if (c == TOK_CNIF || c == TOK_CSIF || c == TOK_CELSE || c == TOK_CEND)
                return NULL;
        } else if (c == '"')
            quoted = !quoted;
        else if (quoted)
            ;
        else if (c == ';')
            return NULL;
        else if (c == '(' || c == '[' || c == '{')
            depth++;
        else if ((c == ')' || c == ']' || c == '}') && !--depth)
            return p;
    }
    return NULL;
}

/* p behind the spaces, or behind the name and the spaces after it (p
   itself: no name there) */
static const UBYTE *skipspc(const UBYTE *p)
{
    while (*p == ' ')
        p++;
    return p;
}

static const UBYTE *skipname(const UBYTE *p)
{
    if (!tstnum2(*p))
        while (*p == '_' || tstalpha(*p) || tstnum2(*p))
            p++;
    return skipspc(p);
}

/* is the argument at p, behind the '(' (countpees), a single variable or
   path and nothing else before the closing parenthesis?  A plain variable
   (a name with '$'), or a name, also a pointer's (*) and with a type, or
   the '\' of a UsePath, with an index or a field behind it: an array's
   element, the current element of a List, fields and field arrays.  By
   the text only (spaces aside); the type is known when the path is read.
   A name with a _ in front is no element with a path (element0). */
static BOOL strpath(const UBYTE *p)
{
    const UBYTE *q;
    UWORD path = 0;                 /* 1: a plain variable, 2: an index or a field */
    BOOL underscore;

    p = skipspc(p);
    underscore = *p == '_';
    if (*p != '\\') {
        BOOL ptr = *p == '*';

        if (ptr)
            p = skipspc(p + 1);
        q = skipname(p);
        if (q == p)
            return FALSE;
        p = q;
        if (*p == '$') {
            path = !ptr;            /* 1 */
            p = skipspc(p + 1);
        } else if (*p == '.')
            p = skipname(p + 1);
        if (*p == '(')
            goto index;
    }
    for (;;) {
        if (*p == '\\') {
            path = 2;
            q = skipspc(p + 1);
            p = skipname(q);
            if (p == q)
                return FALSE;
        } else if (*p == '[') {
index:
            path = 2;
            p = strpathclose(p + 1);
            if (!p)
                return FALSE;
            p = skipspc(p);
        } else
            return *p == ')' && (path == 1 || (path && !underscore));
    }
}

static UWORD vartypeof(UWORD vartype);

/* the argument of a string intrinsic (Len, Asc): a plain string variable,
   a string element of an array or List or a string field (strpath: read
   from srcptr without getchar_, as fracend).  If it is one, the variable
   is fetched as variable does (getvname, fetchvar) and its path read with
   varparse (the code of the indexes, with regat 0 as the call's
   parameter, the pointers and the runtime checks, as for any read of the
   element), and the entry's code is emitted on its long; TRUE, *c the ')'
   (as dolibtoke's reget).  A path of another type is the call's error
   ("Can't Convert Types").  Else FALSE: nothing is read, the call is
   compiled as the original does.  Not inline: its locals would be in the
   frame of every nested element (stackcheck). */
static __attribute__((noinline)) BOOL intrstrvar(const struct intrinsic *in, UWORD *c)
{
    UWORD ch, namelen, vartype;
    struct var *v;
    struct type *t;
    WORD off = 0;

    if (!strpath(srcptr))
        return FALSE;
    ch = getvname(getchar3(), &namelen);
    v = fetchvar(namelen, &t, &ch);
    vartype = calcvar(&v, &t, &ch, &off);
    if ((vartype & 0xff) != T_STRING)
        convprep(vartypeof(vartype), T_STRING);     /* Can't Convert Types */
    if ((vartype & 0xff) != T_STRING || ch != ')')
        syntaxerr();
    emitact(strvaremit, (void *)in, (UWORD)off, vartype);
    *c = reget();
    return TRUE;
}

/* see eval.h */
void intrinsic_let(void)
{
    letdepth = evaldepth + 1;
    letelem = elemcount + 1;
}

/* see eval.h */
WORD intrinsic_argpush(void)
{
    if (intrstate != INTR_ARMED)
        return 1;
    intrstate = INTR_ARG;
    return 2;
}

/* maineval2, the argument of the armed intrinsic compiled (type got):
   compile it inline (TRUE: push no type word)? */
static BOOL intrinsic_quick(UWORD type)
{
    if (intrstate != INTR_ARG || type != T_QUICK
            || (intrcur->accept && !intrcur->accept()))
        return FALSE;
    intrstate = INTR_QUICK;
    return TRUE;
}

/* evalbuild, the argument accepted by intrinsic_quick is a 48.16 value
   (no wanted type, type-system-rework task 4.5: the user's answer of
   2026-11-28, "Int and Frac of a 48.16 argument"): p5exit writes the
   result itself (p5int48, p5frac48), the entry's code is left out
   (libcallnode, intrinsic_code); the flag of the argument's EVAL */
static UWORD intrinsic_q48(void)
{
    intrwide = TRUE;
    return intrcur->emit == intquick ? EVF_INTINT : EVF_INTFRAC;
}

/* see eval.h */
BOOL intrinsic_code(void)
{
    if (intrstate != INTR_QUICK)
        return FALSE;
    if (!intrwide)
        intrcur->emit();
    intrstate = INTR_DONE;
    return TRUE;
}

/* The library calls as nodes.  A library function in an expression is a
   call node as a procedure call (exprtree.h: kind CALL, op CLK_LIB), made
   when its token has been looked up (looktoke, no side effect).  Its
   library is used right after the lookup (calluse, before anything of the
   call is read: the moment findtoke used it, so a library first used in
   another one's parameters comes after it in the program); then its enter
   action: the string base and the registers below regat saved
   (libenter), the brackets counted, regat 0 for the parameters (libregs).
   Its form (libform) and its parameters (libparams: each one an
   expression of its own, compiled into its register or pushed, the
   node's children) follow, then its exit action: the call (libexit), the
   ')', the result into D(regat) and the registers restored (libresult).
   An OS call's node is made by the same lookup (CLK_OS, amigalib).  What
   each one changes besides the code, and when:
   docs/blitz2/expression-tree.md. */

/* no asm counterpart; replaces blitz2.s:6300-6305 findtoke's .found for
   a library function or an OS call in an expression - right after the
   lookup of the call n its token's library (n->aux) used (uselib3:
   copied into the program at its first use, its variable offset), its
   relocations taken where the call's code begins */
static void calluse(struct exprnode *n)
{
    struct blitzlib *bl = (struct blitzlib *)n->aux;

    uselib3(bl, bl->libnum);        /* set lib# */
    stateact(useact, bl, bl->libnum, 0);
}

/* no asm counterpart: makesbase's library (workstart, at the first string
   of a statement) used while the expression is built; its code follows */
static void sbaseuse(void)
{
    strletflush();
    bstrwork = TRUE;
    if (!bsbase)
        tokuse(workstart);
    bsbase = TRUE;
}

/* no asm counterpart: the libraries of a string element's code (a literal,
   a variable): the work area and copstring, held back (eval.h) */
static void strelemuse(void)
{
    strpend++;
    if (cfetchmode || constmode)
        strletflush();
}

/* see eval.h */
void strletflush(void)
{
    if (!strpend)
        return;
    strpend = 0;
    sbaseuse();
    tokuse(copstring);
}

/* no asm counterpart: the string leaf l is read in its own memory, loaded
   by op (strload): what is held back for it goes, that of an evaluation
   around this one stays */
static void strmark(struct exprnode *l, UWORD op)
{
    l->lflags |= ELF_DIRECT;
    l->tbefore = op;
    if (strpend)                    /* 0: made since, by strletflush */
        strpend--;
    p5unit = TRUE;                  /* a library used and not called: its relocations (unitwrite) */
}

/* no asm counterpart: whether a direct mode line, which has only the
   libraries of the program, cannot call compilerlib */
static BOOL strnolib(void)
{
    struct blitzlib *bl;

    if (!dirmode)
        return FALSE;
    looktoke(strasg, &bl);
    return bl->varoff == -1;
}

/* see eval.h */
void strletarm(const struct exprnode *target)
{
    if (strnolib())
        return;
    slet.armed = TRUE;
    slet.depth = evaldepth + 1;
    slet.target = target;
}

/* see eval.h */
UWORD strletdone(void)
{
    UWORD direct = slet.direct;

    slet.direct = 0;                /* an assignment that arms nothing */
    return direct;
}

#define MOVEL_A0 0x2040                 /* move.l ?,a0 */
#define MOVEL_A1 0x2240                 /* move.l ?,a1 */

/* no asm counterpart: the right side e of a string assignment is built:
   one string read without a call, or two of them joined, are not copied
   into the work area.  The target named as a part keeps the general code,
   as does a pointer in a path (the target can be one of the parts) */
static __attribute__((noinline)) void strletdecide(struct exprnode *e)
{
    struct exprnode *n = e->right, *l = (struct exprnode *)exprtree_direct(e), *r;
    const struct exprnode *t = slet.target;

    slet.armed = FALSE;
    if (l) {
        strmark(l, MOVEL_A0);
        slet.direct = strasg;
    } else if (t && n && n->kind == EXN_BINOP && n->op == ETO_ADD
               && (l = (struct exprnode *)exprtree_direct(n->left)) != NULL
               && (r = (struct exprnode *)exprtree_direct(n->right)) != NULL
               && !exprtree_samevar(t, l) && !exprtree_samevar(t, r)
               && !exprtree_pointer(t) && !exprtree_pointer(l) && !exprtree_pointer(r)) {
        /* a path's code ends with the address in a2; the second one's can
           hold an index, which keeps D(regat) only.  What needs no code of
           its own is loaded behind both */
        BOOL rpath = r->op != ELK_STRING && (r->vtype & TF_ADDRINA2);

        strmark(l, l->op == ELK_STRING || !(l->vtype & TF_ADDRINA2) ? 0
                   : rpath ? 0x2000 | (regat << 9) : MOVEL_A0);
        strmark(r, rpath ? MOVEL_A1 : 0);
        n->lflags |= BNF_DIRECT;
        slet.direct = strcat2;
    } else
        return;
    e->lflags |= EVF_DIRECT;
}

/* no asm counterpart: the address of the characters of the string leaf l
   loaded by op, a move.l without its source (0: its operator loads it);
   0 in a variable never assigned */
static void strload(const struct exprnode *l, UWORD op)
{
    if (!op)
        return;
    if (l->op == ELK_STRING) {
        pokewd(op | 0x3c);              /* move.l #text,? */
        addoff();
        pokel(l->value + 4);            /* behind its length */
    } else if (l->vtype & TF_ADDRINA2)
        pokewd(op | 0x12);              /* move.l (a2),? */
    else {
        varmode = (l->lflags & ELF_LOCAL) ? -1 : 0;
        pokewda5s(op | 0x2d);           /* move.l off(a5),? */
        pokewd(l->off);
    }
}

/* no asm counterpart: the + n of two strings read in their own memory: the
   addresses not loaded yet, the first one into a0, the second one into a1 */
static void strjoinemit(const struct exprnode *n)
{
    const struct exprnode *l = exprtree_strleaf(n->left), *r = exprtree_strleaf(n->right);

    if (!l->tbefore)
        strload(l, MOVEL_A0);
    else if (l->tbefore != MOVEL_A0)
        pokewd(MOVEL_A0 | regat);       /* move.l D(regat),a0 */
    if (!r->tbefore)
        strload(r, MOVEL_A1);
}

/* no asm counterpart: the leaf's part of the code of a string l read in its
   own memory: loaded, or for its operator to load */
static void strdirect(const struct exprnode *l)
{
    if (l->lflags & ELF_BASE)
        makesbase();
    if (l->lflags & ELF_KEEP)
        pokewd(0x200a | (regat << 9));  /* move.l a2,D(regat) */
    strload(l, l->tbefore);
}

/* no asm counterpart: the string operand l loaded into a1, or a0 (op),
   behind both operands; keep: the code that reads the address kept */
static __attribute__((noinline)) void strfetch(const struct exprnode *l, UWORD op, UWORD keep)
{
    if (l->lflags & ELF_KEEP) {
        pokewd(op | keep);              /* move.l D(regat),? or move.l (a7)+,? */
        pokewd(op | 0x10 | ((op >> 9) & 7));    /* move.l (?),? */
    } else
        strload(l, op);
}

/* blitz2.s:9273-9290 string compares - the comparison n of two strings.
   Both in the work area: strcomp.
   BUG(orig) (#1457): at regat 6 (an argument from the 7th on, or a comparison
   nested that deep) getelement's spill of d6 around the right string pops
   the right string's length into d6 and leaves the saved d6 on the stack
   (as in addstrings, #971), so strcomp takes the saved d6 for the right
   length: 1+(2+(3+(4+(5+(6+(a$=f${})))))) is wrong for equal strings (test
   compiler-strcmp-d6).
   One or both read in their own memory (strbuild; no asm counterpart):
   compilerlib's strcmph and strcmpl (= and <>: streqh and streql).  An
   operand in the work area is strcmpl's left string; standing on the
   right, it is exchanged with the other one and the condition mirrored. */
static void strcmpemit(const struct exprnode *n)
{
    const struct exprnode *l = exprtree_strleaf(n->left), *r = exprtree_strleaf(n->right);
    UWORD cond = mseq[n->op - ETO_EQ], tok = strcmpl;
    ULONG push, pull;

    if (l && !(l->lflags & ELF_DIRECT))
        l = NULL;
    if (r && !(r->lflags & ELF_DIRECT))
        r = NULL;
    if (!l && !r) {
        tokejsr(strcomp);
        cpoke(cond);
        return;
    }
    if (l && r) {
        tok = strcmph;
        strfetch(l, MOVEL_A0, regat);
        strload(r, MOVEL_A1);
    } else {
        if (r)
            strload(r, MOVEL_A1);
        else if (cond >= *msge)
            cond ^= 0x0300;             /* < and >, <= and >= */
        if (l && n->reg == 6) {
            /* getelement's code around the right operand: its length is in
               d6, the d6 it saved on the stack: the address kept, or
               nothing of use */
            if (!(l->lflags & ELF_KEEP))
                pokewd(0x588f);         /* addq.l #4,a7 */
            strfetch(l, MOVEL_A1, 0x1f);
        } else {
            if (l)
                strfetch(l, MOVEL_A1, regat);
            pokewd(0x201f | (regat << 9));  /* move.l (a7)+,D(regat): the length */
        }
        pokel(0x97c0204bUL | (ULONG)regat << 16);   /* suba.l D(regat),a3 : move.l a3,a0 */
    }
    savereg(&push, &pull);
    if ((UWORD)push)
        pokel(push);
    if (tok == strcmpl && regat)
        pokewd(0x2000 | regat);         /* move.l D(regat),d0 */
    tokejsr(n->op <= ETO_NE ? tok + (streqh - strcmph) : tok);
    if ((UWORD)pull)
        pokel(pull);
    cpoke(cond);
}

/* no asm counterpart; replaces blitz2.s:10121-10128 libfunction's .no0
   and .notst0 - the enter action of the library call n after its use (its
   result type a->y): the string base for a string result, the registers
   below regat saved (fixed #46: and a3, see libfunction) */
static void libenter(struct expract *a)
{
    struct exprnode *n = a->p;
    UWORD mask, c;

    if (a->y == T_STRING)           /* .no0 */
        makesbase();
    if (sbasegot && a->y != T_STRING && liba3((const UBYTE *)n->value)) {
        /* fixed (#46): the movem regs and a3 */
        mask = 0;
        for (c = regat; c; c--)
            mask = (mask >> 1) | 0x8000;
        mask |= 1 << 4;             /* a3, predecrement order */
        pokewd(0x48e7);
        pokewd(mask);
        n->lflags |= CLF_A3;
    } else
        mask = savem();             /* .notst0: the movem regs */
    n->vtype = mask;
}

/* no asm counterpart; replaces blitz2.s:3229-3254 dolibtoke's .skip up
   to .skip4 for a library function in an expression - the exit action of
   the library call n: the call of its form (libjsrcode: a2 above the
   parameters pushed, the repeats a->x, the jsr or, a->y, an intrinsic's
   code, the stack back) */
static void libexit(struct expract *a)
{
    struct exprnode *n = a->p;
    WORD s_numreps = numreps;
    UWORD s_state = intrstate;
    BOOL s_wide = intrwide;
    const struct intrinsic *s_cur = intrcur;

    numreps = (WORD)a->x;
    intrcur = n->prec ? &intrinsics[n->prec - 1] : NULL;
    intrstate = a->y ? INTR_QUICK : INTR_IDLE;
    intrwide = a->y == 2;           /* the 48.16 form: p5exit wrote the result */
    libjsrcode((struct blitzlib *)n->aux, (UBYTE *)n->value + n->off);
    intrcur = s_cur;
    intrstate = s_state;
    intrwide = s_wide;
    numreps = s_numreps;
}

/* no asm counterpart; replaces blitz2.s:10155-10180 libfunction's .skip
   up to .notst - the rest of the exit action of the library call n
   (its result type a->y), after its ')': the result into D(regat), the
   registers restored, a string's length */
static void libresult(struct expract *a)
{
    struct exprnode *n = a->p;

    if (regat)
        pokewd((regat << 9) | 0x2000);  /* move.l d0,regat */
    if (n->vtype) {                 /* .skip2 */
        pokewd(0x4cdf);
        pokewd(revmask(n->vtype));  /* poke movem (a7)+... */
    }
    if (a->y == T_STRING)           /* .nomovem */
        pokewd(*putstlen | regat);
}

/* no asm counterpart: the stack use kept in the action (dolibtoke's save
   around a call) and set back from it (a->p: the saving action) */
static void stacksave(struct expract *a)
{
    a->x = (UWORD)stackuse;
}

static void stackrestore(struct expract *a)
{
    stackuse = (WORD)((const struct expract *)a->p)->x;
}

/* no asm counterpart; replaces blitz2.s:3181-3258 dolibtoke for a library
   function in an expression - the form of the library call n with np
   parameters (libform, its offset in the node), the parameters
   (libparams), what its call uses (userjsruse; an intrinsic the argument
   made inline: none) and the node's exit action (libexit), between the
   save of the globals a nested call changes and their restore, as
   dolibtoke */
static UWORD libcallnode(struct exprnode *n, UWORD np)
{
    WORD s_numreps = numreps;       /* recurs. */
    WORD s_userp = userp;
    struct expract *save;
    UBYTE *sub = (UBYTE *)n->value, *form;
    UWORD inl;

    userp = usertype;
    form = libform(np, sub);
    n->off = (WORD)(form - sub);
    save = stateact(stacksave, NULL, 0, 0);
    libparams(np, form);
    inl = intrstate == INTR_QUICK;  /* intrinsic_code's state */
    if (inl) {
        intrstate = INTR_DONE;
        if (intrwide)
            inl = 2;                /* its 48.16 form (intrinsic_q48) */
    } else
        userjsruse((struct blitzlib *)n->aux, form);
    intrwide = FALSE;
    emitact(libexit, n, (UWORD)numreps, (UWORD)inl);
    stateact(stackrestore, save, 0, 0);     /* .skip3 */
    userp = s_userp;
    numreps = s_numreps;
    return reget();
}

/* blitz2.s:10112 libfunction - do a user library function, eg
   a=pixel{x,y}.  The parse part of the library call n (made and its
   library used by function): the result type (a size specifier), the
   brackets and the parameters counted, the form and the parameters
   (libcallnode), the ')'; the code: the node's enter action (libenter
   before the brackets; libregs's moveq after them: regat kept and 0 for
   the parameters, the type of a size specifier into d0) before the
   parameters, its exit action after them (libexit, the call; libresult
   after the ')'); then the leaf of the call's value (callcont).
   Fixed (intended deviation, #46): a function whose !libs list loads a3
   (an object, $13xx) inside a string expression saves a3, the end of
   the string being built (sbasegot, the criterion afunction uses for
   pushing a3 and amigasave for #344), with the registers below regat in
   the movem before the parameters, and gets it back with them after the
   call.  The original saves only the registers below regat: the rest of
   the expression wrote its characters from the object on (BlitColl's
   Shape, PeekSound's Sound).  A function returning a string leaves its
   result at a3 and is compiled as the original does, as is every call outside a
   string expression.
   tok: the library token (function), for the intrinsics: an entry of
   intrinsics[] is armed for the argument (no asm counterpart); the node
   holds it (prec) and whether the call was compiled inline
   (CLF_INLINE, its type then the entry's). */
static UWORD libfunction(struct exprnode *n, UWORD tok, UWORD *type)
{
    UBYTE *sub = (UBYTE *)n->value;
    UWORD c, np, sstate;
    const struct intrinsic *in, *scur;

    n->own = (UBYTE)(W_(sub) >> 8);
    if (B_(sub + 1) & 8)
        n->own = (UBYTE)sizespec2();
    if (n->own == T_STRING)
        sbaseuse();
    if (liba3(sub))
        bstrwork = TRUE;            /* a3 loaded */
    emitact(libenter, n, 0, n->own);
    c = getchar3();
    np = 0;
    if (c == '(') {
        np = countpees(c);
        if (!np)
            syntaxerr();
    } else
        bakup();                    /* .nopars */
    n->reg = (UBYTE)regat;          /* .skip0 */
    regat = 0;
    if (B_(sub + 1) & 8) {
        emitact(pokeact, NULL, n->own | 0x7000, 0); /* moveq #type,d0 */
        regat++;
    }
    in = intrfind(tok, sub, np, n->tbefore);
    n->prec = in ? (UWORD)(in - intrinsics + 1) : 0;
    scur = intrcur;                 /* an intrinsic around this call */
    sstate = intrstate;
    intrcur = in;
    intrstate = in ? INTR_ARMED : INTR_IDLE;
    if (in && in->argtype == T_STRING) {
        intrstate = INTR_IDLE;      /* nothing for getap to arm */
        if (intrstrvar(in, &c))
            intrstate = INTR_DONE;
        else
            c = libcallnode(n, np);
    } else
        c = libcallnode(n, np);     /* .no2 */
    if (intrstate == INTR_DONE) {
        n->lflags |= CLF_INLINE;
        n->own = (UBYTE)in->restype;    /* compiled inline */
    }
    intrcur = scur;
    intrstate = sstate;
    if (np) {
        if (c != ')')
            syntaxerr();
        getchar3();
    }
    regat = n->reg;                 /* .skip */
    emitact(libresult, n, 0, n->own);
    return callcont(n, type);       /* .notst */
}

/* blitz2.s:10087 function - do a function.  A library function or an OS
   call: its token looked up (looktoke), its call node made and its
   library used (calluse: findtoke's use, at its moment) */
static UWORD function(UWORD c, UWORD *type)
{
    struct blitzlib *bl;
    struct exprnode *n;
    UBYTE *sub;
    UWORD fl;

    if (c <= 0x8000 + tnum)
        syntaxerr();
    /* .overasm */
    if (c == TOK_ERN)
        return doern(c, type);
    if (c == TOK_ADDR)
        return doaddr(type);
    if (c == TOK_MAXIMUM)
        return domaximum(type);
    if (c == TOK_USED)
        return doused(type);
    sub = looktoke(c & 0x7fff, &bl);    /* findtoke: the lookup */
    n = callnode(CLK_LIB, *type);   /* remember old type! */
    n->value = (ULONG)sub;
    n->aux = (ULONG)bl;
    calluse(n);                     /* and the use of the lib */
    fl = W_(sub);
    if (!(fl & 2))
        syntaxerr();
    if (fl & 4) {
        n->op = CLK_OS;
        exprtree_readfact(EXR_CANWRITE);
        return amigalib(n, type);
    }
    return libfunction(n, c & 0x7fff, type);
}


/* blitz2.s:10279 pokemovem */
void pokemovem(ULONG l)
{
    if ((UWORD)l)
        pokel(l);
}

/* blitz2.s:10283 savereg - set up d4 for movem -(a7) and d5 for
   movem (a7)+ */
void savereg(ULONG *push, ULONG *pull)
{
    ULONG pushop = 0x48e70000UL, pullop = 0x4cdf0000UL;

    if (regat) {
        pushop |= 1 << 15;
        pullop |= 1 << 0;
        if (regat >= 2) {
            pushop |= 1 << 14;      /* .skip3 */
            pullop |= 1 << 1;
        }
    } else if (fuckpos) {           /* .skip */
        pushop |= 1 << 14;
        pullop |= 1 << 1;
    }
    *push = pushop;
    *pull = pullop;
}

/* blitz2.s:10305 makesbase */
static void makesbase(void)
{
    if (sbasegot) {
        /* S base has been got, was it for this Eval? */
        if (!sbgot) {
            /* No, push it on da stack! */
            sbgot = 2;
            pokewd(*movea3a7);
        }
        return;
    }
    /* .skip: no sbase got at all! */
    sbasegot = -1;
    sbgot = 1;                      /* voodoo magic! - Will it work? */
    tokejsr(workstart);
}

/* no asm counterpart; replaces blitz2.s:10327 litstring's bsr makesbase -
   the first part of the code of the string literal's leaf (a->p): the
   work area */
static void litbase(struct expract *a)
{
    struct exprnode *l = a->p;

    l->start = pc;
    if (l->lflags & ELF_DIRECT)
        strdirect(l);
    else
        makesbase();
}

/* no asm counterpart; replaces blitz2.s:10391 makelit - the rest of the
   code of the string literal's leaf l: the address of its text in the
   literal area (l->value) into a0 with its relocation, its length
   pushed, the copy into the work area (copstring) */
static void litemit(struct expract *a)
{
    struct exprnode *l = a->p;

    if (!(l->lflags & ELF_DIRECT)) {
        pokewd(*numtoa0);
        addoff();
        pokel(l->value);
        pokewd(*pushlen);
        tokejsr(copstring);
    }
    l->end = pc;
}

/* blitz2.s:10327 litstring.  The work area first (makesbase: the first
   part of the leaf's code, at the original's moment, before the text is
   read); then the parse part: the text read and written to the literal
   area as it is read, its place and length in the leaf (ELK_STRING: value, aux); then the rest
   of its code (litemit).  A String whatever the type so far. */
static UWORD litstring(UWORD *type)
{
    struct exprnode *l = newleaf(ELK_STRING, *type);
    UWORD len = 0, c;

    strelemuse();
    emitact(litbase, l, 0, 0);
    l->value = litdata1 = data1;
    /* placeholder for the length long (asm pokes whatever d1 holds) */
    pokedata1(0);
    pokedata1(0);
    for (;;) {
        c = getchar3();
        if (c == 0)
            notqerr();
        if (c == '"')
            break;
        len++;
        pokedata1b((UBYTE)c);
    }
    if (!nomemleft) {               /* .done */
        W_(litdata1) = 0;
        W_(litdata1 + 2) = len;
    }
    /* .skip - Fixed (#969): the original rounds data1 up to even
       (blitz2.s:10346-10347) and never writes the pad byte: with
       Compile/Run it holds the previous compile's byte. Written as 0,
       pokedata1b bounds it like the string's bytes. */
    if (data1 & 1)
        pokedata1b(0);
    l->aux = len;
    l->own = l->tafter = T_STRING;
    emitact(litemit, l, 0, 0);
    leafdone(l, type);
    return getchar3();
}

/* blitz2.s:10352 makealab - falls through into makealab2 */
struct label *makealab(UWORD *c)
{
    UWORD ch, len = makename2(&ch);

    if (!len)                       /* Fixed (#30): Z not tested in the asm */
        syntaxerr();
    if (c)
        *c = ch;
    return makealab2(len, c);
}

/* no asm counterpart; replaces blitz2.s:10368-10380 makealab2's .makeit - an
   outstanding reference to the label l at pc + 2 (the long of the
   instruction about to be written) */
static void labref(struct label *l)
{
    struct labref *r = doallocerr(sizeof(struct labref), MEMF_PUBLIC);

    r->next = l->refs;
    l->refs = r;
    r->addr = pc + 2;
    r->procnum = procnum;
    r->line = host_place(linenumat);
    r->jump = 0;                    /* a jump: forgoto */
}

/* no asm counterpart; replaces blitz2.s:10353-10364 and 10382-10389
   makealab2 without .makeit - the label named namebuff (len), made if
   there is none (a label not defined yet, in the label list from now
   on); *ref: a reference to it is needed (it is not defined yet) */
static struct label *labfind(UWORD len, BOOL *ref)
{
    struct node *last;
    struct label *l = findadd(len, &last);

    *ref = FALSE;
    if (l) {
        /* Fixed (#977): a constant (refs & 1) goes to gotit and illlaberr
           whatever its value.  blitz2.s decides "made" by the value alone:
           a constant of value 0 counted as a label not defined yet, a
           reference was chained in front of the constant's refs (next
           pointer 1), and the later definition of the label walked it. */
        if (l->pc || ((ULONG)l->refs & 1))
            goto gotit;             /* already made, or a constant */
    } else {
        l = labelnode(last, len);
        l->refs = 0;                /* no refs */
        l->pc = 0;                  /* not created yet (no PC) */
        l->data = 0;                /* no data label */
        l->procnum = linenumat;     /* context - NB(orig): line, not procnum */
    }
    /* .makeit: create an oustanding reference to this label! (labref) */
    *ref = TRUE;
    return l;
gotit:
    if ((ULONG)l->refs & 1)
        illlaberr();
    if (procnum != l->procnum)
        referr();
    return l;
}

/* blitz2.s:10353 makealab2 - the label, and the reference to it if it is
   not defined yet (labfind, labref) */
struct label *makealab2(UWORD len, UWORD *c)
{
    BOOL ref;
    struct label *l = labfind(len, &ref);

    (void)c;
    if (ref)
        labref(l);
    return l;
}

/* no asm counterpart; replaces blitz2.s:10409-10416 qmark's code - the
   reference to the label if it is not defined yet, then move.l
   #label,D(regat) with its relocation */
static void labelemit(struct expract *a)
{
    struct exprnode *l = a->p;
    struct label *lab = (struct label *)l->value;

    l->start = pc;
    if (l->lflags & ELF_REF)
        labref(lab);
    pokewd((regat << 9) | 0x203c);  /* create move.l #loc,dn */
    addoff();
    pokel(lab->pc);
    l->end = pc;
}

/* blitz2.s:10406 qmark - ?label.  The parse part finds the label (or
   makes it: in the label list at first sight); the reference and the
   relocation are made by its code (labelemit).  Not inlined: its locals
   (two of them in memory) would be part of element's frame, which every
   level of brackets holds. */
static __attribute__((noinline)) UWORD qmark(UWORD *type)
{
    struct exprnode *l;
    struct label *lab;
    UWORD ch, len;
    BOOL ref;

    getchar3();
    len = makename2(&ch);           /* makealab */
    if (!len)                       /* Fixed (#30): Z not tested in the asm */
        syntaxerr();
    lab = labfind(len, &ref);
    errscope_callable();            /* not in blitz2.s (change defer-block-heads) */
    l = newleaf(ELK_LABEL, *type);
    l->value = (ULONG)lab;
    if (ref)
        l->lflags |= ELF_REF;
    l->own = l->tafter = T_LONG;
    emitact(labelemit, l, 0, 0);
    leafdone(l, type);
    return reget();
}

/* blitz2.s:10449 fetchqasm - "abcd" character constant */
static UWORD fetchqasm(UWORD *type)
{
    ULONG value = 0;
    UWORD c;

    for (;;) {
        c = getchar3();
        if (eos(c))
            syntaxerr();
        if (c == '"')
            break;
        value = (value << 8) | (UBYTE)c;
    }
    getchar3();                     /* .done */
    return (UWORD)fetchnum2(value, type, FALSE);
}

/* blitz2.s:10460 fetchasm - label/constant value in an asm operand */
static UWORD fetchasm(UWORD *type)
{
    UWORD saved = *type, c, len;
    struct label *l;

    len = makename2(&c);            /* get the things name */
    if (!len)                       /* Fixed (#30): Z not tested in the asm */
        syntaxerr();
    l = findadd(len, NULL);
    if (!l) {
        ULONG value;

        if (!debugconst(len, &value))
            cnferr();
        *type = saved;              /* #__debug: a constant */
        return (UWORD)fetchnum2(value, type, FALSE);
    }
    if ((ULONG)l->refs != 1) {
        asmtype = ~asmtype;         /* NB(orig): toggles (not asmtype) */
        *type = saved;              /* .npc */
        return (UWORD)fetchnum2(l->pc, type, FALSE);
    }
    *type = saved;                  /* Fixed (#1362): a constant at the line */
    return (UWORD)fetchnum2(constvalat(l), type, FALSE);
}

/* ------------------------------------------------------------- variables */

/* blitz2.s:10641 variable2 - get the value of a var into D(regat), from
   the variable's leaf l: l->vtype = calcvar result (asm d2), l->off =
   a5/a4 offset (asm d3) */
static void stvar(const struct exprnode *l);
static void variable2(const struct exprnode *l)
{
    UWORD vartype = l->vtype, opcode;

    if ((vartype & 0xff) == T_STRING) {
        stvar(l);
        return;
    }
    opcode = regat << 9;
    if (vartype & TF_POINTER)
        vartype = (vartype & 0xff00) | 3; /* .pointer: move.b #3,d2 */
    else if (!(vartype & 0xff)) {
        pokewd(opcode | 0x200a);    /* move.l a2,Dn */
        return;
    }
    if (vartype & TF_ADDRINA2) {    /* .skip2 */
        opcode |= *movea2dn;
    } else
        opcode |= *moved3a5dn;      /* .simpvar */
    /* .size - correct for size */
    if (!(vartype & TF_POINTER)) {
        if ((vartype & 0xff) == 1)
            opcode ^= 0x3000;       /* .byte */
        else if ((vartype & 0xff) == 2)
            opcode |= 0x1000;       /* .word */
    }
    if (vartype & TF_ADDRINA2)
        pokewd(opcode);
    else {
        pokewda5s(opcode);
        pokewd(l->off);
    }
}

/* no asm counterpart; replaces the type variable2 leaves in d2
   (blitz2.s:10641-10660: moveq #3 for the address of a NewType variable,
   move.b #3 for a pointer, .more: and #255) - the own type of the value
   of a variable whose calcvar type is vartype */
static UWORD vartypeof(UWORD vartype)
{
    if ((vartype & 0xff) == T_STRING)
        return T_STRING;
    if ((vartype & TF_POINTER) || !(vartype & 0xff))
        return T_LONG;
    return vartype & 0xff;
}

/* no asm counterpart; replaces the decisions of blitz2.s:10479-10498
   varcont - the value of own type l->own under the type so far
   l->tbefore: its facts and the type so far after it, in the leaf
   (exprtype_element) */
static void contleaf(struct exprnode *l)
{
    struct exprtype_elem e = exprtype_element(l->tbefore, l->own, NULL);

    if (e.wordval)
        l->lflags |= ELF_WORD;
    if (e.ext)
        l->lflags |= ELF_BYTE;
    if (e.raw)
        l->lflags |= ELF_RAW;
    else if (e.conv_from)           /* from own to the result */
        l->lflags |= ELF_CONV;
    l->tafter = e.result;
}

/* no asm counterpart; replaces the code of blitz2.s:10479-10499 varcont -
   after a value in D(regat): a Byte extended, the value converted to the
   type so far, from the leaf l (contleaf) */
static void contcode(struct exprnode *l)
{
    /* Fixed (#978): a byte value is fetched sign-extended ($90 ->
       $FF90), while consttype2 takes a constant from 128 to 255 as a
       positive word ($0090): the original's compare of "a.b=$90" with
       "a=$90" never matched (only a=-112 did).  The constant it is
       compared with is sign-extended (binopbuild: ELF_SIGNEXT). */
    if (l->lflags & ELF_BYTE)
        pokewd(regat | 0x4880);     /* ALWAYS CONVERT BYTE TO WORD. ext.w Dn */
    /* .notabyte */
    /* Fixed (#1178): a Quick under a Long type so far is not cut to a
       whole number here (the original's goto conv2, blitz2.s:10491-10498:
       r.l=q*2 with q=1.5 gave 2).  It stays a raw 16.16 value, the type
       so far stays Long and rawq says so (contrecord): the operator
       computes with the fraction and rounds (operate, mixedop: + - *
       down, / towards zero), a comparison takes it as a Quick (#1177), a
       shift, logic operator, Mod, Not and the end of the expression round
       it down as the original does. */
    if ((l->lflags & (ELF_RAW | ELF_CONV | ELF_DROP)) != ELF_CONV)
        return;
    /* Fixed (#1179): the conversion that ends a narrowed later index
       (p5idxnarrow) leaves out the ext.l of a Byte's, Word's or Quick's
       conversion to Long (bytetolong, wordtolong, quicktolong) */
    if (l->lflags & ELF_NARROW) {
        if (l->own == T_QUICK)
            quicktob2();
        return;
    }
    convtype(l->own, l->tafter);    /* bump up new type to old.... */
}

static void contemit(struct expract *a)
{
    contcode(a->p);
}

/* no asm counterpart: the code fn of the leaf l of a value with varcont's
   code (contemit, varemit) recorded, and what the code after it reads
   while the expression is built: the conversion's errors and libraries,
   a Byte or Word value (#1179, the forthstack's wordval), a raw Quick
   (#1178: rawq), the conversion a comparison may drop (#1177: bconv) */
static void contrecord(struct exprnode *l, exprtree_actfn *fn)
{
    UWORD relocs = relocpending();

    if (l->lflags & ELF_CONV) {
        UWORD pend = strpend;

        convprep(l->own, l->tafter);
        if (pend && !strpend)
            relocs = relocpending();    /* strletflush's stay (relocforget) */
    }
    emitact(fn, l, 0, 0);
    p5leaf(l, P5L_CONT);            /* the typing pass (#1216) */
    bforth[nbforth - 1].wordval = (l->lflags & ELF_WORD) != 0;
    if (l->lflags & ELF_BYTE)
        bbyte = codeseq;            /* #978: its code ends in the ext.w */
    if (l->lflags & ELF_RAW)
        rawq = TRUE;
    else if (l->lflags & ELF_CONV) {
        bconv.seq = codeseq;
        bconv.from = l->own;
        bconv.to = l->tafter;
        bconv.depth = evaldepth;
        bconv.leaf = l;
        bconv.relocs = relocs;
    }
}

/* no asm counterpart; replaces blitz2.s:10478 variable's bsr variable2
   and the code of varcont - the code of the variable's leaf l: its value
   into D(regat), then varcont's code */
static void varemit(struct expract *a)
{
    struct exprnode *l = a->p;

    l->start = pc;
    varmode = (l->lflags & ELF_LOCAL) ? -1 : 0;   /* pokewda5s: a4 or a5 */
    if (l->lflags & ELF_DIRECT)
        strdirect(l);
    else {
        variable2(l);
        contcode(l);
    }
    l->end = pc;
}

/* blitz2.s:10471 variable.  The parse part finds the variable (fetchvar
   makes it at first sight, with its offset) and reads its path
   (varparse: the code of an array's indexes, a pointer's or a path's
   address recorded as they are read); its variable node becomes the
   leaf, with calcvar's type, the offset, the type's code and varcont's
   decisions (contleaf).  A string variable uses the string
   base (stvar).  A name with { is a procedure call (afunction, its call
   node). */
static UWORD variable(UWORD c, UWORD *type)
{
    UWORD namelen;          /* asm d2 after getvname */
    UWORD old = *type;              /* remember old type */
    struct var *v;
    struct type *t;
    struct exprnode *l;

    c = getvname(c, &namelen);
    if (c == '{')
        return afunction(old, type, namelen);
    v = fetchvar(namelen, &t, &c);
    l = varparse(v, t, &c);
    varleaf(l, ELK_VAR, old);
    l->own = (UBYTE)vartypeof(l->vtype);
    contleaf(l);
    if ((l->vtype & 0xff) == T_STRING)
        strelemuse();
    contrecord(l, varemit);
    leafdone(l, type);
    return reget();                 /* varcont .done */
}

/* blitz2.s:10502 savem */
UWORD savem(void)
{
    ULONG mask = 0;
    UWORD n = regat;

    if (!n)
        return 0;
    while (n--) {
        mask >>= 1;
        mask |= 0x8000;
    }
    pokewd(0x48e7);
    pokewd((UWORD)mask);
    return (UWORD)mask;
}

/* blitz2.s:10515 makefjsr */
void makefjsr(ULONG addr)
{
    pokewd(0x4eb9);
    addoff();
    pokel(addr);
}

/* no asm counterpart; replaces blitz2.s:10531-10548 and 10556 afunction
   from the stack adjustment up to .sssz's bsr savem - the enter action
   of the procedure call n: the stack the procedure removes, the string
   base, a3 pushed in a string expression, the registers below regat
   saved (regat 0 for the parameters: afunction) */
static void procenter(struct expract *a)
{
    struct exprnode *n = a->p;
    const struct proc *p = (const struct proc *)n->value;

    stackuse -= (UWORD)((p->nparams >> 4) << 2); /* removed by the procedure (4 per string) */
    if (n->own == T_STRING)         /* .skip: function type! */
        makesbase();
    if (sbasegot) {                 /* .sss */
        n->lflags |= CLF_SB;
        dopusha3();
    }
    n->aux = savem();               /* .sssz: the movem regs */
}

/* no asm counterpart; replaces blitz2.s:10550-10553 and 10564-10567
   afunction's makefjsr and bsr chkstak - the first part of the exit
   action of the procedure call n: the stack check and the jsr (the old
   regat back: afunction) */
static void procexit(struct expract *a)
{
    const struct proc *p = (const struct proc *)((struct exprnode *)a->p)->value;

    /* Fixed (#1449): the original calls chkstak only on the path with
       parameters (.somepars), not for a Function without any */
    chkstak();
    makefjsr(p->pc);                /* pc of function call */
}

/* no asm counterpart; replaces blitz2.s:10572-10609 afunction from
   .nopars' result move up to .notst - the rest of the exit action of
   the procedure call n, after its }: the result into D(regat), the
   registers restored, a3 back */
static void procresult(struct expract *a)
{
    struct exprnode *n = a->p;

    if (regat)
        pokewd((regat << 9) | 0x2000);  /* move.l d0,regat */
    if (n->aux) {                   /* .nopars3 */
        pokewd(0x4cdf);
        pokewd(revmask((UWORD)n->aux)); /* poke movem (a7)+... */
    }
    if (n->lflags & CLF_SB) {       /* .nomovem */
        if (n->own == T_STRING)
            pokewd(*deca3);         /* .issb: is a string, wack off last '0' */
        else
            /* not a string...set a3 back to start of any strings... */
            pokecode(geta3, geta3f);
        dopulla3();                 /* .nosb: fix up string base */
    }
    if (n->own == T_STRING)         /* .nores */
        pokewd(*putstlen | regat);
}

/* blitz2.s:10522 afunction - do a local function, eg a=pixel{x,y}.  The
   parse part: the procedure looked up, the call node, the parameters
   (fetchprocps: each compiled into its register or pushed as it is
   read), the }; the code: the node's enter action (procenter) before the
   parameters, its exit action after them (procexit, the jsr; procresult
   after the }, which a call without parameters reads after the jsr).
   regat is kept in the node and 0 for the parameters (.somepars), back
   after the jsr. */
static UWORD afunction(UWORD oldtype, UWORD *type, UWORD namelen)
{
    struct proc *p = findproc(namelen, NULL);
    struct exprnode *n;
    UWORD c;

    if (!p)
        noprocerr();
    if (p->rettype < 0)
        illprocerr();
    n = callnode(CLK_PROC, oldtype);
    n->value = (ULONG)p;
    bstrwork = TRUE;                /* its strings, its a3: not known here */
    n->own = (UBYTE)p->rettype;
    if (n->own == T_STRING)
        sbaseuse();
    emitact(procenter, n, 0, 0);
    n->reg = (UBYTE)regat;          /* .somepars: old regat */
    if (p->nparams) {
        regat = 0;
        c = fetchprocps(p);         /* pointer to var desc */
    }
    if ((debugga & 0xff00) && !makeexec)   /* chkstak (procexit; #1449) */
        tokuse(stchk);
    emitact(procexit, n, 0, 0);
    regat = n->reg;
    if (!p->nparams)
        c = getchar3();
    if (c != '}')                   /* .nopars */
        syntaxerr();
    emitact(procresult, n, 0, 0);
    getchar3();                     /* .notst */
    return callcont(n, type);
}

/* blitz2.s:10617 stvar - handle string variable get!  The code of the
   string variable's leaf l (l->vtype: calcvar's type, l->off: its a5/a4
   offset): the work area (makesbase), the variable's address into a2
   unless its path left it there, its length pushed and its text copied
   into the work area (copstring).  The type (asm moveq #7,d2) is the
   leaf's (vartypeof), the char after it is read by variable (asm: bra
   reget). */
static void stvar(const struct exprnode *l)
{
    makesbase();
    if (!(l->vtype & TF_ADDRINA2)) {
        leaa5d3a2[1] = l->off;
        pokela5s(L_(leaa5d3a2));
    }
    /* .already */
    stvarget2[0] = (regat << 9) | 0x7000;              /* moveq #0,Dn */
    stvarget2[1] = (stvarget2[1] & 0xfff8) | regat;    /* move.l Dn,-(a7) */
    pokecode(stvarget2, stvarget2f);
    /* NB: the template's beq.w skips exactly the 6 byte jsr from tokejsr */
    tokejsr(copstring);
}


/* ======================================================= the typing pass
   No asm counterpart (OpenSpec changes expr-tree-5-operand-typing, design
   decisions 1, 6-10, task 4.1, issues #1216, #1183, and
   type-system-rework: the classes).  While an expression is built, the
   tree of the typing pass is made beside it (struct p5node: exprtyping.h's
   node and the actions of its code: an element's leaf, a minus sign, Not,
   an operator).  When the expression is
   built (evalbuild, p5end), exprtyping_type decides every operation.
   The actions of the code built are rewritten (p5apply): a value is fetched in its own type, every operator, minus
   sign, Not and folded constant writes the code of the pass's decision
   (p5binopact, p5negact, p5notact, p5constact), and the end of the
   evaluation takes the value as the pass says (p5exit).  The libraries
   the new code calls are used when it is decided, while the expression
   is built (the same functions with p5prep set).  A 48.16 intermediate
   result is a register pair, D(r) its low and D(r+1) its high 32 bits
   (design decision 9); the right operand of an operation whose left
   operand is a pair is computed one register higher (p5shift); an
   operand that needs a register beyond D7 is "Expression too Complex",
   as #1185 (design decision 10).  The 48.16 operations are compilerlib's
   routines (a in d0/d1, b in d2/d3, the result in d0/d1; d2 and d3
   changed, every other register kept); an addition, a subtraction and a
   comparison write the routine's add/addx or sub/subx inline in d0-d3
   (task 4.3). */

/* the nodes pending in the build: each has an entry of bforth (an element
   takes its entry before its leaf is pushed, an operator drops one of
   each, an evaluation's end its result from both), so p5sp <= nbforth */
#define P5STACK EVALPENDING
#define P5C_PAIR 100                /* EVAL's vtype: the value as 48.16 (a Select's, T_SELWIDE) */
#define P5C_TEST 101                /* EVAL's vtype: a condition's 48.16 value, a Long that is 0
                                       only when the whole pair is (If, While, Until) */

BOOL evalcond = FALSE;              /* eval.h */
BOOL evalone = FALSE;               /* eval.h */
ULONG condcmppc = 0;                /* eval.h: where a comparison's Scc : ext.w d0 ended */
UWORD condcmpop = 0;                /* eval.h: its Scc */

/* the comparison of the condition (perf-fastpaths, spec compiler/fast-paths)
   just wrote Scc d0 (opcode) : ext.w d0; doif2 branches on its condition
   codes if nothing follows it (condcmppc still pc) */
void condcmpmark(UWORD opcode)
{
    condcmppc = pc;
    condcmpop = opcode;
}

BOOL evalwide = FALSE, p5wide = FALSE;
/* the evaluations nested: the outermost, one in each element that holds
   an entry of bforth (a parameter, an index; the last element's begins
   before its first element is refused) and a ~constant~ read as that
   evaluation's first character (parse.c: a ~constant~ does not nest) */
#define P5MARKS (EVALPENDING + 2)
#define P5DEPTH 64                  /* the deepest nesting of right operands the pass types (the
                                       recursion of its walks; the left operands are their loops) */

enum {
    P5F_SIGNEXTW = 1,               /* a constant from 32768 to 65535 compared with a word value (#1298) */
    P5F_BUILD = 4,                  /* a lone constant written by its leaf's code (constemit) */
    P5F_SIGNEXT = 8,                /* a constant compared with a byte value (#978) */
    P5F_NDIV = 16,                  /* a 48.16 / of a 16.16 value by a whole constant (p5fastmark) */
    P5F_NMULF = 32,                 /* a 48.16 * of a 16.16 value and a constant below 1 */
    P5F_WMUL = 64,                  /* a 48.16 * of a 16.16 value and a Word, Byte or Word constant */
    P5F_LOWNEG = 128,               /* a minus sign of Quick class taken as its low 32 bits (p5lowmark) */
    P5F_SHR = 256,                  /* a 48.16 / of a 16.16 value by 2^k or * by 2^-k: asr.l (P4) */
    P5F_SHL = 512,                  /* a 48.16 * of a 16.16 value by 2^k taken as its low 32 bits: lsl.l */
    P5F_SHLSAT = 1024,              /* the same at the top under a wanted Quick: asl.l, saturated */
    P5F_LOWTERM = 2048,             /* a * whose low 32 bits are taken (a term of a P5Y_LOW chain) */
    P5F_SATTOP = 4096,              /* a * at the top under a wanted Quick (ETC_SAT) */
    P5F_QMUL = 8192,                /* a 48.16 * of two 16.16 values by qmx or qmw (P3, P2) */
    P5F_SHR33 = 16384,              /* P5F_SHR of a two-term sum in 32 bits and its V flag (P5b) */
    P5F_CONVED = 32768              /* a left operand converted at the end of its code (p5convafter) */
};

struct p5node {
    struct exprtyping_node t;       /* the pass's node (first member) */
    struct exprnode *x;             /* a leaf: the element's; NEG: its node; BIN: the BINOP */
    struct expract *prev;           /* the action before its code */
    struct expract *act;            /* CONST: constemit's action; NEG, NOT, BIN: its own */
    struct expract *last;           /* its last action */
    UBYTE lkind;                    /* P5L_* */
    UWORD flags;                    /* P5F_* */
    UBYTE dt, df;                   /* the pass's code: the type and format it leaves */
    UBYTE want;                     /* BIN: the wanted type of its expression */
    UBYTE depth;                    /* the depth of its subtree */
    ULONG whole, ffp;               /* CONST: its whole number, its FFP value */
    ULONG enc, enc2;                /* a folded constant the pass writes: its value (a 48.16 one: the low and the high 32 bits) */
    UBYTE pattern;                  /* CONST: written with $ or % (the warning quickwrap) */
    UBYTE cset;                     /* written as one constant, enc of dt (p5constset) */
};
#define P5(n) ((struct p5node *)(n))

/* an exact value n/d (d > 0, lowest terms); ok FALSE: beyond int64_t */
struct p5q {
    int64_t n, d;
    BOOL ok;
};

/* p5caseok: the last evaluation with evalwide (p5end) was a constant, a
   number or #constant, perhaps negated, of the exact value p5caseq; FALSE
   for every other expression (also an operation of constants, which the
   Select's type would compute otherwise; p5casefold: such an operation
   whose value is a whole number from 128 to 65535, #1302) */
static struct p5q p5caseq;

static FAR_BSS struct p5node *p5stk[P5STACK];
static UWORD p5sp;
static FAR_BSS struct {
    UWORD sp;
    BOOL bad, relax;
} p5mk[P5MARKS];
static UWORD p5nm;
static struct exprnode *p5leafx;    /* the last leaf an element made */
static UBYTE p5leafk;
static UWORD p5leafd;               /* its evaldepth */
static BOOL p5cpoint, p5cinexact, p5cpattern, p5cflt;  /* the last constant's facts (p5constleaf) */
static ULONG p5cwhole, p5cffp;
static struct p5lit p5clit;
BOOL evalcase48 = FALSE;
UBYTE evalcasew = 0;
BOOL evalcaseagain = FALSE;
static struct expract *p5cact;
/* the code functions record what they need and write nothing */
static BOOL p5prep;

#define P5_SPFIX (-30)
#define P5_SPFLT (-36)
#define P5_SPCMP (-42)
#define P5_SPNEG (-60)
#define P5_SPADD (-66)
#define P5_SPSUB (-72)
#define P5_SPMUL (-78)
#define P5_SPDIV (-84)

/* the path of an operation whose value is taken as its low 32 bits only
   (p5lowmark: an ETY_Q48 operation under ETC_KEEP, task 4.3; a + or -
   chain under a wanted Quick, Word or Byte, H(a)) */
#define P5Y_LOW 'l'
/* package P5a (the user's decision of 2026-11-30, "the Quick packages
   after the situation analysis"): a + or - of two 16.16 values in 32 bits
   with its overflow in the next register (svs), P5Y_SUMV, compared with a
   16.16 value by P5Y_CMPV; a - of two 16.16 values compared with 0 as
   their cmp.l, P5Y_CMPSUB and P5Y_CMP0 */
#define P5Y_SUMV 'V'
#define P5Y_CMPV 'C'
#define P5Y_CMPSUB 'U'
#define P5Y_CMP0 'Z'

/* compilerlib's 48.16 routines (libs/compilerlib; q48add $D603 and q48sub
   $D604 are written inline) */
#define q48mul 0xd605
/* the product of two Quicks without the pair (packages P3, P2): saturated,
   its low 32 bits */
#define qmx 0xd615
#define qmw 0xd616
/* their entries and that of q16mod without the register save (d0-d5
   changed; perf-fastpaths, domylibns); qqmult's is qqmultns (main.h) */
#define qmxns 0xd617
#define qmwns 0xd618
#define q16modns 0xd61a
#define q48div 0xd606
#define q48divq 0xd607
#define q48divw 0xd608
#define q48divb 0xd609
#define q48mod 0xd60a
#define q16mod 0xd60f                /* the exact Mod of two 16.16 values (the speed review) */
#define q48mull 0xd610               /* a Long times a Quick, exact, not widened (the speed review) */
#define q48mulf 0xd611               /* q48mul cut down (#1221) */

static void p5reset(void)
{
    p5sp = p5nm = 0;
    p5leafx = NULL;
    p5unit = FALSE;
    evalcond = evalone = evalwide = p5wide = FALSE;
    regtry = regfull = FALSE;
}

/* the build records the tree of the evaluation */
static BOOL p5active(void)
{
    return p5nm && !p5mk[p5nm - 1].bad && exprtree_building();
}

static struct p5node *p5new(unsigned kind)
{
    struct p5node *p = exprtree_alloc(sizeof *p);

    exprtree_memset(p, 0, sizeof *p);
    p->t.kind = (UBYTE)kind;
    p->depth = 1;
    return p;
}

static void p5push(struct p5node *p)
{
    if (p5sp >= P5STACK)
        internalerr();             /* not reached: P5STACK */
    p5stk[p5sp++] = p;
}

static struct p5node *p5pop(void)
{
    if (p5sp <= p5mk[p5nm - 1].sp)
        internalerr();             /* not reached: the pushes and pops are balanced */
    return p5stk[--p5sp];
}

/* an evaluation begins (evalbuild) */
static void p5begin(void)
{
    if (p5nm >= P5MARKS)
        internalerr();             /* not reached: P5MARKS */
    p5mk[p5nm].sp = p5sp;
    p5mk[p5nm].bad = !exprtree_building();
    p5mk[p5nm].relax = FALSE;
    p5nm++;
}

/* the leaf l of kind kind (NULL: an element begins) */
static void p5leaf(struct exprnode *l, unsigned kind)
{
    elemnode = l;
    if (!p5active())
        return;
    p5leafx = l;
    p5leafk = (UBYTE)kind;
    p5leafd = evaldepth;
}

void p5constleaf(struct exprnode *l, BOOL point, BOOL inexact, BOOL pattern, ULONG whole, ULONG ffp,
                 const struct p5lit *lit)
{
    if (!p5active())
        return;
    p5leaf(l, P5L_CONST);
    p5cpoint = point;
    p5cinexact = inexact;
    p5cpattern = pattern;
    p5cflt = FALSE;
    p5cwhole = whole;
    p5cffp = ffp;
    p5clit = *lit;
    p5cact = exprtree_lastact();
}

BOOL p5takesconst(void)
{
    return p5active();
}

/* Pi (fetchpi, its leaf l) a constant
   of the pass, its FFP value, a Float beside every operand (exprtyping's
   flt), as the build's code computed it (Pi keeps constgot) */
static void p5pileaf(struct exprnode *l)
{
    static const struct p5lit lit = { 0, FALSE, FALSE };

    p5constleaf(l, TRUE, TRUE, FALSE, P5_PI, P5_PI, &lit);
    p5cflt = TRUE;
}

/* the exact value of the FFP number f as num/den (FALSE: beyond the
   range of the pass) */
static BOOL p5ffpq(ULONG f, int64_t *num, int64_t *den)
{
    int64_t m = (int64_t)(f >> 8);
    int e = (int)(f & 0x7f) - 64 - 24;

    *num = 0;
    *den = 1;
    if (!m)
        return TRUE;
    while (!(m & 1) && e < 0) {
        m >>= 1;
        e++;
    }
    if (e >= 0) {
        if (e > 36)
            return FALSE;
        *num = m << e;
    } else {
        if (e < -60)
            return FALSE;
        *num = m;
        *den = (int64_t)1 << -e;
    }
    if (f & 0x80)
        *num = -*num;
    return TRUE;
}

/* the literal n's written value sig * 10^dexp as its decimal value
   dnum/dden, where both fit int64_t (dset) */
static void p5decval(struct exprtyping_node *n, uint64_t sig, int dexp)
{
    int64_t v, p = 1;

    while (dexp < 0 && sig && !(sig % 10)) {
        sig /= 10;
        dexp++;
    }
    if (sig > INT64_MAX)
        return;
    for (v = (int64_t)sig; dexp > 0; dexp--)
        if (exprarith_mulovf(v, 10, &v))
            return;
    for (; dexp < 0; dexp++)
        if (exprarith_mulovf(p, 10, &p))
            return;
    n->dnum = v;
    n->dden = p;
    n->dset = 1;
}

/* the element is built (prev: the action before its code): its leaf */
static void p5elemdone(struct expract *prev)
{
    struct exprnode *l = p5leafx;
    struct p5node *p;

    if (!p5active())
        return;
    if (!l || !prev || p5leafd != evaldepth)
        internalerr();             /* not reached: every element makes its leaf */
    if (p5leafk == P5L_CONST) {
        p = p5new(ETN_CONST);
        p->act = p5cact;
        p->whole = p5cwhole;
        p->ffp = p5cffp;
        p->t.point = (UBYTE)p5cpoint;
        p->t.inexact = (UBYTE)p5cinexact;
        p->t.flt = (UBYTE)p5cflt;
        p->pattern = (UBYTE)p5cpattern;
        p->t.pattern = (UBYTE)p5cpattern;  /* the notation (#1321) */
        p->t.q = p5clit.q;
        p->t.qset = (UBYTE)p5clit.qset;
        if (p5cpoint) {
            if (!p5ffpq(p5cffp, &p->t.num, &p->t.den)) {
                /* beyond the range of num/den (an FFP value from 2^60 on
                   or below 2^-60): a Float of no exact value (den 0, its
                   value unknown to the classes), its FFP value the
                   build's (the evaluation has a tree, its Division
                   by Zero too) */
                p->t.num = 0;
                p->t.den = 0;
                p->t.inexact = 1;
            }
            if (p5clit.dset)
                p5decval(&p->t, p5clit.dsig, p5clit.dexp);
        } else {
            p->t.num = (LONG)p5cwhole;
            p->t.den = 1;
        }
    } else {
        UWORD t = l->own ? l->own : l->tafter;

        if (t == T_ADDR)
            t = T_LONG;
        if (t < T_BYTE || t > T_STRING || t == T_ADDR)
            internalerr();         /* not reached: an element's type */
        p = p5new(ETN_VAR);
        p->t.type = (UBYTE)t;
    }
    p->lkind = p5leafk;
    p->x = l;
    p->prev = prev;
    p->last = exprtree_lastact();
    p5push(p);
}

/* a run of minus signs (NEG, x its node) or Not (NOT) on the node on top */
static void p5wrap(unsigned kind, struct exprnode *x, struct expract *prev, struct expract *act)
{
    struct p5node *c, *p;

    if (!p5active())
        return;
    c = p5pop();
    if (!prev)
        internalerr();             /* not reached: evalbuild's evalenter is before it */
    p = p5new(kind);
    p->t.l = &c->t;
    /* a run of minus signs is one node; its count's parity (negate) */
    if (kind == ETN_NEG)
        p->t.even = (UBYTE)!(x->op & 1);
    p->x = x;
    p->prev = prev;
    p->act = p->last = act;
    p->depth = (UBYTE)(c->depth + 1);
    if (p->depth > P5DEPTH)
        p->depth = P5DEPTH + 1;
    p5push(p);
}

/* the operator n is built (act: its action) */
static void p5binop(struct exprnode *n, struct expract *act)
{
    struct p5node *l, *r, *p;

    if (!p5active())
        return;
    r = p5pop();
    l = p5pop();
    if (exprtype_iscompare(n->op) && n->tbefore == T_STRING) {
        /* a comparison of
           strings is a leaf of the pass, its Word, its code the build's
           (from the left operand's first action to the comparison's) */
        p = p5new(ETN_VAR);
        p->t.type = T_WORD;
        p->t.boolv = 1;
        p->lkind = P5L_OTHER;
        p->x = n;
        p->prev = l->prev;
        p->last = act;
        p5push(p);
        return;
    }
    p = p5new(ETN_BIN);
    p->t.op = (UBYTE)n->op;
    p->t.l = &l->t;
    p->t.r = &r->t;
    p->x = n;
    p->prev = l->prev;
    p->act = p->last = act;
    /* the depth of the right operands (the walks loop along the left ones) */
    p->depth = (UBYTE)(l->depth > r->depth ? l->depth : r->depth + 1);
    if (p->depth > P5DEPTH)
        p->depth = P5DEPTH + 1;
    p5push(p);
}

/* a constant with a point in the subtree.  Fixed (#1267): it recurses on
   the right operands only, the left ones (a chain of one precedence,
   l+a+b+..., whose length only the line bounds) are its loop */
static BOOL p5point(const struct exprtyping_node *n)
{
    stackcheck();
    for (;;) {
        switch (n->kind) {
        case ETN_CONST: return n->point;
        case ETN_BIN:
            if (p5point(n->r))
                return TRUE;
            break;
        case ETN_VAR: return FALSE;
        default: break;
        }
        n = n->l;
    }
}

/* a constant subtree of the pass, whose value it folds: exprtyping's (a
   constant, its minus signs, an operation of two) and Not of one (its value
   by the classes, exprtyping_constvalue).  It recurses on the right operands
   only, as exprtyping_isconst */
static BOOL p5const(const struct exprtyping_node *n)
{
    stackcheck();
    for (;;) {
        switch (n->kind) {
        case ETN_CONST: return TRUE;
        case ETN_NEG:
        case ETN_NOT: break;
        case ETN_BIN:
            if (n->op == ETO_POW || !p5const(n->r))
                return FALSE;
            break;
        default: return FALSE;
        }
        n = n->l;
    }
}

static BOOL p5isbit(unsigned op)
{
    return op == ETO_AND || op == ETO_OR || op == ETO_EOR || op == ETO_AMP || op == ETO_BAR
           || (op >= ETO_BITTST && op <= ETO_BITCHG);
}

static BOOL p5isshift(unsigned op)
{
    return op == ETO_LSL || op == ETO_ASL || op == ETO_LSR || op == ETO_ASR;
}

/* the build refuses the operator n (d its decision) for a constant with
   a point under AND, OR, EOR (either operand) or as the shifted operand:
   the pass decides (d gets a type for the build) */
static BOOL p5relaxbin(const struct exprnode *n, struct exprtype_bin *d)
{
    const struct exprtyping_node *l, *r;

    if (!p5active() || constmode || p5sp < p5mk[p5nm - 1].sp + 2)
        return FALSE;
    l = &p5stk[p5sp - 2]->t;
    r = &p5stk[p5sp - 1]->t;
    if (!exprtype_bypass(n->op, n->tbefore, n->vtype, exprtyping_isconst(l) && p5point(l),
                         exprtyping_isconst(r) && p5point(r), (n->lflags & BNF_RCMP) != 0))
        return FALSE;
    memset(d, 0, sizeof *d);
    d->result = T_LONG;
    p5mk[p5nm - 1].relax = TRUE;
    return TRUE;
}

/* Fixed (#1355): in a constant evaluation (cfetchmode) a right operand
   of a bit operator or a shift beside a whole left operand that the
   classes take as a Float (exprtyping_floatconst: a constant with a point
   beyond the Quick range, Pi) is "Illegal Constant Expression", as
   blitz2 1.95 and 2.10 refuse it (they read the operand in the whole type
   so far, a conversion by a library); the classes refused it with
   "Illegal Operator for Type" ($c003 AND 65535.0, 1 LSL 65535.0).  A
   Float left operand stays "Illegal Operator for Type", as in the
   originals (65535.0 AND $c003); a constant with a point the classes
   take as a Quick stays taken ($c003 AND 3.0, #1297) */
static void p5constfloatbin(const struct exprnode *n)
{
    if (!cfetchmode || constmode || !p5active() || p5sp < p5mk[p5nm - 1].sp + 2
        || n->tbefore < T_BYTE || n->tbefore > T_LONG || !(p5isbit(n->op) || p5isshift(n->op)))
        return;
    if (exprtyping_floatconst(&p5stk[p5sp - 1]->t))
        badconerr();
}

/* the same for Not of a constant with a point (of the Float type) */
static BOOL p5relaxnot(UWORD t)
{
    const struct exprtyping_node *c;

    if (!p5active() || constmode || p5sp <= p5mk[p5nm - 1].sp)
        return FALSE;
    c = &p5stk[p5sp - 1]->t;
    if (!exprtype_bypassnot(t, exprtyping_isconst(c) && p5point(c)))
        return FALSE;
    p5mk[p5nm - 1].relax = TRUE;
    return TRUE;
}

/* ------------------------------------------------- the leaves' types */

static UWORD p5norm(UWORD t)
{
    return t == T_ADDR ? T_LONG : t;
}

/* the type a lone constant's leaf writes it in (constemit) */
static UWORD p5leaft(const struct p5node *p)
{
    return (p->x->lflags & ELF_FFP) ? T_FLOAT : p5norm(p->x->tafter);
}

/* the constant subtree n is a single literal (with its minus signs; *negs
   their parity) */
static const struct exprtyping_node *p5literal(const struct exprtyping_node *n, int *negs)
{
    *negs = 0;
    while (n->kind == ETN_NEG) {
        *negs += n->even ? 2 : 1;
        n = n->l;
    }
    return n->kind == ETN_CONST ? n : NULL;
}

/* Fixed (#1325): the constant subtree n is a single literal with a point
   or an exponent (with its minus signs) whose written value is whole
   (16777217.0, -(2147483647.0), 1E9): that value in *w, the value a place
   that takes a whole value takes, not the value of its 24-bit Float
   (#c=16777217.0 was 16777218).  Pi (flt) and a literal without its
   decimal value (dset 0) are not */
static BOOL p5pointlit(const struct exprtyping_node *n, int64_t *w)
{
    int negs;
    const struct exprtyping_node *k = p5literal(n, &negs);

    if (!k || !k->point || k->flt || !k->dset || k->dnum % k->dden)
        return FALSE;
    *w = (negs & 1) ? -(k->dnum / k->dden) : k->dnum / k->dden;
    return TRUE;
}

/* the largest magnitude of a whole constant with a point read as its
   whole value beside a whole one (#1334; exprtyping.c DC_MAX), and of a
   lone one beyond the Long range where a whole value is needed (#1328) */
#define P5_WHOLEMAX (((int64_t)1 << 47) - 1)

static BOOL p5fits(int64_t v, UWORD t);

/* Fixed (#1328): the constant subtree n is a single literal with a point
   or an exponent (p5pointlit) whose written value is whole, beyond the
   Long range and of a magnitude up to 2^47-1 (1e10, 4294967297.0): that
   value in *w.  Where a whole value is needed (a Byte, Word or Long
   destination or typed parameter, a constant evaluation, the inline
   assembler, a shift or bit operand, a Data.l value) it is the low 32 bits
   of that value with the warning decwrap, as the calculation 1e10*1 (spec
   compiler/expression-types, "A whole number with a point beyond the Long
   range keeps the low 32 bits of its written value where a whole value is
   needed"; the user's decision of 2026-12-11, round issues-2026-12,
   question 1, option (b)).  The originals took the Float's conversion (and
   refuse a whole part from 8388608 on); beyond 2^47-1 the literal keeps
   the Float's reading (question 2, option (A)) */
static BOOL p5pointbig(const struct exprtyping_node *n, int64_t *w)
{
    return p5pointlit(n, w) && !p5fits(*w, T_LONG) && *w <= P5_WHOLEMAX && *w >= -P5_WHOLEMAX;
}

/* p5fits, p5qquick and p5qfloor are not inlined: gcc would copy their 64-bit
   arithmetic, a long sequence on the 68000, into every caller */
static __attribute__((noinline)) BOOL p5fits(int64_t v, UWORD t)
{
    switch (t) {
    case T_BYTE: return v >= -128 && v <= 127;
    case T_WORD:
    case T_QUICK: return v >= -32768 && v <= 32767;
    case T_LONG: return v >= INT32_MIN && v <= INT32_MAX;
    case T_FLOAT: return v >= -0xffffff && v <= 0xffffff;
    default: return FALSE;
    }
}

/* the fallback's routines: mathffp's, called here through
   MathBase, the routines the code of a Float operation calls */
static uint32_t p5spflt(int32_t v)
{
    return ffpcall(P5_SPFLT, (ULONG)v, 0, NULL);
}

static uint32_t p5spop(unsigned op, uint32_t a, uint32_t b)
{
    WORD lvo = op == ETO_ADD ? P5_SPADD : op == ETO_SUB ? P5_SPSUB : op == ETO_MUL ? P5_SPMUL : P5_SPDIV;

    return ffpcall(lvo, a, b, NULL);
}

static struct p5q p5qval(const struct exprtyping_node *n);
static BOOL p5q48(int64_t n, int64_t d, int64_t *m);

/* the type a constant is compared in exactly with a value of type x (a
   comparison of the pass's ETY_EXACT): a whole number in x where it fits
   (a Quick's range), else as a Long, beside a Quick one beyond the Long
   range as the 48.16 pair (take 0); a fraction as a Quick, one whose
   48.16 value is beyond 32 bits as the 48.16 pair */
static UWORD p5exactconst(const struct p5node *p, UWORD x)
{
    struct p5q v = p5qval(&p->t);

    x = p5norm(x);
    if (!v.ok)
        return T_LONG;
    if (v.d != 1) {
        int64_t m;

        /* Fixed (#1317): q<100000.5 compared the low 32 bits of the
           constant's 48.16 value (-31071.5) */
        if (!p5q48(v.n, v.d, &m) && (m < INT32_MIN || m > INT32_MAX))
            return 0;
        return T_QUICK;
    }
    if (x >= T_BYTE && x <= T_QUICK && p5fits(v.n, x))
        return x;
    /* Fixed (#1318): q<2147483648 compared the low 32 bits of the
       constant as a Long (-2147483648), as in the original, where the
       literal wraps when it is read.  Fixed (#1321): a decimal
       calculation beyond the Long range classed 48.16 (l<2147483647+1)
       beside a Byte, Word or Long too */
    if ((x == T_QUICK || p->t.cls == ET_QUICK) && !p5fits(v.n, T_LONG))
        return 0;
    return T_LONG;
}

static UWORD p5max(UWORD a, UWORD b)
{
    return a > b ? a : b;
}

/* the value v in the range of a Quick (-32768 .. 32767) */
static __attribute__((noinline)) BOOL p5qquick(struct p5q v)
{
    return v.ok && v.n >= -32768 * v.d && v.n <= 32767 * v.d;
}

static BOOL p5hasstr(const struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        switch (n->kind) {
        case ETN_VAR: return n->type == T_STRING;
        case ETN_CONST: return FALSE;
        case ETN_BIN:
            if (p5hasstr(n->r))
                return TRUE;
            break;
        default: break;
        }
    }
}

/* ------------------------------------------------ the folded constants */

static struct p5q p5qmake(int64_t n, int64_t d, BOOL ok)
{
    struct p5q r;
    int64_t a, b, t;

    r.ok = ok && d != 0 && n != INT64_MIN && d != INT64_MIN;
    r.n = 0;
    r.d = 1;
    if (!r.ok)
        return r;
    if (d < 0) {
        n = -n;
        d = -d;
    }
    a = n < 0 ? -n : n;
    b = d;
    while (b) {
        t = a % b;
        a = b;
        b = t;
    }
    if (!a)
        a = 1;
    r.n = n / a;
    r.d = d / a;
    return r;
}

static struct p5q p5qint(int64_t v)
{
    return p5qmake(v, 1, TRUE);
}

static __attribute__((noinline)) int64_t p5qfloor(struct p5q a)
{
    int64_t q = a.n / a.d;

    if (a.n % a.d && a.n < 0)
        q--;
    return q;
}

/* Fixed (#1316): the 48.16 value n*65536/d of n/d (d > 0), cut towards
   zero, in *m; TRUE: beyond int64_t.  Where d divides 65536 (a Quick-class
   value, an FFP value from 2^-16 on) it is n*(65536/d), without the
   product n*65536 that overflows from 2^47 on (2147483648.00002 is
   (2^47+1)/65536) */
static BOOL p5q48(int64_t n, int64_t d, int64_t *m)
{
    if (!(65536 % d))
        return exprarith_mulovf(n, 65536 / d, m) != 0;
    if (exprarith_mulovf(n, (int64_t)65536, m))
        return TRUE;
    *m /= d;
    return FALSE;
}

/* the value of the constant subtree n as the pass folds it: a classed
   tree (exprtyping_classify) by its classes, as its variable form
   computes it (exprtyping_constvalue; type-system-rework task 3.4); a
   literal under minus signs (a Case's value is read before the tree is
   classed) exactly.  A tree without classes has no other value: the
   classes refused it, and the pass refuses what they refuse (the decision
   of 2026-11-29, Q-A; exprtyping.c's const_value likewise) - p5qval is
   called on an operator only after exprtyping_classify has classed it */
static struct p5q p5qval(const struct exprtyping_node *n)
{
    stackcheck();
    if (exprtyping_foldcls(n)) {
        int64_t num, den;
        BOOL big = exprtyping_constvalue(n, &num, &den) != 0;

        return p5qmake(num, den, !big);
    }
    if (n->kind == ETN_CONST)
        return p5qmake(n->num, n->den, TRUE);
    if (n->kind == ETN_NEG) {
        struct p5q v = p5qval(n->l);

        if (!n->even)
            v.n = -v.n;             /* not INT64_MIN: p5qmake refuses it */
        return v;
    }
    return p5qmake(0, 1, FALSE);
}

static int p5cmpfall(const struct exprtyping_node *n, int32_t *c);

/* the value of the constant subtree n, not a lone literal, as its
   consumer takes it: a classed tree by its classes with the decimal value
   of each literal with a point in Float class (exprtyping_constvalue_dec;
   not known: also a literal without its decimal value or a Float-class
   division by 0), a comparison of a Float without an exact value by the
   fallback wherever it stands (p5cmpfall; Fixed (#1351): only one at the
   top had a value, -(U<1) was refused) */
static struct p5q p5qdec(const struct exprtyping_node *n)
{
    int64_t num, den;
    BOOL bad;

    if (!exprtyping_foldcls(n))
        return p5qval(n);
    bad = exprtyping_constvalue_dec(n, &num, &den, p5cmpfall) != 0;
    return p5qmake(num, den, !bad);
}

/* a Mod b of the FFP values a and b, b not 0, as the code of a Float Mod
   computes it (p5fmod: the floor Mod by the mantissas, its last step
   SPSub) */
static ULONG p5ffpmod(ULONG a, ULONG b)
{
    int e = (int)(a & 0x7f) - (int)(b & 0x7f), eb = (int)(b & 0x7f);
    ULONG mb = b >> 8, r = a >> 8;

    if (!a)
        return 0;
    if (e < 0)
        r = a & ~0x80UL;            /* |a| below |b| */
    else {
        if (r >= mb)
            r -= mb;
        while (e--) {
            r += r;
            if (r >= mb)
                r -= mb;
        }
        if (!r)
            return 0;
        while (!(r & 0x800000UL)) {
            r += r;
            if (--eb < 0)
                return 0;           /* an underflow */
        }
        r = (r << 8) | (ULONG)eb;
    }
    if ((a ^ b) & 0x80) {
        /* the signs differ: |b| - r, b's sign */
        r = p5spop(ETO_SUB, b & ~0x80UL, r);
        return r && (b & 0x80) ? r | 0x80 : r;
    }
    return (b & 0x80) ? r | 0x80 : r;
}

/* the FFP value of the constant subtree n of Float class whose decimal
   value is not known (the fallback): each of its
   operations + - * / Mod in FFP in the order of the classes through mathffp
   (p5spop), its minus signs SPNeg; a literal with a point or Pi its
   FFP value, an operand of whole or Quick class its class's value
   converted as the run-time conversion converts it (a whole value by
   SPFlt, a Quick's by exprarith_q48_ffp, #1359; one with a comparison of
   the fallback in it its value by p5qdec, #1351).  The left operands are
   a loop.  FALSE: not computed here (another operation, a divisor 0 in
   FFP, a value beyond those conversions) */
static BOOL p5ffpfall(const struct exprtyping_node *top, ULONG *f)
{
    struct exprtyping_node *n = (struct exprtyping_node *)top;
    ULONG a;
    uint32_t b;

    stackcheck();
    while (n->cls == ET_FLOAT && (n->kind == ETN_NEG || n->kind == ETN_BIN)) {
        n->l->up = n;
        n = n->l;
    }
    if (n->cls == ET_FLOAT) {
        if (n->kind != ETN_CONST)
            return FALSE;
        if (!n->point)
            internalerr();          /* not reached: the classifier gives no Float literal without a point */
        a = P5(n)->ffp;
    } else {
        struct p5q v = p5qval(n);
        int64_t m;

        if (!v.ok)
            v = p5qdec(n);          /* a comparison of the fallback in it (#1351) */
        if (!v.ok || !exprtyping_foldcls(n))
            return FALSE;
        if (n->cls == ET_QUICK) {
            /* Fixed (#1359): its 48.16 value converted as its variable
               form converts it (qutofl, q48tof: exprarith_q48_ffp), as
               p5encode converts a Quick-class fold; only a 16.16 value
               below 2^24 in magnitude was converted (SPFlt, then the
               division by 65536), one from 256 on refused */
            if ((65536 % v.d) || p5q48(v.n, v.d, &m))
                return FALSE;
            a = exprarith_q48_ffp(m);
        } else {
            if (v.d != 1 || !p5fits(v.n, T_LONG))
                return FALSE;
            a = p5spflt((int32_t)v.n);
        }
    }
    while (n != top) {
        n = n->up;
        if (n->kind == ETN_NEG) {
            if (!n->even)
                a = ffpcall(P5_SPNEG, a, 0, NULL);
            continue;
        }
        if ((n->op != ETO_ADD && n->op != ETO_SUB && n->op != ETO_MUL && n->op != ETO_DIV && n->op != ETO_MOD)
            || !p5ffpfall(n->r, &b) || ((n->op == ETO_DIV || n->op == ETO_MOD) && !(b >> 8)))
            return FALSE;
        a = n->op == ETO_MOD ? p5ffpmod(a, b) : p5spop(n->op, a, b);
    }
    *f = a;
    return TRUE;
}

/* the comparison n of two operands, one of Float class, whose value the
   classes do not know (the fallback): its operands' FFP
   values (p5ffpfall) compared as the code compares them (SPCmp, the left
   operand in d0, then the Scc of the operator); *c -1 or 0.  FALSE: no
   such comparison, or an operand not computed.  The fold asks it for a
   comparison wherever it stands (exprtyping_constvalue_dec) */
static int p5cmpfall(const struct exprtyping_node *n, int32_t *c)
{
    ULONG a, b;
    UWORD cc = 0;
    BOOL lt, z;

    if (n->kind != ETN_BIN || !exprtype_iscompare(n->op) || (n->l->cls != ET_FLOAT && n->r->cls != ET_FLOAT)
        || !p5ffpfall(n->l, &a) || !p5ffpfall(n->r, &b))
        return FALSE;
    ffpcall(P5_SPCMP, a, b, &cc);
    z = (cc & 4) != 0;
    lt = !(cc & 8) != !(cc & 2);    /* N ^ V */
    switch (n->op) {
    case ETO_EQ: break;
    case ETO_NE: z = !z; break;
    case ETO_LT: z = lt; break;
    case ETO_LE: z = z || lt; break;
    case ETO_GT: z = !z && !lt; break;
    default: z = !lt; break;
    }
    *c = z ? -1 : 0;
    return TRUE;
}

/* the folded constant p as its code writes it in the type E (bit: its
   whole part, rounded down; signext: a whole constant from 128 to 255,
   a literal or a fold, compared with a byte value, sign-extended, #978;
   P5F_SIGNEXTW: a whole constant from 32768 to 65535 compared with a
   word value, sign-extended, #1298); FALSE: not here.  A fold (not
   a lone literal) has the value of p5qdec: Fixed (#1292, #1293), a fold
   of Float class computed with its literals' decimal values, converted
   once (to a Float by exprarith_q_ffp; a fold of Quick class, a 48.16
   value, by exprarith_q48_ffp, the rule of compilerlib's q48tof that its
   variable form calls: Fixed (#1289)), a comparison of
   such operands without one by SPCmp wherever it stands (p5cmpfall
   through p5qdec, #1351); without one, a
   Float-class fold is computed in FFP (p5ffpfall), another fold takes its
   classes' value (p5qval).  A lone literal with a point the pass has no exact
   value for (p5ffpq) is its FFP value, as Pi; one whose written value is
   whole, in a Byte, Word or Long E (not bit), is that value (#1325,
   p5pointlit) */
static BOOL p5encode(struct p5node *p, UWORD E, BOOL bit, ULONG *enc)
{
    int negs;
    const struct exprtyping_node *k = p5literal(&p->t, &negs);
    struct p5q v = k ? p5qval(&p->t) : p5qdec(&p->t);
    int64_t x, m, w;

    if (k && !bit && E >= T_BYTE && E <= T_LONG && p5pointlit(&p->t, &w)) {
        /* Fixed (#1325): a lone literal with a point taken as a whole
           number is its written whole value (p5pointlit), not its Float's
           (16777217.0 was 16777218).  Fixed (#1328): beyond the Long range
           up to 2^47-1 the low 32 bits of that value (p5pointbig); beyond
           that: not here */
        if (!p5fits(w, T_LONG) && !p5pointbig(&p->t, &w))
            return FALSE;
        v = p5qint((int32_t)(uint32_t)(uint64_t)w);
    }
    if (!bit && E >= T_BYTE && E <= T_FLOAT
        && (k ? k->point && (k->flt || !v.ok) : !v.ok && p->t.cls == ET_FLOAT && p5ffpfall(&p->t, enc))) {
        /* Pi alone (its FFP number, with its minus signs), a
           literal with a point whose FFP value has no exact value in the
           pass (p5ffpq: -2.5E-12, 9E+18) likewise, and the fallback
           (the FFP fold): converted as the run-time
           conversion converts an FFP value */
        unsigned fl = 0;

        if (k)
            *enc = (negs & 1) ? P5(k)->ffp ^ 0x80 : P5(k)->ffp;
        if (E == T_QUICK)
            *enc = (ULONG)exprarith_ffp_quick(*enc, &fl);
        else if (E != T_FLOAT)
            *enc = (ULONG)exprarith_ffp_whole(*enc, E, &fl);
        if (E < T_LONG)
            *enc = (UWORD)*enc;
        return !(fl & EXA_OVF);
    }
    if (!v.ok && !k)
        v = p5qval(&p->t);          /* the classes' value of the FFP values */
    if (!v.ok && bit && p->t.cls == ET_QUICK)
        v = p5qint(0);              /* #1350: a bit operand or count whose 48.16 value has no exact value
                                       here (-2^47 of (0.5 LSL 47)+(0.5 LSL 47)): the low 32 bits of
                                       its whole part */
    if (!v.ok)
        return FALSE;
    if (bit)
        v = p5qint(p5qfloor(v));
    /* Fixed (#978): compared with a byte value (P5F_SIGNEXT), a whole
       constant from 128 to 255, a literal or a fold, is the byte it
       stands for in the type of the comparison (a Word, or a Long or Quick
       where the constant is written with a point) */
    if ((p->flags & P5F_SIGNEXT) && E >= T_BYTE && E <= T_QUICK && v.d == 1 && v.n >= 128 && v.n <= 255)
        v.n -= 256;
    /* Fixed (#1298): compared with a word value (P5F_SIGNEXTW), a whole
       constant from 32768 to 65535 is the word it stands for, in the type
       of the comparison (a Long: $9000 is $FFFF9000, as the word ext.l) */
    if ((p->flags & P5F_SIGNEXTW) && E >= T_BYTE && E <= T_QUICK && v.d == 1 && v.n >= 32768 && v.n <= 65535)
        v.n -= 65536;
    x = p5qfloor(v);
    if (exprtyping_foldcls(&p->t) && !bit && !k && E >= T_BYTE && E <= T_QUICK) {
        /* a classed constant subtree (type-system-rework task 3.4): its
           value converted as its class's value converts (spec delta
           compiler/expression-types, the conversion requirements): to a
           whole number a Float cut towards zero, else rounded down, the
           low bits kept; to a Quick a Float cut towards zero to 1/65536
           (the decision of 2026-11-30, "review 1's questions"), else
           rounded down, saturated (the left-shift wrap J and a + or - chain
           or minus sign of Quick class, H(a): wrapped) */
        if (E != T_QUICK) {
            if (p->t.cls == T_FLOAT)
                x = v.n / v.d;
            *enc = E == T_LONG ? (ULONG)x : (UWORD)x;
            return TRUE;
        }
        /* Fixed (#1324): where d divides 65536 the 48.16 value is exact,
           n*(65536/d) by p5q48, without the product n*65536 that
           overflowed from 2^47 on and was saturated before the wrap
           (32767.5*32767.5*32767.5+0.5 was -1) */
        if (!(65536 % v.d) ? p5q48(v.n, v.d, &m) : exprarith_mulovf(v.n, (int64_t)65536, &m))
            m = v.n < 0 ? INT64_MIN : INT64_MAX;
        else if (!(65536 % v.d))
            ;                       /* exact: nothing to cut or round */
        else if (p->t.cls == T_FLOAT)
            m /= v.d;
        else
            m = p5qfloor(p5qmake(m, v.d, TRUE));
        if ((p->t.exc & ETX_SHIFTWRAP)
            || (p->t.cls == ET_QUICK
                && (p->t.kind == ETN_NEG || (p->t.kind == ETN_BIN && (p->t.op == ETO_ADD || p->t.op == ETO_SUB)))))
            *enc = (ULONG)m;        /* J; H(a): a + or - chain or a minus sign wraps */
        else
            *enc = m > INT32_MAX ? 0x7fffffffUL : m < INT32_MIN ? 0x80000000UL : (ULONG)m;
        return TRUE;
    }
    switch (E) {
    case T_BYTE:
    case T_WORD:
        *enc = (UWORD)x;
        return TRUE;
    case T_LONG:
        *enc = (ULONG)x;
        return TRUE;
    case T_QUICK:
        if (v.d == 1) {
            *enc = (ULONG)((uint64_t)x << 16);
            return TRUE;
        }
        /* the magnitude's 16.16 value rounded down, negated (as a literal
           and its minus sign) */
        if (p5q48(v.n < 0 ? -v.n : v.n, v.d, &m))
            return FALSE;
        *enc = (ULONG)(v.n < 0 ? -m : m);
        return TRUE;
    case T_FLOAT: {
        unsigned fl = 0;

        if (k && k->point && !bit) {
            /* a literal: its FFP value, with its minus signs */
            *enc = P5(k)->ffp;
            if ((negs & 1) && *enc)
                *enc ^= 0x80;
            return TRUE;
        }
        /* Fixed (#1289): a Quick-class value as its 48.16 value (p5q48;
           exact where d divides 65536) converts at run time (q48tof), not
           rounded to the nearest */
        if (p->t.cls == ET_QUICK && !(65536 % v.d) && !p5q48(v.n, v.d, &m)) {
            *enc = exprarith_q48_ffp(m);
            return TRUE;
        }
        /* the exact value rounded once to the nearest Float */
        *enc = exprarith_q_ffp(v.n, v.d, &fl);
        return !(fl & EXA_OVF);
    }
    default: return FALSE;
    }
}

/* ------------------------------------------------------- the code */

static void p5w(UWORD w)
{
    if (!p5prep)
        pokewd(w);
}

static void p5l(ULONG l)
{
    if (!p5prep)
        pokel(l);
}

/* a register the pass's code needs */
static void p5reg(UWORD r)
{
    if (r > 7)
        regsout();                  /* #1185: no register beyond d7 */
}

/* jsr lvo(a6) of mathffp */
static void p5ffp(WORD lvo)
{
    p5w(0x4eae);
    p5w((UWORD)lvo);
}

/* the 48.16 pair D(r)/D(r+1) to a Long in D(r), rounded down: its bits
   16 to 47 */
static void p5floor48(UWORD r)
{
    if (p5prep)
        return;
    p5reg(r + 1);
    p5w(0x4840 | (r + 1));                  /* swap D(r+1) */
    p5w(0x4840 | r);                        /* swap D(r) */
    p5w(0x3000 | ((r + 1) << 9) | r);       /* move.w D(r),D(r+1) */
    p5w(0x2000 | (r << 9) | (r + 1));       /* move.l D(r+1),D(r) */
}

/* the 48.16 pair D(r)/D(r+1) to a Quick in D(r), saturated (task 4.2;
   compilerlib's q48sat inline, D(r+2) its scratch): the low 32 bits when
   the high 32 bits are their sign, else $7FFFFFFF for a positive and
   $80000000 for a negative value */
static void p5sat(UWORD r)
{
    UWORD t = r + 2;

    if (p5prep)
        return;
    p5reg(t);
    p5w(0x2000 | (t << 9) | r);             /* move.l D(r),Dt */
    p5w(0xd080 | (t << 9) | t);             /* add.l Dt,Dt */
    p5w(0x9180 | (t << 9) | t);             /* subx.l Dt,Dt: the sign of the low part */
    p5w(0xb080 | (t << 9) | (r + 1));       /* cmp.l D(r+1),Dt */
    p5w(0x670c);                            /* beq.s .done: it fits */
    p5w(0x2000 | (r << 9) | (r + 1));       /* move.l D(r+1),D(r) */
    p5w(0xd080 | (r << 9) | r);             /* add.l D(r),D(r) */
    p5w(0x9180 | (r << 9) | r);             /* subx.l D(r),D(r): -1 below, 0 above */
    p5w(0x4680 | r);                        /* not.l D(r) */
    p5w(0x0840 | r);                        /* bchg #31,D(r) */
    p5w(31);
}

/* the 48.16 pair D(r)/D(r+1) to a Float in D(r): compilerlib's q48tof
   (floatquicklib's qutofl rule, exprarith_q48_ffp).  Fixed (#1289): the
   inline mathffp sequence lost bit 0 of the 16.16 value and rounded
   twice */
static void p5q48tof(UWORD r)
{
    UWORD s = regat;

    if (p5prep) {
        tokuse(q48tof);
        return;
    }
    p5reg(r + 1);
    regat = r;
    domylib(q48tof);
    regat = s;
}

/* the value in D(regat) of type dt (a 48.16 pair when df is ETF_Q48) to
   the type to; left: D(regat+1) holds the right operand (convtypef) */
static void p5conv(UWORD dt, UWORD df, UWORD to, BOOL left)
{
    if (df == ETF_Q48) {
        if (to == T_QUICK)
            return;                 /* D(regat): its 16.16 value */
        if (to == T_FLOAT) {
            p5q48tof(regat);
            return;
        }
        p5floor48(regat);
        dt = T_LONG;
    }
    if (!to || dt == to || (p5norm(dt) == T_LONG && p5norm(to) == T_LONG))
        return;
    if (p5prep)
        convprep(dt, to);
    else if (left)
        convtypef(dt, to);
    else
        convtype(dt, to);
}

/* the narrow value of type t in dn as the 48.16 pair dn/dn+1 */
static void p5widen(UWORD n, UWORD t)
{
    t = p5norm(t);
    if (t == T_BYTE || t == T_WORD) {
        p5w(0x48c0 | n);                    /* ext.l dn */
        t = T_LONG;
    }
    p5w(0x2000 | ((n + 1) << 9) | n);       /* move.l dn,dn+1 */
    if (t == T_LONG) {
        p5w(0x4840 | (n + 1));              /* swap dn+1 */
        p5w(0x48c0 | (n + 1));              /* ext.l dn+1: the whole part's high word */
        p5w(0x4840 | n);                    /* swap dn */
        p5w(0x4240 | n);                    /* clr.w dn */
    } else {                                /* a Quick: the sign */
        p5w(0xd080 | ((n + 1) << 9) | (n + 1));     /* add.l dn+1,dn+1 */
        p5w(0x9180 | ((n + 1) << 9) | (n + 1));     /* subx.l dn+1,dn+1 */
    }
}

/* the registers p5callin saved (movem.l, d0 bit 0) */
static UWORD p5saved;
/* p5callin's next call leaves the narrow operands as they are (not
   widened to 48.16): the caller's code takes them so */
static BOOL p5nowide;

/* the moves of the registers src[i] to d0-d3 (src[i] > 7: d(i) gets no
   value), in parallel: a move whose destination no other move still
   reads first, a cycle by exg */
static void p5moves(UWORD *src)
{
    UWORD i, j, n;

    for (;;) {
        for (n = i = 0; i < 4; i++)
            if (src[i] <= 7 && src[i] != i)
                n++;
        if (!n)
            return;
        for (i = 0; i < 4; i++) {
            if (src[i] > 7 || src[i] == i)
                continue;
            for (j = 0; j < 4 && !(j != i && src[j] == i); j++)
                ;
            if (j == 4)
                break;
        }
        if (i < 4) {
            p5w(0x2000 | (i << 9) | src[i]);        /* move.l Ds,Di */
            src[i] = i;
            continue;
        }
        /* a cycle: Di and its source exchanged, the move reading Di reads
           the source now */
        for (i = 0; i < 4 && (src[i] > 7 || src[i] == i); i++)
            ;
        p5w(0xc140 | (src[i] << 9) | i);            /* exg Ds,Di */
        for (j = 0; j < 4; j++)
            if (j != i && src[j] == i)
                src[j] = src[i];
        src[i] = i;
    }
}

/* a 48.16 routine tok on a in D(r) (of type at, a pair when aw) and b in
   D(r+1+aw) (of type bt, a pair when bw): the registers below D(r) among
   d0-d3 saved, a in d0/d1 and b in d2/d3 (swap: the other way), each
   widened to 48.16; trap: a divisor 0 raises the CPU's division trap
   (a Quick Mod, as today); tok 0: the caller writes the operation
   (inline, in d0-d3) */
static void p5callin(UWORD tok, UWORD r, UWORD at, BOOL aw, UWORD bt, BOOL bw, BOOL swap, BOOL trap)
{
    UWORD q = r + 1 + aw, k = r < 4 ? r : 4, i, mask = 0, src[4];
    UWORD xr = swap ? q : r, yr = swap ? r : q, xt = swap ? bt : at, yt = swap ? at : bt;
    BOOL xw = swap ? bw : aw, yw = swap ? aw : bw;
    BOOL nowide = p5nowide;

    p5nowide = FALSE;
    if (p5prep) {
        if (tok)
            tokuse(tok);
        return;
    }
    p5reg(q + bw);
    p5reg(r + 1);
    for (i = 0; i < k; i++)
        mask |= 0x8000 >> i;                /* predecrement: d0 is bit 15 */
    if (mask) {
        p5w(0x48e7);                        /* movem.l d0-..,-(a7) */
        p5w(mask);
    }
    p5saved = 0;
    for (i = 0; i < k; i++)
        p5saved |= 1 << i;
    /* the operands to d0-d3 (they may lie there already) */
    src[0] = xr;
    src[1] = xw ? xr + 1 : 8;
    src[2] = yr;
    src[3] = yw ? yr + 1 : 8;
    p5moves(src);
    if (!xw && !nowide)
        p5widen(0, xt);
    if (!yw && !nowide)
        p5widen(2, yt);
    if (trap) {
        p5w(0x4a82);                        /* tst.l d2 */
        p5w(0x6602);                        /* bne.s +2 */
        p5w(0x85c2);                        /* divs.w d2,d2: the trap */
    }
    if (tok)
        tokejsr(tok);
}

/* the routine's result to D(r) (pair: d0/d1 to D(r)/D(r+1), else d0),
   the saved registers back */
static void p5callout(UWORD r, BOOL pair)
{
    if (p5prep)
        return;
    if (pair) {
        if (r == 1) {
            p5w(0x2401);                    /* move.l d1,d2 */
            p5w(0x2200);                    /* move.l d0,d1 */
        } else if (r >= 2) {
            p5w(0x2000 | (r << 9));         /* move.l d0,D(r) */
            p5w(0x2001 | ((r + 1) << 9));   /* move.l d1,D(r+1) */
        }
    } else if (r)
        p5w(0x2000 | (r << 9));
    if (p5saved) {
        p5w(0x4cdf);                        /* movem.l (a7)+,d0-.. */
        p5w(p5saved);
    }
}

/* the operands of an operation: the right one in D(q) to rto, the left
   one in D(r) to lto, the right one to D(r+1) */
static void p5operands(struct p5node *L, struct p5node *R, UWORD r, UWORD q, UWORD lto, UWORD rto)
{
    regat = q;
    p5conv(R->dt, R->df, rto, FALSE);
    regat = r;
    if (!(L->flags & P5F_CONVED))
        p5conv(L->dt, L->df, lto, TRUE);
    if (q != r + 1)
        p5w(0x2000 | ((r + 1) << 9) | q);   /* move.l D(q),D(r+1) */
    regat = r;
}

/* the operator op in type t by its handler; words: two values in the Word
   range (the whole-width rule: a Long / by #1179's inline DIVS.W) */
static void p5doop(unsigned op, UWORD t, BOOL words)
{
    if (p5prep)
        opprep(op, t, words);
    else
        doop(&operators[op], t, words);
}

/* a Mod in Float, exact: the floor Mod (#1197) a - b * floor(a / b) of the
   two FFP values (D(r) a, D(r+1) b, the result in D(r)); b 0: a, the
   dividend, as domodfloat (the decision of 2026-11-30, "division and Mod
   by a run-time 0 after review 1").  The remainder is found on the mantissas, not by a
   quotient in Float (which beyond the Long range SPFix saturated, and
   beyond 2^24 has no whole part of its own: 1e10 Mod 3 was about 3.56e9):
   with a = ma * 2^ea and b = mb * 2^eb (24-bit mantissas, the exponents of
   the FFP format), |a| below |b| when ea < eb, else |a| mod |b| =
   ((ma mod mb) * 2^(ea-eb) mod mb) * 2^eb, one doubling per step of the
   exponent difference (at most 127), normalized to FFP (an underflow 0).
   That remainder r of |a| has a's sign; when it is not 0 and the signs of
   a and b differ the floor Mod is |b| - r with b's sign (SPSub).  The value
   is the exact one of the operands' FFP values, as the fold of a constant
   Mod (exprtyping.c, cls_val) gives it.  The host test test_exprarith.cpp
   ("the exact Float Mod") runs the same steps against the exact value. */
static ULONG p5bra(UWORD op);
static void p5patch(ULONG at);

/* a branch with a word displacement to a later place (p5patchw) */
static ULONG p5braw(UWORD op)
{
    ULONG at = (pc + 1) & ~1UL;

    p5w(op);
    p5w(0);
    return at;
}

static void p5patchw(ULONG at)
{
    if (at + 4 <= libat && !nomemleft)
        W_(at + 2) = (UWORD)(pc - at - 2);
}

static void p5fmod(UWORD r)
{
    ULONG push, pull, bnz, anz, done1, small, zero1, zero2, sign, diff, d1, d2, d3, d4, d5;
    UWORD s = regat;

    if (p5prep) {
        tokuse(getffpbase);
        return;
    }
    regat = r;
    savereg(&push, &pull);
    regat = s;
    pokemovem(push);
    tokejsr(getffpbase);
    p5w(0x2f00 | (r + 1));                  /* move.l D(r+1),-(a7): b */
    p5w(0x2f00 | r);                        /* move.l D(r),-(a7): a */
    p5w(0x48e7);                            /* movem.l d2-d4,-(a7): a 12(a7), b 16(a7) */
    p5w(0x3800);
    p5w(0x202f);                            /* move.l 12(a7),d0: a */
    p5w(12);
    p5w(0x222f);                            /* move.l 16(a7),d1: b */
    p5w(16);
    bnz = p5bra(0x6600);                    /* bne.s .bnz */
    p5w(0x202f);                            /* b 0: move.l 12(a7),d0: a, the dividend (domodfloat's value) */
    p5w(12);
    done1 = p5braw(0x6000);                 /* bra.w .done */
    p5patch(bnz);
    p5w(0x4a80);                            /* .bnz: tst.l d0 */
    anz = p5braw(0x6700);                   /* beq.w .done: a 0, 0 */
    p5w(0x747f);                            /* moveq #127,d2 */
    p5w(0xc400);                            /* and.b d0,d2: ea */
    p5w(0x767f);                            /* moveq #127,d3 */
    p5w(0xc601);                            /* and.b d1,d3: eb */
    p5w(0x9443);                            /* sub.w d3,d2: ea - eb */
    small = p5bra(0x6b00);                  /* bmi.s .small: |a| below |b| */
    p5w(0x2601);                            /* move.l d1,d3 */
    p5w(0x4203);                            /* clr.b d3 */
    p5w(0xe08b);                            /* lsr.l #8,d3: mb */
    p5w(0x2800);                            /* move.l d0,d4 */
    p5w(0x4204);                            /* clr.b d4 */
    p5w(0xe08c);                            /* lsr.l #8,d4: ma */
    p5w(0xb883);                            /* cmp.l d3,d4 */
    p5w(0x6502);                            /* bcs.s */
    p5w(0x9883);                            /* sub.l d3,d4: ma mod mb */
    p5w(0x6008);                            /* bra.s .test */
    p5w(0xd884);                            /* .loop: add.l d4,d4 */
    p5w(0xb883);                            /* cmp.l d3,d4 */
    p5w(0x6502);                            /* bcs.s .test */
    p5w(0x9883);                            /* sub.l d3,d4 */
    p5w(0x51ca);                            /* .test: dbra d2,.loop */
    p5w(0xfff6);
    p5w(0x4a84);                            /* tst.l d4 */
    zero1 = p5bra(0x6700);                  /* beq.s .zero */
    p5w(0x747f);                            /* moveq #127,d2 */
    p5w(0xc401);                            /* and.b d1,d2: eb */
    p5w(0x0804);                            /* .norm: btst #23,d4 */
    p5w(23);
    p5w(0x6608);                            /* bne.s .normd */
    p5w(0xd884);                            /* add.l d4,d4 */
    p5w(0x5342);                            /* subq.w #1,d2 */
    zero2 = p5bra(0x6b00);                  /* bmi.s .zero: an underflow */
    p5w(0x60f2);                            /* bra.s .norm */
    p5w(0xe18c);                            /* .normd: lsl.l #8,d4 */
    p5w(0x8802);                            /* or.b d2,d4: r as FFP, positive */
    sign = p5bra(0x6000);                   /* bra.s .sign */
    p5patch(small);
    p5w(0x2800);                            /* .small: move.l d0,d4 */
    p5w(0x0204);                            /* andi.b #$7f,d4: |a| */
    p5w(0x007f);
    p5patch(sign);
    p5w(0x1400);                            /* .sign: move.b d0,d2 */
    p5w(0xb302);                            /* eor.b d1,d2 */
    diff = p5bra(0x6b00);                   /* bmi.s .diff: the signs differ */
    p5w(0x2004);                            /* move.l d4,d0 */
    p5w(0x4a01);                            /* tst.b d1 */
    d1 = p5bra(0x6a00);                     /* bpl.s .done */
    p5w(0x08c0);                            /* bset #7,d0: b's (and a's) sign */
    p5w(7);
    d2 = p5bra(0x6000);                     /* bra.s .done */
    p5patch(diff);
    p5w(0x2204);                            /* .diff: move.l d4,d1 */
    p5w(0x202f);                            /* move.l 16(a7),d0 */
    p5w(16);
    p5w(0x0880);                            /* bclr #7,d0: |b| */
    p5w(7);
    p5ffp(P5_SPSUB);                        /* |b| - r */
    p5w(0x4a80);                            /* tst.l d0 */
    d3 = p5bra(0x6700);                     /* beq.s .done */
    p5w(0x4a2f);                            /* tst.b 19(a7): b's sign */
    p5w(19);
    d4 = p5bra(0x6a00);                     /* bpl.s .done */
    p5w(0x08c0);                            /* bset #7,d0 */
    p5w(7);
    d5 = p5bra(0x6000);                     /* bra.s .done */
    p5patch(zero1);
    p5patch(zero2);
    p5w(0x7000);                            /* .zero: moveq #0,d0 */
    p5patchw(done1);
    p5patchw(anz);
    p5patch(d1);
    p5patch(d2);
    p5patch(d3);
    p5patch(d4);
    p5patch(d5);
    p5w(0x4cdf);                            /* .done: movem.l (a7)+,d2-d4 */
    p5w(0x001c);
    p5w(0x508f);                            /* addq.l #8,a7 */
    if (r)
        p5w(0x2000 | (r << 9));             /* move.l d0,D(r) */
    pokemovem(pull);
}

static int p5mixkind(const struct exprtyping_node *n);

/* the scratch registers of the inline 48.16 code at D(r) (p5fast): n
   registers other than D(r), D(r+1), from D(r+2) up, then below D(r);
   one below D(r) or beyond d5 kept on the stack around the code */
static UWORD p5scr[2], p5nscr;

static void p5scratch(UWORD r, UWORD n)
{
    UWORD k, i = 0;

    for (k = r + 2; k <= 7 && i < n; k++)
        p5scr[i++] = k;
    for (k = 0; k < r && i < n; k++)
        p5scr[i++] = k;
    p5nscr = n;
    for (k = 0; k < n; k++)
        if (p5scr[k] < r || p5scr[k] > 5)
            p5w(0x2f00 | p5scr[k]);             /* move.l Dk,-(a7) */
}

static void p5scratchend(UWORD r)
{
    UWORD k;

    for (k = p5nscr; k--;)
        if (p5scr[k] < r || p5scr[k] > 5)
            p5w(0x201f | (p5scr[k] << 9));      /* move.l (a7)+,Dk */
}

/* task 4.3 (decision "expr-tree-5 4.3: fast path for a Quick with a
   constant divisor/factor", "the Word fast path q*w"): a 48.16 operation
   of a 16.16 value A (in D(r)) whose value p5fastmark knows to be what
   q48div or q48mul gives, written inline:
   - P5F_NDIV, A / d (d whole, 2 <= |d| <= 65535, p->whole = |d|, p->ffp:
     d < 0): q48div's (|A| << 16) / (|d| << 16) = |A| / |d| rounded down by
     two DIVU, the sign applied, cut down (type-system-rework task 4.2:
     every cut of a 48.16 operation rounds down, spec "An operation with
     a Quick is computed in 48.16"); fits 16.16, the result in D(r) alone;
   - P5F_NMULF, A * X (X a constant's 16.16 value, |X| < 65536, in the
     other operand's register): q48mul's (|A| * |X|) >> 16 by two MULU,
     the sign applied; fits 16.16, in D(r) alone;
   - P5F_WMUL, A * w (w a Word, Byte or whole constant of the Word range,
     the low word of its register as the 48.16 code widens it): q48mul's
     |A| * |w| exactly (no fraction is cut) by two MULU, as 48.16 in
     D(r)/D(r+1), the sign applied in 64 bits.
   The host test test_exprarith.cpp ("fast paths") checks the same
   steps against exprarith_q48. */
/* a shift of D(a) by k (1..16) of the kind op (0xe080 asr.l, 0xe188
   lsl.l): by 8 and the rest */
static void p5shiftk(UWORD op, UWORD a, UWORD k)
{
    while (k > 8) {
        p5w(op | a);                            /* by 8 (the count 0) */
        k -= 8;
    }
    p5w(op | ((k & 7) << 9) | a);
}

static void p5fast(struct p5node *p, UWORD r)
{
    UWORD a = r, x = r + 1, t, u;

    if (p5prep)
        return;
    if (p->flags & (P5F_SHR | P5F_SHL | P5F_SHLSAT)) {
        /* package P4 (the user's decision of 2026-11-30, "the Quick
           packages after the situation analysis"): a power of two 2^k.
           A / 2^k and A * 2^-k cut down are floor(A / 2^k): asr.l #k.
           A * 2^k taken as its low 32 bits (a term of a chain, under a
           wanted Word or Byte): lsl.l #k.  At the top under a wanted Quick
           the product saturates (Q12): asl.l #k sets V exactly when the
           value leaves 32 bits, then $7FFFFFFF or $80000000 by A's sign
           (Dx, the constant's register, holds A) */
        UWORD k = (UWORD)p->whole;

        if (p->ffp & 1)
            p5w(0x2000 | (a << 9) | x);         /* move.l Dx,Da: A in Da */
        if (p->flags & P5F_SHR33) {
            /* P5b: the sum or difference of two 16.16 values just made
               in Da by add.l or sub.l (no code between: the constant's
               load is gone), V its overflow: then the true value has 33
               bits, bit 32 its sign, the other one than bit 31 (F9);
               halved by roxr.l with X the carry of add.l, for sub.l the
               borrow, whose bit is the other one (bchg) */
            ULONG ovf, done;

            ovf = p5bra(0x6900);                /* bvs.s .ovf */
            p5shiftk(0xe080, a, k);             /* asr.l #k,Da */
            done = p5bra(0x6000);               /* bra.s .done */
            p5patch(ovf);
            p5w(0xe290 | a);                    /* .ovf: roxr.l #1,Da */
            if (p->ffp & 2) {
                p5w(0x0840 | a);                /* bchg #31,Da */
                p5w(31);
            }
            if (k > 1)
                p5shiftk(0xe080, a, k - 1);     /* asr.l #k-1,Da */
            p5patch(done);
        } else if (p->flags & P5F_SHR)
            p5shiftk(0xe080, a, k);             /* asr.l #k,Da */
        else if (p->flags & P5F_SHL)
            p5shiftk(0xe188, a, k);             /* lsl.l #k,Da */
        else if (k == 1) {
            p5w(0xd080 | (a << 9) | a);         /* add.l Da,Da: X the sign */
            p5w(0x6808);                        /* bvc.s .done */
            p5w(0x9180 | (a << 9) | a);         /* subx.l Da,Da: -1 or 0 */
            p5w(0x4680 | a);                    /* not.l Da */
            p5w(0x0840 | a);                    /* bchg #31,Da */
            p5w(31);
        } else {
            p5w(0x2000 | (x << 9) | a);         /* move.l Da,Dx */
            p5shiftk(0xe180, a, k);             /* asl.l #k,Da */
            p5w(0x680a);                        /* bvc.s .done */
            p5w(0xd080 | (x << 9) | x);         /* add.l Dx,Dx: X A's sign */
            p5w(0x9180 | (a << 9) | a);         /* subx.l Da,Da */
            p5w(0x4680 | a);                    /* not.l Da */
            p5w(0x0840 | a);                    /* bchg #31,Da */
            p5w(31);
        }
        return;
    }
    if (p->flags & P5F_NDIV) {
        p5scratch(r, 1);
        t = p5scr[0];
        p5w(0x2000 | (x << 9) | a);             /* move.l Da,Dx: |A| in Dx */
        p5w(0x6a02);                            /* bpl.s */
        p5w(0x4480 | x);                        /* neg.l Dx */
        p5w(0x4840 | x);                        /* swap Dx */
        p5w(0x7000 | (t << 9));                 /* moveq #0,Dt */
        p5w(0x3000 | (t << 9) | x);             /* move.w Dx,Dt: the high word */
        p5w(0x80fc | (t << 9));                 /* divu.w #d,Dt */
        p5w((UWORD)p->whole);
        p5w(0x3000 | (x << 9) | t);             /* move.w Dt,Dx */
        p5w(0x4840 | x);                        /* swap Dx: q1, the low word */
        p5w(0x3000 | (t << 9) | x);             /* move.w Dx,Dt: the remainder and the low word */
        p5w(0x80fc | (t << 9));                 /* divu.w #d,Dt */
        p5w((UWORD)p->whole);
        p5w(0x3000 | (x << 9) | t);             /* move.w Dt,Dx: q1:q2 */
        /* cut down: a negative quotient with a remainder one 1/65536
           lower (#1221) */
        p5w(0x4a80 | a);                        /* tst.l Da */
        p5w(p->ffp ? 0x6b0a : 0x6a0a);          /* bmi.s / bpl.s: not negative */
        p5w(0x4840 | t);                        /* swap Dt */
        p5w(0x4a40 | t);                        /* tst.w Dt: the remainder */
        p5w(0x6702);                            /* beq.s */
        p5w(0x5280 | x);                        /* addq.l #1,Dx */
        p5w(0x4480 | x);                        /* neg.l Dx */
        p5scratchend(r);
        p5w(0x2000 | (a << 9) | x);             /* move.l Dx,Da */
        return;
    }
    if (p->ffp & 1)
        p5w(0xc140 | (a << 9) | x);             /* exg Da,Dx: A in Da */
    p5scratch(r, 2);
    t = p5scr[0];
    u = p5scr[1];
    if (p->flags & P5F_NMULF) {
        p5w(0x2000 | (u << 9) | a);             /* move.l Da,Du */
        p5w(0xb180 | (x << 9) | u);             /* eor.l Dx,Du: the sign */
        p5w(0x4a80 | a);                        /* tst.l Da */
        p5w(0x6a02);                            /* bpl.s */
        p5w(0x4480 | a);                        /* neg.l Da */
        p5w(0x4a80 | x);                        /* tst.l Dx */
        p5w(0x6a02);                            /* bpl.s */
        p5w(0x4480 | x);                        /* neg.l Dx: |X| < 65536 */
        p5w(0x3000 | (t << 9) | a);             /* move.w Da,Dt */
        p5w(0xc0c0 | (t << 9) | x);             /* mulu.w Dx,Dt: al * |X| */
        /* cut down: a negative product with cut bits one 1/65536 lower
           (#1221) */
        p5w(0x4840 | a);                        /* swap Da */
        p5w(0xc0c0 | (a << 9) | x);             /* mulu.w Dx,Da: ah * |X| */
        p5w(0x3000 | (x << 9) | t);             /* move.w Dt,Dx: the cut bits */
        p5w(0x4240 | t);                        /* clr.w Dt */
        p5w(0x4840 | t);                        /* swap Dt: >> 16 */
        p5w(0xd080 | (a << 9) | t);             /* add.l Dt,Da */
        p5w(0x4a80 | u);                        /* tst.l Du */
        p5w(0x6a08);                            /* bpl.s */
        p5w(0x4480 | a);                        /* neg.l Da */
        p5w(0x4a40 | x);                        /* tst.w Dx */
        p5w(0x6702);                            /* beq.s */
        p5w(0x5380 | a);                        /* subq.l #1,Da */
        p5scratchend(r);
        return;
    }
    /* P5F_WMUL */
    p5w(0x2000 | (u << 9) | a);                 /* move.l Da,Du */
    p5w(0x4840 | u);                            /* swap Du */
    p5w(0xb140 | (x << 9) | u);                 /* eor.w Dx,Du: the sign */
    p5w(0x4a80 | a);                            /* tst.l Da */
    p5w(0x6a02);                                /* bpl.s */
    p5w(0x4480 | a);                            /* neg.l Da */
    p5w(0x4a40 | x);                            /* tst.w Dx */
    p5w(0x6a02);                                /* bpl.s */
    p5w(0x4440 | x);                            /* neg.w Dx: |w| */
    p5w(0x2000 | (t << 9) | a);                 /* move.l Da,Dt */
    p5w(0x4840 | t);                            /* swap Dt */
    p5w(0xc0c0 | (t << 9) | x);                 /* mulu.w Dx,Dt: ah * |w| */
    p5w(0xc0c0 | (a << 9) | x);                 /* mulu.w Dx,Da: al * |w| */
    p5w(0x2000 | (x << 9) | t);                 /* move.l Dt,Dx */
    p5w(0x4240 | x);                            /* clr.w Dx */
    p5w(0x4840 | x);                            /* swap Dx: the high part */
    p5w(0x4840 | t);                            /* swap Dt */
    p5w(0x4240 | t);                            /* clr.w Dt: << 16 */
    p5w(0xd080 | (a << 9) | t);                 /* add.l Dt,Da: the low part */
    p5w(0x7000 | (t << 9));                     /* moveq #0,Dt */
    p5w(0xd180 | (x << 9) | t);                 /* addx.l Dt,Dx: the carry */
    p5w(0x4a40 | u);                            /* tst.w Du */
    p5w(0x6a04);                                /* bpl.s */
    p5w(0x4480 | a);                            /* neg.l Da */
    p5w(0x4080 | x);                            /* negx.l Dx */
    p5scratchend(r);
}

/* n is a * of a 16.16 value (not a constant) and a whole constant 2^k
   (k 1..15): P4's lsl.l where its low 32 bits are taken */
static BOOL p5pow2mul(const struct exprtyping_node *n)
{
    int i;

    for (i = 0; i < 2; i++) {
        const struct exprtyping_node *c = i ? n->l : n->r, *o = i ? n->r : n->l;
        struct p5q v;

        if (!p5const(c) || p5const(o) || p5mixkind(o) != 2)
            continue;
        v = p5qval(c);
        if (v.ok && v.d == 1 && v.n >= 2 && v.n <= 32768 && !(v.n & (v.n - 1)))
            return TRUE;
    }
    return FALSE;
}

/* the k of a power of two 2^k */
static int p5log2(int64_t v)
{
    int k = 0;

    while (v > 1) {
        v >>= 1;
        k++;
    }
    return k;
}

/* a 16.16 operand of p5fastmark: not a constant, held as a Quick */
static BOOL p5fastq(const struct p5node *k)
{
    return !p5const(&k->t) && p5mixkind(&k->t) == 2 && k->dt == T_QUICK && k->df == ETF_TYPE;
}

static void p5nopall(struct p5node *p, struct p5node *keep);

/* the fast paths of p5fast, decided when the operands are applied */
static void p5fastmark(struct p5node *p)
{
    struct p5node *L = P5(p->t.l), *R = P5(p->t.r), *Q, *O;
    struct p5q v;

    if (p->t.o.path != ETY_Q48)
        return;
    if (p->flags & P5F_SHR33) {
        p->flags |= P5F_SHR;        /* p5sum2pow: k in p->whole, the - in ffp */
        p5nopall(R, NULL);
        return;
    }
    if (p->t.op == ETO_DIV) {
        if (!p5fastq(L) || !p5const(&R->t) || R->df != ETF_TYPE
            || (R->dt != T_BYTE && R->dt != T_WORD && R->dt != T_LONG))
            return;
        v = p5qval(&R->t);
        if (!v.ok || v.d != 1 || v.n < -65535 || v.n > 65535 || (v.n > -2 && v.n < 2))
            return;
        if (v.n > 0 && !(v.n & (v.n - 1))) {
            /* P4: a power of two, asr.l */
            p->flags |= P5F_SHR;
            p->whole = (ULONG)p5log2(v.n);
            p->ffp = 0;
            p5nopall(R, NULL);
            return;
        }
        p->flags |= P5F_NDIV;
        p->whole = (ULONG)(v.n < 0 ? -v.n : v.n);
        p->ffp = v.n < 0;
        /* the divisor is an immediate of the DIVU: its load is dead */
        p5nopall(R, NULL);
        return;
    }
    if (p->t.op != ETO_MUL)
        return;
    if (p5fastq(L) && p5fastq(R)) {
        /* P3, P2: two Quicks, the product taken saturated or as its low
           32 bits */
        if (p->flags & (P5F_SATTOP | P5F_LOWTERM))
            p->flags |= P5F_QMUL;
        return;
    }
    if (p5fastq(L) && !p5fastq(R)) {
        Q = L;
        O = R;
    } else if (p5fastq(R) && !p5fastq(L)) {
        Q = R;
        O = L;
    } else
        return;
    if (O->df != ETF_TYPE)
        return;
    p->ffp = Q == R;                            /* the 16.16 value on the right */
    if (p5const(&O->t)) {
        v = p5qval(&O->t);
        if (!v.ok)
            return;
        /* P4: a power of two; 2^-k (k 1..16) read exactly as a Quick, 2^k
           (k 1..15) a whole constant: lsl.l where the low 32 bits are taken,
           asl.l saturated at the top under a wanted Quick (k up to 8),
           else the product's code below */
        if (v.n == 1 && v.d >= 2 && v.d <= 65536 && !(v.d & (v.d - 1)) && O->dt == T_QUICK) {
            p->flags |= P5F_SHR;
            p->whole = (ULONG)p5log2(v.d);
            p5nopall(O, NULL);
            return;
        }
        if (v.d == 1 && v.n >= 2 && v.n <= 32768 && !(v.n & (v.n - 1))
            && (O->dt == T_BYTE || O->dt == T_WORD || O->dt == T_LONG)
            && ((p->flags & P5F_LOWTERM) || ((p->flags & P5F_SATTOP) && v.n <= 256))) {
            p->flags |= (p->flags & P5F_LOWTERM) ? P5F_SHL : P5F_SHLSAT;
            p->whole = (ULONG)p5log2(v.n);
            p5nopall(O, NULL);
            return;
        }
        if (v.d == 1) {
            if (v.n >= -32768 && v.n <= 32767 && (O->dt == T_BYTE || O->dt == T_WORD || O->dt == T_LONG))
                p->flags |= P5F_WMUL;
            return;
        }
        /* below 1, its 16.16 value below 65536 whatever its rounding */
        if (O->dt == T_QUICK && (v.n < 0 ? -v.n : v.n) * 65536 < 65535 * v.d)
            p->flags |= P5F_NMULF;
        else if (O->dt == T_QUICK && (p->flags & (P5F_SATTOP | P5F_LOWTERM)))
            p->flags |= P5F_QMUL;   /* P3, P2: a constant with a fraction, 1 or more */
        return;
    }
    if (O->t.typed && O->t.fmt == ETF_TYPE && (O->t.t == ET_WORD || O->t.t == ET_BYTE)
        && (O->dt == T_WORD || O->dt == T_BYTE))
        p->flags |= P5F_WMUL;
}

/* a branch whose displacement p5patch writes when its target is known */
static ULONG p5bra(UWORD op)
{
    ULONG at = (pc + 1) & ~1UL;

    p5w(op);
    return at;
}

static void p5patch(ULONG at)
{
    if (at + 2 <= libat && !nomemleft)
        W_(at) = (UWORD)((W_(at) & 0xff00) | ((pc - at - 2) & 0xff));
}

/* task 4.3 (decision "expr-tree-5 4.3: a whole Quick divisor at run
   time"; the speed review, "the candidates and the rest", 2026-11-26):
   the 48.16 division of a by a 16.16 value b (in d2, its high word the
   whole part m) in p5callin's frame: when b is whole and not 0 (its low
   word 0), q48div's (|a| << 16) / (|m| << 16) is |a| / |m| rounded down
   (|m| <= 32768), one DIVU per 16-bit digit of |a| (each digit's
   quotient fits a word: the remainder above it is below |m|), a leading
   zero digit skipped (its quotient and remainder are 0), the sign of a
   eor b applied; a fraction or 0 calls the routine tok (its value for 0,
   its error check) on the operands widened to 48.16.  longa: a is a
   whole number of type at in d0 and b in d2, neither widened (p5callin's
   p5nowide; a Byte or Word extended to a Long first): |a| << 16 has the
   digits hi(|a|), lo(|a|) and 0; else a is a 48.16 value in d0/d1 (four
   digits) and b is widened in d2/d3.  The cut rounds down (#1221,
   p5divsign; tok is one of q48div, q48divq, q48divw, q48divb, which cut
   down too; type-system-rework task 4.2).  The host test test_exprarith.cpp ("a whole divisor at
   run time") runs the same steps against exprarith_q48 and
   exprarith_q48_down. */
/* the sign of a 48.16 quotient d1:d0 (its magnitude) applied when the
   long at (a7)+ (stack) or in d2 is negative, cut down (#1221): a
   remainder in d3's high word not 0 makes it one 1/65536 lower */
static void p5divsign(BOOL stack)
{
    p5w(stack ? 0x4a9f : 0x4a82);               /* tst.l (a7)+ / tst.l d2: the sign */
    p5w(0x6a10);                                /* bpl.s .done */
    p5w(0x4243);                                /* clr.w d3 */
    p5w(0x4a83);                                /* tst.l d3: the remainder */
    p5w(0x6706);                                /* beq.s */
    p5w(0x5280);                                /* addq.l #1,d0 */
    p5w(0x6402);                                /* bcc.s */
    p5w(0x5281);                                /* addq.l #1,d1 */
    p5w(0x4480);                                /* neg.l d0 */
    p5w(0x4081);                                /* negx.l d1 */
}

static void p5wholediv(UWORD tok, UWORD at, BOOL longa)
{
    ULONG frac, nul, done, high;

    if (longa && p5norm(at) != T_LONG)
        p5w(0x48c0);                            /* ext.l d0 */
    p5w(0x4a42);                                /* tst.w d2: a fraction */
    frac = p5bra(0x6600);                       /* bne.s .call */
    p5w(0x4a82);                                /* tst.l d2 */
    nul = p5bra(0x6700);                        /* beq.s .call */
    if (longa) {
        p5w(0x2200);                            /* move.l d0,d1 */
        p5w(0xb581);                            /* eor.l d2,d1: the sign */
        p5w(0x4a80);                            /* tst.l d0 */
        p5w(0x6a02);                            /* bpl.s */
        p5w(0x4480);                            /* neg.l d0: |a| */
        p5w(0x4842);                            /* swap d2 */
        p5w(0x4a42);                            /* tst.w d2 */
        p5w(0x6a02);                            /* bpl.s */
        p5w(0x4442);                            /* neg.w d2: |m| */
        p5w(0x7600);                            /* moveq #0,d3 */
        p5w(0x4840);                            /* swap d0 */
        p5w(0x3600);                            /* move.w d0,d3: 0:hi */
        p5w(0x6702);                            /* beq.s: 0 */
        p5w(0x86c2);                            /* divu.w d2,d3 */
        p5w(0x3003);                            /* move.w d3,d0 */
        p5w(0x4840);                            /* swap d0 */
        p5w(0x3600);                            /* move.w d0,d3: r:lo */
        p5w(0x86c2);                            /* divu.w d2,d3 */
        p5w(0x3003);                            /* move.w d3,d0: the whole quotient */
        p5w(0x4243);                            /* clr.w d3: r:0 */
        p5w(0x86c2);                            /* divu.w d2,d3: the fraction */
        p5w(0x2401);                            /* move.l d1,d2: the sign */
        p5w(0x7200);                            /* moveq #0,d1 */
        p5w(0x4840);                            /* swap d0 */
        p5w(0x3200);                            /* move.w d0,d1: the high word */
        p5w(0x3003);                            /* move.w d3,d0 */
        p5divsign(FALSE);
    } else {
        p5w(0x2601);                            /* move.l d1,d3 */
        p5w(0xb583);                            /* eor.l d2,d3: the sign */
        p5w(0x2f03);                            /* move.l d3,-(a7) */
        p5w(0x4a81);                            /* tst.l d1 */
        p5w(0x6a04);                            /* bpl.s */
        p5w(0x4480);                            /* neg.l d0 */
        p5w(0x4081);                            /* negx.l d1: |a| */
        p5w(0x4842);                            /* swap d2 */
        p5w(0x4a42);                            /* tst.w d2 */
        p5w(0x6a02);                            /* bpl.s */
        p5w(0x4442);                            /* neg.w d2: |m| */
        p5w(0x7600);                            /* moveq #0,d3 */
        p5w(0x4a81);                            /* tst.l d1 */
        high = p5bra(0x6700);                   /* beq.s .low: the high digits 0 */
        p5w(0x4841);                            /* swap d1 */
        p5w(0x3601);                            /* move.w d1,d3: 0:w3 */
        p5w(0x6702);                            /* beq.s: 0 */
        p5w(0x86c2);                            /* divu.w d2,d3 */
        p5w(0x3203);                            /* move.w d3,d1 */
        p5w(0x4841);                            /* swap d1 */
        p5w(0x3601);                            /* move.w d1,d3: r:w2 */
        p5w(0x86c2);                            /* divu.w d2,d3 */
        p5w(0x3203);                            /* move.w d3,d1 */
        p5patch(high);
        p5w(0x4840);                            /* .low: swap d0 */
        p5w(0x3600);                            /* move.w d0,d3: r:w1 */
        p5w(0x86c2);                            /* divu.w d2,d3 */
        p5w(0x3003);                            /* move.w d3,d0 */
        p5w(0x4840);                            /* swap d0 */
        p5w(0x3600);                            /* move.w d0,d3: r:w0 */
        p5w(0x86c2);                            /* divu.w d2,d3 */
        p5w(0x3003);                            /* move.w d3,d0 */
        p5divsign(TRUE);
    }
    done = p5bra(0x6000);                       /* bra.s .done */
    p5patch(frac);
    p5patch(nul);
    if (longa) {
        p5widen(0, T_LONG);                     /* .call: the operands as 48.16 */
        p5widen(2, T_QUICK);
    }
    tokejsr(tok);
    p5patch(done);
}

/* the follow-up of task 4.3 (decision "expr-tree-5 4.3 follow-up: a whole
   Quick divisor for Mod"; the speed review, 2026-11-26): q48mod's exact
   floor Mod of a and b, a - trunc(a / b) * b plus b when that is not 0
   and of the other sign (exprarith_q48's rule, #1197), for a whole b = m
   << 16 (m not 0, |m| <= 32768) is the remainder of |a|'s whole part by
   |m| with |a|'s fraction below it, a's sign applied, b added when that
   is not 0 and b's sign is not a's.  p5wholemod: a dividend a by a 16.16
   divisor b (d2) in p5callin's frame, b tested at run time: one DIVU per
   16-bit digit of the whole part (each digit's quotient fits a word), a
   leading zero digit skipped; a fraction or 0 calls the routine tok (its
   Mod by 0: the division trap, as a Quick Mod) on the operands
   widened to 48.16.  longa: a is a whole number of type at in d0 and b in
   d2, neither widened (p5nowide; a Byte or Word extended to a Long
   first): the whole part's digits hi(|a|), lo(|a|), no fraction; a's
   sign kept in the high word of d3 (DIVU reads its low word); else a is a
   48.16 value in d0/d1 (the whole part's three digits) and b is widened
   in d2/d3.  The result in d0/d1.  The host test test_exprarith.cpp ("Mod
   by a whole divisor") runs the same steps against exprarith_q48. */
static void p5wholemod(UWORD tok, UWORD at, BOOL longa)
{
    ULONG frac, nul, apos, rzero, rzero2, bneg, bpos, add, done, high = 0;
    static const UWORD lng[] = {
        0x2602,                 /* move.l d2,d3 */
        0x6a02,                 /* bpl.s */
        0x4483,                 /* neg.l d3: |m|:0 */
        0x2200,                 /* move.l d0,d1 */
        0x6a02,                 /* bpl.s */
        0x4481,                 /* neg.l d1: |a| */
        0x4840,                 /* swap d0 */
        0x3600,                 /* move.w d0,d3 */
        0x4843,                 /* swap d3: a's high word (its sign) : |m| */
        0x7000,                 /* moveq #0,d0 */
        0x4841,                 /* swap d1 */
        0x3001,                 /* move.w d1,d0: 0:hi */
        0x6702,                 /* beq.s: 0 */
        0x80c3,                 /* divu.w d3,d0 */
        0x4841,                 /* swap d1 */
        0x3001,                 /* move.w d1,d0: r:lo */
        0x80c3,                 /* divu.w d3,d0 */
        0x4240,                 /* clr.w d0: |a| Mod |b| */
        0x7200,                 /* moveq #0,d1 */
        0x4a83,                 /* tst.l d3: the sign of a */
    }, digits[] = {
        0x4841,                 /* swap d1 */
        0x3401,                 /* move.w d1,d2: 0:w2 */
        0x6702,                 /* beq.s: 0 */
        0x84c3,                 /* divu.w d3,d2 */
        0x4841,                 /* swap d1 */
        0x3401,                 /* move.w d1,d2: r:w1 */
        0x84c3,                 /* divu.w d3,d2 */
    }, low[] = {
        0x4840,                 /* .low: swap d0 */
        0x3400,                 /* move.w d0,d2: r:w0 */
        0x84c3,                 /* divu.w d3,d2 */
        0x4840,                 /* swap d0 */
        0x3400,                 /* move.w d0,d2: r:fraction, |a| Mod |b| */
        0x7200,                 /* moveq #0,d1 */
        0x2002,                 /* move.l d2,d0 */
        0x241f,                 /* move.l (a7)+,d2: b */
        0x4a9f,                 /* tst.l (a7)+: the sign of a */
    };
    UWORD i;

    if (longa && p5norm(at) != T_LONG)
        p5w(0x48c0);                            /* ext.l d0 */
    p5w(0x4a42);                                /* tst.w d2: a fraction */
    frac = p5bra(0x6600);                       /* bne.s .call */
    p5w(0x4a82);                                /* tst.l d2 */
    nul = p5bra(0x6700);                        /* beq.s .call */
    if (longa) {
        for (i = 0; i < sizeof lng / sizeof lng[0]; i++)
            p5w(lng[i]);
    } else {
        p5w(0x2f01);                            /* move.l d1,-(a7): the sign of a */
        p5w(0x6a04);                            /* bpl.s */
        p5w(0x4480);                            /* neg.l d0 */
        p5w(0x4081);                            /* negx.l d1: |a| */
        p5w(0x2602);                            /* move.l d2,d3 */
        p5w(0x6a02);                            /* bpl.s */
        p5w(0x4483);                            /* neg.l d3 */
        p5w(0x4843);                            /* swap d3: |m| */
        p5w(0x2f02);                            /* move.l d2,-(a7): b */
        p5w(0x7400);                            /* moveq #0,d2 */
        p5w(0x4a81);                            /* tst.l d1 */
        high = p5bra(0x6700);                   /* beq.s .low: the high digits 0 */
        for (i = 0; i < sizeof digits / sizeof digits[0]; i++)
            p5w(digits[i]);
        p5patch(high);
        for (i = 0; i < sizeof low / sizeof low[0]; i++)
            p5w(low[i]);
    }
    /* |a| Mod |b| in d0 (below 2^31), d1 0, b in d2, the CCR a's sign:
       the floor Mod (#1197), a's sign applied, b added when the remainder
       is not 0 and the signs differ */
    apos = p5bra(0x6a00);                       /* bpl.s .apos */
    p5w(0x4480);                                /* neg.l d0 */
    rzero = p5bra(0x6a00);                      /* bpl.s .done: 0 */
    p5w(0x72ff);                                /* moveq #-1,d1 */
    p5w(0x4a82);                                /* tst.l d2 */
    bneg = p5bra(0x6b00);                       /* bmi.s .done: b negative too */
    add = p5bra(0x6000);                        /* bra.s .add */
    p5patch(apos);
    p5w(0x4a82);                                /* .apos: tst.l d2 */
    bpos = p5bra(0x6a00);                       /* bpl.s .done: b positive too */
    p5w(0x4a80);                                /* tst.l d0 */
    rzero2 = p5bra(0x6700);                     /* beq.s .done: 0 */
    p5patch(add);
    p5w(0x7600);                                /* .add: moveq #0,d3 */
    p5w(0x4a82);                                /* tst.l d2 */
    p5w(0x6a02);                                /* bpl.s */
    p5w(0x76ff);                                /* moveq #-1,d3 */
    p5w(0xd082);                                /* add.l d2,d0 */
    p5w(0xd383);                                /* addx.l d3,d1: + b */
    done = p5bra(0x6000);                       /* bra.s .done */
    p5patch(frac);
    p5patch(nul);
    if (longa) {
        p5widen(0, T_LONG);                     /* .call: the operands as 48.16 */
        p5widen(2, T_QUICK);
    }
    tokejsr(tok);                               /* .call */
    p5patch(rzero);
    p5patch(bneg);
    p5patch(bpos);
    p5patch(rzero2);
    p5patch(done);
}

/* the Mod of two 16.16 values a in D(r) and b in D(r+1) (the exact floor
   Mod, p5bin; #1197) for a whole b as p5wholemod: one DIVU of |a|'s whole
   part (at most 32768) by |m|, a's sign applied, b added when the
   remainder is not 0 and b's sign is not a's; the result in D(r).  cst: b
   is the constant m << 16 (m not 0), no test, its sign known; else b is
   tested at run time: a fraction calls compilerlib's q16mod (the exact
   16.16 Mod, the speed review); a whole b with a >= 0 and b >= 0 takes
   the lane without signs (perf-fastpaths design decision 5: the whole
   part of a by DIVU, a's fraction under the remainder), the other signs
   the code below; b = 0 traps in the DIVU of either (no test before it,
   spec compiler/expression-types) */
static void p5qmod(UWORD r, BOOL cst, LONG m)
{
    UWORD a = r, b = r + 1, t, u;
    ULONG frac = 0, apos, rzero, bneg = 0, add = 0, bpos = 0, rzero2 = 0, done, lane = 0, gen1, gen2;

    if (!cst) {
        p5w(0x4a40 | b);                        /* tst.w Db: a fraction */
        frac = p5bra(0x6600);                   /* bne.s .call */
    }
    p5scratch(r, cst ? 1 : 2);
    t = p5scr[0];
    u = cst ? b : p5scr[1];
    if (!cst) {
        p5w(0x2000 | (t << 9) | a);             /* move.l Da,Dt */
        gen1 = p5bra(0x6b00);                   /* bmi.s .gen */
        p5w(0x4a80 | b);                        /* tst.l Db */
        gen2 = p5bra(0x6b00);                   /* bmi.s .gen */
        p5w(0x4240 | t);                        /* clr.w Dt */
        p5w(0x4840 | t);                        /* swap Dt: a's whole part */
        p5w(0x4840 | b);                        /* swap Db: m */
        p5w(0x80c0 | (t << 9) | b);             /* divu.w Db,Dt: m = 0 traps */
        p5w(0x3000 | (t << 9) | a);             /* move.w Da,Dt: the remainder, a's fraction */
        lane = p5bra(0x6000);                   /* bra.s .pos */
        p5patch(gen1);
        p5patch(gen2);
        p5w(0x2000 | (u << 9) | b);             /* .gen: move.l Db,Du */
        p5w(0x6a02);                            /* bpl.s */
        p5w(0x4480 | u);                        /* neg.l Du: |m|:0 */
    }
    p5w(0x2000 | (t << 9) | a);                 /* move.l Da,Dt */
    p5w(0x6a02);                                /* bpl.s */
    p5w(0x4480 | t);                            /* neg.l Dt: |a| */
    p5w(0x3000 | (u << 9) | t);                 /* move.w Dt,Du: the fraction */
    if (!cst)
        p5w(0x4840 | u);                        /* swap Du: |m| in the low word */
    p5w(0x4240 | t);                            /* clr.w Dt */
    p5w(0x4840 | t);                            /* swap Dt: the whole part */
    if (cst) {
        p5w(0x80fc | (t << 9));                 /* divu.w #|m|,Dt */
        p5w((UWORD)(m < 0 ? -m : m));
    } else {
        p5w(0x80c0 | (t << 9) | u);             /* divu.w Du,Dt */
        p5w(0x4840 | u);                        /* swap Du: the fraction */
    }
    p5w(0x3000 | (t << 9) | u);                 /* move.w Du,Dt: the remainder, the fraction */
    p5w(0x4a80 | a);                            /* tst.l Da */
    apos = p5bra(0x6a00);                       /* bpl.s .apos (b > 0: .pos) */
    p5w(0x4480 | t);                            /* neg.l Dt */
    rzero = p5bra(0x6a00);                      /* bpl.s .pos: 0 */
    if (cst && m < 0) {
        bneg = p5bra(0x6000);                   /* bra.s .pos: b negative too */
        p5patch(apos);
        p5w(0x4a80 | t);                        /* .apos: tst.l Dt */
        rzero2 = p5bra(0x6700);                 /* beq.s .pos: 0 */
    } else if (!cst) {
        p5w(0x4a80 | b);                        /* tst.l Db */
        bneg = p5bra(0x6b00);                   /* bmi.s .pos: b negative too */
        add = p5bra(0x6000);                    /* bra.s .add */
        p5patch(apos);
        p5w(0x4a80 | b);                        /* .apos: tst.l Db */
        bpos = p5bra(0x6a00);                   /* bpl.s .pos: b positive too */
        p5w(0x4a80 | t);                        /* tst.l Dt */
        rzero2 = p5bra(0x6700);                 /* beq.s .pos: 0 */
        p5patch(add);
    }
    if (cst) {
        p5w(0x0680 | t);                        /* .add: addi.l #b,Dt */
        p5l((ULONG)m << 16);
    } else
        p5w(0xd080 | (t << 9) | b);             /* .add: add.l Db,Dt */
    if (cst && m > 0)
        p5patch(apos);
    p5patch(rzero);
    if (bneg)
        p5patch(bneg);
    if (bpos)
        p5patch(bpos);
    if (rzero2)
        p5patch(rzero2);
    if (lane)
        p5patch(lane);
    p5w(0x2000 | (a << 9) | t);                 /* .pos: move.l Dt,Da */
    p5scratchend(r);
    if (cst)
        return;
    done = p5bra(0x6000);                       /* bra.s .done */
    p5patch(frac);
    domylibns(q16mod, q16modns);                /* .call: b with a fraction, not 0 */
    p5patch(done);
}

/* the divisor of a 16.16 Mod (p5qmod) that is a whole constant m, not 0,
   that 16.16 takes exactly */
static BOOL p5modconst(const struct p5node *R, LONG *m)
{
    struct p5q v;

    if (!p5const(&R->t) || R->df != ETF_TYPE
        || (R->dt != T_BYTE && R->dt != T_WORD && R->dt != T_LONG && R->dt != T_QUICK))
        return FALSE;
    v = p5qval(&R->t);
    if (!v.ok || v.d != 1 || v.n < -32768 || v.n > 32767 || !v.n)
        return FALSE;
    *m = (LONG)v.n;
    return TRUE;
}

/* a constant divisor of a Mod that p5modconst does not take: the
   routine without the run-time test */
static BOOL p5modfrac(const struct p5node *R)
{
    LONG m;

    return p5const(&R->t) && !p5modconst(R, &m);
}

/* perf-fastpaths design decision 3: a Quick Mod whose divisor R is a
   constant 2^k or -2^k (k 0..14, the range of p5modconst) or 2^-k or
   -2^-k (k 1..16): *m its 16.16 bits; a Mod of whole numbers is the
   build's (operate, modpow2right) */
static BOOL p5modpow2const(const struct p5node *R, LONG *m)
{
    struct p5q v;
    int64_t a;

    if (!p5const(&R->t) || R->df != ETF_TYPE)
        return FALSE;
    v = p5qval(&R->t);
    if (!v.ok || !v.n)
        return FALSE;
    if ((v.n == 1 || v.n == -1) && v.d >= 2 && v.d <= 65536 && !(v.d & (v.d - 1))) {
        *m = (LONG)(v.n * (65536 / v.d));       /* 2^-k: 65536 >> k */
        return TRUE;
    }
    a = v.n < 0 ? -v.n : v.n;
    if (v.d != 1 || (a & (a - 1)) || a > 16384)
        return FALSE;
    *m = (LONG)(v.n * 65536);
    return TRUE;
}

/* a Mod of whole numbers in the type t whose divisor R is a constant
   2^k or -2^k: *m its value, in the range modpow2right gives the build's
   Mod (perf-fastpaths design decision 3) */
static BOOL p5modpow2whole(const struct p5node *R, UWORD t, LONG *m)
{
    struct p5q v;
    int64_t a;
    WORD k = 0;

    if (!p5const(&R->t) || R->df != ETF_TYPE)
        return FALSE;
    v = p5qval(&R->t);
    if (!v.ok || v.d != 1 || !v.n || v.n < -((int64_t)1 << 30) || v.n > (int64_t)1 << 30)
        return FALSE;
    a = v.n < 0 ? -v.n : v.n;
    if (a & (a - 1))
        return FALSE;
    while (a > 1) {
        a >>= 1;
        k++;
    }
    return modpow2right(v.n < 0 ? (WORD)-(k + 1) : (WORD)(k + 1), t, m);
}

/* the Mod of D(r) by the constant m = 2^k or -2^k (p5modpow2const,
   modpow2right) in the type t: the floor Mod by a positive power of two
   is the low k bits of the two's-complement value, andi #|m|-1 (.w for a Byte or Word,
   whose value is the low word: its high word is no part of it, as after
   modlib's domodword); by a negative one the remainder of -a negated:
   neg, andi, neg.  The host test test_exprarith.cpp ("a Mod by a constant
   power of two") runs the same steps against the Mod. */
static void p5modpow2(UWORD r, UWORD t, LONG m)
{
    BOOL word = t == T_BYTE || t == T_WORD;
    ULONG mask = (ULONG)(m < 0 ? -m : m) - 1;

    if (m < 0)
        pokewd((word ? 0x4440 : 0x4480) | r);     /* neg.w / neg.l Dr */
    if (word) {
        pokewd(0x0240 | r);                        /* andi.w #|m|-1,Dr */
        pokewd((UWORD)mask);
    } else {
        pokewd(0x0280 | r);                        /* andi.l #|m|-1,Dr */
        pokewd((UWORD)(mask >> 16));
        pokewd((UWORD)mask);
    }
    if (m < 0)
        pokewd((word ? 0x4440 : 0x4480) | r);     /* neg.w / neg.l Dr */
}

/* #1285: a whole division in the
   type t (a Byte, Word or Long) whose divisor R is a constant 2^k, k from
   1 to the type's largest power (a Byte 2^6, a Word 2^14, a Long 2^30):
   *k */
static BOOL p5divpow2(const struct p5node *R, UWORD t, LONG *k)
{
    struct p5q v;
    int64_t a;
    LONG n = 0;

    if ((t != T_BYTE && t != T_WORD && t != T_LONG) || !p5const(&R->t) || R->df != ETF_TYPE)
        return FALSE;
    v = p5qval(&R->t);
    if (!v.ok || v.d != 1 || v.n < 2 || (v.n & (v.n - 1)))
        return FALSE;
    for (a = v.n; a > 1; a >>= 1)
        n++;
    if (n > (t == T_BYTE ? 6 : t == T_WORD ? 14 : 30))
        return FALSE;
    *k = n;
    return TRUE;
}

/* #1285: the divisor R of a Long division of a value of the Word range is
   a constant of the Word range other than 0, 1 and -1 (divs.w cannot
   overflow) */
static BOOL p5divwordconst(const struct p5node *R)
{
    struct p5q v;

    if (!p5const(&R->t) || R->df != ETF_TYPE)
        return FALSE;
    v = p5qval(&R->t);
    return v.ok && v.d == 1 && p5fits(v.n, T_WORD) && (v.n < -1 || v.n > 1);
}

/* the division of D(r) by the constant 2^k (p5divpow2) in the type t,
   truncated towards zero as DIVS.W and ldivlib divide: a negative
   dividend gets 2^k-1 added before the arithmetic shift by k
   (tst, bpl.s, addq/addi #2^k-1, asr #k; .w for a Byte or Word, whose
   value is the low word of the register, .l for a Long).  A shift by
   more than 8: asr #8 and the rest, a Long by 16 swap and ext.l; no
   scratch register.  The host test test_exprarith.cpp ("a whole division
   by a constant power of two") runs the same steps against the
   division. */
static void p5divshift(UWORD r, UWORD t, UWORD k)
{
    BOOL word = t != T_LONG;
    ULONG m = ((ULONG)1 << k) - 1;
    UWORD sz = word ? 0x0040 : 0x0080;

    pokewd(0x4a00 | sz | r);                                /* tst.w / tst.l Dr */
    pokewd(0x6a00 | (m <= 8 ? 2 : word ? 4 : 6));           /* bpl.s over the add */
    if (m <= 8)
        pokewd(0x5000 | sz | ((m & 7) << 9) | r);           /* addq #m,Dr */
    else {
        pokewd(0x0600 | sz | r);                            /* addi #m,Dr */
        if (!word)
            pokewd((UWORD)(m >> 16));
        pokewd((UWORD)m);
    }
    if (!word && k >= 16) {
        pokewd(0x4840 | r);                                 /* swap Dr */
        pokewd(0x48c0 | r);                                 /* ext.l Dr */
        k -= 16;
    }
    while (k) {
        UWORD n = k > 8 ? 8 : k;

        pokewd(0xe000 | sz | ((n & 7) << 9) | r);           /* asr #n,Dr */
        k -= n;
    }
}

/* the conversion of a left operand written at its end (p5convafter): the
   value in D(regat) from the type a->y to the type a->x */
static void p5lconvact(struct expract *a)
{
    p5conv(a->y, ETF_TYPE, (UWORD)a->x, FALSE);
}

/* W5: the conversion of the left
   operand L (in D(r)) to the type to as an action of its own after L's
   last action, before the right operand R's code; the operation
   converts it no more (P5F_CONVED, p5operands) */
static void p5convafter(struct p5node *L, struct p5node *R, UWORD r, UWORD to)
{
    struct expract *at = L->last, *a = exprtree_alloc(sizeof *a);

    memset(a, 0, sizeof *a);
    a->fn = p5lconvact;
    a->x = to;
    a->y = L->dt;
    a->ctx[0] = r;
    a->ctx[1] = at->ctx[1];
    a->ctx[2] = at->ctx[2];
    a->next = at->next;
    at->next = a;
    for (;; R = P5(R->t.l)) {       /* R and the first operands down its tree begin after it */
        if (R->prev == at)
            R->prev = a;
        if (R->t.kind == ETN_CONST || R->t.kind == ETN_VAR)
            break;
    }
    L->last = a;
    L->flags |= P5F_CONVED;
}

/* the operand p is a value of the Word range as the pass writes it: a
   Byte or Word value, a whole constant from -32768 to 32767 */
static BOOL p5wordval(const struct p5node *p)
{
    struct p5q v;

    if (p->df != ETF_TYPE)
        return FALSE;
    if (!p5const(&p->t))
        return p->dt == T_BYTE || p->dt == T_WORD;
    v = p5qval(&p->t);
    return v.ok && v.d == 1 && p5fits(v.n, T_WORD);
}

/* a whole number in one register (p5bin's type of an operand) */
static BOOL p5whole1(UWORD t)
{
    return t == T_LONG || t == T_WORD || t == T_BYTE;
}

/* the operator p in D(r) (its left operand, a pair when that is 48.16)
   and D(r+1+lwide) (its right operand), its result in D(r) (a pair for
   48.16); in prep mode the libraries its code calls are used */
/* No asm counterpart (type-system-rework task 4.4; exprtyping.c's
   frac_shift): the shift p of Quick class of the pass's own code (a whole
   shift is the build's handler, shpoke: Fixed (#1244)), its left operand
   in D(r) (a pair D(r)/D(r+1) when it is 48.16), its count in D(q): the
   48.16 pair shifted one bit per step (a 64-bit shift: lsl/roxl, asr/roxr, lsr/roxr) by the count
   modulo 64 in D(r+2), the left operand widened first (a Quick, or the
   Long of the shift exception as l << 16); the LSR of a Long (the shift
   exception) on the 16.16 bits when the Long is in the Quick range (its
   result extended to the pair), else in 48.16 (N1). */
static void p5shiftop(const struct p5node *p, UWORD r, UWORD q)
{
    const struct exprtyping_op *o = &p->t.o;
    struct p5node *L = P5(p->t.l), *R = P5(p->t.r);
    unsigned op = p->t.op;
    BOOL lw = L->df == ETF_Q48;
    UWORD n = r + 2, step;
    ULONG wide = 0, done = 0;

    p5reg(n);
    regat = q;
    p5conv(R->dt, R->df, o->ras, FALSE);
    regat = r;
    if (!lw)
        p5conv(L->dt, L->df, o->las, TRUE);
    if (p5prep)
        return;
    if (!lw)
        p5w(0x2000 | (n << 9) | q);                     /* move.l D(q),D(r+2): the count */
    p5w(0x0240 | n);                                    /* andi.w #63,D(r+2) */
    p5w(63);
    if (!lw && op == ETO_LSR) {
        /* the shift exception of a Long: in the Quick range on the 16.16
           bits */
        p5w(0x3000 | ((r + 1) << 9) | r);               /* move.w D(r),D(r+1) */
        p5w(0x48c0 | (r + 1));                          /* ext.l D(r+1) */
        p5w(0xb080 | ((r + 1) << 9) | r);               /* cmp.l D(r),D(r+1) */
        wide = p5bra(0x6600);                           /* bne.s .wide */
        p5w(0x4840 | r);                                /* swap D(r) */
        p5w(0x4240 | r);                                /* clr.w D(r): l << 16 */
        p5w(0xe0a8 | (n << 9) | r);                     /* lsr.l D(r+2),D(r) */
        p5w(0x2000 | ((r + 1) << 9) | r);               /* move.l D(r),D(r+1) */
        p5w(0xd080 | ((r + 1) << 9) | (r + 1));         /* add.l D(r+1),D(r+1) */
        p5w(0x9180 | ((r + 1) << 9) | (r + 1));         /* subx.l D(r+1),D(r+1): the sign */
        done = p5bra(0x6000);                           /* bra.s .done */
        p5patch(wide);                                  /* .wide: */
    }
    if (!lw)
        p5widen(r, o->las);
    p5w(0x6004);                                        /* bra.s .test */
    if (op == ETO_LSL || op == ETO_ASL) {
        p5w(0xe388 | r);                                /* .step: lsl.l #1,D(r) */
        step = 0xe390 | (r + 1);                        /* roxl.l #1,D(r+1) */
    } else {
        p5w((op == ETO_ASR ? 0xe280 : 0xe288) | (r + 1));   /* .step: asr.l / lsr.l #1,D(r+1) */
        step = 0xe290 | r;                              /* roxr.l #1,D(r) */
    }
    p5w(step);
    p5w(0x51c8 | n);                                    /* .test: dbra D(r+2),.step */
    p5w(0xfffa);
    if (done)
        p5patch(done);                                  /* .done: */
}

/* scc of the comparison op (signed), its register 0 */
static UWORD p5scc(unsigned op)
{
    switch (op) {
    case ETO_EQ: return 0x57c0;     /* seq */
    case ETO_NE: return 0x56c0;     /* sne */
    case ETO_LT: return 0x5dc0;     /* slt */
    case ETO_LE: return 0x5fc0;     /* sle */
    case ETO_GT: return 0x5ec0;     /* sgt */
    default: return 0x5cc0;         /* sge */
    }
}

static void p5bin(struct p5node *p, UWORD r)
{
    LONG k2;
    const struct exprtyping_op *o = &p->t.o;
    struct p5node *L = P5(p->t.l), *R = P5(p->t.r);
    UWORD q = r + 1 + (L->df == ETF_Q48), lt = p5norm(L->dt), rt = p5norm(R->dt), T;
    unsigned op = p->t.op;
    BOOL lw = L->df == ETF_Q48, rw = R->df == ETF_Q48;
    UWORD s = regat;

    switch (o->path) {
    case ETY_Q48: {
        UWORD tok;

        if (p->flags & (P5F_NDIV | P5F_NMULF | P5F_WMUL | P5F_SHR | P5F_SHL | P5F_SHLSAT)) {
            p5fast(p, r);
            break;
        }
        if (p->flags & P5F_QMUL) {
            /* packages P3 and P2: two 16.16 factors in one register each,
               compilerlib's qmx (the product saturated, at the top under a
               wanted Quick) or qmw (its low 32 bits) */
            tok = (p->flags & P5F_LOWTERM) ? qmw : qmx;
            p5operands(L, R, r, q, T_QUICK, T_QUICK);
            if (p5prep)
                tokuse(tok);
            else
                domylibns(tok, tok == qmw ? qmwns : qmxns);
            break;
        }
        switch (op) {
        case ETO_ADD:
        case ETO_SUB: tok = 0; break;   /* inline: q48add's, q48sub's code */
        case ETO_MUL: tok = q48mulf; break;
        case ETO_MOD: tok = q48mod; break;
        default:
            /* the quotient cut down (task 4.2); a divisor 0 gives the
               largest value of the wanted type with the dividend's sign
               (the decision of 2026-11-30, "division and Mod by a run-time
               0 after review 1", as Q4 of 2026-11-27): one routine per
               wanted type, no test of the divisor in the code */
            tok = p->want == T_BYTE ? q48divb : p->want == T_WORD ? q48divw : p->want == T_QUICK ? q48divq : q48div;
            break;
        }
        if ((op == ETO_DIV || (op == ETO_MOD && !p5modfrac(R))) && !rw && rt == T_QUICK) {
            /* a 16.16 divisor: whole at run time, the division or Mod
               inline (not a Mod by a constant with a fraction); a whole
               dividend not widened */
            BOOL longa = !lw && (lt == T_LONG || lt == T_WORD || lt == T_BYTE);

            if (p5prep) {
                p5callin(tok, r, lt, lw, rt, rw, FALSE, FALSE);
                break;
            }
            p5nowide = longa;
            p5callin(0, r, lt, lw, rt, rw, FALSE, FALSE);
            if (op == ETO_DIV)
                p5wholediv(tok, lt, longa);
            else
                p5wholemod(tok, lt, longa);
        } else if (op == ETO_MUL && !lw && !rw && ((p5whole1(lt) && rt == T_QUICK) || (lt == T_QUICK && p5whole1(rt)))) {
            /* a whole number times a 16.16 value (the speed review,
               candidate #8): compilerlib's q48mull on the two 32-bit
               values, not widened, the exact product q48mul gives */
            p5nowide = TRUE;
            p5callin(p5prep ? q48mull : 0, r, lt, lw, rt, rw, FALSE, FALSE);
            if (lt != T_QUICK && lt != T_LONG)
                p5w(0x48c0);                /* ext.l d0: a Word or Byte */
            if (rt != T_QUICK && rt != T_LONG)
                p5w(0x48c2);                /* ext.l d2 */
            if (!p5prep)
                tokejsr(q48mull);
        } else
            p5callin(tok, r, lt, lw, rt, rw, FALSE, FALSE);
        if (op == ETO_ADD) {
            p5w(0xd082);                    /* add.l d2,d0 */
            p5w(0xd383);                    /* addx.l d3,d1 */
        } else if (op == ETO_SUB) {
            p5w(0x9082);                    /* sub.l d2,d0 */
            p5w(0x9383);                    /* subx.l d3,d1 */
        }
        p5callout(r, TRUE);
        break;
    }
    case ETY_EXACT:
        if (o->lwide || o->rwide || lw || rw) {
            /* the difference of the two 48.16 values, its sign */
            BOOL swap = op == ETO_GT || op == ETO_LE;
            UWORD scc = op == ETO_EQ ? *mseq : op == ETO_NE ? *msne : op == ETO_LT || op == ETO_GT ? *mslt : *msge;

            p5callin(0, r, lt, lw, rt, rw, swap, FALSE);
            p5w(0x9082);                    /* sub.l d2,d0: q48sub's code */
            p5w(0x9383);                    /* subx.l d3,d1 */
            if (op == ETO_EQ || op == ETO_NE)
                p5w(0x8081);                /* or.l d1,d0 */
            else
                p5w(0x4a81);                /* tst.l d1 */
            p5w(scc);                       /* scc d0 */
            p5w(0x4880);                    /* ext.w d0 */
            if (!p5prep)
                condcmpmark(scc);           /* the flags of or.l / tst.l */
            p5callout(r, FALSE);
            break;
        }
        if ((lt == T_LONG && rt == T_QUICK) || (lt == T_QUICK && rt == T_LONG)) {
            p5operands(L, R, r, q, lt, rt);
            if (!p5prep)
                cmplq(&operators[op], lt);
            break;
        }
        T = lt == T_QUICK || rt == T_QUICK ? T_QUICK : p5max(lt, rt);
        p5operands(L, R, r, q, T, T);
        p5doop(op, T, FALSE);
        break;
    case P5Y_LOW:
        /* the low 32 bits of the 48.16 value: a whole operand as l << 16
           modulo 2^32, a 16.16 one as it is */
        p5operands(L, R, r, q, o->las, o->ras);
        if (op == ETO_MUL) {
            /* l * q modulo 2^32 (one operand whole, the 48.16 product of
               the two is exact): three MULU in D(r+2), D(r+3) */
            p5w(0x2000 | ((r + 2) << 9) | r);           /* move.l D(r),D(r+2) */
            p5w(0x4840 | (r + 2));                      /* swap D(r+2) */
            p5w(0xc0c0 | ((r + 2) << 9) | (r + 1));     /* mulu.w D(r+1),D(r+2): ah*bl */
            p5w(0x2000 | ((r + 3) << 9) | (r + 1));     /* move.l D(r+1),D(r+3) */
            p5w(0x4840 | (r + 3));                      /* swap D(r+3) */
            p5w(0xc0c0 | ((r + 3) << 9) | r);           /* mulu.w D(r),D(r+3): al*bh */
            p5w(0xd040 | ((r + 2) << 9) | (r + 3));     /* add.w D(r+3),D(r+2) */
            p5w(0x4840 | (r + 2));                      /* swap D(r+2) */
            p5w(0x4240 | (r + 2));                      /* clr.w D(r+2) */
            p5w(0xc0c0 | (r << 9) | (r + 1));           /* mulu.w D(r+1),D(r): al*bl */
            p5w(0xd080 | (r << 9) | (r + 2));           /* add.l D(r+2),D(r) */
            break;
        }
        if (o->ras == T_LONG) {
            p5w(0x4840 | (r + 1));                      /* swap D(r+1) */
            p5w(0x4240 | (r + 1));                      /* clr.w D(r+1) */
        }
        if (o->las == T_LONG) {
            p5w(0x4840 | r);                            /* swap D(r) */
            p5w(0x4240 | r);                            /* clr.w D(r) */
        }
        p5w((op == ETO_ADD ? 0xd080 : 0x9080) | (r << 9) | (r + 1));   /* add.l / sub.l D(r+1),D(r) */
        break;
    case P5Y_SUMV:
    case P5Y_CMPSUB:
        /* the two 16.16 values; the sum or difference and its overflow
           (svs, $FF or 0) in D(r+1), or only their comparison's flags */
        p5operands(L, R, r, q, T_QUICK, T_QUICK);
        if (o->path == P5Y_CMPSUB) {
            p5w(0xb080 | (r << 9) | (r + 1));           /* cmp.l D(r+1),D(r) */
            break;
        }
        p5w((op == ETO_ADD ? 0xd080 : 0x9080) | (r << 9) | (r + 1));   /* add.l / sub.l D(r+1),D(r) */
        p5w(0x59c0 | (r + 1));                          /* svs D(r+1) */
        break;
    case P5Y_CMP0:
        /* the flags of P5Y_CMPSUB's cmp.l: the signed condition is the
           exact comparison of the two values (F9) */
        if (!p5prep) {
            p5w(p5scc(op) | r);                         /* scc D(r) */
            p5w(0x4880 | r);                            /* ext.w D(r) */
        }
        break;
    case P5Y_CMPV: {
        /* the sum in D(r) (its overflow in D(r+1)) and a 16.16 value in
           D(q): without an overflow their cmp.l; with one the true sum is
           beyond the Quick range and its sign, the other one than the
           wrapped sum's, decides */
        ULONG ovf, done;

        regat = q;
        p5conv(R->dt, R->df, T_QUICK, FALSE);
        regat = r;
        if (p5prep)
            break;
        p5w(0x4a00 | (r + 1));                          /* tst.b D(r+1) */
        ovf = p5bra(0x6600);                            /* bne.s .ovf */
        p5w(0xb080 | (r << 9) | q);                     /* cmp.l D(q),D(r) */
        p5w(p5scc(op) | r);                             /* scc D(r) */
        done = p5bra(0x6000);                           /* bra.s .done */
        p5patch(ovf);
        p5w(0x4a80 | r);                                /* .ovf: tst.l D(r) */
        p5w((op == ETO_EQ ? 0x51c0 : op == ETO_NE ? 0x50c0 : op == ETO_GT || op == ETO_GE ? 0x5bc0 : 0x5ac0) | r);
        p5patch(done);
        p5w(0x4880 | r);                                /* .done: ext.w D(r) */
        break;
    }
    case ETY_SHIFT:
        p5shiftop(p, r, q);
        break;
    case ETY_MIXED: {
        struct exprtype_bin d;

        memset(&d, 0, sizeof d);
        d.path = ETP_MIXED;
        d.lq = o->lwide;
        d.rq = o->rwide;
        p5operands(L, R, r, q, o->lwide ? T_QUICK : T_LONG, o->rwide ? T_QUICK : T_LONG);
        if (p5prep) {
            if (op == ETO_MUL)
                tokuse(d.lq && d.rq ? qqmult : mixmult);
            else if (op == ETO_DIV)
                tokuse(d.rq && !d.lq ? lqdiv : longdiv);
        } else
            mixedop(&operators[op], &d);
        break;
    }
    default:
        T = o->path == ETY_Q16 ? T_QUICK : o->las;
        if (op == ETO_MOD && (p->dt == T_QUICK || p->dt == T_FLOAT)) {
            /* the exact Mod (an operand with a fraction) */
            LONG m;

            p5operands(L, R, r, q, p->dt, p->dt);
            if (p->dt == T_FLOAT)
                p5fmod(r);
            else if (p5modpow2const(R, &m)) {
                if (!p5prep)
                    p5modpow2(r, T_QUICK, m);   /* +-2^k, 2^-k: andi.l */
            } else if (p5modconst(R, &m)) {
                if (!p5prep)
                    p5qmod(r, TRUE, m);         /* a whole constant divisor */
            } else if (!p5prep && !p5const(&R->t))
                p5qmod(r, FALSE, 0);            /* whole at run time, else q16mod */
            else if (p5const(&R->t) && !p5qval(&R->t).n) {
                /* a constant 0: the trap */
                p5callin(q48mod, r, T_QUICK, FALSE, T_QUICK, FALSE, FALSE, TRUE);
                p5callout(r, FALSE);
            } else if (p5prep)
                tokuse(q16mod);
            else
                domylibns(q16mod, q16modns);    /* a constant with a fraction: not 0, no trap */
            break;
        }
        if (op == ETO_POW && o->las != o->ras) {
            p5operands(L, R, r, q, o->las, o->ras);
            regat = r + 1;
            p5conv(o->ras, ETF_TYPE, T_FLOAT, FALSE);
            regat = r;
            p5conv(o->las, ETF_TYPE, T_FLOAT, TRUE);
            if (p5prep)
                tokuse(mathq * 128 + 1);
            else
                domylib(mathq * 128 + 1);
            break;
        }
        if (op == ETO_MOD && o->path == ETY_PLAIN && L->df == ETF_TYPE && p5modpow2whole(R, T, &k2)) {
            /* W3: a whole Mod by
               +-2^k as operate writes it (modpow2right: the range of the
               type), andi on the left operand; the
               divisor is not loaded (decided at the preparation, before
               any code) */
            if (p5prep) {
                p5nopall(R, NULL);
                break;
            }
            regat = r;
            p5conv(L->dt, L->df, T, FALSE);
            p5modpow2(r, T, k2);
            break;
        }
        if (op == ETO_DIV && o->path == ETY_PLAIN && L->df == ETF_TYPE && p5divpow2(R, T, &k2)) {
            /* #1285: a whole / by 2^k as a shift, the divisor
               not loaded (decided at the preparation, as the Mod above) */
            if (p5prep) {
                p5nopall(R, NULL);
                break;
            }
            regat = r;
            p5conv(L->dt, L->df, T, FALSE);
            p5divshift(r, T, (UWORD)k2);
            break;
        }
        if (op == ETO_DIV && o->path == ETY_PLAIN && T == T_LONG
            && (o->fast || p5wordval(L)) && p5divwordconst(R)) {
            /* #1285: a value of the Word range by a constant of
               the Word range other than 0, 1 and -1 in a Long: divs.w,
               whose quotient always fits a Word (#1179's fall-back for
               -32768 / -1 not needed) */
            p5operands(L, R, r, q, T, o->ras);
            p5w(0x81c0 | (r << 9) | q);    /* divs.w D(q),D(r) */
            p5w(0x48c0 | r);                /* ext.l D(r) */
            break;
        }
        /* W5: the library conversion of the left
           operand to a Float (SPFlt, a Quick's routine) at the end of the
           left operand, where the build records cutact and contcode writes: no
           register to save around it (decided at the preparation) */
        if (p5prep && T == T_FLOAT && L->df == ETF_TYPE && L->dt >= T_BYTE && L->dt <= T_QUICK
            && !(L->flags & P5F_CONVED)) {
            regat = r;
            p5conv(L->dt, L->df, T, FALSE);     /* its libraries */
            p5convafter(L, R, r, T);
        }
        p5operands(L, R, r, q, T, o->path == ETY_Q16 ? T_QUICK : o->ras);
        /* W4: a * or / of two Word values in a later index
           (BNF_WORDS, the build's #1179) inline as the build writes it */
        p5doop(op, T,
               o->path == ETY_PLAIN
                   && (o->fast
                       || ((p->x->lflags & BNF_WORDS) && T == T_LONG && (op == ETO_MUL || op == ETO_DIV)
                           && p5wordval(L) && p5wordval(R))));
        break;
    }
    regat = s;
}

static void p5binopact(struct expract *a)
{
    p5bin(P5(a->x), regat);
}

static void p5nop(struct expract *a)
{
    (void)a;
}

/* a folded constant (a->x: its p5node) */
static void p5constact(struct expract *a)
{
    const struct p5node *p = P5(a->x);

    if (p->df == ETF_Q48) {
        /* a 48.16 value (#1220): the low 32 bits in Dn, the high ones in Dn+1 */
        p5reg(regat + 1);
        pokewd((UWORD)(regat << 9) | 0x203c);
        pokel(p->enc);
        pokewd((UWORD)((regat + 1) << 9) | 0x203c);
        pokel(p->enc2);
    } else if (p->dt < T_LONG) {
        pokewd((UWORD)(regat << 9) | 0x303c);   /* move.w #v,Dn */
        pokewd((UWORD)p->enc);
    } else {
        pokewd((UWORD)(regat << 9) | 0x203c);   /* move.l #v,Dn */
        pokel(p->enc);
    }
}

/* the run of minus signs on its operand (a->x: its p5node) */
static void p5neg(const struct p5node *p)
{
    const struct p5node *c = P5(p->t.l);
    UWORD k, t = c->dt;
    BOOL pair = p->df == ETF_Q48;

    if (p->flags & P5F_LOWNEG) {
        /* H(a): the low 32 bits of the operand as a Quick (a 48.16 pair:
           its low register), neg.l per sign */
        p5conv(c->dt, c->df, T_QUICK, FALSE);
        t = T_QUICK;
    } else if (pair && c->df != ETF_Q48) {
        /* the classes (task 4.2): a minus sign of Quick class in 48.16,
           its operand widened in place */
        p5reg(regat + 1);
        p5widen(regat, c->dt);
    } else if (p->t.wide) {
        /* the whole-width rule: one step wider than its operand */
        p5conv(c->dt, c->df, p->dt, FALSE);
        t = p->dt;
    }
    for (k = p->x->op; k; k--) {
        if (pair) {
            p5reg(regat + 1);
            p5w(0x4480 | regat);                /* neg.l D(r) */
            p5w(0x4080 | (regat + 1));          /* negx.l D(r+1) */
        } else if (t >= T_FLOAT) {
            if (p5prep)
                tokuse(getffpbase);
            else
                fdo2(P5_SPNEG);
        } else
            p5w((t >= T_LONG ? 0x4480 : 0x4440) | regat);    /* neg.l / neg.w */
    }
}

static void p5negact(struct expract *a)
{
    p5neg(P5(a->x));
}

/* Not of its operand in its type (a->p: its p5node) */
static void p5not(const struct p5node *p)
{
    const struct p5node *c = P5(p->t.l);
    UWORD t = p->dt;

    p5conv(c->dt, c->df, t, FALSE);
    p5w((t >= T_LONG ? 0x4680 : 0x4640) | regat);  /* not.l / not.w */
    if (!p5prep)
        quickwhole(t);              /* Fixed (#1209): Not of floor(q) */
}

static void p5notact(struct expract *a)
{
    p5not(a->p);
}

/* the actions of the node p's code, from its first one to its last */
#define P5ACTS(a, p) for ((a) = (p)->prev->next; (a); (a) = (a) == (p)->last ? NULL : (a)->next)

/* the right operand R of an operation whose left operand is a pair:
   computed one register higher.  Fixed (#1241): not the arguments of a
   library function or a procedure call in it, from its enter action up to
   its result: they start at regat 0 themselves (libfunction, afunction),
   only the call's save and its result move up */
static void p5shift(const struct p5node *R)
{
    struct expract *a;
    const void *call = NULL;        /* the call whose arguments are skipped */

    P5ACTS(a, R) {
        if (call) {
            if (a->p == call && (a->fn == libresult || a->fn == procresult))
                call = NULL;        /* the result into D(regat) */
            else
                continue;
        } else if (a->fn == libenter || a->fn == procenter)
            call = a->p;
        if (a->fn == spillact || ++a->ctx[0] > 7)
            regsout();              /* #1185 */
    }
}

static void p5nopall(struct p5node *p, struct p5node *keep)
{
    stackcheck();
    for (;;) {
        switch (p->t.kind) {
        case ETN_CONST:
            if (p != keep)
                p->act->fn = p5nop;
            return;
        case ETN_NEG:
        case ETN_NOT:
            p->act->fn = p5nop;
            break;
        case ETN_BIN:
            p->act->fn = p5nop;
            p5nopall(P5(p->t.r), keep);
            break;
        default: return;
        }
        p = P5(p->t.l);
    }
}

/* the folded constant p, a literal
   under its minus signs, as the value of the type want, read as cls says
   (a literal with a point: T_QUICK by its digits, T_FLOAT as its FFP
   value; exprarith_lit_conv); FALSE: no literal, or the value does not
   fit want (the conversion stays).  Fixed (#1325): a literal with a point
   whose written value is whole and fits a Long (p5pointlit) is that
   value under a Long, its low 16 or 8 bits under a Word or Byte, with no
   conversion left to run time (l.l=16777217.0 was 16777218, the Float's,
   and l.l=2147483647.0 -2147483648 or "OverFlow Error") */
static BOOL p5litconv(const struct p5node *p, UWORD cls, UWORD want, ULONG *v)
{
    const struct exprtyping_node *k;
    struct exprarith_lit l;
    uint32_t r;
    int negs;
    int64_t w;

    k = p5literal(&p->t, &negs);
    if (!k)
        return FALSE;
    if (want >= T_BYTE && want <= T_LONG && p5pointlit(&p->t, &w)) {
        /* Fixed (#1328): beyond the Long range up to 2^47-1 its low bits
           (p5pointbig) */
        if (!p5fits(w, T_LONG) && !p5pointbig(&p->t, &w))
            return FALSE;
        *v = want == T_LONG ? (ULONG)(uint64_t)w : (ULONG)(LONG)(int16_t)(UWORD)w;
        return TRUE;
    }
    if (!k->point && k->qset && cls == T_QUICK && want == T_FLOAT) {
        /* Fixed (#1328): a whole literal beyond the Long range classed
           48.16 (exprtyping's dc_root): the Float of its written value
           (f.f=3000000000 3E+9, not the Long's -1.294967E+9) */
        unsigned fl = 0;

        *v = exprarith_dec_ffp((uint64_t)(k->q / 65536), 0, 0, &fl);
        if ((negs & 1) && *v)
            *v |= 0x80;
        return TRUE;
    }
    l.point = k->point;
    l.quick = cls == T_QUICK;
    l.qset = k->qset;
    l.q = k->q;
    l.ffp = P5(k)->ffp;
    l.whole = P5(k)->whole;
    if (!exprarith_lit_conv(&l, negs & 1, want, &r))
        return FALSE;
    *v = r;
    return TRUE;
}

/* the folded constant p of the pass's type cls (not a literal: that is
   p5litconv's) as the value of the type want: the pass's own value in
   cls, converted as the run-time conversion converts it (a Float by its
   FFP value cut towards zero, to a Quick to 1/65536; a Quick rounded
   down; a whole number to a Quick), a subtree of Float class by its
   exact value cut once (p5encode); FALSE where the
   conversion is none of these or the value does not fit want (by its
   FFP value).  Fixed (#1326): a subtree of Float class whose exact value
   is whole and fits a Long goes to a Word or Byte as that value's low
   bits, whatever its FFP value */
static BOOL p5constconv(struct p5node *p, UWORD cls, UWORD want, ULONG *v)
{
    ULONG enc;
    unsigned fl = 0;
    int32_t r;
    BOOL ok = p5encode(p, cls, FALSE, &enc);

    if (!ok)
        return FALSE;
    switch (cls) {
    case T_FLOAT:
        if (want == T_QUICK)
            r = exprarith_ffp_quick(enc, &fl);
        else if (want <= T_LONG)
            r = exprarith_ffp_whole(enc, want, &fl);
        else
            return FALSE;
        if (p->t.cls == ET_FLOAT && (want == T_WORD || want == T_BYTE)) {
            /* Fixed (#1326): a fold whose exact value is whole and fits a
               Long is that value's low 16 or 8 bits, not its Float's
               (w.w=16777217.0+0 was 2: the Float 16777218 does not fit a
               Word, so the conversion was left to run time) */
            struct p5q q = p5qdec(&p->t);

            if (q.ok && q.d == 1 && p5fits(q.n, T_LONG) && p5encode(p, want, FALSE, &enc)) {
                *v = (ULONG)(LONG)(int16_t)enc;
                return TRUE;
            }
        }
        if (!(fl & EXA_OVF) && p->t.cls == ET_FLOAT && p5encode(p, want, FALSE, &enc))
            r = want >= T_LONG ? (int32_t)enc : (int16_t)enc;
        break;
    case T_QUICK:
        if (want > T_LONG)
            return FALSE;
        r = exprarith_q16_floor((int32_t)enc, want, &fl);
        break;
    case T_BYTE:
    case T_WORD:
    case T_LONG:
        if (want != T_QUICK)
            return FALSE;
        r = exprarith_whole_q16(cls < T_LONG ? (int16_t)enc : (int32_t)enc, &fl);
        /* beyond the Quick range the
           conversion (swap ; clr.w) wraps where it has no overflow check
           (overchk: runtime error checking with overflow checking) */
        if (!((debugga >> 8) && (b2opts.ovfcheck & B2OPT_ON)))
            fl &= ~EXA_OVF;
        break;
    default: return FALSE;
    }
    if (fl & EXA_OVF)
        return FALSE;
    *v = (ULONG)r;
    return TRUE;
}

/* the folded constant p written as the value enc of the type t: by its
   first constant, the others' code none */
static void p5constset(struct p5node *p, ULONG enc, UWORD t)
{
    struct p5node *k = p;
    struct expract *a;

    p->enc = enc;
    p->dt = (UBYTE)t;
    p->df = ETF_TYPE;
    p->cset = TRUE;
    while (k->t.kind != ETN_CONST)
        k = P5(k->t.l);             /* the first constant writes the value */
    p5nopall(p, k);
    k->act->fn = p5constact;
    k->act->x = (ULONG)p;
    /* getelement's spill of a constant after the first one (the spill of
       the first one, at d7, lies around the subtree's code) */
    P5ACTS(a, p) {
        if (a->fn == spillact)
            a->fn = p5nop;
    }
}

/* the value of the divisor n where the types cannot change it:
   whole constants under + - *, the bit operators AND OR EOR, Not, minus signs and comparisons, every value within -128..127 (no type
   the classes give wraps or cuts it), at most *left nodes (a bound of the
   recursion).  FALSE: another divisor, decided at the end of the
   expression (p5divcheck) */
static BOOL p5divearly(const struct exprtyping_node *n, int *left, WORD *v)
{
    /* a comparison's truth by the sign of a-b (bit 0 below, 1 equal, 2
       above), ETO_EQ to ETO_GE */
    static const UBYTE cmp[] = { 2, 5, 1, 3, 4, 6 };
    WORD a, b = 0;

    stackcheck();
    if (--*left < 0)
        return FALSE;
    if (n->kind == ETN_CONST) {
        /* a whole constant's num is its Long (p5elemdone) */
        a = (WORD)(LONG)n->num;
        if (n->point || a != (LONG)n->num)
            return FALSE;
    } else {
        if ((n->kind != ETN_NEG && n->kind != ETN_NOT && n->kind != ETN_BIN) || !p5divearly(n->l, left, &a)
            || (n->kind == ETN_BIN && !p5divearly(n->r, left, &b)))
            return FALSE;
        if (n->kind == ETN_NEG)
            a = n->even ? a : -a;
        else if (n->kind == ETN_NOT)
            a = ~a;
        else if (exprtype_iscompare(n->op))
            a = -((cmp[n->op - ETO_EQ] >> ((a > b) - (a < b) + 1)) & 1);
        else
            switch (n->op) {
            case ETO_ADD: a += b; break;
            case ETO_SUB: a -= b; break;
            case ETO_MUL: a *= b; break;
            case ETO_AND:
            case ETO_AMP: a &= b; break;
            case ETO_OR:
            case ETO_BAR: a |= b; break;
            case ETO_EOR: a ^= b; break;
            default: return FALSE;
            }
    }
    *v = a;
    return (UWORD)(a + 128) <= 255;
}

/* "Division by Zero" of a / or Mod of two constants (BNF_FOLD; Fixed
   #1044), when the operator n is built (binopbuild, before what is read
   after it, where the original folded it), where its divisor's value
   cannot depend on the types (p5divearly); every
   other divisor is decided at the end of the expression (p5divcheck).
   Nothing is written or run */
static void p5divzero(const struct exprnode *n, const struct exprtype_bin *d)
{
    struct p5node *R;
    int left = P5DEPTH;
    WORD v;

    if ((n->op != ETO_DIV && n->op != ETO_MOD) || d->handler < T_BYTE || d->handler > T_FLOAT
        || (d->path != ETP_PLAIN && d->path != ETP_MIXED) || !p5nm || p5mk[p5nm - 1].bad
        || p5sp < p5mk[p5nm - 1].sp + 2)
        return;
    R = p5stk[p5sp - 1];
    if (p5divearly(&R->t, &left, &v) && !v)
        divzeroerr();
}

/* "Division by Zero" at the end of the expression (the user's
   answer of 2026-12-07, "a divisor the fold computes as 0 is an error,
   unless the type supports +/-INF": FFP has none), before any code is
   written: a / or Mod of two constants in the tree n whose divisor the
   fold computes as 0 in the division's class (exprtyping_divzero, the
   literals' decimal values: `x.f=1/(0.1*3*10-3)` too, which is
   3.0000002-3 in FFP; a comparison without an exact value in it by SPCmp,
   p5cmpfall, wherever it stands, #1351), a divisor of Float class
   without an exact value by its FFP value of the fallback (p5ffpfall).
   In a tree the classes do not type (cls
   FALSE: p5end's first branch, a string in it) each such / or Mod is
   typed by the classes as an evaluation of its own.  The left operands
   are a loop */
static void p5divcheck(const struct exprtyping_node *n, BOOL cls)
{
    unsigned warn;
    ULONG f;
    int z;

    stackcheck();
    for (;;) {
        switch (n->kind) {
        case ETN_BIN:
            if ((n->op == ETO_DIV || n->op == ETO_MOD) && p5const(n)) {
                if (cls ? !exprtyping_foldcls(n) : exprtyping_classify((struct exprtyping_node *)n, ET_NONE, &warn))
                    z = 0;          /* not typed (not reached) */
                else if ((z = exprtyping_divzero(n, p5cmpfall)) < 0)
                    z = n->r->cls == ET_FLOAT && p5ffpfall(n->r, &f) && !(f >> 8);
                if (z)
                    divzeroerr();
            }
            p5divcheck(n->r, cls);
            break;
        case ETN_NEG:
        case ETN_NOT: break;
        default: return;
        }
        n = n->l;
    }
}

/* the value of a constant evaluation
   (cfetchmode: evalconst2; constmode: an operand of the inline assembler)
   as the Long its code would have left, where the root of its tree is
   one constant of a whole type: the pass's value (p5constset; classed:
   the tree the pass refuses typed by the classes, p5end) or a lone
   constant's leaf, widened as the code at its end widens it (ext.w,
   ext.l); constknown FALSE otherwise (evalunit then refuses it: "Illegal
   Constant Expression").  Fixed (#1297): a value with a fraction
   (#c=1.9, #c=Pi, #c=1.5 LSR 1) is refused, as the original refuses it;
   only a whole value is taken (the user's decision of 2026-12-08),
   also one reached through a point
   (#c=2.0, #c=1.5 LSL 1).  Fixed (#1325): a lone literal with a point
   whose written value is whole (p5pointlit) is that value, and "Numeric
   Over Flow" beyond the Long range by that value (#c=16777217.0 was
   16777218, #c=2147483646.0 "Numeric Over Flow", #c=-2147483649.0
   -2147483648: their Floats') */
BOOL constknown = FALSE;
ULONG constvalue;

/* the constant evaluation root, whose value is v in the type t, has a
   whole value: the pass's value of the constant with the written decimal
   value of each literal with a point (p5qdec) where it has one, else v (a
   Quick its 16.16 bits, a Float its FFP number; the pass may have
   converted the value to the wanted Long already, so its value comes
   first).  Fixed (#1319): a literal with a point whose FFP number is
   whole but whose value is not (#c=100000000.5, #c=-2147483648.5, both
   whole in 24 bits) is refused; the FFP value (p5qval) took them */
static BOOL p5constwhole(const struct p5node *root, UWORD t, ULONG v)
{
    LONG e = (LONG)(v & 0x7f) - 64;
    ULONG m = v >> 8;

    if (p5const(&root->t)) {
        struct p5q q = p5qdec(&root->t);

        if (q.ok)
            return q.d == 1;
    }
    if (t == T_QUICK)
        return !(v & 0xffff);
    if (t != T_FLOAT || !m || e >= 24)
        return TRUE;
    return e > 0 && !(m & ((1UL << (24 - e)) - 1));
}

/* the value the code of root leaves in D(regat), where root is one
   constant: written by the pass (p5constset) or a lone constant's leaf
   (constemit); returns its type, 0 for no constant */
static UWORD p5constcode(const struct p5node *root, ULONG *v)
{
    const struct exprnode *x = root->x;

    if (root->cset && root->df == ETF_TYPE) {
        *v = root->enc;
        return root->dt;
    }
    if (root->t.kind == ETN_CONST && !root->cset && !(x->lflags & ELF_SIGNEXT)) {
        *v = (x->lflags & ELF_FFP) ? x->aux : x->value;
        return p5leaft(root);
    }
    return 0;
}

UWORD evalctype;
ULONG evalcvalue;

/* the constant evaluated for a value of type t (evalctype): the value its
   code gives, a Byte or a Word sign-extended, in *v; the code can be taken
   back.  FALSE: no constant, or its conversion to t is computed at run time.
   With overflow checking that is so for every whole number of another
   type: overchk's call cannot be taken back. */
BOOL evalconstas(UWORD t, ULONG *v)
{
    UWORD ct = evalctype;

    if (!ct || (ct != t && (ct > T_LONG || t > T_LONG
                            || ((debugga >> 8) && (b2opts.ovfcheck & B2OPT_ON)))))
        return FALSE;
    *v = evalcvalue;
    if (ct < T_LONG || t < T_LONG)
        *v = (ULONG)(LONG)(WORD)*v;
    return TRUE;
}

static void p5constresult(struct p5node *root, BOOL ok, BOOL classed)
{
    UWORD t = 0;
    ULONG v = 0;
    int64_t w;
    BOOL lit = p5pointlit(&root->t, &w);

    constknown = FALSE;
    if (ok && (t = p5constcode(root, &v)) != 0)
        ;
    else if (classed && !root->cset && root->t.kind != ETN_CONST && p5const(&root->t)) {
        /* a tree the pass refuses that the classes type (an operand of the
           assembler): its value in its class (p5encode), as
           the pass would write it */
        t = root->t.cls;
        if (!p5encode(root, t, FALSE, &v))
            return;
    }
    switch (t) {
    case T_BYTE: constvalue = (ULONG)(LONG)(int8_t)v; break;
    case T_WORD: constvalue = (ULONG)(LONG)(int16_t)v; break;
    case T_LONG: constvalue = v; break;
    case T_QUICK:
        /* quicktolong: clr.w, swap, ext.l (the value whole: p5constwhole) */
        constvalue = (ULONG)((LONG)v >> 16);
        break;
    case T_FLOAT: {
        /* floattolong: SPFix (the value whole: p5constwhole).  Fixed
           (#1300): a value beyond the Long range (#c=5000000000000000000.0,
           an FFP number from 2^31 on is whole) is
           "Numeric Over Flow", as blitz2 1.95 and 2.10 refuse such a literal
           (their reading of a number with a point refuses a whole part from
           8388608 on); the port took it wrapped or as 0.  A lone literal with a
           point whose written value is whole: below (#1325, #1328) */
        unsigned fl = 0;

        constvalue = (ULONG)exprarith_ffp_whole(v, T_LONG, &fl);
        if ((fl & EXA_OVF) && !lit)
            overerr();
        break;
    }
    default: return;
    }
    if (!p5constwhole(root, t, v))
        return;                     /* Fixed (#1297): not whole */
    if (lit) {
        /* Fixed (#1325): the written whole value, its range by that value.
           Fixed (#1328): beyond the Long range up to 2^47-1 its low 32
           bits (p5pointbig; the warning decwrap: p5typewarn, p5end);
           beyond that "Numeric Over Flow" */
        if (!p5fits(w, T_LONG) && !p5pointbig(&root->t, &w))
            overerr();
        constvalue = (ULONG)(uint64_t)w;
    }
    constknown = TRUE;
}

/* the folded constant p taken in the type take (0: as an operand of a
   48.16 operation, a whole number a Long, else a Quick); bit: its whole
   part.  Its value is the pass's (p5encode).  A lone constant
   taken in its leaf's own type (not one compared with a word value,
   P5F_SIGNEXTW, #1298) keeps its leaf's code (P5F_BUILD, constemit).
   A constant without a value in take is "Illegal Operator for Type" */
static void p5constapply(struct p5node *p, UWORD take, BOOL bit)
{
    ULONG enc = 0;
    BOOL ok;
    BOOL pair = FALSE;
    int64_t m = 0;

    if (!take) {
        struct p5q v = p5qval(&p->t);

        take = v.ok && v.d == 1 && p5fits(v.n, T_LONG) ? T_LONG : T_QUICK;
        /* a value beyond the Quick range (a fraction, 16.16 value beyond
           32 bits): a 48.16 value in a register pair (#1220) */
        if (take == T_QUICK && v.ok && !p5q48(v.n, v.d, &m))
            pair = m < INT32_MIN || m > INT32_MAX;
    }
    if (pair) {
        p5constset(p, (ULONG)(uint64_t)m, T_LONG);
        p->enc2 = (ULONG)((uint64_t)m >> 32);
        p->df = ETF_Q48;
        return;
    }
    ok = p5encode(p, take, bit, &enc);
    /* (not a whole literal beyond the Long range classed 48.16, #1328: its
       leaf's code is its low 32 bits, f.f=h*2147483648) */
    if (p->t.kind == ETN_CONST && p5leaft(p) == take && !p->t.flt && !(p->flags & P5F_SIGNEXTW)
        && !(!p->t.point && p->t.qset && p->t.cls == ET_QUICK)) {
        p->dt = (UBYTE)p5leaft(p);
        p->df = ETF_TYPE;
        p->flags |= P5F_BUILD;
        return;
    }
    if (!ok) {
        /* a constant of Quick class whose 48.16 value wraps to -2^63 and
           that is no left shift nor minus signs over one ((0.5 LSL 47)+
           (0.5 LSL 47); those are -2^47, exprtyping.c's cls_rq, #1364) has
           no exact value here: "Numeric Over Flow" at its line, as a
           decimal calculation beyond -(2^47-1) to 2^47-1 */
        if (p->t.cls == ET_QUICK && !p5qval(&p->t).ok)
            overerr();
        illoperr();                 /* a value beyond the pass (an overflow) */
    }
    p5constset(p, enc, take);
}

static void p5apply(struct p5node *p, UWORD take, BOOL bit, UWORD want);

static void p5lowset(struct exprtyping_node *n);

/* a + or - of two 16.16 values (a Quick or a Quick constant, not both
   constants) in 48.16: P5's operand */
static BOOL p5sum2(const struct exprtyping_node *n)
{
    return n->kind == ETN_BIN && n->typed && n->o.path == ETY_Q48 && (n->op == ETO_ADD || n->op == ETO_SUB)
           && !p5const(n) && p5mixkind(n->l) == 2 && p5mixkind(n->r) == 2;
}

/* P5a, P5b (the user's decision of 2026-11-30, "the Quick packages after
   the situation analysis"; reports/review2/quick-situations.md, C2, C3,
   A20), decided before the operands are applied:
   - a 48.16 comparison of such a sum (its left operand) with a value of
     the Quick range (a Quick, a Byte or Word, a constant): the sum in 32
     bits with its overflow (P5Y_SUMV) and P5Y_CMPV;
   - a - of two such values compared with the constant 0: their cmp.l
     (P5Y_CMPSUB, P5Y_CMP0);
   - such a sum divided by a literal 2^k or multiplied by a literal 2^-k
     (its left operand): the sum in 32 bits (P5Y_LOW) and P5F_SHR33's
     roxr.l on its overflow */
static void p5sumpremark(struct p5node *p)
{
    struct exprtyping_node *n = &p->t, *l = n->l, *c = n->r;
    struct exprtyping_op *o = &n->o;
    struct p5q v;

    if (n->kind != ETN_BIN || !n->typed || !p5sum2(l))
        return;
    if (exprtype_iscompare(n->op) && o->path == ETY_EXACT && o->lwide && !o->rwide) {
        int rk = p5mixkind(c);
        BOOL q = rk == 2 || (rk == 1 && (p5const(c) ? p5qquick(p5qval(c)) : c->t == ET_WORD || c->t == ET_BYTE));

        if (!q)
            return;
        if (l->op == ETO_SUB && p5const(c) && p5qval(c).ok && p5qval(c).n == 0) {
            l->o.path = P5Y_CMPSUB;
            o->path = P5Y_CMP0;
        } else {
            l->o.path = P5Y_SUMV;
            o->path = P5Y_CMPV;
        }
        l->o.las = l->o.ras = ET_QUICK;
        l->o.lwide = l->o.rwide = 0;
        o->lwide = 0;
        return;
    }
    if (o->path != ETY_Q48 || c->kind != ETN_CONST || !p5const(c))
        return;
    v = p5qval(c);
    if (!v.ok)
        return;
    if (n->op == ETO_DIV && v.d == 1 && v.n >= 2 && v.n <= 32768 && !(v.n & (v.n - 1)))
        p->whole = (ULONG)p5log2(v.n);
    else if (n->op == ETO_MUL && v.n == 1 && v.d >= 2 && v.d <= 65536 && !(v.d & (v.d - 1)))
        p->whole = (ULONG)p5log2(v.d);
    else
        return;
    p->ffp = l->op == ETO_SUB ? 2 : 0;
    p->flags |= P5F_SHR33;
    p5lowset(l);
}

/* the pass's code for the node p (take: the type its consumer takes a
   folded constant in, bit: as its whole part).  The walk goes down the
   left operands (of a minus sign, NOT, an operator: applied first) and
   comes up with each node's part after its left operand (p5applypost); a
   node's part before it is p5applypre, what its part after needs is kept
   in p->t.fr meanwhile */
enum { AP_NEG = 1, AP_NOT, AP_BIN };

/* Fixed (#1298): the constant subtree n is a whole number from 32768 to
   65535 (its value as p5encode takes it) */
static BOOL p5wordconst(const struct exprtyping_node *n)
{
    int negs;
    struct p5q v;

    if (!p5const(n))
        return FALSE;
    v = p5literal(n, &negs) ? p5qval(n) : p5qdec(n);
    return v.ok && v.d == 1 && v.n >= 32768 && v.n <= 65535;
}

/* the operator p before its left operand: *take, *bit, *want that
   operand's; its right operand's take and its want kept.  An equality
   comparison of one byte value and a constant marks the constant
   P5F_SIGNEXT (#978), of one word value and a constant from 32768 to
   65535 P5F_SIGNEXTW (#1298) */
static __attribute__((noinline)) void p5binpre(struct p5node *p, UWORD *take, BOOL *bit, UWORD *want)
{
    const struct exprtyping_op *o = &p->t.o;
    struct p5node *L = P5(p->t.l), *R = P5(p->t.r);
    unsigned op = p->t.op;
    UWORD lt, rt;

    p5sumpremark(p);
    lt = o->las;
    rt = o->ras;
    switch (o->path) {
    case ETY_Q48: lt = rt = 0; break;
    case ETY_Q16: lt = rt = T_QUICK; break;
    case P5Y_SUMV:
    case P5Y_CMPSUB:
        lt = rt = T_QUICK;
        break;
    case P5Y_CMPV:
    case P5Y_CMP0:
        lt = rt = 0;
        break;
    case P5Y_LOW:
        /* las, ras: T_LONG or T_QUICK; a constant beyond both (a fraction
           beyond the Quick range) as its 48.16 pair, taken as its low 32
           bits */
        if (p5const(&L->t) && !p5mixkind(&L->t))
            lt = 0;
        if (p5const(&R->t) && !p5mixkind(&R->t))
            rt = 0;
        break;
    case ETY_MIXED:
        lt = o->lwide ? T_QUICK : T_LONG;
        rt = o->rwide ? T_QUICK : T_LONG;
        break;
    case ETY_EXACT:
        if (o->lwide || o->rwide) {
            lt = o->las == ETY_CONST ? 0 : o->las;
            rt = o->ras == ETY_CONST ? 0 : o->ras;
            break;
        }
        if (o->las == ETY_CONST)
            lt = p5exactconst(L, o->ras);
        if (o->ras == ETY_CONST)
            rt = p5exactconst(R, o->las);
        break;
    default: break;
    }
    /* #978: an equality comparison of a byte value with a constant from
       128 to 255 (a literal, a fold, a whole value written with a point:
       144.0) takes the byte the constant stands for (p5encode): in a Word
       comparison (ETY_COMPARE), or in the exact comparison (ETY_EXACT) of
       the whole number written with a point */
    if ((op == ETO_EQ || op == ETO_NE) && (o->path == ETY_COMPARE || o->path == ETY_EXACT)) {
        if (L->t.kind == ETN_VAR && L->t.type == T_BYTE && p5const(&R->t))
            R->flags |= P5F_SIGNEXT;
        if (R->t.kind == ETN_VAR && R->t.type == T_BYTE && p5const(&L->t))
            L->flags |= P5F_SIGNEXT;
        /* Fixed (#1298): the same for a word value and a constant from
           32768 to 65535 (a Long comparison): the word it stands for */
        if (L->t.kind == ETN_VAR && L->t.type == T_WORD && p5wordconst(&R->t))
            R->flags |= P5F_SIGNEXTW;
        if (R->t.kind == ETN_VAR && R->t.type == T_WORD && p5wordconst(&L->t))
            L->flags |= P5F_SIGNEXTW;
    }
    p->t.fr[0] = AP_BIN;
    p->t.fr[1] = (UBYTE)rt;
    p->t.fr[2] = (UBYTE)*want;
    /* the operands of a comparison have no wanted type (part 8) */
    *take = lt;
    *bit = p5isbit(op);
    if (exprtype_iscompare(op))
        *want = 0;
}

/* the operator p after its operands (want: kept by p5binpre) */
static void p5binpost(struct p5node *p, UWORD want)
{
    const struct exprtyping_op *o = &p->t.o;
    struct p5node *L = P5(p->t.l), *R = P5(p->t.r);

    if (o->path == P5Y_CMP0)
        p5nopall(R, NULL);          /* the 0 is not loaded: P5Y_CMPSUB's flags */
    if (L->df == ETF_Q48)
        p5shift(R);
    p->want = (UBYTE)want;
    p5fastmark(p);
    switch (o->path) {
    case ETY_Q48:
        p->dt = T_LONG;
        p->df = ETF_Q48;
        if (p->flags & (P5F_NDIV | P5F_NMULF | P5F_SHR | P5F_SHL | P5F_SHLSAT | P5F_QMUL)) {
            p->dt = T_QUICK;        /* its value fits 16.16 (or its low 32 bits taken): one register */
            p->df = ETF_TYPE;
        }
        break;
    case ETY_Q16: p->dt = T_QUICK; break;
    case ETY_EXACT:
    case ETY_COMPARE: p->dt = T_WORD; break;
    case ETY_MIXED: p->dt = T_LONG; break;
    case ETY_SHIFT:
        p->dt = o->result;
        if (p->t.cls == ET_QUICK)
            p->df = ETF_Q48;        /* a 48.16 shift (p5shiftop) */
        break;
    case P5Y_LOW: p->dt = T_QUICK; break;
    case P5Y_SUMV:
    case P5Y_CMPSUB:
        p->dt = T_QUICK;
        p->df = ETF_Q48;            /* two registers: the value and its overflow */
        break;
    default: p->dt = o->result; break;
    }
    p->act->fn = p5binopact;
    p->act->x = (ULONG)p;
    p5prep = TRUE;
    p5bin(p, p->x->reg);
    p5prep = FALSE;
}

/* TRUE: p done; FALSE: its left operand is the walk's next node, applied
   under *take, *bit, *want */
static __attribute__((noinline)) BOOL p5applypre(struct p5node *p, UWORD *take, BOOL *bit, UWORD *want)
{
    struct exprnode *x = p->x;

    if (p5const(&p->t)) {
        p5constapply(p, p5norm(*take), *bit);
        return TRUE;
    }
    p->df = ETF_TYPE;
    switch (p->t.kind) {
    case ETN_VAR:
        if (p->lkind == P5L_CONT) {
            /* fetched in its own type */
            x->tafter = x->own;
            x->lflags &= ~(ELF_RAW | ELF_CONV | ELF_DROP | ELF_NARROW);
        }
        p->dt = (UBYTE)(x->own ? x->own : x->tafter);
        return TRUE;
    case ETN_NEG:
        p->t.fr[0] = AP_NEG;
        *bit = FALSE;
        return FALSE;
    case ETN_NOT:
        p->t.fr[0] = AP_NOT;
        p->dt = p->t.t;
        *take = p->t.t;
        *bit = TRUE;
        return FALSE;
    default:
        p5binpre(p, take, bit, want);
        return FALSE;
    }
}

/* the node p after its operands */
static __attribute__((noinline)) void p5applypost(struct p5node *p)
{
    struct p5node *c = P5(p->t.l);

    stackcheck();                   /* the code's routines below it (main.c STACKRESERVE) */
    switch (p->t.fr[0]) {
    case AP_NEG:
        if (p->flags & P5F_LOWNEG) {
            p->dt = T_QUICK;        /* the 16.16 negation of the low 32 bits */
            p->df = ETF_TYPE;
        } else if (p->t.cls == ET_QUICK && p->t.fmt == ETF_Q48) {
            p->dt = T_LONG;         /* the classes: a 48.16 pair */
            p->df = ETF_Q48;
        } else {
            p->dt = p->t.wide ? p->t.t : c->dt;
            p->df = p->t.wide ? ETF_TYPE : c->df;
        }
        p->act->fn = p5negact;
        p->act->x = (ULONG)p;
        p5prep = TRUE;
        p5neg(p);
        p5prep = FALSE;
        break;
    case AP_NOT:
        p->act->fn = p5notact;
        p->act->p = p;
        p5prep = TRUE;
        p5not(p);
        p5prep = FALSE;
        break;
    default:
        p5binpost(p, p->t.fr[2]);
        break;
    }
}

/* the subtree p applied (p5applypre, p5applypost): down the left operands,
   each right operand by recursion with the take, the bit flag and the
   wanted type p5binpre kept, up again by the links the way down set */
static void p5apply(struct p5node *p, UWORD take, BOOL bit, UWORD want)
{
    struct p5node *top = p;

    stackcheck();
    while (!p5applypre(p, &take, &bit, &want)) {
        p->t.l->up = &p->t;
        p = P5(p->t.l);
    }
    while (p != top) {
        p = P5(p->t.up);
        if (p->t.fr[0] == AP_BIN) {
            /* the right operand (its take and want kept by p5binpre; the
               operands of a comparison have no wanted type, part 8) */
            unsigned op = p->t.op;
            const struct exprtyping_node *r = p->t.r;
            /* #1350: a constant count of Quick class whose 48.16 value the
               pass holds no exact value of (-2^47: (0.5 LSL 47)+(0.5 LSL 47))
               is taken as a bit operand is, the low 32 bits of its whole part
               (p5encode) */
            BOOL rbit = p5isbit(op)
                       || (p5isshift(op) && p5const(r) && r->cls == ET_QUICK && !p5qdec(r).ok && !p5qval(r).ok);

            p5apply(P5(p->t.r), p->t.fr[1], rbit, exprtype_iscompare(op) ? 0 : p->t.fr[2]);
        }
        p5applypost(p);
    }
}

/* an operand of an operation under ETC_FLOOR (p5mixfloor): 1 a whole
   number in one register (a Word or Long value, a whole constant of the
   Long range), 2 a 16.16 value (a Quick, a 16.16 result, a constant with
   a fraction in the Quick range), 0 else (a 48.16 value, a Byte, a Float) */
static int p5mixkind(const struct exprtyping_node *n)
{
    if (p5const(n)) {
        struct p5q v = p5qval(n);

        if (!v.ok)
            return 0;
        if (v.d == 1)
            return p5fits(v.n, T_LONG) ? 1 : 0;
        return p5fits(p5qfloor(v), T_QUICK) ? 2 : 0;
    }
    if (!n->typed)
        return 0;
    if (n->fmt == ETF_Q16)
        return 2;
    if (n->fmt != ETF_TYPE)
        return 0;
    if (n->kind == ETN_VAR && n->type == ET_QUICK)
        return 2;
    return n->t == ET_WORD || n->t == ET_LONG ? 1 : 0;
}

/* a constant below 1 with a fraction: a factor p5fastmark takes inline
   (P5F_NMULF) beside a 16.16 value */
static BOOL p5below1(const struct exprtyping_node *n)
{
    struct p5q v;

    if (!p5const(n))
        return FALSE;
    v = p5qval(n);
    return v.ok && v.d != 1 && (v.n < 0 ? -v.n : v.n) * 65536 < 65535 * v.d;
}

/* n is a 48.16 * of two 16.16 values that the routine qqmult of #1178 takes
   (not a factor below 1: that is inline) */
static BOOL p5qqmul(const struct exprtyping_node *n)
{
    return n->kind == ETN_BIN && n->typed && n->op == ETO_MUL && n->o.path == ETY_Q48 && p5mixkind(n->l) == 2
           && p5mixkind(n->r) == 2 && !p5below1(n->l) && !p5below1(n->r);
}

/* the operation n of the routines of #1178 (ETY_MIXED; qqmult for two
   16.16 values): a whole number (lk, rk 1) or a 16.16 value (2) on each
   side, the whole part rounded down as a Long */
static void p5mixset(struct exprtyping_node *n, int lk, int rk)
{
    struct exprtyping_op *o = &n->o;

    o->path = ETY_MIXED;
    o->lwide = (unsigned char)(lk == 2);
    o->rwide = (unsigned char)(rk == 2);
    o->las = lk == 2 ? ET_QUICK : ET_LONG;
    o->ras = rk == 2 ? ET_QUICK : ET_LONG;
    o->result = ET_LONG;
    o->fast = 0;
    n->t = ET_LONG;
    n->fmt = ETF_TYPE;
}

/* task 4.3 (a tree optimisation, design decision 9): the root of an
   expression taken as its whole part rounded down (ETC_FLOOR), a 48.16
   +, - or * of a whole number and a 16.16 value (+ and - also of two
   16.16 values), is the routine of #1178 that gives that whole part
   directly (mixedop: l + floor(q), l - ceil(q), mixmult's bits 16..47 of
   the product), the same value: neither operand has more than 32 bits,
   so the 48.16 operation is exact and its floor is the routine's.  The
   speed review (2026-11-26, candidate #4): a * of two 16.16 values is
   compilerlib's qqmult, the exact product rounded down (p5qqmul; with the cut of
   #1221 that is the 48.16 value: the cut rounds down there too); a + of such a
   product and a whole number l, or a - of l from it, is floor(q * p) + l
   or - l as Longs (floor(x + l) = floor(x) + l for a whole l, modulo
   2^32 as the consumer takes it). */
static void p5mixfloor(struct p5node *root, struct exprtyping_result *res)
{
    struct exprtyping_op *o = &root->t.o;
    struct exprtyping_node *l = root->t.l, *r = root->t.r;
    int lk, rk;

    if (res->consumer != ETC_FLOOR || res->fmt != ETF_Q48 || root->t.kind != ETN_BIN || o->path != ETY_Q48
        || (root->t.op != ETO_ADD && root->t.op != ETO_SUB && root->t.op != ETO_MUL))
        return;
    lk = p5mixkind(l);
    rk = p5mixkind(r);
    if (root->t.op != ETO_MUL && ((p5qqmul(l) && rk == 1) || (root->t.op == ETO_ADD && lk == 1 && p5qqmul(r)))) {
        /* floor(q * p) + l, floor(q * p) - l, l + floor(q * p) */
        if (lk == 1)
            p5mixset(r, 2, 2);
        else
            p5mixset(l, 2, 2);
        o->path = ETY_PLAIN;
        o->las = o->ras = o->result = ET_LONG;
        o->lwide = o->rwide = 0;
        o->fast = 0;
        root->t.t = ET_LONG;
        root->t.fmt = ETF_TYPE;
        res->fmt = ETF_TYPE;
        return;
    }
    if (!lk || !rk || (lk == 1 && rk == 1) || (root->t.op == ETO_MUL && lk == 2 && rk == 2 && !p5qqmul(&root->t)))
        return;
    p5mixset(&root->t, lk, rk);
    res->fmt = ETF_TYPE;
}

/* n, a 48.16 + or - whose value is taken as its low 32 bits, computes
   them alone: the low 32 bits of a sum or difference are those of the
   low 32 bits of its operands (modulo 2^32), whatever the operands are
   (a whole number as l << 16, a 16.16 value, such an operation, a minus
   sign, any other value of Quick class computed exactly and taken as its
   low 32 bits: a product, a quotient, a shift, a Mod) */
static BOOL p5lowable(const struct exprtyping_node *n)
{
    return n->kind == ETN_BIN && n->typed && n->o.path == ETY_Q48 && (n->op == ETO_ADD || n->op == ETO_SUB)
           && !p5const(n);
}

/* n, a run of minus signs of Quick class computed in 48.16, taken as its
   low 32 bits: the 16.16 negation of its operand's low 32 bits (neg.l per
   sign, P5F_LOWNEG; its operand on the path P5Y_LOW when it is a + or -) */
static BOOL p5lownegable(const struct exprtyping_node *n)
{
    return n->kind == ETN_NEG && n->typed && n->cls == ET_QUICK && n->fmt == ETF_Q48 && !p5const(n);
}

static void p5lowset(struct exprtyping_node *n);

static void p5lownegset(struct exprtyping_node *n)
{
    P5(n)->flags |= P5F_LOWNEG;
    n->wide = 0;                    /* not widened to the pair */
    n->t = ET_QUICK;
    n->fmt = ETF_TYPE;
    if (p5lowable(n->l))
        p5lowset(n->l);
}

/* the operation n (and the + and - and minus signs below it, p5lowable)
   on the path P5Y_LOW */
static void p5lowset(struct exprtyping_node *n)
{
    struct exprtyping_node *k[2];
    int i, m[2];

    stackcheck();
    while (n) {
        struct exprtyping_op *o = &n->o;
        struct exprtyping_node *next = NULL;

        /* each operand: its kind before either is changed (the changes of
           one operand's subtree do not reach the other's); the right one
           by recursion, the left one the loop's next node */
        k[0] = n->l;
        k[1] = n->r;
        m[0] = p5mixkind(k[0]);
        m[1] = p5mixkind(k[1]);
        for (i = 1; i >= 0; i--) {
            if (!m[i] && p5lowable(k[i])) {
                if (i)
                    p5lowset(k[i]);
                else
                    next = k[i];
            } else if (!m[i] && p5lownegable(k[i]))
                p5lownegset(k[i]);
            else if (!m[i] && k[i]->kind == ETN_BIN && k[i]->typed && k[i]->o.path == ETY_Q48 && k[i]->op == ETO_MUL)
                P5(k[i])->flags |= P5F_LOWTERM;     /* its low 32 bits (P4: lsl.l) */
        }
        o->las = m[0] == 1 ? ET_LONG : ET_QUICK;
        o->ras = m[1] == 1 ? ET_LONG : ET_QUICK;
        o->path = P5Y_LOW;
        o->lwide = o->rwide = 0;
        o->result = ET_QUICK;
        o->fast = 0;
        n->t = ET_QUICK;
        n->fmt = ETF_TYPE;
        n = next;
    }
}

/* task 4.3 (a tree optimisation, design decision 9): an expression taken
   as its low 32 bits (ETC_KEEP: a wanted Quick takes the 16.16 value)
   whose root is a 48.16 operation that needs no more than the low 32 bits
   of its operands: a chain of + and - of whole numbers and 16.16 values
   (the low 32 bits of a sum are the sum of the low 32 bits), or a * of a
   whole number and a 16.16 value (the exact product l * q, its low 32
   bits by three MULU; D(r+2), D(r+3) free below d6) computes in 32 bits
   (P5Y_LOW): the same value without the 48.16 operations.

   Type-system-rework, H(a) (the user's decisions of 2026-11-30, "review 2,
   Quick * and chains; H" and "the Quick packages after the situation
   analysis", P1): the result of a + or - chain converted to a Quick
   (ETC_SAT) wraps modulo 2^32 in 16.16 instead of saturating, whatever
   its terms (decision (i): a product or quotient as a term is computed
   exactly and taken as its low 32 bits; only a product or quotient that
   is itself the converted result saturates, Q12); a minus sign at the top
   wraps like 0-q (decision (a)).  So such a chain is P5Y_LOW at the top
   under a wanted Quick, and under a wanted Word or Byte (ETC_FLOOR: the
   wanted bits are bits 16 to 31 of the 48.16 value, inside the low 32
   bits) with the Quick's conversion (swap) after it.  want: the wanted
   type */
static void p5lowmark(struct p5node *root, struct exprtyping_result *res, UWORD want)
{
    struct exprtyping_node *n = &root->t;
    BOOL low = res->consumer == ETC_KEEP || res->consumer == ETC_SAT
               || (res->consumer == ETC_FLOOR && (want == T_WORD || want == T_BYTE));

    if (res->fmt != ETF_Q48 || !n->typed || !low)
        return;
    if (p5lownegable(n)) {
        p5lownegset(n);
        res->fmt = ETF_TYPE;
        return;
    }
    if (n->kind != ETN_BIN || n->o.path != ETY_Q48)
        return;
    if (res->consumer == ETC_KEEP && n->op == ETO_MUL) {
        int lk = p5mixkind(n->l), rk = p5mixkind(n->r);

        if (lk + rk != 3 || root->x->reg + 3 > 5)
            return;
    } else if (!p5lowable(n))
        return;
    p5lowset(n);
    res->fmt = ETF_TYPE;
}

/* the type warnings of the expression n under the wanted type want (spec
   compiler/warnings, "The type exceptions warn"; change
   type-system-rework, task 3.5): each exception of its rules that gives a
   node another type or conversion than the standard rules
   (exprtyping_classify) is one warning of its name for the expression,
   also where the value is the same; the classes are also the code's
   (tasks 4.1 to 4.8), so the warning stands where the exception changes
   the code.  names[i] is the warning of ETX bit i.  longwrap ("A Float
   conversion that wraps warns"): a constant expression of Float class
   under a wanted Long (a destination or a typed parameter) whose value,
   cut towards zero, is beyond the Long range: the conversion known at
   compile time; a Float known only at run time does not warn.  quickwrap
   ("A whole constant that wraps in a Quick warns"; the decision of
   2026-11-29, Q12): a constant expression of whole class under a wanted
   Quick whose value loses bits in the wrap: a pattern, one with at least
   one $ or % number or pattern #constant in it (a #constant whose
   definition has one is a pattern: parse.h constpattern; also a mixed one,
   $7FFF+1, the user's decision of 2026-12-10, round first-release, Q20 of
   decimal-constant-intent;
   before: of patterns only, Q14 of 2026-11-29), beyond -32768..65535 (a
   pattern of 16 bits fits), any other beyond -32768..32767 (also a left
   shift at the top: 1 LSL 16, Q15); a whole value known only at run time
   does not warn.  constfrac ("A fraction cut
   from a constant warns"; the user's decision of 2026-12-08): a constant
   with a fraction taken as its whole part as a bit operand or shift count
   (exprtyping_constfrac), one warning for the expression.  decwrap ("A
   decimal constant that wraps to 32 bits warns", Fixed (#1321)): a
   decimal calculation beyond the Long range that keeps its low 32 bits
   where a whole value is needed (exprtyping_decimal), also one with a
   point whose exact value is whole (the whole constant of its value,
   p5calcwhole), one with a point of Quick class beyond the Long range
   under a Byte, Word or Long destination and one with a point that
   constfrac cuts as a bit operand or shift count whose whole part is
   beyond the Long range (exprtyping_constfracwrap, #1350), one warning
   for the expression; a part of one beyond
   -(2^47-1) to 2^47-1 is "Numeric Over Flow" (p5decimal).  decpattern
   ("A decimal constant compared as a bit pattern warns"): a decimal
   constant (also a calculation with a point whose exact value is whole)
   that =, <> or a Case of a Byte, Word or Long reads as the bit pattern
   of the width (p5decpattern), one warning for the expression. */
static BOOL p5pattern(const struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        if (n->kind == ETN_CONST)
            return P5(n)->pattern;
        if (n->r && p5pattern(n->r))
            return TRUE;
        if (!n->l)
            return FALSE;
    }
}

/* the root p is a literal (also under minus signs) of Quick class whose
   value as 48.16 is beyond 32 bits: a 48.16 constant (#1250).  Fixed
   (#1323): the 48.16 value by p5q48, so a fine fraction from 2^31 on
   (Case 2147483648.00002, n from 2^47) is no longer left to a comparison
   in Float */
static BOOL p5case48(struct p5node *p)
{
    int negs;
    struct p5q v;
    int64_t m;

    if (!p5literal(&p->t, &negs) || p->t.cls != ET_QUICK)
        return FALSE;
    v = p5qval(&p->t);
    if (!v.ok || p5q48(v.n, v.d, &m))
        return FALSE;
    return m < INT32_MIN || m > INT32_MAX;
}

/* the literal c (also under minus signs) with a point whose written value
   is whole and of a magnitude up to 2^47-1: the literal k itself, its
   value in *v; else NULL.  Pi (flt) and a literal without its decimal
   value are not */
static struct exprtyping_node *p5pointk(struct exprtyping_node *c, int64_t *v)
{
    int negs;
    struct exprtyping_node *k = (struct exprtyping_node *)p5literal(c, &negs);

    if (!k || !k->point || k->flt || !k->dset || k->dnum % k->dden || k->dnum / k->dden > P5_WHOLEMAX)
        return NULL;
    *v = k->dnum / k->dden;
    return k;
}

/* the literal k with a point (p5pointk) becomes the whole literal of its
   value v, as the reader writes one: beyond the Long range the Long of its
   low 32 bits with its written value as 48.16 (qset) */
static void p5wholelit(struct exprtyping_node *k, int64_t v)
{
    BOOL big = !p5fits(v, T_LONG);

    k->num = big ? (int32_t)(uint32_t)(uint64_t)v : v;
    k->den = 1;
    k->point = 0;
    k->inexact = 0;
    k->qset = (UBYTE)big;
    k->q = big ? v * 65536 : 0;
    k->dset = 0;
    P5(k)->whole = (ULONG)k->num;
}

/* Fixed (#1298): the literal c (also under minus signs), compared with
   the operand o: a literal with a point whose written value is whole,
   beside one byte, word or long value, is the whole literal of that value
   (spec "A constant with a point is read by its operands": w=36864.0 as
   w=36864, w<40000.0 as w<40000, l=100000001.0 by its written value): no
   Float comparison.  Fixed (#1334): also beyond the Long range up to
   2^47-1 (l=4294967294.0 as l=4294967294, the Long of its bit pattern;
   l<4294967296.0 by its written value, exprtyping's cls_bigcmp).  Pi (flt)
   and a literal without its decimal value stay */
static void p5pointwhole(struct exprtyping_node *c, const struct exprtyping_node *o)
{
    int64_t v;
    struct exprtyping_node *k = p5pointk(c, &v);

    if (k && o->kind == ETN_VAR && o->type >= T_BYTE && o->type <= T_LONG)
        p5wholelit(k, v);
}

/* Fixed (#1298): every comparison (= <> < > <= >=) of the tree n, before
   it is classed (p5end): a literal with a point beside a whole value as
   p5pointwhole says.  Down the left operands, the right ones by
   recursion */
static void p5cmpwhole(struct exprtyping_node *n)
{
    stackcheck();
    for (; n->kind == ETN_BIN || n->kind == ETN_NEG || n->kind == ETN_NOT; n = n->l) {
        if (n->kind != ETN_BIN)
            continue;
        if (exprtype_iscompare(n->op)) {
            p5pointwhole(n->l, n->r);
            p5pointwhole(n->r, n->l);
        }
        p5cmpwhole(n->r);
    }
}

/* Fixed (#1328): the lone literal c with a point (also under minus signs)
   whose written value is whole and beyond the Long range up to 2^47-1
   (p5pointbig), where a whole value is needed, is the whole literal of
   that value (p5wholelit): its low 32 bits with the warning decwrap
   (exprtyping_decimal), as the calculation c*1 (1e10 LSR 1, k AND 1e10,
   l.l=4294967297.0: 1, not the Float's 0).  Its decimal state and the
   one of its minus signs are read again (exprtyping's dc_of) */
static void p5pointwide(struct exprtyping_node *c)
{
    int64_t v;
    struct exprtyping_node *k = p5pointk(c, &v), *n;

    if (!k || p5fits(v, T_LONG))
        return;
    p5wholelit(k, v);
    for (n = c;; n = n->l) {
        n->dst = 0;
        if (n == k)
            return;
    }
}

/* Fixed (#1334): the constant subtree c (not a lone literal) is a decimal
   calculation with a point (exprtyping_decpoint) whose exact value, as
   the classed tree takes it (p5qdec), is a whole number of a magnitude up
   to 2^47-1, beyond the Long range when big: it is the whole constant of
   that value (pw).  In a tree the classes refuse (a calculation of Float
   class as a bit operand) c is classed as an evaluation of its own, as an
   operand of a bit operator is reached.  A lone literal with a point
   beyond the Long range when big: p5pointwide */
static void p5pwmark(struct exprtyping_node *c, BOOL big)
{
    int negs;
    unsigned warn;
    struct p5q q;

    if (big && !c->pw && p5const(c) && p5literal(c, &negs)) {
        p5pointwide(c);
        return;
    }

    if (c->pw || !p5const(c) || p5literal(c, &negs) || !exprtyping_decpoint(c)
        || (!c->cls && exprtyping_classify(c, 0, &warn)))
        return;
    q = p5qdec(c);
    if (!q.ok || q.d != 1 || q.n > P5_WHOLEMAX || q.n < -P5_WHOLEMAX || (big && p5fits(q.n, T_LONG)))
        return;
    c->pw = 1;
    c->pwv = q.n;
    c->dst = 0;                     /* its decimal state again (exprtyping's dc_of) */
}

/* the places of the classed tree n where p5pwmark reads a decimal
   calculation with a point as the whole constant of its value: an operand
   of a comparison beside one byte, word or long value, beyond the Long
   range an operand of a shift, a bit operator or NOT outside a constant
   evaluation.  Down the left operands, the right ones by recursion */
static void p5pwwalk(struct exprtyping_node *n)
{
    stackcheck();
    for (; !n->pw && (n->kind == ETN_BIN || n->kind == ETN_NEG || n->kind == ETN_NOT); n = n->l) {
        if (n->kind == ETN_NOT) {
            if (!cfetchmode)
                p5pwmark(n->l, TRUE);
            continue;
        }
        if (n->kind != ETN_BIN)
            continue;
        if (exprtype_iscompare(n->op)) {
            if (n->r->kind == ETN_VAR && n->r->type >= T_BYTE && n->r->type <= T_LONG)
                p5pwmark(n->l, FALSE);
            if (n->l->kind == ETN_VAR && n->l->type >= T_BYTE && n->l->type <= T_LONG)
                p5pwmark(n->r, FALSE);
        } else if (!cfetchmode && (p5isbit(n->op) || p5isshift(n->op))) {
            p5pwmark(n->l, TRUE);
            p5pwmark(n->r, TRUE);
        }
        p5pwwalk(n->r);
    }
}

/* the tree n holds a whole literal from 2^32 on (its written value, qset),
   which only the typing pass reads (#1328): a tree it does not type (one
   with a string) refuses it, "Numeric Over Flow" (#1250).  Down the left
   operands, the right ones by recursion */
static BOOL p5hasbig(const struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        if (n->kind == ETN_CONST)
            return !n->point && n->qset && (n->q >= (int64_t)1 << 48 || n->q <= -((int64_t)1 << 48));
        if (n->kind == ETN_BIN && p5hasbig(n->r))
            return TRUE;
        if (n->kind != ETN_NEG && n->kind != ETN_NOT && n->kind != ETN_BIN)
            return FALSE;
    }
}

/* the tree n holds a literal with a point that is no Float of its own (Pi):
   a decimal calculation with a point may be in it.  Down the left operands,
   the right ones by recursion */
static BOOL p5haspoint(const struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        if (n->kind == ETN_CONST)
            return n->point && !n->flt;
        if (n->kind == ETN_BIN && p5haspoint(n->r))
            return TRUE;
        if (n->kind != ETN_NEG && n->kind != ETN_NOT && n->kind != ETN_BIN)
            return FALSE;
    }
}

/* Fixed (#1334): a decimal calculation with a point whose exact value is
   whole is the whole constant of that value (spec compiler/expression-
   types, "A constant with a point is read by its operands" and "A decimal
   calculation with a point whose exact value is whole keeps its low 32
   bits where a whole value is needed"; the user's decision of 2026-12-10,
   round first-release, "decimal-constant-intent: task 3.6 for the values
   still wrong", planned as task 3.6: 36863.5+0.5
   as 36864.0):
   beside a byte, word or long value in a comparison (w=36864.0+0 as
   w=36864, D-057; l=4294967293.5+0.5 as l=4294967294), as the Case of a
   Byte, Word or Long Select (casew), and beyond the Long range where a
   whole value is needed: the root under a wanted Byte, Word or Long (also
   a typed parameter), an operand of a shift, a bit operator or NOT
   (s.l=4294967296.0*1 its low 32 bits, with decwrap).  Its value is the
   one the tree classed without it takes (p5qdec), so the tree is classed
   first.  Arithmetic beside a variable, a Quick or Float destination, no
   wanted type, a constant evaluation and a value beyond 2^47-1 keep the
   calculation's reading (design Q22 of decimal-constant-intent) */
static void p5calcwhole(struct exprtyping_node *root, UWORD want)
{
    unsigned warn;

    if (!p5haspoint(root))
        return;
    exprtyping_classify(root, want, &warn);     /* refused: no classes (p5pwmark) */
    if (root->casew)
        p5pwmark(root, FALSE);
    else if (!cfetchmode && want >= T_BYTE && want <= T_LONG)
        p5pwmark(root, TRUE);
    p5pwwalk(root);
}

/* Fixed (#1321): the decimal calculations of the classed tree n under the
   wanted type want: "Numeric Over Flow" for one beyond -(2^47-1) to
   2^47-1 (also a part of it), the warning decwrap for one beyond the Long
   range that keeps its low 32 bits (exprtyping_decimal) */
static BOOL p5decimal(const struct exprtyping_node *n, UWORD want)
{
    int d = exprtyping_decimal(n, want);

    if (d & ETD_OVER)
        overerr();
    if ((d & ETD_WRAP) && !evalcaseagain)
        typewarn(W_DECWRAP);
    return (d & ETD_WRAP) != 0;
}

/* the constant subtree c is a decimal calculation with a point
   (exprtyping_decpoint) whose exact value, reduced, is a whole number
   (denominator 1: 36863.5+0.5 is 36864, as 36864.0 and 36864; the user's
   decision of 2026-12-10, round first-release):
   that value
   (p5qdec, the value its consumer takes) */
static BOOL p5decpoint(const struct exprtyping_node *c, int64_t *v)
{
    struct p5q q;

    if (!exprtyping_decpoint(c))
        return FALSE;
    q = p5qdec(c);
    if (!q.ok || q.d != 1)
        return FALSE;
    *v = q.n;
    return TRUE;
}

/* the constant subtree c is a whole constant written in decimal: its
   value (a whole value written with a point, p5pointlit; a decimal
   literal, #constant or calculation, exprtyping_decwhole; a decimal
   calculation with a point whose exact value is whole, p5decpoint) */
static BOOL p5decwhole(const struct exprtyping_node *c, int64_t *v)
{
    return p5const(c) && (p5pointlit(c, v) || exprtyping_decwhole(c, v) || p5decpoint(c, v));
}

/* the decimal constant c (p5decwhole), compared by = or <> with o (no
   constant), is taken as the bit pattern of o's width (D-057): a byte
   value and one from 128 to 255 (P5F_SIGNEXT, #978), a word value and one
   from 32768 to 65535 (P5F_SIGNEXTW, #1298; also a decimal calculation
   with a point whose exact value is whole, the whole constant of its
   value, #1334: 36864.0+0), a whole value of Long class and one from 2147483648 to 4294967295 classed whole (the
   Long of its low 32 bits; #1321, #1327: one outside the unsigned range
   is classed 48.16 and compared exactly) */
static BOOL p5decpat1(const struct exprtyping_node *c, const struct exprtyping_node *o)
{
    int64_t v;

    if (p5const(o) || !p5decwhole(c, &v))
        return FALSE;
    if (o->kind == ETN_VAR && o->type == T_BYTE)
        return v >= 128 && v <= 255;
    if (o->kind == ETN_VAR && o->type == T_WORD)
        return v >= 32768 && v <= 65535;
    return o->cls == ET_LONG && c->cls >= ET_BYTE && c->cls <= ET_LONG && v >= (int64_t)1 << 31
           && v <= (int64_t)0xffffffff;
}

/* the warning decpattern (spec compiler/warnings, "A decimal constant
   compared as a bit pattern warns"; the user's decisions of 2026-12-10,
   round first-release, Q18 of decimal-constant-intent):
   an = or <> of
   the classed tree n reads a decimal constant as the bit pattern of the
   other operand's width (p5decpat1), or n is the Case of a Byte, Word or
   Long Select (casew; its first evaluation) that selcasefits takes as the
   byte or word it stands for (#1302) or a Long Select as its low 32 bits.
   A constant with a $ or % number (also a #constant whose definition has
   one, and a #constant of a resident), one inside the signed range or
   outside the unsigned range of the width, an ordering comparison and a
   value known at run time give none.  Down the left operands, the right
   ones by recursion */
static BOOL p5decpattern(const struct exprtyping_node *n)
{
    int64_t v;

    if (n->casew && p5decwhole(n, &v)) {
        if (n->casew == 8)
            return v >= 128 && v <= 255;
        if (n->casew == 16)
            return v >= 32768 && v <= 65535;
        return n->cls >= ET_BYTE && n->cls <= ET_LONG && v >= (int64_t)1 << 31 && v <= (int64_t)0xffffffff;
    }
    stackcheck();
    for (;; n = n->l) {
        if (n->kind == ETN_BIN) {
            if ((n->op == ETO_EQ || n->op == ETO_NE) && (p5decpat1(n->l, n->r) || p5decpat1(n->r, n->l)))
                return TRUE;
            if (p5decpattern(n->r))
                return TRUE;
        } else if (n->kind != ETN_NEG && n->kind != ETN_NOT)
            return FALSE;
    }
}

static void p5typewarn(struct exprtyping_node *n, UWORD want)
{
    static const UWORD names[] = { W_DIVFRAC, W_DIVQUICK, W_FLOATTOP, W_SHIFTFRAC, W_SHIFTWRAP };
    unsigned warn, i;
    BOOL wrap;

    if (exprtyping_classify(n, want, &warn))
        return;
    /* decwrap also for a decimal calculation with a point of Quick class
       beyond the Long range under a Byte, Word or Long destination: one
       whose exact value is whole beyond 2^47-1 (one up to it is the whole
       constant of its value, p5calcwhole, and p5decimal warns), and one
       that is not whole (s.l=4294967295.5+0.25, its value the low 32 bits
       of its whole part, as before; design D12 of
       decimal-constant-intent); one
       of Float class gives longwrap */
    wrap = p5decimal(n, want);
    if (!wrap && want >= T_BYTE && want <= T_LONG && n->cls == ET_QUICK && p5const(n)
        && exprtyping_decpoint(n)) {
        struct p5q q = p5qdec(n);

        if (q.ok && !p5fits(p5qfloor(q), T_LONG)) {
            typewarn(W_DECWRAP);
            wrap = TRUE;
        }
    }
    /* and for a constant bit operand, bit number or shift count that loses
       both its fraction and its bits beyond 32 (with constfrac; #1350, the
       user's decision of 2026-12-10, round first-release, "#1350 warnings;
       0.5 LSL 48 as a value") */
    if (!wrap && exprtyping_constfracwrap(n))
        typewarn(W_DECWRAP);
    /* Fixed (#1364): a constant left shift of Quick class taken as a value
       whose 48.16 value wraps (1.5 LSL 47, 0.5 LSL 48) has the value of
       the variable form, with shiftwrap (the user's decision of
       2026-12-10, round first-release, "#1364: a warning and the variable
       form's value, not an error");
       at the top under a
       Quick destination it warns as the left-shift wrap (ETX_SHIFTWRAP) */
    if (!(warn & ETX_SHIFTWRAP) && exprtyping_constshiftwrap(n))
        warn |= ETX_SHIFTWRAP;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (warn & (1u << i))
            typewarn(names[i]);
    if (want >= T_BYTE && want <= T_LONG && n->cls == ET_FLOAT && p5const(n)) {
        struct p5q v = p5qval(n);
        int64_t x = v.ok ? v.n / v.d : 0;

        /* a lone literal with a point whose written value is whole: that
           value, the one the Long takes (#1325; m.l=2147483647.0 does
           not wrap); beyond the Long range up to 2^47-1 its low 32 bits
           with decwrap (#1328: in a constant evaluation, #c=1e10; the
           other whole uses read it as a whole literal, p5pointwide) */
        if (p5pointbig(n, &x))
            typewarn(W_DECWRAP);
        else if (want == T_LONG) {
            if (p5pointlit(n, &x))
                v.ok = TRUE;
            if (!v.ok || x > INT32_MAX || x < INT32_MIN)
                typewarn(W_LONGWRAP);
        }
    }
    if (want == T_QUICK && n->cls >= ET_BYTE && n->cls <= ET_LONG && p5const(n)) {
        struct p5q v = p5qval(n);
        int64_t x = v.ok ? v.n / v.d : 0;
        int negs;

        /* Fixed (#1328): a lone decimal literal by its written value
           (q.q=4294967295 wraps, its Long -1 does not) */
        if (p5literal(n, &negs) && exprtyping_decwhole(n, &x))
            v.ok = TRUE;
        if (!v.ok || x < -32768 || x > (p5pattern(n) ? 65535 : 32767))
            typewarn(W_QUICKWRAP);
    }
    if (exprtyping_constfrac(n))
        typewarn(W_CONSTFRAC);
    if (p5decpattern(n))
        typewarn(W_DECPATTERN);
}

/* W4: a later index without runtime
   error checking that is one element, written by the pass, is narrowed
   (#1179: makelmul reads only the low
   word): one integer constant whose code stays the build's (ELF_NARROW:
   a move.w), one Byte, Word or Quick value fetched in its own type
   (ELF_NARROW: the conversion to Long without its ext.l); root->dt the
   Long the index is taken as */
static void p5idxnarrow(struct p5node *root)
{
    struct exprnode *x = root->x;

    if (root->t.kind == ETN_CONST) {
        if ((root->flags & P5F_BUILD) && (x->tafter == T_LONG || x->tafter == T_QUICK)
            && !(x->lflags & ELF_FFP))
            x->lflags |= ELF_NARROW;
        return;
    }
    if (root->t.kind != ETN_VAR || root->lkind != P5L_CONT
        || (root->dt != T_BYTE && root->dt != T_WORD && root->dt != T_QUICK))
        return;
    x->tafter = T_LONG;
    x->lflags = (x->lflags & ~(ELF_RAW | ELF_DROP)) | ELF_CONV | ELF_NARROW;
    root->dt = T_LONG;
}

/* the evaluation is built (asked: the type asked for, unk: none): the
   typing pass; TRUE: its code is the pass's, *type the type it gets
   (e: the evaluation's node) */
static BOOL p5end(UWORD asked, WORD unk, UWORD *type, struct exprnode *e, WORD push, BOOL cond, BOOL wide)
{
    struct p5node *root = NULL;
    struct exprtyping_result res;
    struct expract *a;
    BOOL relax, pair, case48;
    UWORD want, S;
    BOOL kfold;                     /* the constant as the wanted type's value (D2) */
    ULONG kv = 0;

    constknown = FALSE;             /* p5constresult */
    evalctype = 0;
    if (!p5nm)
        return FALSE;
    p5nm--;
    relax = p5mk[p5nm].relax;
    if (!p5mk[p5nm].bad && p5sp == p5mk[p5nm].sp + 1)
        root = p5stk[p5sp - 1];
    p5sp = p5mk[p5nm].sp;
    if (root && root->depth > P5DEPTH)
        conmemerr();                /* "Expression too Complex": deeper than the pass types */
    if (!root || constmode || asked == T_STRING || p5hasstr(&root->t)) {
        if (root && !constmode && p5hasbig(&root->t))
            overerr();              /* #1250: no 48.16 constant without the pass */
        if (relax)
            illoperr();
        if (root) {
            /* an operand of the inline assembler: its value by the classes
               under a wanted Long, its code none; a tree with a
               string: the build's code, its constant divisors each typed
               by the classes as an evaluation of its own */
            unsigned warn;
            BOOL cls = constmode && !exprtyping_classify(&root->t, ET_LONG, &warn);
            int64_t w;

            if (cls) {
                p5decimal(&root->t, ET_LONG);   /* #1321, #1328 */
                if (p5pointbig(&root->t, &w))
                    typewarn(W_DECWRAP);        /* #1328 */
            }
            p5divcheck(&root->t, cls);  /* "Division by Zero" */
            if (cfetchmode || constmode)
                p5constresult(root, TRUE, cls);
        }
        return FALSE;
    }
    /* an address asked for is a Long (no caller asks for one); no type asked (unk) wants none */
    want = unk ? 0 : asked == T_ADDR ? T_LONG : asked;
    root->t.case48 = (UBYTE)(wide && evalcase48);
    root->t.casew = (UBYTE)(wide ? evalcasew : 0);    /* #1321 */
    if (wide) {
        /* a Case: whether it is a plain constant (selcasefits, #1238) */
        const struct exprtyping_node *k = root->t.kind == ETN_NEG ? root->t.l : &root->t;

        if (k->kind == ETN_CONST && p5const(&root->t)) {
            int64_t w;

            /* Fixed (#1325): a literal with a point by its written whole
               value (p5pointlit), not its Float's.  Fixed (#1327): a
               decimal literal beyond the Long range compared by its
               written value (exprtyping_bigcase) by that value, which no
               value of the Select holds (not its low 32 bits) */
            p5caseq = p5pointlit(&root->t, &w) || exprtyping_bigcase(&root->t, &w) ? p5qint(w) : p5qval(&root->t);
            p5caseok = p5caseq.ok;
        }
    }
    if (wide && root->t.casew) {
        /* Fixed (#1334): a literal with a point whose written value is
           whole and beyond the Long range as the Case of a Byte, Word or
           Long Select is the whole literal of that value (Case
           4294967294.0 as Case 4294967294; p5caseq keeps its value) */
        int64_t w;
        struct exprtyping_node *k = p5pointk(&root->t, &w);

        if (k && !p5fits(w, T_LONG))
            p5wholelit(k, w);
    }
    p5cmpwhole(&root->t);
    p5calcwhole(&root->t, want);
    p5typewarn(&root->t, want);
    if (wide && !p5caseok && p5const(&root->t)) {
        /* Fixed (#1302): a Case that is an operation of constants
           ($80+$10), classed: its value, for a Byte or Word Select
           (selcasefits) */
        struct p5q v = p5qdec(&root->t);

        if (v.ok && v.d == 1 && v.n >= 128 && v.n <= 65535) {
            p5caseq = v;
            p5casefold = TRUE;
        }
    }
    if (exprtyping_type(&root->t, want, &res))
        illoperr();                 /* refused by the classes */
    p5divcheck(&root->t, TRUE);     /* "Division by Zero", before any code */
    /* a literal Case of a 48.16 Select beyond the Quick range is a 48.16
       constant of its written value, compared as the pair (#1250) */
    case48 = wide && root->t.case48 && p5case48(root);
    /* a Select's 48.16 value is kept as 48.16 (#1216; a Quick or 16.16
       Select as before) */
    pair = (wide && res.consumer != ETC_BOOL && res.fmt == ETF_Q48) || case48;
    if (!pair) {
        p5lowmark(root, &res, want);    /* first: under a Word or Byte the chain in 32 bits */
        if (res.fmt == ETF_Q48 && root->t.kind == ETN_BIN && root->t.op == ETO_MUL && root->t.o.path == ETY_Q48) {
            /* P4, P3, P2: a product at the top taken as a Quick
               (saturated) or as its low 32 bits (a wanted Word or Byte; a
               power of two then lsl.l, two 16.16 factors qmw, not
               p5mixfloor's routine) */
            if (res.consumer == ETC_SAT)
                root->flags |= P5F_SATTOP;
            else if (res.consumer == ETC_FLOOR && (want == T_WORD || want == T_BYTE)
                     && (p5pow2mul(&root->t)
                         || (p5mixkind(root->t.l) == 2 && p5mixkind(root->t.r) == 2
                             && !(p5const(root->t.l) && p5const(root->t.r)))))
                root->flags |= P5F_LOWTERM;
        }
        if (!(root->flags & P5F_LOWTERM))
            p5mixfloor(root, &res);
    }
    /* the left-shift wrap at the top under a Quick destination (J): the
       Long converts wrapped, not saturated */
    if (want == T_QUICK && (root->t.exc & ETX_SHIFTWRAP))
        e->lflags |= EVF_QWRAP;
    /* a folded constant whose value
       a wanted type takes is written as that type's value, without its
       conversion or minus signs at run time, where it fits that type
       (kfold).  Not in a constant evaluation (cfetchmode: its code and
       the libraries it may use stay) */
    kfold = !relax && !pair && !cfetchmode && want >= T_BYTE && want <= T_FLOAT && res.fmt != ETF_Q48
            && res.consumer != ETC_BOOL && p5const(&root->t);
    if (kfold) {
        /* the pass's value as its conversion gives it */
        int negs;

        if (want == T_QUICK && (root->t.exc & ETX_SHIFTWRAP) && root->t.cls == ET_QUICK
            && p5norm(res.t) != want && p5qval(&root->t).ok)
            /* Fixed (#1352): a left shift of Quick class at the top under
               a Quick destination whose value is beyond the Quick range
               (q.q=20000.5 LSL 2) is the low 32 bits of its 16.16 form,
               the value of the variable form (qa LSL 2), folded here (the
               user's decision of 2026-12-10, round first-release, "A
               constant left shift at the top under a Quick destination:
               fold it": the value of the variable form, with
               the warning
               shiftwrap, p5typewarn); it was read as a Float and converted
               at run time by floattoquick, which with runtime error and
               overflow checking stopped with "OverFlow Error".  One whose
               48.16 value wraps to -2^63 (q.q=0.5 LSL 48) is -2^47 (cls_rq,
               #1364), its low 32 bits 0 */
            kfold = p5encode(root, T_QUICK, FALSE, &kv);
        else
            kfold = p5norm(res.t) != want
                    && (p5literal(&root->t, &negs) ? p5litconv(root, res.t, want, &kv)
                                                   : p5constconv(root, res.t, want, &kv));
    }
    if (p5casebits && !cfetchmode) {
        /* Fixed (#1302): the Case evaluated again in the type of its Byte
           or Word Select (selcasefits): the byte or word it stands for,
           written as that type's value (no run-time conversion of a value
           with a point).  Not the end of a constant evaluation inside it
           (cfetchmode: the ~expr~ of Case ~144~, read again by docase),
           which cleared the note before the Case's own end: the Case was
           converted at run time, "OverFlow Error" with overflow checking
           where Case $90 matches */
        p5casebits = FALSE;
        if (!relax && !pair && (want == T_BYTE || want == T_WORD) && p5const(&root->t)) {
            kfold = TRUE;
            kv = (UWORD)p5caseq.n;
        }
    }
    /* the pass's code: the conversions of the raw Quicks (#1178) and
       getelement's spills of this evaluation whole longs */
    P5ACTS(a, root) {
        if (a->ctx[2] != evaldepth)
            continue;
        if (a->fn == cutact)
            a->fn = p5nop;
        else if (a->fn == spillact) {
            if (a->x & ACT_TWO) {
                a->x = ACT_TWO | 0x2e06;    /* move.l d6,d7 */
                a->y = 0x2c1f;              /* move.l (a7)+,d6 */
            } else
                a->x = 0x2f06;              /* move.l d6,-(a7) */
        }
    }
    /* a 48.16 or 16.16 / at the top under a wanted Byte, Word or Long
       gives its value towards zero as a Long itself (part 3, #1222: the
       consumer's cut once) */
    if (case48)
        p5constapply(root, 0, FALSE);   /* its pair (take 0) */
    else if (kfold)
        p5constset(root, kv, want);
    else {
        p5apply(root, res.t, FALSE, want);
        if (laterindex && !(debugga >> 8) && want == T_LONG && root->df == ETF_TYPE
            && (res.consumer == ETC_TYPE || res.consumer == ETC_FLOOR))
            p5idxnarrow(root);
    }
    switch (res.consumer) {
    case ETC_BOOL: S = T_WORD; break;
    case ETC_FLOOR: S = root->df == ETF_Q48 ? T_LONG : root->dt; break;
    case ETC_SAT:
        S = root->df == ETF_Q48 ? T_QUICK : root->dt;
        break;
    case ETC_TOFLOAT:
        S = root->df == ETF_Q48 ? T_FLOAT : root->dt;
        if (root->df == ETF_Q48)
            tokuse(q48tof);
        break;
    case ETC_FIT: S = root->df == ETF_Q48 ? T_LONG : root->dt; break;   /* only for 48.16 */
    default: S = root->df == ETF_Q48 ? T_QUICK : root->dt; break;
    }
    e->lflags |= EVF_P5;
    p5unit = TRUE;
    if (res.consumer == ETC_FIT && root->df == ETF_Q48)
        e->lflags |= EVF_FIT;
    e->left = (struct exprnode *)root;
    e->vtype = res.consumer;
    if (pair) {
        e->vtype = P5C_PAIR;
        e->lflags &= ~EVF_FIT;
        S = T_QUICK;
        p5wide = TRUE;
    } else if (res.consumer == ETC_FIT && cond && root->df == ETF_Q48) {
        /* the condition of If, While or Until tests the full value
           (type-system-rework task 4.6, "Comparisons compare the full
           value"): the two halves of the pair ORed, not the value as a
           Quick or its whole part (q*l with q=16384 and l=262144 is 2^32) */
        e->vtype = P5C_TEST;
        e->lflags &= ~EVF_FIT;
        S = T_LONG;
    } else if (res.consumer == ETC_FIT && push <= 0 && !cond) {
        /* no type word, no condition: as an assignment to a Quick takes it
           (its low 32 bits, the 16.16 value) */
        e->vtype = ETC_KEEP;
        e->lflags &= ~EVF_FIT;
        S = T_QUICK;
    } else if ((e->lflags & EVF_FIT) && push == 2) {
        /* the argument of an intrinsic: offered as a Quick, so that Int
           and Frac take it inline in their 48.16 form (evalbuild; task
           4.5), else the call with p5fit's type word */
        S = T_QUICK;
    } else if ((e->lflags & EVF_FIT) && push > 0) {
        /* the type got pushed (task 4.5): p5fit's Float form */
        tokuse(q48tof);
    }
    if (cfetchmode) {
        constknown = FALSE;
        /* the value of the constant */
        p5constresult(root, !pair && root->df == ETF_TYPE && S == root->dt, FALSE);
    }
    if (!pair && root->df == ETF_TYPE && S == root->dt)
        evalctype = p5constcode(root, &evalcvalue);     /* #1440: For */
    *type = S;
    return TRUE;
}

/* the 48.16 pair D(r)/D(r+1) where no type is wanted and the type got is
   pushed (Print, NPrint, Str$, a parameter of unknown type; spec
   compiler/expression-types, "Without a destination a 48.16 value is a
   Quick, a Long or a Float"; type-system-rework task 4.5), decided at run
   time: the Quick in D(r) when the value fits the Quick range, else the
   Long when it is whole and fits one, else its Float; the type in D(r+1),
   D(r+2) the scratch */
static void p5fit(UWORD r)
{
    UWORD t = r + 2;
    ULONG quick, frac, wide, long_end, quick_end;

    p5reg(t);
    p5w(0x2000 | (t << 9) | r);             /* move.l D(r),Dt */
    p5w(0xd080 | (t << 9) | t);             /* add.l Dt,Dt */
    p5w(0x9180 | (t << 9) | t);             /* subx.l Dt,Dt: the sign of the low part */
    p5w(0xb080 | (t << 9) | (r + 1));       /* cmp.l D(r+1),Dt */
    quick = p5bra(0x6700);                  /* beq.s .quick: it fits */
    p5w(0x4a40 | r);                        /* tst.w D(r): a fraction */
    frac = p5bra(0x6600);                   /* bne.s .float */
    p5w(0x3000 | (t << 9) | (r + 1));       /* move.w D(r+1),Dt */
    p5w(0x48c0 | t);                        /* ext.l Dt */
    p5w(0xb080 | (t << 9) | (r + 1));       /* cmp.l D(r+1),Dt: bits 47-63 one sign */
    wide = p5bra(0x6600);                   /* bne.s .float: beyond a Long */
    p5floor48(r);
    p5w(0x7003 | ((r + 1) << 9));           /* moveq #3,D(r+1): a Long */
    long_end = p5bra(0x6000);               /* bra.s .end */
    p5patch(quick);
    p5w(0x7004 | ((r + 1) << 9));           /* .quick: moveq #4,D(r+1): a Quick */
    quick_end = p5bra(0x6000);              /* bra.s .end */
    p5patch(frac);
    p5patch(wide);
    p5q48tof(r);                            /* .float */
    p5w(0x7005 | ((r + 1) << 9));           /* moveq #5,D(r+1): a Float */
    p5patch(long_end);
    p5patch(quick_end);
}

/* Int of the 48.16 pair D(r)/D(r+1) inline (the intrinsic's 48.16 form,
   intrinsic_q48; type-system-rework task 4.5, the user's answer of
   2026-11-28): the value towards zero as a Long in D(r), as the library's
   Int (Int(-1.75) = -1).  A negative value with a fraction gets 1 added
   to its whole part (the pair + $10000, its fraction then left out).
   Beyond the Long range the Long wraps (its low 32 bits, as every
   conversion to a whole number; the user's rule of 2026-11-28); with
   runtime error checking and the option "overflow checking"
   (b2opts.ovfcheck, the .xtra's word at byte 22) on, and not in a constant
   expression the compiler runs itself, as every overflow check of a
   conversion (overchk, blitz2.s:8573; the user's answer of 2026-11-28),
   that is the runtime error "OverFlow Error" (runerrlib's message,
   raised inline as BLITZ_RUNERR does: the message's address in d0,
   trap #0).  D(r+2) the scratch. */
static void p5int48(UWORD r)
{
    static const char over[] = "OverFlow Error";    /* 14 characters, a 0, a pad */
    UWORD t = r + 2, i;
    ULONG pos, nofrac, fits;

    p5reg(t);
    p5w(0x4a80 | (r + 1));                  /* tst.l D(r+1) */
    pos = p5bra(0x6a00);                    /* bpl.s .floor */
    p5w(0x4a40 | r);                        /* tst.w D(r): a fraction */
    nofrac = p5bra(0x6700);                 /* beq.s .floor */
    p5w(0x7000 | (t << 9));                 /* moveq #0,Dt */
    p5w(0x0680 | r);                        /* addi.l #$10000,D(r) */
    p5l(0x00010000UL);
    p5w(0xd180 | ((r + 1) << 9) | t);       /* addx.l Dt,D(r+1) */
    p5patch(pos);
    p5patch(nofrac);
    if ((debugga >> 8) && (b2opts.ovfcheck & B2OPT_ON) && !cfetchmode) {
        /* .floor: the whole part fits a Long, bits 47-63 one sign */
        p5w(0x3000 | (t << 9) | (r + 1));   /* move.w D(r+1),Dt */
        p5w(0x48c0 | t);                    /* ext.l Dt */
        p5w(0xb080 | (t << 9) | (r + 1));   /* cmp.l D(r+1),Dt */
        fits = p5bra(0x6700);               /* beq.s .fits */
        p5w(0x41fa);                        /* lea .msg(pc),a0 */
        p5w(6);
        p5w(0x2008);                        /* move.l a0,d0 */
        p5w(0x4e40);                        /* trap #0: the runtime error */
        for (i = 0; i < sizeof over; i += 2)    /* .msg: the text, its 0 and a pad */
            p5w((UWORD)((UBYTE)over[i] << 8 | (i + 1 < sizeof over ? (UBYTE)over[i + 1] : 0)));
        p5patch(fits);
    }
    p5floor48(r);                           /* .fits: bits 16-47 */
}

/* Frac of the 48.16 pair D(r)/D(r+1) inline (the intrinsic's 48.16
   form, as p5int48): the fraction of the magnitude with the sign of the
   argument as a Quick in D(r), as fracquick (Frac(-1.25) = -0.25); it
   always fits a Quick.  The low word of the negated pair is that of the
   negated low part. */
static void p5frac48(UWORD r)
{
    ULONG pos, done;

    p5w(0x4a80 | (r + 1));                  /* tst.l D(r+1) */
    pos = p5bra(0x6a00);                    /* bpl.s .pos */
    p5w(0x4480 | r);                        /* neg.l D(r): the magnitude */
    p5w(0x4840 | r);                        /* swap D(r) */
    p5w(0x4240 | r);                        /* clr.w D(r) */
    p5w(0x4840 | r);                        /* swap D(r): its fraction word */
    p5w(0x4480 | r);                        /* neg.l D(r) */
    done = p5bra(0x6000);                   /* bra.s .done */
    p5patch(pos);
    p5w(0x4840 | r);                        /* .pos: swap D(r) */
    p5w(0x4240 | r);                        /* clr.w D(r) */
    p5w(0x4840 | r);                        /* swap D(r) */
    p5patch(done);
}

/* the end of the evaluation e of the pass's code: its value taken as the
   pass says (push > 0: the type got is pushed) */
static void p5exit(struct exprnode *e, WORD push)
{
    const struct p5node *p = P5(e->left);
    UWORD r = regat;

    if (e->vtype == P5C_PAIR) {
        /* a Select's value with a fraction (#1216): as 48.16 */
        if (p->df != ETF_Q48) {
            p5reg(r + 1);
            p5widen(r, p->dt);
        }
        return;
    }
    if (e->vtype == P5C_TEST) {
        pokewd(0x8080 | (r << 9) | (r + 1));        /* or.l D(r+1),D(r) */
        return;
    }
    if (p->df != ETF_Q48)
        return;
    switch (e->vtype) {
    case ETC_FLOOR: p5floor48(r); break;
    case ETC_SAT: p5sat(r); break;
    case ETC_TOFLOAT: p5q48tof(r); break;
    case ETC_FIT:
        if (e->lflags & EVF_INTINT) {
            p5int48(r);
            break;
        }
        if (e->lflags & EVF_INTFRAC) {
            p5frac48(r);
            break;
        }
        if (push > 0) {
            p5fit(r);
            break;
        }
        /* a condition: a Quick when the value fits one, else its whole part */
        p5reg(r + 2);
        pokewd(0x2000 | ((r + 2) << 9) | r);        /* move.l D(r),D(r+2) */
        pokewd(0xd080 | ((r + 2) << 9) | (r + 2));  /* add.l D(r+2),D(r+2) */
        pokewd(0x9180 | ((r + 2) << 9) | (r + 2));  /* subx.l D(r+2),D(r+2): the sign */
        pokewd(0xb080 | ((r + 2) << 9) | (r + 1));  /* cmp.l D(r+1),D(r+2) */
        pokewd(0x6708);                             /* beq.s: it fits */
        p5floor48(r);
        break;
    default: break;                 /* its low 32 bits: the 16.16 value */
    }
}

/* the unit a (its actions) is built: the registers of the typing pass's
   code, its register pairs and the right operands it computes one
   register higher (p5shift: also those of evaluations inside it, not
   the arguments of a call), fit
   d0-d7 (#1185, design decision 10: refused when the expression is
   built, as exprtree_pre's check; the line is the statement's) */
static void p5check(const struct expract *a)
{
    for (; a; a = a->next) {
        UWORD r = a->ctx[0], need = r;

        if (a->fn == p5binopact) {
            const struct p5node *p = P5(a->x), *L = P5(p->t.l), *R = P5(p->t.r);

            need = r + 1 + (L->df == ETF_Q48) + (R->df == ETF_Q48);
            if (p->df == ETF_Q48 && need < r + 1)
                need = r + 1;
            if (p->t.o.path == ETY_SHIFT && p->df == ETF_Q48 && need < r + 2)
                need = r + 2;       /* p5shiftop: the count in D(r+2) */
        } else if (a->fn == p5negact || a->fn == p5notact) {
            const struct p5node *p = a->fn == p5negact ? P5(a->x) : P5(a->p);

            if (P5(p->t.l)->df == ETF_Q48 || p->df == ETF_Q48)
                need = r + 1;
        } else if (a->fn == evalexit) {
            const struct exprnode *e = a->p;

            if ((e->lflags & EVF_P5) && (P5(e->left)->df == ETF_Q48 || e->vtype == P5C_PAIR))
                need = r + ((e->lflags & EVF_FIT) || e->vtype == ETC_SAT ? 2 : 1);
        }
        if (need > 7) {
            regsout();              /* "Expression too Complex" */
            return;
        }
    }
}

/* ------------------------------------------------------ the Case of a Select
   No asm counterpart (#1441, design in openspec: compiler-select-case).  The
   value of a numeric Select stays in d0 while its Cases are compared; a value
   the pass computes in 48.16 (T_SELWIDE, eval.h; #1216, decisions "the
   Select value with a fraction", "only a 48.16 Select is wide") as 48.16 in
   d0/d1.  A Case is evaluated in the registers above it, as the right
   operand of value=case, and compared with it or with a converted copy.
   The original kept the value on the stack until End Select. */

/* the registers the value of a Select of type st has */
#define SELREGS(st) ((st) == T_SELWIDE ? 2 : 1)

/* the value of a numeric Select of type st in d0 (d0/d1) on the stack, and
   back; a Byte or Word as a long too */
void selpush(UWORD st)
{
    if (st == T_SELWIDE)
        pokel(0x48e7c000UL);                /* movem.l d0-d1,-(a7) */
    else
        pokewd(0x2f00);                     /* move.l d0,-(a7) */
}

void selpull(UWORD st)
{
    if (st == T_SELWIDE)
        pokel(0x4cdf0003UL);                /* movem.l (a7)+,d0-d1 */
    else
        pokewd(0x201f);                     /* move.l (a7)+,d0 */
}

/* the emitter's state before a Case's evaluation, and back: its code (a
   constant's load) taken back */
static ULONG p5casepc, p5casebig;
static WORD p5casenomem;

static void casestart(void)
{
    p5casepc = pc;
    p5casebig = bigpc;
    p5casenomem = nomemleft;
}

static void casetake(void)
{
    pc = p5casepc;
    bigpc = p5casebig;
    nomemleft = p5casenomem;
}

/* (#1238): the Case just evaluated is a constant (p5caseok, no
   48.16 value) whose value the type st of the Select holds exactly: a
   whole number in the range of a Byte, Word or Long Select; for a Quick
   Select a value of its range, read as a Quick (as beside a Quick in a
   comparison, "A constant with a point is read by its operands"); for a
   Float Select every constant (the comparison is in Float).  Fixed
   (#1302): also a whole constant from 128 to 255 under a Byte Select and
   from 32768 to 65535 under a Word Select (a literal, a #constant, an
   operation of constants: p5casefold, a whole value with a point): the
   byte or word it stands for, as in the original ("Case $90" matches
   a.b=$90).  Its code is taken back and selcase evaluates it again in st:
   the value of the exact comparison.  The decision reads no code, so it
   is the same in a pass without room for the code. */
static BOOL selcasefits(UWORD st)
{
    int64_t n = p5caseq.n, d = p5caseq.d, lo, hi;
    BOOL bits;

    if (p5wide || (!p5caseok && !p5casefold))
        return FALSE;
    st = p5norm(st);
    bits = d == 1 && ((st == T_BYTE && n >= 128 && n <= 255) || (st == T_WORD && n >= 32768 && n <= 65535));
    if (bits) {
        p5casebits = TRUE;      /* p5end: its value written as the byte or word */
        casetake();
        return TRUE;
    }
    if (!p5caseok)
        return FALSE;
    switch (st) {
    case T_BYTE: lo = -128; hi = 127; break;
    case T_WORD: lo = -32768; hi = 32767; break;
    case T_LONG: lo = -2147483647 - 1; hi = 2147483647; break;
    case T_QUICK:
        if (n < -32768 * d || n >= 32768 * d)
            return FALSE;
        lo = hi = 0;
        break;
    case T_FLOAT: lo = hi = 0; break;
    default: return FALSE;              /* a 48.16 or a string Select */
    }
    if (lo != hi && (d != 1 || n < lo || n > hi))
        return FALSE;
    casetake();
    return TRUE;
}

/* the type a Case of type type is compared in with a Select of type st
   (neither T_ADDR): the wider of the two, in which both values are exact
   (as a comparison, "Comparisons compare the full value"): a Float beside
   a Float, the wider whole type of two whole numbers, a Quick beside a
   Byte or a Word, else (a Long and a Quick, a 48.16 value) 48.16 */
static UWORD selcmptype(UWORD st, UWORD type)
{
    if (st == T_FLOAT || type == T_FLOAT)
        return T_FLOAT;
    if (st == T_SELWIDE || type == T_SELWIDE)
        return T_SELWIDE;
    if (st == T_QUICK || type == T_QUICK) {
        UWORD o = st == T_QUICK ? type : st;

        return o == T_LONG ? T_SELWIDE : T_QUICK;
    }
    return st > type ? st : type;
}

/* the long constant k compared with D(r), D(t) free */
static void selcmpk(ULONG k, UWORD r, UWORD t)
{
    if (!k)
        pokewd(0x4a80 | r);                 /* tst.l D(r) */
    else if ((LONG)k >= -128 && (LONG)k <= 127) {
        pokewd(0x7000 | (t << 9) | (UBYTE)k);       /* moveq #k,D(t) */
        pokewd(0xb080 | (r << 9) | t);      /* cmp.l D(t),D(r) */
    } else {
        pokewd(0x0c80 | r);                 /* cmpi.l #k,D(r) */
        pokel(k);
    }
}

/* the Case, a constant of the value k in the type st of the Select,
   compared with the Select's value */
static void selcmpconst(UWORD st, ULONG k)
{
    if (st == T_BYTE)
        k = (UBYTE)k;
    else if (st == T_WORD)
        k = (UWORD)k;
    else {
        selcmpk(k, 0, 1);
        return;
    }
    if (st == T_WORD)
        pokewd(k ? 0x0c40 : 0x4a40);        /* cmpi.w #k,d0, tst.w d0 */
    else
        pokewd(k ? 0x0c00 : 0x4a00);        /* cmpi.b #k,d0, tst.b d0 */
    if (k)
        pokewd((UWORD)k);
}

/* the Case of a 48.16 Select, a constant of the value k in the type type,
   compared with the Select's value as two immediates; FALSE: a Float */
static BOOL selcmpconst48(UWORD type, ULONG k)
{
    int64_t v;
    ULONG ne;

    switch (type) {
    case T_BYTE: v = (int64_t)(BYTE)k * 65536; break;
    case T_WORD: v = (int64_t)(WORD)k * 65536; break;
    case T_LONG: v = (int64_t)(LONG)k * 65536; break;
    case T_QUICK: v = (LONG)k; break;
    default: return FALSE;
    }
    casetake();
    selcmpk((ULONG)v, 0, 2);                /* the low parts */
    ne = p5bra(0x6600);                     /* bne.s: not equal */
    selcmpk((ULONG)((uint64_t)v >> 32), 1, 2);      /* the high parts */
    p5patch(ne);
    return TRUE;
}

/* the 48.16 pairs D(a)/D(a+1) and D(b)/D(b+1) compared */
static void selcmp48(UWORD a, UWORD b)
{
    pokewd(0xb080 | (a << 9) | b);          /* cmp.l D(b),D(a) */
    pokewd(0x6602);                         /* bne.s: not equal */
    pokewd(0xb080 | ((a + 1) << 9) | (b + 1));      /* cmp.l D(b+1),D(a+1) */
}

/* the value of type type in D(r) as the 48.16 pair D(r)/D(r+1) */
static void selwiden(UWORD r, UWORD type)
{
    if (type == T_BYTE)
        pokewd(0x4880 | r);                 /* ext.w D(r) */
    p5widen(r, type == T_BYTE ? T_WORD : type);
}

/* (Fixed (#1238)): the Case's value of type type (T_SELWIDE: a 48.16
   value) in the registers above the value of the Select of type st compared
   with it, both exact in the type selcmptype gives; the flags for docase's
   bne.  The original converted every Case to st (Select w matched Case 3.5
   with w=3, Case l with l=70003 w=4467).  The Select's value stays as it
   is, a copy is converted. */
static void selcompare(UWORD st, UWORD type)
{
    UWORD c = SELREGS(st), k = selcmptype(st, type), v;

    v = c + SELREGS(type);                  /* free: the copy */
    if (k == T_SELWIDE) {
        if (type != T_SELWIDE)
            selwiden(c, type);
        if (st == T_SELWIDE)
            v = 0;
        else {
            v = c + 2;
            pokewd(0x2000 | (v << 9));      /* move.l d0,D(v) */
            selwiden(v, st);
        }
        selcmp48(v, c);
        return;
    }
    regat = c;
    if (type == T_SELWIDE)
        p5q48tof(c);                        /* under a Float Select */
    else if (type != k)
        convtype(type, k);
    if (st == k)
        v = 0;
    else {
        pokewd(0x2000 | (v << 9));          /* move.l d0,D(v) */
        if (st == T_SELWIDE) {
            pokewd(0x2001 | ((v + 1) << 9));        /* move.l d1,D(v+1) */
            p5q48tof(v);
        } else {
            if (st == T_BYTE)
                pokewd(0x4880 | v);         /* ext.w D(v) */
            regat = v;
            convtype(st, k);
        }
    }
    regat = 0;
    pokewd((k == T_BYTE ? 0xb000 : k == T_WORD ? 0xb040 : 0xb080) | (v << 9) | c);  /* cmp D(c),D(v) */
}

/* a Case that needs the registers of the Select's value: the value, of type
   deepst, saved in front of its evaluation in d0 up (deeppush, the before
   of evalunit), then the Case's value of type type moved up and the
   Select's taken back, as if it had been kept */
static UWORD deepst;

static void deeppush(UWORD type)
{
    (void)type;
    selpush(deepst);
}

static void deeppull(UWORD st, UWORD type)
{
    UWORD c = SELREGS(st);

    if (type == T_SELWIDE)
        pokewd(0x2001 | ((c + 1) << 9));    /* move.l d1,D(c+1) */
    pokewd(0x2000 | (c << 9));              /* move.l d0,D(c) */
    selpull(st);
}

/* where the Case's expression begins, to read it again.  Fixed (#1358): a
   Case whose first character comes from a constant maker is read again from
   its '~' in the line (cmakeline, taken here: the evaluation changes
   cmakeat), not from cmakebuff, which a later ~expr~ of the Case has
   overwritten (Case ~1~~2~ compared with 2) */
struct caseplace {
    UBYTE *at, *prev;
    WORD a6qf[2], oqf;
    UWORD lc;
};

static void caseback(const struct caseplace *p)
{
    srcptr = p->at;
    prevloc = p->prev;
    lasta6qf[0] = p->a6qf[0];
    lasta6qf[1] = p->a6qf[1];
    oldqflag = p->oqf;
    lastchar = p->lc;
}

/* the Case read here compared with the value of the numeric Select of type
   st in d0 (d0/d1), which is kept; the flags for docase's bne.  Fixed
   (#1238): the Case evaluated as itself (no wanted type, a 48.16 value
   kept) and compared with the Select's value exactly, in the wider of the
   two types; the original converted it to the Select's type first.  A
   constant the Select's type holds exactly is read again in that type.

   A Case that needs all of d0 to d7 does not fit beside the value: the
   build notes it (regtry, regfull) and writes no code; the Case is read
   again, its warnings given already, with d0 free and the value pushed. */
void selcase(UWORD st)
{
    const struct caseplace at = { srcptr, cmakeline(prevloc), { lasta6qf[0], lasta6qf[1] }, oldqflag, lastchar };
    UWORD type = 0, ks = p5norm(st);
    BOOL deep = FALSE, taken;
    UBYTE warn = 0;
    ULONG k;

    casestart();
    for (;;) {
        evalwide = TRUE;
        evalcase48 = st == T_SELWIDE;       /* #1250: its literal a 48.16 constant */
        /* #1321: the width of a whole Select, a Case of it an equality */
        evalcasew = ks == T_BYTE ? 8 : ks == T_WORD ? 16 : ks == T_LONG ? 32 : 0;
        regfull = FALSE;
        regtry = !deep;
        regat = deep ? 0 : SELREGS(st);
        bakup();
        evalunit(0, &type, -1, deep ? deeppush : NULL);
        evalcase48 = FALSE;
        evalcasew = 0;
        if (!regfull)
            break;
        regfull = FALSE;
        deep = TRUE;
        deepst = st;
        warn = typewarnhold();
        caseback(&at);
        type = 0;
    }
    if (deep)
        typewarnasmend(warn);
    taken = selcasefits(st);
    if (taken) {
        caseback(&at);
        type = st;
        evalcaseagain = TRUE;               /* #1328 */
        regat = deep ? 0 : SELREGS(st);
        bakup();
        evalunit(0, &type, 0, deep ? deeppush : NULL);
        evalcaseagain = FALSE;
        if (evalconstas(ks, &k)) {
            casetake();
            selcmpconst(ks, k);
            regat = 0;
            return;
        }
    } else if (p5wide) {
        p5wide = FALSE;
        type = T_SELWIDE;
    } else if (type == T_STRING)
        noconerr();                         /* as a Case of a numeric Select */
    else if (st == T_SELWIDE && evalctype && selcmpconst48(p5norm(evalctype), evalcvalue)) {
        regat = 0;
        return;
    }
    type = p5norm(type);
    if (deep)
        deeppull(st, type);
    selcompare(ks, type);
}
