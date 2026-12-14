/*
 * ricopperfxlib - RWE userlib 11 (#ricopperfx): custom copper lists for
 * the Blitz mode display library (displaylib 143) - colour splits with
 * AGA 24 bit colours (DoColSplit, RedoColSplit), single copper
 * instructions (CopperMove, CopperWait, CopperSkip, CopperCommand,
 * CopperAGACol, CopperEnd) written into the custom copper space of a
 * coplist, and their bookkeeping (CopperReset, CopperResetAdr,
 * CopperInfoBlock, GetCCOffset, ColSplitBplcon3).
 *
 * C translation of rwelibsrc/Copperlib/CopperFX3.bb (Reflective Images,
 * 8/3/95); the declarations equal the CD's BSS2 RICOPPERFXLIB.OBJ
 * (ctest rwe_declarations_ricopperfxlib) but for the error check area of
 * #589 (ricopperfxlib.declarations-intended.txt), the behaviour is
 * compared with it in libs/tests/rwe/ricopperfxlib.c.  Notes:
 * docs/rwelibs/port/ricopperfxlib.md.
 *
 * Nothing here touches the hardware: the routines only write copper
 * instructions into memory (the custom copper space).  C but for
 * CopperWait, CopperSkip, CopperMove and CopperCommand, one assembler
 * block for speed (the thunk of a short command; below).  DoColSplit and
 * RedoColSplit are C entries without a thunk (BLITZ_ENTRYPOINT).
 * The word arithmetic of the original (ASR.w, ROL.b, ADD.w, DBRA) is kept
 * with UWORD/UBYTE operands, DIVS/MULS through bl_divs_w/bl_muls_w.
 *
 * State (struct cfx, CopperInfoBlock = its address; the layout is the
 * original's, a program may read it):
 *   coplistaddr  coplist of CopperReset (0 after CopperResetAdr)
 *   customaddr   start of the custom copper space (CopperReset: the long
 *                at coplist+28), 0 = none: then every command does nothing
 *   startline    line of the next colour split
 *   ccoffset     byte offset of the next instruction in the custom space
 *                (the arguments ccoffset of CopperReset and RedoColSplit
 *                and GetCCOffset count instructions = 4 bytes)
 *   bplcon3LO/HI BPLCON3 selecting the low/high nibbles of the colour
 *                bank of the last DoColSplit (| lo_bplcon3)
 *   colreg       colour register of the last DoColSplit
 *   lo_bplcon3   low byte of BPLCON3 (ColSplitBplcon3); the original
 *                writes and reads it as the first byte of a word
 *                (MOVE.b d0,lo_bplcon3 with lo_bplcon3: Dc.w 0)
 *
 * Fixed:
 *   - CopperAGACol returns -1 when it wrote the colour, 0 without a custom
 *     space (a command with a long result; the original returned 1234,
 *     or its col# argument) (#590).
 *   - DoColSplit returns -1 when it wrote the split, 0 without a custom
 *     space (a command with a word result; the original left the red step
 *     value in d0, or its cols_adr argument) (#592).
 *   - With runtime error checking DoColSplit and RedoColSplit refuse
 *     numlines below 1: "Colour split needs at least one line" (colsplitchk;
 *     the original has no error check area).  The release code is
 *     unchanged: 0 divides by zero (DIVS, the divide-by-zero exception as
 *     in the original), a negative value makes the DBRA counter
 *     numlines - 1 a word, up to 65536 lines (#589; an invalid argument,
 *     D-005).
 *   - DoColSplit writes the $FFE1FFFE wait (line 256) only when the line
 *     (the word) is not 0: the original tested the low byte alone and
 *     wrote it also before line 0, so a split from line 0 started at line
 *     256 (#588).
 *   - GetCCOffset tests customaddr, as every other command (the original
 *     tests coplistaddr: after CopperResetAdr, coplistaddr 0, it returned
 *     -1 although the commands worked) (#593).
 *   - CopperWait masks the x position after the +6: the original's
 *     ((x >> 1) & $FE) + 6 as a word carried into the line bits for
 *     x >= 500 (#591).
 *   - RedoColSplit shifts the whole long ccoffset (ASL.l): the original's
 *     ASL.w shifted only the low word and added the upper word unchanged,
 *     so an offset of $4000 instructions and more landed in 64 KB steps
 *     off (#594).
 *   - init clears the state block (the original's is an RTS): a second
 *     run from the editor with the library still loaded wrote into the
 *     custom space of the run before before its CopperReset and kept its
 *     ColSplitBplcon3 byte (#1126).
 * Kept: the step (1 << 14) / numlines is a word quotient (named in #589;
 * numlines above 16384 gives a step of 0, the source says "256 is MAX!").
 * Registers: the original changes d6/d7/a0 (and more) in every command,
 * but keeps others depending on the routine (a1 nearly always, d0/d1 in
 * the statements); the thunks keep all of d0/d1/a0/a1 that are not the
 * result, GCC keeps d2-d7/a2-a6.  DoColSplit and RedoColSplit keep a3-a6
 * (the original changes d0-d7/a0-a2), the assembler block changes d6/a0
 * and its arguments' registers as named there (the original also d7).
 */
#include "blitzlib.h"
#include "blitzobj.h"

/* custom chip registers (custom.res) */
#define DMACON  0x096
#define BPLCON3 0x106
#define COLOR00 0x180
/* #bplspr_dmaoff: switch off bitplane and sprite DMA; #AGAhighnibble /
   #AGAlownibble: BPLCON3 with LOCT clear / set (high / low nibbles) */
#define BPLSPR_DMAOFF (((ULONG)DMACON << 16) + 0x120)
#define AGAHIGHNIBBLE (((ULONG)BPLCON3 << 16) + 0xc00)
#define AGALOWNIBBLE  (((ULONG)BPLCON3 << 16) + 0xe00)
/* #calcfactor = 1 ASL #rolfactor; the colour values are shifted back by
   #rolfactor1 + #rolfactor2 (8 + 6) */
#define ROLFACTOR  14
#define CALCFACTOR (1 << ROLFACTOR)

/* entries (thunks below) */
void ricopperfxlib_libinit(void), ricopperfxlib_libfinit(void);
void ricopperfxlib_docolsplit(void), redocolsplit(void), splitreset2(void);
void splitreset(void), EndSplit(void), InfoBlock(void), CustomCommand(void);
void CustomMove(void), CustomWait(void), CustomSkip(void), getccoffset(void);
void CustomAGACol(void), splitresethard(void), splitbplcon3(void);
void colsplitchk(void);

BLITZ_ENTRY_DECL(finit);
BLITZ_ENTRY_DECL(init);

/* !libheader {#ricopperfx,init,0,finit,0}; error field: the error check
   area of colsplitchk (fixed, #589) */
BLITZ_LIBHEADER(LIB_ricopperfx, init, BL_NORET, finit, BLITZ_ERROR_AREA);

BLITZ_ACOMMAND(BL_WORD);
BLITZ_ARGS(BL_LONG, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(ricopperfxlib_docolsplit, colsplitchk, 0);     /* check: fixed #589 */
BLITZ_NAME("DoColSplit", "cols_adr,numlines,colour_register");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_WORD, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(redocolsplit, colsplitchk, 0);                 /* check: fixed #589 */
BLITZ_NAME("RedoColSplit", "cols_adr,numlines,ccoffset");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, BL_IA0|BL_PD0);                   /* #ia0|#pd0 */
BLITZ_SUBS(splitreset2, 0, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, BL_IA0|BL_PD0);
BLITZ_SUBS(splitreset, 0, 0);
BLITZ_NAME("CopperReset", "coplist#,startline[,ccoffset]");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(EndSplit, 0, 0);
BLITZ_NAME("CopperEnd", "");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(InfoBlock, 0, 0);
BLITZ_NAME("CopperInfoBlock", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(CustomCommand, 0, 0);
BLITZ_NAME("CopperCommand", "copins1,copins2");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(CustomMove, 0, 0);
BLITZ_NAME("CopperMove", "register,value");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(CustomWait, 0, 0);
BLITZ_NAME("CopperWait", "x,y");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(CustomSkip, 0, 0);
BLITZ_NAME("CopperSkip", "x,y");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(getccoffset, 0, 0);
BLITZ_NAME("GetCCOffset", "- get current custom copper offset");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(CustomAGACol, 0, 0);
BLITZ_NAME("CopperAGACol", "col#,r,g,b");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(splitresethard, 0, 0);
BLITZ_NAME("CopperResetAdr", "coplist#,startline");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(splitbplcon3, 0, 0);
BLITZ_NAME("ColSplitBplcon3", "bplcon3 - low byte of bplcon 3");

BLITZ_NULLSUB_AT(finit, ricopperfxlib_libfinit, 0, 0);
BLITZ_NULLSUB_AT(init, ricopperfxlib_libinit, 0, 0);

BLITZ_LIBFIN();

/* the state block (CopperInfoBlock) */
static struct cfx {
    UBYTE *coplistaddr;                 /* +0  */
    UBYTE *customaddr;                  /* +4  */
    UWORD startline;                    /* +8  */
    UWORD ccoffset;                     /* +10 */
    UWORD bplcon3LO;                    /* +12 */
    UWORD bplcon3HI;                    /* +14 */
    UWORD colreg;                       /* +16 */
    UBYTE lo_bplcon3;                   /* +18 (first byte of a word) */
    UBYTE lo_pad;
} cfx __asm__("_cfx") __attribute__((used));   /* the assembler block reads it */
_Static_assert(sizeof(struct cfx) == 20, "cfx layout");

/* a coplist object of displaylib (NEWTYPE .mycop, 128 bytes): struct
   bb_coplist (blitzobj.h); +28 customs, the custom space */

/* the colours of a colour split (cols_adr): the r, g, b of the first
   line, then of the last, 8 bit values as longs */
struct colsplit {
    LONG start[3], end[3];
};
static_assert(sizeof(struct colsplit) == 24);

/* _getcustom: the next free place in the custom space, NULL if there is
   none */
static UWORD *getcustom(void)
{
    if (!cfx.customaddr)
        return NULL;
    return (UWORD *)(cfx.customaddr + cfx.ccoffset);
}

/* colour bank of a colour register (0-255): bits 13-15 of BPLCON3
   (MOVEQ #0,d6:MOVE.b reg,d6:ASR.w #5,d6:ROR.w #3,d6) */
static UWORD bank(UBYTE reg)
{
    return (UWORD)((reg >> 5) << 13);
}

/* COLORxx of a register in its bank (ANDI.w #%11111:ROL.b #1:ADD.w
   #color00) */
static UWORD colourreg(UBYTE reg)
{
    return (UWORD)(COLOR00 + ((reg & 31) << 1));
}

/* the high and low nibbles of three 8 bit components (word values) as
   the 12 bit colours of the two BPLCON3 halves */
static UWORD highnibbles(UWORD r, UWORD g, UWORD b)
{
    return (UWORD)(((r & 0xf0) << 4) | (g & 0xf0) | ((b & 0xf0) >> 4));
}

static UWORD lownibbles(UWORD r, UWORD g, UWORD b)
{
    return (UWORD)(((r & 0xf) << 8) | ((g & 0xf) << 4) | (b & 0xf));
}

/* the gradient of DoColSplit/RedoColSplit.  The original keeps the
   colour values as start << 14 and adds the steps (end - start) *
   (16384 / numlines), MULS.w of the low words, as longs; the colour of a
   line is the value ASR.l #14, of which only the low byte counts (the
   nibble masks).  Here the values and steps are kept 4 times larger
   (<< 2, modulo 2^32): bits 16-31 of the sum are bits 14-29 of the
   original's sum, so the colour is the upper word (SWAP) instead of two
   ASR.l, with the same low byte also where the values wrap. */
struct grad {
    ULONG r, g, b, sr, sg, sb;
};

BL_ALWAYS_INLINE void gradient(struct grad *g, const struct colsplit *cols, UWORD numlines)
{
    WORD f = (WORD)bl_divs_w(CALCFACTOR, (WORD)numlines);   /* DIVS d7,d3 */

    g->sr = (ULONG)bl_muls_w((WORD)(cols->end[0] - cols->start[0]), f) << 2;
    g->sg = (ULONG)bl_muls_w((WORD)(cols->end[1] - cols->start[1]), f) << 2;
    g->sb = (ULONG)bl_muls_w((WORD)(cols->end[2] - cols->start[2]), f) << 2;
    /* MULS.w #calcfactor: (WORD)start << 14, here << 16 */
    g->r = (ULONG)(UWORD)cols->start[0] << 16;
    g->g = (ULONG)(UWORD)cols->start[1] << 16;
    g->b = (ULONG)(UWORD)cols->start[2] << 16;
}

/* the colour of a gradient value: SWAP, the low word is the upper word
   (the original's value ASR.l #14), of which only the low byte counts.
   One instruction: GCC makes v >> 16 a CLR.w and a SWAP */
BL_ALWAYS_INLINE ULONG gradcol(ULONG v)
{
    __asm__("swap %0" : "+d"(v));
    return v;
}

/* the high (*hi) and low (*lo) nibbles of the colour r, g, b as the 12
   bit colours of the two BPLCON3 halves (highnibbles(), lownibbles()):
   r << 8 | b (the low byte by MOVE.b) split into its high and low
   nibbles, g added to both */
BL_ALWAYS_INLINE void splitnibbles(const struct grad *g, UWORD *hi, UWORD *lo)
{
    ULONG rb = gradcol(g->r) << 8;
    ULONG gc = gradcol(g->g);
    UWORD l;

    BL_SETB(rb, gradcol(g->b));
    l = (UWORD)rb & 0x0f0f;
    *hi = (UWORD)(((UWORD)rb >> 4) & 0x0f0f) | (UWORD)(gc & 0xf0);
    *lo = l | (UWORD)((gc << 4) & 0xf0);
}

BL_ALWAYS_INLINE void gradstep(struct grad *g)
{
    g->r += g->sr;
    g->g += g->sg;
    g->b += g->sb;
}

/**
 * @brief DoColSplit cols_adr,numlines,colour_register: a 24 bit colour gradient over numlines lines.
 *
 * Writes into the custom space from ccoffset on, per line: a WAIT for
 * the line (startline, counted up), BPLCON3 (high nibbles), the colour
 * register, BPLCON3 (low nibbles), the colour register; the bank of the
 * register selects bits 13-15 of BPLCON3 (| ColSplitBplcon3's low byte).
 * The colours run linearly from the start to the end r, g, b.  Without a
 * custom space only bplcon3LO/HI and colreg are set.  numlines below 1
 * is the programmer's: with runtime error checking colsplitchk refuses
 * it (fixed #589); without it 0 divides by zero (the exception as in the
 * original) and a negative value runs up to 65536 lines (the DBRA counter
 * as a word).  The step (1 << 14) / numlines is a word quotient.  The
 * $FFE1FFFE wait (line 256) comes before a line whose low byte is 0 but
 * not before line 0: fixed (#588), the original tested the low byte
 * alone, so a split from line 0 waited for line 256 first.
 *
 * The entry itself (no thunk, no register saved): the original changes
 * d0-d7/a0-a2 and keeps a3-a6, the register rule asks for a3-a6; a6 is
 * kept by BLITZ_EP_KEEP_A6.  The line (startline) is counted in a
 * register and stored at the end.
 * @param cols      d0: the colours (cols_adr)
 * @param numlines  d1: the number of lines
 * @param reg       d2: the colour register (0-255)
 * @return d0: -1 when the split was written, 0 without a custom space
 *         (fixed #592: the original left the red step value, or cols_adr
 *         without a custom space)
 */
static BLITZ_ENTRYPOINT ULONG BLITZ_ROUTINE c_docolsplit(const struct colsplit *cols BL_REG(d0),
                                                         UWORD numlines BL_REG(d1),
                                                         UBYTE reg BL_REG(d2))
{
    struct grad g;
    UWORD *p, n, line, colreg, hi, lo;
    ULONG con3hi, con3lo;
    UBYTE *custom;

    BLITZ_EP_KEEP_A6();
    con3hi = (ULONG)BPLCON3 << 16 | (UWORD)(0x0c00 | cfx.lo_bplcon3 | bank(reg));
    con3lo = (ULONG)BPLCON3 << 16 | (UWORD)(0x0e00 | cfx.lo_bplcon3 | bank(reg));
    colreg = colourreg(reg);
    cfx.bplcon3HI = (UWORD)con3hi;
    cfx.bplcon3LO = (UWORD)con3lo;
    cfx.colreg = colreg;
    custom = cfx.customaddr;
    if (!custom) {
        BLITZ_EP_KEEP_A6_END();
        return 0;                           /* fixed #592 (the original: cols) */
    }
    p = (UWORD *)(custom + cfx.ccoffset);
    line = cfx.startline;
    gradient(&g, cols, numlines);
    n = (UWORD)(numlines - 1);
    do {
        /* fixed #588: not before line 0 (the original: the low byte
           alone) */
        if (!(UBYTE)line && line) {
            *(ULONG *)p = 0xffe1fffe;       /* wait for $e0,$ff */
            p += 2;
        }
        *(UBYTE *)p = (UBYTE)line;          /* y position */
        ((UBYTE *)p)[1] = 1;                /* x position and command */
        p[1] = 0xffee;
        splitnibbles(&g, &hi, &lo);
        *(ULONG *)(p + 2) = con3hi;         /* BPLCON3, high nibbles */
        p[4] = colreg;
        p[5] = hi;
        *(ULONG *)(p + 6) = con3lo;         /* BPLCON3, low nibbles */
        p[8] = colreg;
        p[9] = lo;
        p += 10;
        gradstep(&g);
        line++;
    } while (n-- != 0);                     /* DBRA */
    cfx.startline = line;
    cfx.ccoffset = (UWORD)((UBYTE *)p - cfx.customaddr);
    BLITZ_EP_KEEP_A6_END();
    return (ULONG)-1;                       /* fixed #592 (the original: the red step) */
}
BLITZ_ALIAS_EP(ricopperfxlib_docolsplit, c_docolsplit);

/**
 * @brief RedoColSplit cols_adr,numlines,ccoffset: new colours for a split made by DoColSplit.
 *
 * Starts at instruction ccoffset of the custom space, skips a line 256
 * WAIT, writes only the two colour values per line.  Nothing without a
 * custom space.  The byte offset is ccoffset * 4 as a long: fixed (#594),
 * the original's ASL.w #2 shifted only the low word and added the upper
 * word unchanged.  numlines as in DoColSplit (colsplitchk, fixed #589).
 * The entry itself, as DoColSplit (the original changes d0-d7/a0-a2).
 * @param cols      d0: the colours (cols_adr)
 * @param numlines  d1: the number of lines
 * @param ccoffset  d2: the split's offset in instructions (4 bytes)
 */
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE c_redocolsplit(const struct colsplit *cols BL_REG(d0),
                                                          UWORD numlines BL_REG(d1),
                                                          ULONG ccoffset BL_REG(d2))
{
    struct grad g;
    UWORD *p, n, hi, lo;

    BLITZ_EP_KEEP_A6();
    if (cfx.customaddr) {
        /* ASL.l #2,d2:ADD.l d2,a0 (fixed #594: the original's ASL.w
           shifted only the low word) */
        p = (UWORD *)(cfx.customaddr + (ccoffset << 2));
        gradient(&g, cols, numlines);
        n = (UWORD)(numlines - 1);
        do {
            if (*p == 0xffe1)
                p += 2;
            splitnibbles(&g, &hi, &lo);
            p[5] = hi;                      /* WAIT, BPLCON3, colour */
            p[9] = lo;                      /* BPLCON3, colour */
            p += 10;
            gradstep(&g);
        } while (n-- != 0);
    }
    BLITZ_EP_KEEP_A6_END();
}
BLITZ_ALIAS_EP(redocolsplit, c_redocolsplit);

/**
 * @brief CopperReset coplist#,startline,ccoffset: use the custom copper space of a coplist.
 *
 * customaddr = the coplist's custom space (+28), 0 = none: then every
 * command does nothing.
 * @param startline  d1: the line of the next colour split
 * @param ccoffset   d2: the offset of the next instruction, in instructions
 * @param coplist    a0: the coplist object (!libs #displaylib,#ia0|#pd0)
 */
void BLITZ_ROUTINE c_splitreset(UWORD startline BL_REG(d1),
                                       UWORD ccoffset BL_REG(d2),
                                       struct bb_coplist *coplist BL_REG(a0))
{
    cfx.coplistaddr = (UBYTE *)coplist;
    cfx.customaddr = (UBYTE *)coplist->customs;
    cfx.startline = startline;
    cfx.ccoffset = (UWORD)(ccoffset << 2);
}

/**
 * @brief CopperReset coplist#,startline: c_splitreset() with ccoffset 0.
 * @param startline  d1: the line of the next colour split
 * @param coplist    a0: the coplist object
 */
void BLITZ_ROUTINE c_splitreset2(UWORD startline BL_REG(d1),
                                        struct bb_coplist *coplist BL_REG(a0))
{
    c_splitreset(startline, 0, coplist);
}

/**
 * @brief CopperResetAdr address,startline: use a custom copper space at an address.
 *
 * coplistaddr becomes 0, ccoffset 0.
 * @param custom     d0: the address of the custom space
 * @param startline  d1: the line of the next colour split
 */
void BLITZ_ROUTINE c_splitresethard(UBYTE *custom BL_REG(d0),
                                           UWORD startline BL_REG(d1))
{
    cfx.coplistaddr = NULL;
    cfx.customaddr = custom;
    cfx.startline = startline;
    cfx.ccoffset = 0;
}

/**
 * @brief GetCCOffset: the current offset in the custom space, in instructions.
 *
 * ASR.w on a d0 cleared by MOVEQ: the upper word is 0.  Fixed (#593):
 * tests customaddr as every other command; the original tests
 * coplistaddr, so after CopperResetAdr it returned -1 although the
 * commands worked.
 * @return d0: ccoffset / 4, -1 without a custom space
 */
ULONG BLITZ_ROUTINE c_getccoffset(void)
{
    if (!cfx.customaddr)
        return (ULONG)-1;
    return (UWORD)((WORD)cfx.ccoffset >> 2);
}

/**
 * @brief ColSplitBplcon3 bplcon3: the low byte of BPLCON3 for the next DoColSplit.
 * @param lo  d0: the low byte
 */
void BLITZ_ROUTINE c_splitbplcon3(UBYTE lo BL_REG(d0))
{
    cfx.lo_bplcon3 = lo;
}

/*
 * CopperWait, CopperSkip, CopperMove and CopperCommand: one assembler
 * block in the original's form, for speed (a program writes its copper
 * instructions one call each, tests/perf bcopfx coppermove): behind a
 * thunk (MOVEM around a JSR into C) CopperMove took 1.44 times the
 * original's cycles.  Wait, Skip and Move build the instruction in d0/d1
 * and go on in CopperCommand, which writes it at customaddr + ccoffset
 * (the offset zero-extended, as the original's MOVEQ #0:MOVE.w) and adds
 * 4 to ccoffset; nothing without a custom space.  Changes against the
 * original: CopperCommand loads customaddr once into d6 (MOVE sets the
 * flags) instead of TST.l, MOVE.l and CMP.l #0,a0 in _getcustom, and
 * reads only ccoffset, not startline.  Registers: d6 and a0 changed, and
 * d0/d1 by Wait and Skip, d0 by Move (the original also changes d7); the
 * KEEPS cases of the library test name what is kept.
 *
 * CopperCommand copins1,copins2 (d0.w, d1.w): one copper instruction (two
 * words).
 * CopperMove register,value (d0.w, d1.w): a MOVE instruction, bit 0 of the
 * register cleared.
 * CopperWait x,y (d0.w, d1.w): a WAIT instruction for the position x,y.
 * The x position is ((x >> 1) & $FE) + 6, masked with $FE again: fixed
 * (#591), the original adds the 6 as a word after the mask, so for
 * x >= 500 it carried into the line bits (line y | 1, x 0-4); now the
 * horizontal position wraps within its byte and the line stays y.  (6 is
 * even: masking after the ADDQ alone gives the same byte.)
 * CopperSkip x,y (d0.w, d1.w): a SKIP instruction for the position x,y,
 * bit 0 of x cleared.
 */
BLITZ_ASM_BLOCK(commands,
"   .globl  _CustomWait\n"
"_CustomWait:\n"
"   asl.w   #8,d1\n"                    /* the line */
"   asr.w   #1,d0\n"
"   addq.w  #6,d0\n"
"   andi.w  #0xfe,d0\n"                 /* fixed #591: after the +6 */
"   or.w    d1,d0\n"
"   bset    #0,d0\n"
"   move.w  #0xffee,d1\n"
"   bra.s   _CustomCommand\n"
"   .globl  _CustomSkip\n"
"_CustomSkip:\n"
"   asl.w   #8,d1\n"
"   andi.w  #0xfe,d0\n"
"   or.w    d1,d0\n"
"   bset    #0,d0\n"
"   move.w  #0xffef,d1\n"
"   bra.s   _CustomCommand\n"
"   .globl  _CustomMove\n"
"_CustomMove:\n"
"   bclr    #0,d0\n"
"   .globl  _CustomCommand\n"
"_CustomCommand:\n"
"   move.l  _cfx+4,d6\n"                /* customaddr */
"   beq.s   1f\n"
"   move.l  d6,a0\n"
"   moveq   #0,d6\n"
"   move.w  _cfx+10,d6\n"               /* ccoffset */
"   add.l   d6,a0\n"
"   move.w  d0,(a0)+\n"
"   move.w  d1,(a0)\n"
"   addq.w  #4,_cfx+10\n"
"1: rts");

/**
 * @brief CopperEnd: end the custom part: WAIT line $2c, DMA off, BPLCON3 bank 0, COLOR00 = 0.
 *
 * Four instructions; nothing without a custom space.
 */
void BLITZ_ROUTINE c_EndSplit(void)
{
    ULONG *p = (ULONG *)getcustom();

    if (!p)
        return;
    p[0] = 0x2c01ffee;
    p[1] = BPLSPR_DMAOFF;
    p[2] = AGAHIGHNIBBLE;
    p[3] = (ULONG)COLOR00 << 16;
    cfx.ccoffset += 16;
}

/**
 * @brief CopperAGACol col#,r,g,b: set one 24 bit colour (4 instructions).
 *
 * BPLCON3 with the high nibbles of the colour's bank, the register,
 * BPLCON3 with the low nibbles, the register.
 * @param col  d0: the colour register (0-255)
 * @param r    d1: red (8 bit)
 * @param g    d2: green
 * @param b    d3: blue
 * @return d0: -1 when the colour was written, 0 without a custom space
 *         (fixed #590: the original returned the col# argument, 1234
 *         without a custom space)
 */
ULONG BLITZ_ROUTINE c_CustomAGACol(ULONG col BL_REG(d0), UWORD r BL_REG(d1),
                                          UWORD g BL_REG(d2), UWORD b BL_REG(d3))
{
    UWORD *p = getcustom(), reg;

    if (!p)
        return 0;                           /* fixed #590 (the original: 1234) */
    reg = colourreg((UBYTE)col);
    *(ULONG *)p = AGAHIGHNIBBLE | bank((UBYTE)col);
    p[2] = reg;
    p[3] = highnibbles(r, g, b);
    *(ULONG *)(p + 4) = AGALOWNIBBLE | bank((UBYTE)col);
    p[6] = reg;
    p[7] = lownibbles(r, g, b);
    cfx.ccoffset += 16;
    return (ULONG)-1;                       /* fixed #590 (the original: col) */
}

/**
 * @brief CopperInfoBlock: the address of the state block (struct cfx, the original's layout).
 * @return d0: &cfx
 */
ULONG BLITZ_ROUTINE c_InfoBlock(void)
{
    return (ULONG)&cfx;
}

/**
 * @brief init: no custom space, the state block cleared.
 *
 * Fixed (#1126): the original's init is an RTS, so a second run of a
 * program with the library still loaded (from the editor) started with
 * the state of the run before: a command before CopperReset wrote into
 * the custom space of the run before (perhaps a freed coplist), and its
 * ColSplitBplcon3 byte stayed in effect.  The whole block is cleared,
 * as at the first load (Dc.l 0/Dc.w 0); stores to absolute addresses,
 * no register changes.
 */
static void BLITZ_ROUTINE c_libinit(void)
{
    ULONG *p = (ULONG *)&cfx;

    p[0] = p[1] = p[2] = p[3] = p[4] = 0;
}

/**
 * @brief finit: nothing (_libfinit is an RTS).
 */
static void BLITZ_ROUTINE c_libfinit(void)
{
}

/* entries: keep every one of d0/d1/a0/a1 that is not the result */
BLITZ_THUNK(splitreset2, c_splitreset2, "d0-d1/a0-a1");
BLITZ_THUNK(splitreset, c_splitreset, "d0-d1/a0-a1");
BLITZ_THUNK(EndSplit, c_EndSplit, "d0-d1/a0-a1");
BLITZ_THUNK(InfoBlock, c_InfoBlock, "d1/a0-a1");
BLITZ_THUNK(getccoffset, c_getccoffset, "d1/a0-a1");
BLITZ_THUNK(CustomAGACol, c_CustomAGACol, "d1/a0-a1");
BLITZ_THUNK(splitresethard, c_splitresethard, "d0-d1/a0-a1");
BLITZ_THUNK(splitbplcon3, c_splitbplcon3, "d0-d1/a0-a1");
/* init clears the state block (fixed, #1126); _libfinit: RTS */
BLITZ_THUNK(ricopperfxlib_libinit, c_libinit, "d0-d1/a0-a1");
BLITZ_THUNK(ricopperfxlib_libfinit, c_libfinit, "d0-d1/a0-a1");

/* ------------------------------------------- error checks (debugger only) */

BLITZ_ERRCHK_MESSAGE(badlines, "Colour split needs at least one line");  /* fixed, #589 */

/**
 * @brief The error check of DoColSplit and RedoColSplit (debugger only).
 *
 * Fixed (#589), not in the original (ricopperfxlib had no error check
 * area): both compute the colour step with DIVS by numlines and loop with
 * DBRA on numlines - 1 as a word, without a look at numlines: 0 raised
 * the divide-by-zero exception, a negative value wrote (DoColSplit) or
 * rewrote (RedoColSplit) up to 65536 lines of 20 bytes behind the custom
 * space.  The release code is unchanged (an invalid argument, D-005).
 *
 * Errors: "Colour split needs at least one line" (numlines, a word, below
 * 1).
 * @param numlines  d1: the number of lines (a word; the upper word is
 *                  the caller's)
 */
static void BLITZ_ERRCHK colsplitchk_c(ULONG numlines BL_REG(d1))
{
    if ((WORD)numlines < 1)
        BLITZ_RUNERR(badlines);
}

/* the thunk of the check function */
BLITZ_ERRCHK_THUNK(colsplitchk, colsplitchk_c, "d0-d1/a0-a1");
