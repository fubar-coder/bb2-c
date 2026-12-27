/*
 * tokens1.c - chunk 08, blitz2.s 12136-13326: built-in token handlers
 * part 1 (DefType, MaxLen, Free/Use, Else, CERR/CNIF/CSIF, Restore/Read/
 * Data, DC/DCB/DS/Even, Shared, Include/XInclude/IncBin, Macro,
 * Select/Case/Default/End Select, Repeat/Forever/Until, If/While).
 * See notes/survey-08.md.
 *
 * Statement handlers are entered after getchar3 (c = current char/token,
 * asm d0 + Z flag = eos(c)).  doline re-reads the current char with reget()
 * after a handler, so where the asm ended with `bra getchar3` / `bra reget`
 * / `bra bakup` the C code calls that routine too (it updates lastchar /
 * srcptr) and returns.
 */
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "blitz2.h"
#include "stackcheck.h"
/* a template long (two UWORDs, high first) - avoids type-punned L_() reads
   of UWORD arrays */
static inline ULONG tl(const UWORD *p)
{
    return ((ULONG)p[0] << 16) | p[1];
}


/* ======================================================= templates / data */

/* blitz2.s:12165 maxprep1 / maxprep2 (6 bytes) */
UWORD maxprep1[] = {
    0x45ED, 0x0000,                    /* +0   maxprep1 lea 0(a5),a2 */
    0x200A,                            /* +4   maxprep2 move.l a2,d0 */
};

/* blitz2.s:12247 free..freef (6 bytes); free+2 and free+4 patched by dofree */
UWORD free_[] = {
    0x266D, 0x0000,                    /* +0   free move.l 0(a5),a3 */
    0xD6C0,                            /* +4   add d0,a3 (add.l: Fixed (#939)) */
};

/* blitz2.s:12348 rescode / rescode2 (12 bytes); rescode+6 and rescode2+2
   are patched by uselib (chunk 04) with the data pointer's a5 offset */
UWORD rescode[] = {
    0x2B7C, 0x0000, 0x0000, 0x0000,    /* +0   rescode move.l #0,0(a5) */
    0x2B40, 0x0000,                    /* +8   rescode2 move.l d0,0(a5) */
};

/* blitz2.s:12847 macline dc 0 */
WORD macline;

/* blitz2.s:12962 thetst1..negbr (20 bytes) */
UWORD thetst1[] = {
    0x4A00,                            /* +0   thetst1 tst.b d0 */
    0x4A40,                            /* +2   thetst2 tst.w d0 */
    0x4A80,                            /* +4   thetst3 tst.l d0 */
    0x4A9F,                            /* +6   thetst4 tst.l (a7)+ ;Any Length? */
    0x4EAE, 0xFFD0,                    /* +8   thetst5 jsr -48(a6) (SPTst: d1) */
    0x6700, 0xFFFE,                    /* +12  posbr beq posbr */
    0x6600, 0xFFFE,                    /* +16  negbr bne negbr */
};

/* blitz2.s:13014 firstsel dc.l 0 */
struct selnode *firstsel;

/* blitz2.s:13015 selpushb..endsel (26 bytes).  DIFF: and #255,d0 as Devpac
   encodes it (andi, $0240) like the compiler of the CD (2.10, docs/v2.10):
   the programs are byte-identical to those of 2.10; the reference build
   (vasm) has $C07C */
UWORD selpushb[] = {
    0x0240, 0x00FF,                    /* +0   selpushb and #255,d0 */
    0x3F00,                            /* +4   selpushw move d0,-(a7) */
    0x2F00,                            /* +6   selpushl move.l d0,-(a7) */
    0x45EF, 0x0004,                    /* +8   selpushs lea 4(a7),a2 ;(a7)=len of string! */
    0x0240, 0x00FF,                    /* +12  selcomb and #255,d0 */
    0xB057,                            /* +16  selcomw cmp (a7),d0 */
    0xB097,                            /* +18  selcoml cmp.l (a7),d0 */
    0x6600, 0xFFFE,                    /* +20  selbne bne selbne */
    0x504F,                            /* +24  endsel addq #8,a7 */
};

/* blitz2.s:13070 endselstr..endselstrf2 (10 bytes, used by popselect) */
UWORD endselstr[] = {
    0x225F,                            /* +0   endselstr move.l (a7)+,a1 */
    0x5149,                            /* +2   subq #8,a1 */
    0x7009,                            /* +4   moveq #9,d0 */
    0xD091,                            /* +6   add.l (a1),d0 */
    0x544F,                            /* +8   endselstrf addq #2,a7 ;for runtime errs! */
};

/* blitz2.s:13169 pcchk / clrst (6 bytes) */
UWORD pcchk[] = {
    0x3F3C, 0x7345,                    /* +0   pcchk move #"sE",-(a7) */
    0x42A7,                            /* +4   clrst clr.l -(a7) */
};

/* blitz2.s:13173 sellineat dc 0 / 13271 iflineat dc 0 */
WORD sellineat;
WORD iflineat;

/* ===================================================== DefType / MaxLen */

/* blitz2.s:12139 dodeftype */
void dodeftype(UWORD c)
{
    UWORD namelen;          /* asm d2 after getvname */
    struct type *t, *old, *vt;
    UWORD len;

    if (c != '.')
        syntaxerr();
    len = makename(&c);
    t = findtype((struct node *)&alltypes, len, NULL);
    if (!t)
        notypeerr();
    c = reget();
    if (eos(c)) {
        defaulttype = t;
        return;
    }
    /* deftype.l varlist... */
    old = defaulttype;
    defaulttype = t;
    for (;;) {                                  /* .loopz */
        c = getvname(c, &namelen);
        fetchvar(namelen, &vt, &c);
        if (c != ',')
            break;
        c = getchar3();
    }
    defaulttype = old;                          /* .done */
}

/* blitz2.s:12168 domaxlen - set a strings maximum length. */
void domaxlen(UWORD c)
{
    UWORD namelen;          /* asm d2 after getvname */
    struct var *v;
    struct type *t;
    WORD off;
    UWORD vtype, type;
    WORD vm;

    c = getvname(c, &namelen);
    v = fetchvar(namelen, &t, &c);
    vtype = calcvar(&v, &t, &c, &off);
    if ((vtype & 0xff) != T_STRING)
        mismatcherr();
    vm = varmode;
    if (c != '=')
        syntaxerr();
    if (!(vtype & TF_ADDRINA2)) {
        pokewda5s(maxprep1[0]);                 /* lea d3(a5|a4),a2 */
        pokewd((UWORD)off);
    }
    pokewd(maxprep2[0]);                        /* .already: move.l a2,d0 */
    regat++;                                    /* setsvars resets it per statement */
    type = T_LONG;
    eval(&type);
    tokejsr(vm ? maxlen + 1 : maxlen);
}

/* ================================================================ Free/Use */

/* Fixed (#939): blitz2.s shifts the object number with lsl.w and adds it
   as a word (free/use `add d0,a3`, addrcode `add d0,a0`, toreg `adda.w`):
   from n << shift = $8000 on the object was addressed before the object
   table (the debugger's maximum check lets it through).  objlong tells
   whether the largest object of the maximum, (max - 1) << shift, is past
   $7FFF; only then the offset is computed as a long (objlongcode) and
   added with adda.l, so programs with smaller maxima (the defaults are far
   below) are compiled as before. */
int objlong(const UBYTE *e)
{
    UWORD max = *(const UWORD *)(e - 4);
    UWORD shifts = *(const UWORD *)(e - 2) & 63;

    if (!max)
        return 0;
    return shifts >= 16 || ((ULONG)(max - 1) << shifts) > 0x7fff;
}

/* the long object offset of objlong: dn = (ULONG)(UWORD)dn << shift.
   mulu #1 << shift,dn (the unsigned word times the object size); for a
   shift of 16 and more swap dn / clr.w dn and lsl.l for the rest. */
void objlongcode(UWORD dn, UWORD shifts)
{
    UWORD k;

    shifts &= 63;
    if (shifts < 16) {
        pokewd(0xc0fc | (dn << 9));             /* mulu #x,dn */
        pokewd((UWORD)(1 << shifts));
        return;
    }
    pokewd(0x4840 | dn);                        /* swap dn */
    pokewd(0x4240 | dn);                        /* clr.w dn */
    for (shifts -= 16; shifts; shifts -= k) {
        k = shifts < 8 ? shifts : 8;
        pokewd(0xe188 | ((k & 7) << 9) | dn);   /* lsl.l #k,dn */
    }
}

/* blitz2.s:12196 getmaxel after the index - its code (the object's
   maximum entry a->p): the check of the maximum with runtime error
   checking, the index times the object size */
static void maxelact(struct expract *a)
{
    UBYTE *e = a->p;
    UWORD opcode;
    WORD shifts;

    if (debugga) {
        /* check maximum overflow */
        pokewd(0xb07c | (regat << 9));         /* cmp #x,dn */
        pokewd(*(UWORD *)(e - 4));
        pokel(tl(maxchk));                      /* bcs */
        tokejsr(maxerr);
    }
    shifts = *(WORD *)(e - 2);                  /* .pen: # shifts */
    if (objlong(e)) {
        objlongcode(regat, (UWORD)shifts);
        return;
    }
    for (;;) {                                  /* .loop */
        opcode = regat | lslimm[0];
        if ((UWORD)shifts < 8) {                /* .under */
            pokewd(opcode | (shifts << 9));
            break;
        }
        pokewd(opcode);
        shifts -= 8;
        if (!shifts)
            break;
    }
}

/* blitz2.s:12196 getmaxel, *libp = the lib.  The asm kept the lib in the
   global mymaxlib (12251) for maxjsr; Free/Use now hand it over.  The
   offset is a long where objlong says so (Fixed (#939)). */
static UBYTE *getmaxlib(UWORD c, struct blitzlib **libp)
{
    struct blitzlib *bl;
    UBYTE *e;
    UWORD type;

    if (!(c & 0x8000))
        syntaxerr();
    findtokeact(c & 0x7fff, &bl);
    if (LIBMAX_SHIFT(bl) == 0)
        freeerr();
    type = T_WORD;
    eval(&type);
    *libp = bl;
    e = LIBMAX_E(bl);
    if (debugga)
        tokuse(maxerr);
    emitact(maxelact, e, 0, 0);
    return e;
}

/* blitz2.s:12196 getmaxel (for Addr, which does not need the lib) */
UBYTE *getmaxel(UWORD c)
{
    struct blitzlib *bl;

    return getmaxlib(c, &bl);
}

/* blitz2.s:12262 maxjsr - asm: Z flag of the caller's move.l d1 */
static void maxjsr(struct blitzlib *bl, ULONG sub)
{
    if (!sub)
        nosuperr();
    makelibsub(bl, sub);
}

/* blitz2.s:12253 dofree - Fixed (#939): a long object offset, see objlong */
void dofree(UWORD c)
{
    struct blitzlib *bl;
    UBYTE *e = getmaxlib(c, &bl);

    free_[1] = *(UWORD *)(e - 6);               /* patched in place */
    free_[2] = objlong(e) ? 0xD7C0 : 0xD6C0;    /* add.l / add d0,a3 */
    pokecode(free_, freef);
    maxjsr(bl, *(ULONG *)(e - 10));
}

/* blitz2.s:12266 douse - Fixed (#939): a long object offset, see objlong */
void douse(UWORD c)
{
    struct blitzlib *bl;
    UBYTE *e = getmaxlib(c, &bl);

    use[1] = *(UWORD *)(e - 6);                 /* patched in place */
    use[2] = objlong(e) ? 0xD7C0 : 0xD6C0;      /* add.l / add d0,a3 */
    usef[-1] = *(UWORD *)(e - 6);
    usef[-1] += 4;
    pokecode(use, usef);
    maxjsr(bl, *(ULONG *)(e - 14));
}

/* ================================================================== Else */

/* blitz2.s:12279 doelse2 */
void doelse2(UWORD c)
{
    (void)c;
    doelse(getchar3());
}

/* blitz2.s:12280 doelse */
void doelse(UWORD c)
{
    struct ifnode *ifn = firstif;

    if (!ifn)
        noiferr();
    if ((ifn->kind & 0xff) == IFK_WHILE)
        illelseerr();
    /* DIFF: the asm poked $6000 in the high word and whatever d1's high
       word was in the low word (a placeholder, patched by EndIf) */
    pokel(0x60000000);
    doendif2(ifn, 0);
    forblockend(TRUE);
    ifn->brapc = pc;
    dothen(c);
}

/* =================================================== conditional compile */

/* blitz2.s:12293 docerr */
void docerr(UWORD c)
{
    getsp(c, namebuff);
    /* asm: pushes namebuff as the faked inline string of `bsr err` */
    err((const char *)namebuff);
}

/* blitz2.s:12299 docnif.  Fixed (#1267): a CNIF or CSIF after another on
   one line recurses (getchar_), its stack is checked (stackcheck.h) */
void docnif(UWORD c)
{
    ULONG value;

    stackcheck();
    (void)c;
    value = evalconst(NULL);
    bakup();
    compare(numcom(value), 5);                  /* asm comment says beq: index 5 = cifne */
}

/* blitz2.s:12942 collif - collect a comparison thingy.
   *c in: first char, out: next char.  Returns the cifbras index. */
static UWORD collif(UWORD *c)
{
    UWORD c1 = *c, c2, cond;

    if (!ifchar(&c1))
        syntaxerr();
    cond = c1;
    c2 = getchar3();
    *c = c2;
    if (ifchar(&c2)) {
        cond += 3 * (c2 + 1);
        if ((cond & 3) == 3)
            syntaxerr();
        *c = getchar3();
    }
    return cond;
}

/* blitz2.s:12306 docsif (its stack checked as docnif's) */
void docsif(UWORD c)
{
    UWORD cond;

    stackcheck();
    getsp(c, namebuff);
    c = getchar3();
    cond = collif(&c);
    getsp(c, namebuff2);
    compare(strcom(), cond);
}

/* blitz2.s:12339/12340 cifdont / cifdo */
static void cifdo(WORD flag)
{
    /* Fixed (#1269): blitz2.s:12340 pushes without a bound check;
       the 33rd nested CNIF/CSIF wrote behind concomstack[32] */
    if (concomsp == concomstack + (sizeof concomstack / sizeof concomstack[0]))
        cnifdeeperr();
    *concomsp++ = comflag;
    comflag = flag;
    if (!eos(getchar3()))
        syntaxerr();
    bakup();
}
static void cifdont(void) { cifdo(0); }

/* blitz2.s:12327-12337 */
void cifeq(int res) { if (res == 0) cifdo(-1); else cifdont(); }
void cifne(int res) { if (res != 0) cifdo(-1); else cifdont(); }
void ciflt(int res) { if (res < 0)  cifdo(-1); else cifdont(); }
void cifle(int res) { if (res <= 0) cifdo(-1); else cifdont(); }
void cifgt(int res) { if (res > 0)  cifdo(-1); else cifdont(); }
void cifge(int res) { if (res >= 0) cifdo(-1); else cifdont(); }

/* blitz2.s:1294 cifbras */
void (*const cifbras[12])(int res) = {
    ciflt, cifeq, cifgt, 0,
    cifle, cifne, cifle, 0,
    cifge, cifne, cifge, 0
};

/* blitz2.s:12315 compare - use subroutine in a0, cc in d1 to compare then
   enable or disable compilation accordingly.
   DIFF: the asm called the compare routine here and jumped to the cifbras
   entry with its CCR; the caller passes the routine's result instead. */
void compare(int res, UWORD cond)
{
    cifbras[cond](res);
}

/* ================================================== Restore / Read / Data */

/* blitz2.s:12351 dorestore - Restore 'label' */
void dorestore(UWORD c)
{
    struct label *lab;

    uselib(64535);
    c = reget();
    if (eos(c)) {
        /* .resbeg: restore to beginning... */
        tokejsr(getdstart);
        pokel(tl(rescode2));
        return;
    }
    lab = makealab(NULL);                       /* get label name! */
    pokewd(rescode[0]);
    addoff();                                   /* add offset */
    pokel(lab->data);
    pokewd(rescode[3]);
    if (!lab->pc) {                             /* is it outstanding? (the asm:
                                                   refs; a label inside a For
                                                   loop has one, #1440) */
        /* yes - tell it that reference is a DATA statement one */
        lab->refs->addr += 1;                   /* make odd - flag for data reference. */
    }
    /* .no: data label not outstanding...this not working!?!? */
}

/* blitz2.s:12384 doread */
void b2doread(UWORD c)
{
    UWORD namelen;          /* asm d2 after getvname */
    struct var *v;
    struct type *t;
    WORD off;
    UWORD vtype, basetype;
    UWORD *code, *codef;

    uselib(64535);
    for (;;) {                                  /* .loop */
        pokel(tl(dataget));
        c = getvname(c, &namelen);
        v = fetchvar(namelen, &t, &c);
        vtype = calcvar(&v, &t, &c, &off);
        if (vtype & TF_POINTER)
            vtype = (vtype & 0xff00) | T_ADDR;  /* pointer becomes an address! */
        if (!(vtype & 0xff))
            noleterr();                         /* read in a whole struct....later! */
        if (debugga) {
            pokewd(0x7000 | (vtype & 15));      /* moveq #type,d0 */
            tokejsr(datachk);
        } else if (chklayout)
            pokewd(0x548b);                     /* addq.l #2,a3: the type word
                                                   (pdt, #1438), unchecked */
        basetype = vtype & 0xff;                /* .norerr */
        if (basetype == T_STRING) {             /* .string */
            pokewd(stlenget[0]);                /* move.l (a3)+,-(a7) */
            if (!(vtype & TF_ADDRINA2)) {
                if (varmode) {
                    leaampl[1] = (UWORD)off;
                    pokel(tl(leaampl));
                } else {
                    leaamp[1] = (UWORD)off;     /* .sglobal */
                    pokel(tl(leaamp));
                }
            }
            tokejsr(varmode ? astring - 1 : astring);   /* .ok */
            lasta6 = -1;
            pokecode(stalign, stalignf);
        } else if (basetype == T_BYTE) {
            if (vtype & TF_ADDRINA2) {
                pokecode(dataletb2, dataletb2f);
            } else {                            /* .bimm */
                code = dataletb;
                codef = dataletbf;
                if (varmode) {
                    code = dataletbl;
                    codef = dataletblf;
                }
                code[2] = (UWORD)off;           /* .byteglobal (patched in place) */
                pokecode(code, codef);
            }
        } else {                                /* .notbyte */
            code = dataletw;
            if (basetype >= T_LONG)
                code = dataletl;
            if (vtype & TF_ADDRINA2) {          /* .word */
                pokewd(code[2]);
            } else {                            /* .imm */
                if (varmode)
                    code += 3;
                code[1] = (UWORD)off;           /* .wlglobal (patched in place) */
                pokel(tl(code));
            }
        }
        pokel(tl(dataput));                     /* .next */
        if (c != ',')
            return;
        c = getchar3();                         /* .more */
    }
}

/* blitz2.s:12483 getsize2 - .b/.w/.l -> 0/1/2 (none: 1, bakup) */
static UWORD getsize2(UWORD c)
{
    if (c != '.') {
        bakup();
        return 1;
    }
    c = getchar3();
    if (c == 'w')
        return 1;
    if (c == 'b')
        return 0;
    if (c != 'l')
        syntaxerr();
    return 2;
}

/* blitz2.s:12501 dodcb (= dodcb2) */
void dodcb(UWORD c)
{
    UWORD size;
    ULONG cnt, val;

    size = getsize2(c);
    cnt = evalconst2(&c);
    if (c != ',')
        syntaxerr();
    val = evalconst2(&c);                       /* to put in memory */
    /* Fixed (#37): a count of 0 emits nothing (no alignment either), a
       negative one is "Illegal Constant"; the original's do-while loops
       made 2^32 copies for 0 and took a negative count as unsigned */
    if ((LONG)cnt < 0)
        ilconsterr();
    if (!cnt)
        return;
    if (size == 0) {
        do pokebyte((UBYTE)val); while (--cnt);         /* .byte */
        return;
    }
    alignpc();
    if (size == 1) {
        do pokewd((UWORD)val); while (--cnt);           /* .word */
        return;
    }
    do {                                                /* .long */
        pokewd((UWORD)(val >> 16));
        pokewd((UWORD)val);
    } while (--cnt);
}

/* Fixed (#969): moves pc to `to` and writes the bytes it skips as 0, the
   way pokebyte writes (bounded by libat, nomemleft past it, bigpc).  The
   original's alignment (Even, Even4, Even8, alignpc: blitz2.s:12600-12612,
   pokewd: 8478-8479) and Ds (12532) move pc only: the bytes hold what the
   object buffer held there, with runtime error checking on the debug record
   undodebug withdrew, with Compile/Run the bytes of the previous compile.
   A pc that would wrap (Ds with a huge count) moves as in the original. */
void zeropc(ULONG to)
{
    ULONG at = pc;

    if (to > at) {
        if (at < libat)
            memset((void *)at, 0, (to < libat ? to : libat) - at);
        if (to > libat)
            nomemleft = -1;
        if (to > bigpc && !cfetchmode)
            bigpc = to;
    }
    pc = to;
}

/* blitz2.s:12532 dods - Fixed (#969): the storage is written as 0 */
void dods(UWORD c)
{
    UWORD size = getsize2(c);
    ULONG n = evalconst2(NULL);

    zeropc(pc + (n << size));
}

/* blitz2.s:12540 insasm2 */
static void insasm2(UWORD mode)
{
    asmlen = asmlen2;
    insasm(&dummyasm, pc, mode);
}

/* blitz2.s:12548 dodc
   DIFF: the asm poked d1 as left by asmconst (copyconst's text count) as a
   placeholder; C pokes asmlen2 (equal to it except for the indirect
   "pointer into the source" form).  The asm resolver overwrites it. */
void dodc(UWORD c)
{
    UWORD size = getsize2(c);

    asmbuff = namebuff;
    if (size == 0) {
        /* Byte! */
        do {                                    /* .bloop */
            c = getchar3();
            if (c == '"') {
                for (;;) {                      /* .qloop */
                    c = getchar3();
                    if (eos(c))
                        syntaxerr();
                    if (c == '"')
                        break;
                    pokebyte((UBYTE)c);
                }
                c = getchar3();                 /* .qdone */
            } else {                            /* .notq */
                bakup();
                c = asmconst();
                pc--;
                insasm2(17);
                pc++;
                pokebyte((UBYTE)asmlen2);
            }
        } while (c == ',');                     /* .bdone */
        return;
    }
    if (size == 1) {
        /* Word */
        alignpc();
        do {                                    /* .wloop */
            c = asmconst();
            insasm2(16);
            pokewd((UWORD)asmlen2);
        } while (c == ',');
        return;
    }
    /* Long! */
    alignpc();
    do {                                        /* .lloop */
        c = asmconst();
        insasm2(11);
        pokel((ULONG)asmlen2);
    } while (c == ',');
}

/* blitz2.s:12600 doeven4 - long align; Fixed (#969): pad bytes 0 */
void doeven4(UWORD c)
{
    (void)c;
    zeropc((pc + 3) & ~3UL);
}

/* blitz2.s:12605 doeven8 - phrase align; Fixed (#969): pad bytes 0 */
void doeven8(UWORD c)
{
    (void)c;
    zeropc((pc + 7) & ~7UL);
}

/* blitz2.s:12611 alignpc - Fixed (#969): the pad byte is written as 0 */
void alignpc(void)
{
    zeropc((pc + 1) & ~1UL);
}

/* blitz2.s:12610 doeven - word align (same address as alignpc) */
void doeven(UWORD c)
{
    (void)c;
    alignpc();
}

/* blitz2.s:12617 pdt - insert type of data item into code if runtime error
   checking is on.....  codes for data..... Dn, when 'D' means data, and
   n = 1 (byte) to 7 (string).  datasize: the asm's global datasize
   (12615), set by dodata, the only caller.  DIFF (#1438): in the whole
   program, also behind RunErrsOff: a Read of either side can come to it */
static void pdt(UWORD datasize)
{
    if (chklayout)
        pokedata2((UWORD)(('D' << 8) | (datasize & 0xff)));
}

/* blitz2.s:12629 dodata */
void dodata(UWORD c)
{
    UWORD want, type;
    ULONG val, raw, lenat, len;
    BOOL wrapped = FALSE, big;

    uselib(64535);
    bakup();
    want = sizespec2();                         /* get size of it into d1 */
    /* (eg. Data.w) */
    if (want != T_STRING) {
        do {                                    /* .more */
            pdt(want);
            type = want;
            val = fetchdata(&type, &raw);   /* raw: asm d3 */
            /* Fixed (#1328): a value written in decimal whose written
               value, with its sign, is a whole number beyond the Long
               range (up to 2^47-1; fetchdata, datadec) is, as a Data.l
               value, its low 32 bits with the warning decwrap, once per
               Data (Data.l 4294967301 5, Data.l 1e10 1410065408, as Dc.l;
               the user's decisions of 2026-12-11, round issues-2026-12,
               Q3: both, Data.f and Data.l); the original wrapped a
               whole one silently and refused one with a point ("Bad
               Data").  Data.b, Data.w and Data.q refuse it as before: "Bad
               Data", a whole one from 2^32 on "Numeric Over Flow" */
            big = datadecset && (datadec < INT32_MIN || datadec > INT32_MAX);
            if (big && want == T_LONG && type == T_FLOAT) {
                val = (ULONG)(uint64_t)datadec;
                type = T_LONG;
            }
            if (big && want != T_LONG && want != T_FLOAT && type != T_FLOAT
                && (datadec >= (int64_t)1 << 32 || datadec <= -((int64_t)1 << 32)))
                overerr();
            if (big && want == T_LONG && !wrapped) {
                typewarn(W_DECWRAP);
                wrapped = TRUE;
            }
            /* Fixed (#1366): a value with a point or an exponent whose
               written value is whole and inside the Long range is the
               whole literal of that value, sized as that one is (a Data.b
               from 128 to 255 and a Data.w up to 65535 the bit pattern of
               the width, as "Data.w 65535"; a larger one is bad data as
               its whole literal).  The original sized it as a Quick or a
               Float ("Data.w 3.0", "Data.l 2.0" bad data) and, under a
               Byte, refused it from 128 on.  A fraction stays as it was
               (Data.b cut, Data.w and Data.l bad data); Data.q, Data.f
               and the other values are not touched */
            if (type != want && datadecset && datapoint && !big
                && (want == T_BYTE || want == T_WORD || want == T_LONG)) {
                uint64_t mag = datadec < 0 ? (uint64_t)-datadec : (uint64_t)datadec;

                if (want == T_LONG || mag < (want == T_WORD ? 65536U : 256U)) {
                    val = (ULONG)(uint64_t)datadec;
                    type = want;
                }
            }
            if (type != want) {
                if (want == T_WORD) {
                    if (type != T_LONG || raw >= 65536)
                        baddaterr();
                } else if (want == T_BYTE) {    /* .notw */
                    if (type != T_WORD || raw >= 256)
                        baddaterr();
                } else if (want == T_QUICK) {
                    /* Fixed (#1074): fetchdata reads the '-' itself and
                       sizes the integer 32768, which does not fit a Quick
                       and comes back as the long 32768 negated: the
                       original refused "Data.q -32768" as bad data.  That
                       value is the Quick -32768 ($80000000) now; every
                       other long stays bad data, also "Data.q 32768"
                       (test compiler-data-quick-min) */
                    if (type != T_LONG || raw != 32768 ||
                        val != 0xffff8000UL)
                        baddaterr();
                    val = 0x80000000UL;
                } else {
                    baddaterr();                /* .notb */
                }
            }
            /* a Data.b value with a point and a fraction: the Byte keeps
               the value cut towards zero (consttype2, "Data.b -1.5" -1);
               the warning datafrac (change type-system-rework, I8) */
            if (want == T_BYTE && datafrac)
                typewarn(W_DATAFRAC);
            if (want < T_LONG)                  /* .dataok */
                pokedata2((UWORD)val);
            else
                pokedata2l(val);                /* .notword */
            c = reget();                        /* .next */
        } while (c == ',');
        return;
    }
    for (;;) {                                  /* .string */
        pdt(want);
        lenat = data2;
        pokedata2l(0);  /* DIFF: asm poked d0 (garbage) as length placeholder */
        len = 0;
        c = getchar3();                         /* .loop */
        if (!eos(c)) {
            if (c == '"') {
                for (;;) {                      /* .quoted */
                    c = getchar3();
                    if (eos(c))
                        notqerr();
                    if (c == '"')
                        break;
                    pokedata2b((UBYTE)c);
                    len++;
                }
                c = getchar3();                 /* .done2 */
            } else if (c != ',') {
                do {                            /* .loop2 */
                    pokedata2b((UBYTE)c);
                    len++;
                    c = getchar_();
                } while (c && c != ',');
            }
        }
        if (!nomemleft)                         /* .done */
            L_(lenat) = len;
        /* .nopoke - Fixed (#969): the original rounds data2 up to even
           (blitz2.s:12710-12711) and never writes the pad byte: with
           Compile/Run it holds the previous compile's byte. Written as
           0, pokedata2b bounds it like the string's bytes. */
        if (data2 & 1)
            pokedata2b(0);
        if (c != ',')
            return;
    }
}

/* ================================================================= Shared */

/* blitz2.s:12716 doshared - set up SHARED variables..... */
void doshared(UWORD c)
{
    WORD pm = procmode;
    struct node *last;
    struct var *g, *v;
    struct type *t;
    UWORD len;

    if (!pm)
        sharederr();
    procmode = 0;
    for (;;) {                                  /* .loop2 */
        c = getvname(c, &len);
        g = findvar((struct node *)&firstglob, len, &last);
        while (g) {                             /* .try2 */
            if (((g->flags ^ flagmask) & 0xff) == 0)
                dupsherr();
            g = (struct var *)findlab((struct node *)g, NAMEOFF_VAR, len, &last);
        }
        g = (struct var *)addhere(last, NAMEOFF_VAR, len);   /* .notfound */
        c = reget();                            /* asm: d0 from addhere's reget */
        v = fetchvar(len, &t, &c);
        memcpy(&g->offset, &v->offset, 10);     /* 5 words from +4 */
        if (flagmask & 2) {
            c = getchar3();
            if (c != ')')
                syntaxerr();
            c = getchar3();
        }
        if (c != ',')                           /* .done */
            break;
        c = getchar3();
    }
    procmode = pm;                              /* .done2 */
}

/* ============================================================== Includes */

/* blitz2.s:12760 doxinclude - do EXCLUSIVE (once only!) include */
void doxinclude(UWORD c)
{
    struct node *last;
    UWORD len;

    (void)c;
    len = makeiname(FALSE);                     /* as Include (#17) */
    if (findxinc(len, &last))
        return;                                 /* .done */
    addhere(last, NAMEOFF_XINC, len);
    doinc2(len);
}

/* blitz2.s:12772 doincbin.
   Fixed (#38, intended deviation): the original leaves the lock behind
   for a directory (the type test comes before the UnLock), the file open
   on a read error (readerr before the Close) and does not check Examine
   (an old content of macrobuff counts as the FileInfoBlock).  Here the
   lock is released before the errors, the file is closed before readerr,
   and a failed Examine is "Can't open Include". */
void doincbin(UWORD c)
{
    BPTR lk, fh;
    struct FileInfoBlock *fib;
    ULONG size, end;
    LONG r, ok, isdir;

    (void)c;
    makeiname(TRUE);                            /* Fixed (#17): ':' goes on */
    lk = Lock((CONST_STRPTR)namebuff, ACCESS_READ);
    if (!lk)
        noincerr();
    fib = (struct FileInfoBlock *)macrobuff;
    ok = Examine(lk, fib);
    isdir = fib->fib_DirEntryType >= 0;
    size = fib->fib_Size;                       /* length */
    UnLock(lk);
    if (!ok || isdir)
        noincerr();
    fh = Open((CONST_STRPTR)namebuff, MODE_OLDFILE);
    if (!fh)
        noincerr();
    end = pc + size;
    if (end > libat) {                          /* .over */
        nomemleft = -1;
        pc = end;
    } else {
        r = Read(fh, (APTR)pc, size);
        if (r == -1) {
            Close(fh);                          /* Fixed (#38): the original keeps it open */
            readerr();
        }
        pc += r;
    }
    Close(fh);                                  /* .close */
}

/* blitz2.s:12811 doinclude - do a standard include.
   Fixed (#17): after a quoted name only a comment or the line end
   (makeiname(FALSE)); a ':' is a syntax error, because doinc2 goes on
   with the next line (longjmp to passnxt) and would skip the rest of
   this one silently.  Continuing the line after an include is #996. */
void doinclude(UWORD c)
{
    (void)c;
    if (dirmode)
        illdirerr();
    doinc2(makeiname(FALSE));
}

/* blitz2.s:12818 doinc2 */
void doinc2(UWORD namelen)
{
    struct include *n;

    if (findinc(namelen, NULL))
        alincerr();
    n = (struct include *)addhere2((struct node *)&firstinc, NAMEOFF_INC, namelen);
    n->nbuf = 0;
    n->buf = NULL;
    n->buf = doallocerr(INCLEN, MEMF_PUBLIC);
    n->ptr = n->buf;
    srcptr = n->buf;
    n->fh = Open((CONST_STRPTR)namebuff, MODE_OLDFILE);
    if (!n->fh)
        noincerr();
    numincs++;
    host_incopen(n);
    /* DIFF: asm `move.l passstack,a7 / jmp passnxt` */
    longjmp(*passjmp, 1);
}

/* ================================================================= Macro */

/* text being gathered by domacro, handed to macputb/macputw */
struct macbuild {
    UBYTE *at;              /* asm a0: write position in macrobuff */
    WORD got;               /* asm d2: 0 = nothing got yet */
    ULONG colons;           /* ':' characters put since the last other
                               item (Fixed (#1206), see .mclean) */
};

/* the longest macro text: its length is a word (struct macro textlen,
   the resident format) */
#define MACTEXTMAX 65535

/* blitz2.s:12936 macputb.  Fixed (#964): also "Macro too Big" when the
   text gets longer than MACTEXTMAX bytes, as when macrobuff is full; one
   byte more is gathered, the ':' of a line end that .mclean removes
   before End Macro (the original checks only macrobufff, its macrobuff
   always has 8192 bytes) */
static void macputb(struct macbuild *mb, UWORD c)
{
    mb->got = -1;
    mb->colons = (UBYTE)c == ':' ? mb->colons + 1 : 0;
    *mb->at++ = (UBYTE)c;
    if (mb->at >= macrobufff || mb->at > macrobuff + MACTEXTMAX + 1)
        macbigerr();
}

/* blitz2.s:12933 macputw - high byte, then falls into macputb */
static void macputw(struct macbuild *mb, UWORD c)
{
    *mb->at++ = (UBYTE)(c >> 8);
    macputb(mb, c);
    mb->colons = 0;         /* a low byte $3A is no ':' (#1206) */
}

/* blitz2.s:12849 domacro */
void domacro(UWORD c)
{
    struct node *last;
    struct macro *m;
    struct macbuild mb;
    WORD coolnest;              /* blitz2.s:12845 coolnest dc 0 */
    UWORD len;
    ULONG n;

    (void)c;
    macline = linenumat;
    len = makename2(NULL);
    if (!len)
        syntaxerr();
    bakup();
    if (findmac(len, &last))
        dupmacerr();
    m = (struct macro *)addhere(last, NAMEOFF_MACRO, len);
    m->usecnt = 0;
    /* Fixed (#965): the original sets only usecnt (blitz2.s:12858) and
       writes text and textlen at .cdone: an error before End Macro
       ("Macro too Big", "Macro without End Macro") leaves them as the
       memory of addhere held, and freemacs (errcont freeemup) frees
       that text.  Cleared here, the half-built macro has no text. */
    m->text = NULL;
    m->textlen = 0;
    mb.at = macrobuff;
    mb.got = 0;                                 /* flag for nothing got yet! */
    mb.colons = 0;
    coolnest = 0;
    for (;;) {                                  /* .gather */
        c = getcharb();         /* get next character but not conditional stuff */
        if (c == 0) {
            if (!nextline())
                macenderr();
            if (!mb.got)
                continue;
            macputb(&mb, ':');                  /* .notend2 (58) */
            continue;
        }
        if (!(c & 0x8000)) {
            /* Fixed (#942): a leading ':' (right after the name) is
               skipped like the line end - blitz2.s stores it */
            if (c == ':' && !mb.got)
                continue;
            macputb(&mb, c);                    /* .notend2 */
            continue;
        }
        if (c == TOK_MACRO) {
            coolnest++;
        } else if (c == TOK_END) {
            c = getchar3();
            if (c == TOK_MACRO && --coolnest < 0)
                break;                          /* .macdone */
            /* .notem.  A plain char after End is put as a word
               ($00,char; the 0 ends the statement), spaces/comments after End are lost.
               Fixed (#968): when the line ends right after End (also
               after spaces or a comment), getcharb has stepped past the
               line's NUL and returns 0 (blitz2.s:7147-7158), and
               blitz2.s stored this 0 unchecked ($8002,$0000; .notem
               blitz2.s:12889-12893).  Only .gather handles a line end
               (blitz2.s:12863-12869), the getchar3 after End
               (blitz2.s:12884) does not call nextline: the stored 0
               ended the expanded line (the rest of the macro and of the
               calling line was never compiled; "If Without End If"), and
               the collector went on behind the line's terminator; in an
               include readinc then handed the same line out a second
               time (blitz2.s:11972-12018, "Syntax Error" at the Include
               line when it is End Macro).  As AmiBlitz3's do_Macro
               (AmiBlitz3.ab3:20944-20957 at 58a11658): before a line end
               (0, also for a comment) or a ':' only End is stored, and
               .gather reads the line end or the ':' again as after any
               other token.  AmiBlitz3 also stores only End before its
               statement End noa7 (doend2, 22682), which the port does
               not have. */
            macputw(&mb, TOK_END);
            if (c == 0 || c == ':') {
                bakup();                        /* .gather reads c again */
                continue;
            }
        }
        macputw(&mb, c);                        /* .notend */
    }
    /* .macdone: DIFF: asm `addq #4,a7` dropped the return into doline */
    dolineabort = 1;
    n = mb.at - macrobuff;
    /* clean up leading and trailing ':'s (only trailing ones here; the
       leading ones are skipped in .gather, Fixed (#942): blitz2.s kept a
       ':' right after the name, Macro a:1:End Macro gave ":1",
       blitz2.s:12904-12915).
       Fixed (#1206): blitz2.s looked back at the byte before each ':'
       and kept the ':' when that byte had bit 7 set, taking the ':' for
       the low byte of a token ($3A: BLibJsr $803A, CMove_, ...).  That
       byte is also the low byte of a whole token whose number has bit 7
       set (NOT $8089, OR, MOD, Print, Len, ...): a macro whose last line
       ended in such a token kept the ':' of its line end, and a calling
       line that went on after the macro was split there ("Syntax
       Error").  The gathering counts the ':' characters put since the
       last other item (macputb, macputw), and exactly those are removed:
       a token's low byte $3A is never cut, a ':' after any token is. */
    n -= mb.colons;                             /* .mclean */
    /* Fixed (#964): textlen is a word (blitz2.s:12916 move d0,8(a2)), the
       allocation takes the long n: a macro text of 65536 bytes or more
       was cut to n & $ffff and later freed with that size (freemacs,
       blitz2.s:6688), the rest of the block lost.  Reachable only with
       a Macro Buffer over 65535 (#336 made the option effective).  A
       text is at most MACTEXTMAX bytes: macputb gathers at most one byte
       more, and a text still that long after .mclean is refused here. */
    if (n > MACTEXTMAX)
        macbigerr();
    if (n) {            /* text stays NULL when empty (never read then) */
        /* cleared like the nodes (#970); textlen only with the text, so
           that freemacs does not free a text that out of memory left
           NULL (#369) */
        m->text = doallocerr(n, MEMF_PUBLIC | MEMF_CLEAR);
        memcpy(m->text, macrobuff, n);
    }
    m->textlen = (UWORD)n;                      /* .cdone */
    getchar3();                                 /* .skip2 */
}

/* ============================================================ If / While */

/* blitz2.s:12971 dounless - not referenced in the asm (not in atokens) */
__attribute__((unused)) static void dounless(UWORD c)
{
    (void)c;
    doif2(0, -1);
}

/* blitz2.s:12974 dowhile */
void dowhile(UWORD c)
{
    (void)c;
    doif2(IFK_WHILE, 0);                        /* while flag, negate flag */
}

/* blitz2.s:13272 doif / 13273 doifm */
void doif(UWORD c)
{
    (void)c;
    doif2(0, 0);
}

/* blitz2.s:13275 doif2 - the main IF bit */
void doif2(UWORD kind, WORD negate)
{
    struct ifnode *n;
    ULONG start = pc, br;
    UWORD type, c;

    iflineat = linenumat;
    type = 0;
    evalcond = TRUE;                            /* #1216: tested as itself */
    condcmppc = 0;
    bakevalu(&type);                            /* Get True/False Expression! */
    br = negate ? tl(negbr) : tl(posbr);
    if (type == T_WORD && condcmppc == pc && (condcmpop & 0xf0ff) == 0x50c0) {
        /* DIFF (perf-fastpaths, spec compiler/fast-paths): the condition's
           last code is a comparison's Scc d0 : ext.w d0 (blitz2.s:9322
           cpoke; nothing written after it, eval.h condcmppc).  In their
           place the branch on the comparison's condition codes: Bcc.w with
           the inverse condition (the condition itself for negbr), where
           the asm wrote Scc : ext.w : tst.w : beq.w.  The displacement word
           stays at brapc - 2 for doendif2, doelse and dountil; a bne.s of
           cmplq to the Scc lands on the Bcc with the same flags. */
        UWORD bcc = 0x6000 | (condcmpop & 0x0f00);

        if (!negate)
            bcc ^= 0x0100;
        pc -= 4;
        br = (ULONG)bcc << 16 | 0xfffe;         /* bcc.w, as posbr's beq.w */
    } else if (type == T_FLOAT) {               /* .float */
        /* Fixed (#1187): mathffp SPTst tests d1, not d0; blitz2.s:13299
           emits only the base and the call, so the branch followed what
           the code before left in d1.  Now the value is copied to d1
           first (move.l d0,d1, as vallib's Sgn since #301). */
        tokejsr(getffpbase);
        pokewd(0x2200);                         /* move.l d0,d1 */
        pokel(tl(thetst5));
    } else if (type == T_BYTE) {
        pokewd(thetst1[0]);
    } else if (type == T_WORD) {
        pokewd(thetst2[0]);
    } else if (type == T_STRING) {
        pokewd(thetst4[0]);
    } else {
        pokewd(thetst3[0]);
    }
    pokel(br);                                  /* .gotst2 */
    n = doallocerr(sizeof(struct ifnode), MEMF_PUBLIC);
    n->next = firstif;
    firstif = n;
    n->startpc = start;
    n->brapc = pc;
    n->kind = kind;
    c = reget();
    if (eos(c))
        return;                                 /* block If */
    n->kind |= IFK_ONELINE;                     /* one liner */
    dothen(c);                                  /* falls through into dothen */
}

/* ===================================================== Repeat lists etc. */

/* blitz2.s:12989 freelist - a2=lea of list, d2=size of item, d3=offset to
   sub list, d4=size of sublist item.  if d3=0 then single list free only. */
void freelist(APTR head, ULONG size, UWORD suboff, ULONG subsize)
{
    struct node **h = head;
    struct node *n = *h, *nx;

    *h = NULL;
    while (n) {
        if (suboff)
            freeslist((UBYTE *)n + suboff, subsize);
        nx = n->next;
        FreeMem(n, size);
        n = nx;
    }
}

/* blitz2.s:12985 freeslist - free a simple list. a2=lea of list, d2=size */
void freeslist(APTR head, ULONG size)
{
    freelist(head, size, 0, 0);
}

/* blitz2.s:12978 freereps */
void freereps(void)
{
    freeslist(&firstrep, sizeof(struct repnode));
}

/* blitz2.s:12982 freesels */
void freesels(void)
{
    freeslist(&firstsel, sizeof(struct selnode));
}

/* blitz2.s:13266 unlinkrep */
static void unlinkrep(void)
{
    struct repnode *r = firstrep;

    forblockend(TRUE);
    firstrep = r->next;
    FreeMem(r, sizeof(struct repnode));
}

/* blitz2.s:13228 doforever */
void doforever(UWORD c)
{
    struct repnode *r = firstrep;
    LONG d;

    (void)c;
    if (!r)
        unterr1();
    pokewd(0x6000);                             /* BRA */
    d = r->pc - pc;                             /* dest pc */
    /* Fixed (#1348): the original tested only the low word of the
       distance (tst d1 / bpl unterr2), so a branch back of 65537 to 98304
       bytes compiled and the BRA went 65536 bytes past Repeat, into the
       block;
       the whole distance is compared, as If, While and For do. */
    if (d >= 0 || d < -32768)
        unterr2();
    pokewd((UWORD)d);
    unlinkrep();
}

/* blitz2.s:13241 dountil */
void dountil(UWORD c)
{
    struct ifnode *n;
    ULONG at;
    LONG disp;

    if (!firstrep)
        unterr1();                              /* no repeat! */
    doif(c);                                    /* do the until */
    if (!eos(reget()))
        syntaxerr();
    if (!nomemleft) {
        at = pc - 2;
        disp = firstrep->pc - at;               /* dest pc. */
        /* Fixed (#1348): the whole distance, as in doforever */
        if (disp >= 0 || disp < -32768)
            unterr2();
        W_(at) = (UWORD)disp;                   /* put in bra dest. */
    }
    n = firstif;                                /* .skip */
    firstif = n->next;
    FreeMem(n, sizeof(struct ifnode));
    unlinkrep();
}

/* ================================================================ Select */

/* blitz2.s:13086 fillbne - a2=sel */
static void fillbne(struct selnode *s)
{
    LONG d;

    if (!s->bnepc)
        return;                                 /* none to do! */
    d = pc - s->bnepc;
    if ((ULONG)d > 32767)
        cbraerr();
    if (!nomemleft)
        W_(s->bnepc) = (UWORD)d;
}

/* blitz2.s:13099 fillbra - make a bra if necessary */
static void fillbra(struct selnode *s)
{
    struct addrnode *b;

    if (!s->bnepc)
        return;
    /* OK, we're after a case thingy. add a BRA */
    pokewd(0x6000);                             /* BRA */
    b = doallocerr(sizeof(struct addrnode), MEMF_PUBLIC);
    b->next = s->bras;
    s->bras = b;
    b->addr = pc;
    pokewd(0);  /* DIFF: asm poked d1 as left by doallocmem (placeholder) */
}

/* blitz2.s:13121 casechk */
static void casechk(UWORD type)
{
    if (debugga)                /* a 48.16 Select (#1216): its "sE" at 2(a7) */
        tokejsr(type < T_LONG || type == T_SELWIDE ? casechkw : casechkl);
}

/* no asm counterpart (DIFF, #1441): a Case or Default stands in the block of
   its Select, not in an If, While, Repeat, For or SetErr that began behind it
   and is still open: such a block would pass over the comparison.  The newest
   block of a kind is the first of its list, and it began behind the Select
   when its place in the code is not in front of the Select's (which has
   code of its own) */
static void caseblock(const struct selnode *s)
{
    if ((firstif && firstif->startpc >= s->pc) || (firstrep && firstrep->pc >= s->pc) ||
        (firstfor && firstfor->toppc >= s->pc) || (inerr && errjmp_ >= s->pc))
        caseblockerr();
}

/* blitz2.s:13032 doendsel - END SELECT */
void doendsel(UWORD c)
{
    struct selnode *s = firstsel;
    struct addrnode *b;
    LONG d;

    (void)c;
    if (!s)
        eselerr();
    fillbne(s);
    /* fill in all bras at end of cases! */
    while ((b = s->bras) != NULL) {             /* .loop */
        d = pc - b->addr;
        if ((ULONG)d > 32767)
            cbraerr();
        if (!nomemleft)
            W_(b->addr) = (UWORD)d;
        s->bras = b->next;                      /* free it up! */
        FreeMem(b, sizeof(struct addrnode));
    }
    popselect(s);                               /* fix stack on select */
    forblockend(TRUE);
    s = firstsel;
    firstsel = s->next;
    FreeMem(s, sizeof(struct selnode));
    getchar3();
}

/* blitz2.s:13077 dodefault */
void dodefault(UWORD c)
{
    struct selnode *s = firstsel;

    (void)c;
    if (!s)
        defaerr();
    if (s->deflt)
        defdeferr();                            /* DIFF (#1441) */
    caseblock(s);
    s->deflt = TRUE;
    fillbra(s);
    fillbne(s);
    forblockend(TRUE);
    s->bnepc = 0;
    casechk(s->type);
}

/* blitz2.s:13130 docase - eg : CASE a+10 */
void docase(UWORD c)
{
    struct selnode *s = firstsel;
    UWORD t, type;

    (void)c;
    /* first, fill in last bra (if there is one!) */
    if (!s)
        caseerr();
    /* DIFF (#1441): the body of Default has no branch to the end, so the
       original goes on with the comparison and can run a second body */
    if (s->deflt)
        casedeferr();
    caseblock(s);
    fillbra(s);
    fillbne(s);
    forblockend(TRUE);
    t = s->type;                                /* type to get! */
    casechk(t);
    if (t == T_STRING) {
        type = t;
        bakeval(&type);
    } else {
        /* Fixed (#1238): the Case evaluated as itself (no wanted type, a
           48.16 value kept) and compared with the Select's value exactly,
           in the wider of the two types; the original converted it to the
           Select's type first.  Fixed (#1358): a Case whose first
           character comes from a constant maker is read again from its
           '~' in the line (cmakeline, taken here: the evaluation below
           changes cmakeat), not from cmakebuff, which a later ~expr~ of
           the Case has overwritten (Case ~1~~2~ compared with 2) */
        UBYTE *at = srcptr, *prev = cmakeline(prevloc);
        WORD a6qf[2] = { lasta6qf[0], lasta6qf[1] }, oqf = oldqflag;
        UWORD lc = lastchar;

        type = 0;
        evalwide = TRUE;
        evalcase48 = t == T_SELWIDE;            /* #1250: its literal a 48.16 constant */
        /* #1321: the width of a whole Select, a Case of it an equality */
        evalcasew = t == T_BYTE ? 8 : t == T_WORD ? 16 : t == T_LONG || t == T_ADDR ? 32 : 0;
        selwidestart();
        bakevalu(&type);
        evalcase48 = FALSE;
        evalcasew = 0;
        if (selcasefits(t)) {
            /* a constant the Select's type holds exactly: read again and
               evaluated in that type, the code as before */
            srcptr = at;
            prevloc = prev;
            lasta6qf[0] = a6qf[0];
            lasta6qf[1] = a6qf[1];
            oldqflag = oqf;
            lastchar = lc;
            type = t;
            evalcaseagain = TRUE;               /* #1328 */
            bakeval(&type);
            evalcaseagain = FALSE;
        } else
            t = selwidecase(t, type);
    }
    /* types to compare: the select's type (asm: popped d2) */
    if (!t)
        ;                                       /* selwidecase's compare */
    else if (t == T_BYTE)
        pokecode(selcomb, selcombf);
    else if (t == T_WORD)
        pokecode(selcomw, selcombf);
    else if (t < T_STRING)
        pokecode(selcoml, selcomlf);
    else
        tokejsr(casestrcomp);                   /* Strings.... */
    pokewd(selbne[0]);                          /* .doneit */
    firstsel->bnepc = pc;
    pokewd(selbne[0]);                          /* disp placeholder */
}

/* no asm counterpart; replaces blitz2.s:13183-13192 doselect's pushstart,
   pushdo, clr and pushput - the code before Select's expression of type
   type (built whole): for a string the clr.l -(a7) the original put in
   front of the expression's code it had moved away */
static void selclr(UWORD type)
{
    if (type == T_STRING)
        pokewd(clrst[0]);
}

/* blitz2.s:13175 doselect - OK, as in : SELECT opt */
void doselect(UWORD c)
{
    struct selnode *s;
    UWORD type;

    (void)c;
    if (chklayout)                              /* DIFF (#1438): not debugga */
        pokel(tl(pcchk));                       /* move #"sE",-(a7) */
    sellineat = linenumat;
    type = 0;
    evalwide = TRUE;                            /* #1216: with a fraction 48.16 */
    bakevalubefore(&type, selclr);              /* Evaluate; .nos */
    if (p5wide) {
        p5wide = FALSE;
        type = T_SELWIDE;
        selwidepush();
    } else if (type == T_BYTE) {
        pokecode(selpushb, selpushbf);
    } else if (type == T_WORD) {
        pokecode(selpushw, selpushbf);
    } else if (type < T_STRING) {
        pokecode(selpushl, selpushlf);
    } else {
        pokewd(moved0a3[0]);                    /* d0 to a3! */
        pokecode(selpushs, selpushsf);
        tokejsr(astring);
    }
    s = doallocerr(sizeof(struct selnode), MEMF_PUBLIC);    /* .doneit */
    s->next = firstsel;
    firstsel = s;
    s->bras = NULL;
    s->bnepc = 0;                               /* default mode! */
    s->type = type;
    s->deflt = FALSE;
    s->popped = 0;
    s->pc = pc;
}
