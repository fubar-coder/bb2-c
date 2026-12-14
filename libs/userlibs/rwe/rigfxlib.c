/*
 * rigfxlib - userlib 65 (RWE): palette and bitmap helpers.
 *   PaletteInfo palette#   PalRed/PalGreen/PalBlue(c)   AGAPalRed/...(c)
 *   PalAdjust palette#,ratio.q[,start,end]
 *   FillPalette / AGAFillPalette palette#,r,g,b[,start,end]
 *   CopyColour(srcpal#,destpal#,srccol#,destcol#)
 *   CPUCls bitmap#   SaveCMAP(palette#,filename)
 *   MergeBitplanes src1,src2,dest,planes
 *
 * C translation of rwelibsrc/GFXLib/GFX-Library2.bb (21/01/96); the
 * declarations equal BSS2/REDBLITZLIBS/LIBRARIES/USERLIBS/RIGFXLIB.OBJ
 * (ctest rwe_declarations_rigfxlib), the behaviour is compared with it in
 * the emulator (libs/tests/rwe/rigfxlib.c).  Notes:
 * docs/rwelibs/port/rigfxlib.md.
 *
 * Palette objects (palettelib, !libs #palettelib,#ia0|#pd0: a0 = the
 * object): +0.l the data, +4.w the number of colours; the data: +0.w the
 * number of colours, +2.w, then 12 bytes per colour (r.l g.l b.l, the
 * value in the top byte).  Bitmap objects (bitmaplib): a struct BitMap
 * (+0.w BytesPerRow, +2.w Rows, +4.w Flags<<8|Depth, +8 the planes), +52,
 * +56, +62.w "the planes are allocated here" (struct bb_palette and struct
 * bb_bitmap of blitzobj.h, paldata below).
 *
 * The routines are C behind thunks that keep d1/a0/a1 (the original
 * changes several of them), except CPUCls and MergeBitplanes: assembler
 * entries in the original's form for speed (#1393), which change what
 * the original changes.  The word arithmetic of the original
 * (MULU.w, ADDA.w with a sign-extended word, DBRA on a word, the tests
 * on words or the whole register) is reproduced, so that out-of-range
 * colour numbers and counts come out the same.  SaveCMAP calls memlib
 * and RIAmosFuncLib's BSave (form 1) through ALibJsr.
 *
 * SaveCMAP's BMHD chunk is 20 zero bytes, like the original: no defect
 * (a palette file: what is read of it is the CMAP).
 * Fixed (intended deviations, docs/libs/deviations.md):
 *   - CPUCls on a bitmap without plane 0 returns without doing anything;
 *     the original's BEQ 'oops went to the MOVEM.l (a7)+,a4-a6:RTS of the
 *     routine's end before the MOVEM.l a4-a6,-(a7) had run: it popped the
 *     return address and two more longs into a4-a6 and returned to a
 *     foreign address (#680).
 *   - CPUCls clears with blocks of 40 bytes, DBRA on blocks - 1; a plane
 *     of less than 40 bytes has no block (the original's counter was
 *     $FFFF: 65536 blocks, 2.6 MB below the plane) (#682).
 *   - CPUCls clears the last byte of an odd rest, the plane's first byte;
 *     the original cleared the rest as words (ASR.w #1) and left it
 *     (#681).
 *   - CPUCls reads the depth as the byte Depth; the original read the
 *     word Flags<<8|Depth, so a Flags byte other than 0 gave hundreds of
 *     planes.  With runtime error checking a depth of 0 or above 8 is
 *     refused: "Illegal BitMap Depth" (cpuclschk; the original has no
 *     error check area); the release code clears 65536 planes for depth
 *     0, and takes plane pointers behind the 8 for a depth above 8, as
 *     the original (an invalid argument, D-005) (#679).
 *   - CopyColour compares the colour numbers unsigned (CMP.w : BCC), so
 *     negative ones fail (0), as the manual says ("The command fails if
 *     either of the colour numbers is out of the range of the relevant
 *     palette"); the original compared them signed (BGE): they passed and
 *     indexed up to 786 KB behind the palette (MULU.w) (#678).
 *   - With runtime error checking PalAdjust's long form refuses end <
 *     start (signed words, as FillPalette's own test): "PalAdjust end
 *     colour before the start colour" (paladj2chk).  The release code is
 *     unchanged: the count end - start + 1 is a word, * 3 (MULU.w) - 1
 *     the DBRA counter, so end = start - 1 writes 65536 channels (an
 *     invalid argument, D-005) (#684).
 *   - FillPalette/AGAFillPalette test the word of `end` for 0 (= the last
 *     colour), as the comparison with start; the original tested the
 *     whole register (TST.l), so an end of 0 with an upper word other than
 *     0 was colour 0 (#683).
 *   - SaveCMAP writes the pad byte behind a CMAP of odd length (an odd
 *     number of colours): the file and the FORM length are rounded up to
 *     even, the CMAP length is not; the original wrote no pad byte, the
 *     file was no correct IFF file (#687).
 *   - SaveCMAP of a palette of 0 colours writes a CMAP of length 0 (a
 *     file of 48 bytes); the original copied with DBRA from numcols - 1,
 *     65536 colours, 196608 bytes behind its 48-byte block (#688).
 *   - init (the original has none) clears the PaletteInfo palette: a
 *     second run from the editor with the library still loaded started
 *     with the run before's palette, which PalRed ... and PalAdjust read
 *     before a PaletteInfo (#1125).
 *   - With runtime error checking PalRed ... AGAPalBlue and both forms
 *     of PalAdjust refuse to run before a PaletteInfo: "No palette
 *     selected with PaletteInfo" (colchk, paladjchk, paladj2chk).  The
 *     release code is unchanged: before the first PaletteInfo they read
 *     from address 0 (a programming error, as #176) (#686).
 *   - With runtime error checking the colour number of PalRed ...
 *     AGAPalBlue and PalAdjust's start and end are refused when their
 *     word is not below the number of colours of PaletteInfo's palette:
 *     "Colour number outside the PaletteInfo palette" (colchk,
 *     paladj2chk).  The release code is unchanged: the offset is the low
 *     word of 12 * colour (MULU.w) as a signed index, so from colour 2731
 *     on the colour is read (by PalAdjust written) before the palette
 *     (an invalid argument, D-005) (#677).
 *   - With runtime error checking PalAdjust refuses a target too small
 *     for the colours it writes: "PalAdjust colours outside the target
 *     palette" (paladjchk: the short form, the target's colour data have
 *     fewer colours than PaletteInfo's palette; paladj2chk: end not below
 *     the target's number of colours).  The release code is unchanged: the
 *     short form adjusts as many colours as PaletteInfo's palette has,
 *     without a look at the target (the manual: the target "should be AT
 *     LEAST as big [as] the source palette"; user decision W6 Q5 (a))
 *     (#685).
 */
#include "blitzlib.h"
#include "blitzobj.h"
#include <datatypes/pictureclass.h>
#include <stddef.h>

/* RIAmosFuncLib (75) BSave: index 15 of the token list of the CD's
   BSS2 RIAMOSFUNCLIB.OBJ; form 1 = (filename$,address/bank,length):
   d0 = name, d1 = address, d2 = length -> d0 */
#define TOK_bsave ((LIB_riamosfunclib << 7) + 16)

/* entry points (thunks, defined below) */
void palred(void), palgreen(void), palblue(void), paletteinfo(void);
void agapalred(void), agapalgreen(void), agapalblue(void);
void paladjust(void), paladjust2(void), fillpalette(void), fillpalette2(void);
void agafillpalette(void), agafillpalette2(void), copycolour(void);
void cpucls(void), savecmap(void), mergebitplanes(void), cpuclschk(void), paladj2chk(void);
void colchk(void), paladjchk(void);
static void codeinit(void);

BLITZ_ENTRY_DECL(init);

/* !libheader {#rigfxlib,0,0,0,0}; init: fixed, #1125 (the original has
   none); error field: the error check area (fixed, #679, #684, #686; the
   original has none) */
BLITZ_LIBHEADER(LIB_rigfxlib, init, BL_NORET, 0, BLITZ_ERROR_AREA);

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(palred, colchk, 0);                       /* check: fixed #686 */
BLITZ_NAME("PalRed", "(colour#)");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(palgreen, colchk, 0);                     /* check: fixed #686 */
BLITZ_NAME("PalGreen", "(colour#)");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(palblue, colchk, 0);                      /* check: fixed #686 */
BLITZ_NAME("PalBlue", "(colour#)");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS(LIB_palettelib, BL_IA0|BL_PD0);
BLITZ_SUBS(paletteinfo, 0, 0);
BLITZ_NAME("PaletteInfo", "palette#");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(agapalred, colchk, 0);                    /* check: fixed #686 */
BLITZ_NAME("AGAPalRed", "(colour#)");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(agapalgreen, colchk, 0);                  /* check: fixed #686 */
BLITZ_NAME("AGAPalGreen", "(colour#)");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(agapalblue, colchk, 0);                   /* check: fixed #686 */
BLITZ_NAME("AGAPalBlue", "(colour#)");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_QUICK);
BLITZ_LIBS(LIB_palettelib, BL_IA0|BL_PD0);
BLITZ_SUBS(paladjust, paladjchk, 0);                 /* check: fixed #686 */
BLITZ_ARGS(BL_WORD, BL_QUICK, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_palettelib, BL_IA0|BL_PD0);
BLITZ_SUBS(paladjust2, paladj2chk, 0);               /* check: fixed #684, #686 */
BLITZ_NAME("PalAdjust", "palette#,ratio.q[,start_col,end_col]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_palettelib, BL_IA0|BL_PD0);
BLITZ_SUBS(fillpalette, 0, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_palettelib, BL_IA0|BL_PD0);
BLITZ_SUBS(fillpalette2, 0, 0);
BLITZ_NAME("FillPalette", "palette#,r,g,b[,start_col,end_col] - fill palette with r,g,b values");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_palettelib, BL_IA0|BL_PD0);
BLITZ_SUBS(agafillpalette, 0, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_palettelib, BL_IA0|BL_PD0);
BLITZ_SUBS(agafillpalette2, 0, 0);
BLITZ_NAME("AGAFillPalette",
           "palette#,r,g,b[,start_col,end_col] - fill palette with AGA r,g,b values");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_palettelib, BL_IA0|BL_PD0, LIB_palettelib, BL_IA1|BL_PD1);
BLITZ_SUBS(copycolour, 0, 0);
BLITZ_NAME("CopyColour", "sourcepal#,destpal#,colsource#,coldest#");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS(LIB_bitmaplib, BL_IA0|BL_PD0);
BLITZ_SUBS(cpucls, cpuclschk, 0);                    /* check: fixed #679 */
BLITZ_NAME("CPUCls", "bitmap#");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS(LIB_palettelib, BL_IA0|BL_PD0);
BLITZ_SUBS(BLITZ_AMIGAONLY(savecmap), 0, 0);
BLITZ_NAME("SaveCMAP", "palette#,filename$");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_bitmaplib, BL_IA0|BL_PD0, LIB_bitmaplib, BL_IA1|BL_PD1, LIB_bitmaplib, BL_IA2|BL_PD2);
BLITZ_SUBS(mergebitplanes, 0, 0);
BLITZ_NAME("MergeBitplanes", "srcbitmap,srcbitmap,destbitmap,numplanes");

BLITZ_NULLSUB_AT(init, codeinit, 0, 0);                  /* fixed #1125 */

BLITZ_LIBFIN();

/* ---------------------------------------------------------------- data */

/* the data of a palette object: 12 bytes per colour, each channel's value
   in the top byte of its long */
struct palcol {
    ULONG r, g, b;
};
struct paldata {
    UWORD numcols;                      /* +0 */
    UWORD w2;                           /* +2 */
    struct palcol col[];                /* +4 */
};
static_assert(sizeof(struct palcol) == 12 && offsetof(struct paldata, col) == 4);
/* the colours of a paldata as bytes (the original's +4, then its byte
   offset) and the paldata of a colour 0 (PaletteInfo's paladdr) */
#define COLBYTES(d) ((UBYTE *)(d) + offsetof(struct paldata, col))
#define PALOF(c) ((struct paldata *)((UBYTE *)(c) - offsetof(struct paldata, col)))

/* a palette object (palettelib, 2^7 bytes): struct bb_palette (blitzobj.h),
   its colour block a struct paldata */
#define PALDATA(o) ((struct paldata *)(o)->pdata)

/* a bitmap object (bitmaplib, 2^6 bytes): struct bb_bitmap (blitzobj.h); this
   library takes the planes as longs; CPUCls reads the byte Depth (fixed
   #679), MergeBitplanes the word Flags<<8|Depth (it writes numplanes there,
   Flags 0) and copies two words at a time as a long (PAIR) */
#define PAIR(b, m) (*(ULONG *)&(b)->m)

/* the file SaveCMAP writes: FORM ILBM with an empty BMHD, then the CMAP
   (3 bytes per colour) */
struct cmapfile {
    ULONG form, formlen, ilbm;
    ULONG bmhd, bmhdlen;
    struct BitMapHeader bmhddata;       /* +20: left 0 */
    ULONG cmap, cmaplen;                /* +40 */
    UBYTE colours[];                    /* +48 */
};
static_assert(sizeof(struct cmapfile) == 48);

static UBYTE *paladdr;                  /* colour 0 of PaletteInfo's palette */

/**
 * @brief init: no PaletteInfo palette.
 *
 * Fixed (#1125): the original has no init, so a second run of a program
 * with the library still loaded (from the editor) started with the
 * PaletteInfo palette of the run before: PalRed ... AGAPalBlue and
 * PalAdjust before a PaletteInfo read the first run's freed palette.
 * Clears with CLR.l on an absolute address: no register changes.
 */
static void BLITZ_ROUTINE codeinit(void)
{
    paladdr = NULL;
}

/* 12 * colour as the original indexes: MULU.w #12, then the low word as
   a signed index (0(a0,d0.w), ADDA.w) */
static LONG colindex(ULONG c)
{
    return (WORD)(UWORD)bl_mulu_w((UWORD)c, 12);
}

/* ------------------------------------------------------- colour values */

/**
 * @brief PaletteInfo palette#: select the palette PalRed ... and PalAdjust read.
 *
 * Remembers the address of its colour 0 (paladdr); the object's data
 * pointer is taken as it is, not checked.
 * @param obj  a0: the palette object (!libs #palettelib,#ia0|#pd0)
 */
static void BLITZ_ROUTINE paletteinfo_c(struct bb_palette *obj BL_REG(a0))
{
    paladdr = COLBYTES(PALDATA(obj));
}
BLITZ_THUNK(paletteinfo, paletteinfo_c, "d0-d1/a0-a1");

/**
 * @brief PalRed(colour#): the red value (4 bit) of a colour of PaletteInfo's palette.
 *
 * MOVE.b 0/4/8(a0,d0.w),d0: ASR.l #4:ANDI.l #15 (4 bit) or ANDI.l #$ff
 * (the AGA functions).  The palette of the last PaletteInfo is used
 * unchecked (before one: address 0), and colour numbers from 2731 on
 * index before the palette (12 * c as a signed word), any past its
 * colours behind it: refused by colchk with runtime error checking
 * (fixed #686, #677), here unchecked.
 * @param c  d0: colour# (its low word)
 * @return d0: the top 4 bits of the colour's red byte
 */
static ULONG BLITZ_ROUTINE palred_c(ULONG c BL_REG(d0))
{
    return paladdr[colindex(c)] >> 4;
}
BLITZ_THUNK(palred, palred_c, "d1/a0-a1");

/**
 * @brief PalGreen(colour#): the green value (4 bit); as PalRed (fixed #686, #677).
 * @param c  d0: colour#
 * @return d0: the top 4 bits of the colour's green byte
 */
static ULONG BLITZ_ROUTINE palgreen_c(ULONG c BL_REG(d0))
{
    return paladdr[colindex(c) + 4] >> 4;
}
BLITZ_THUNK(palgreen, palgreen_c, "d1/a0-a1");

/**
 * @brief PalBlue(colour#): the blue value (4 bit); as PalRed (fixed #686, #677).
 * @param c  d0: colour#
 * @return d0: the top 4 bits of the colour's blue byte
 */
static ULONG BLITZ_ROUTINE palblue_c(ULONG c BL_REG(d0))
{
    return paladdr[colindex(c) + 8] >> 4;
}
BLITZ_THUNK(palblue, palblue_c, "d1/a0-a1");

/**
 * @brief AGAPalRed(colour#): the red value (8 bit); as PalRed (fixed #686, #677).
 * @param c  d0: colour#
 * @return d0: the colour's red byte
 */
static ULONG BLITZ_ROUTINE agapalred_c(ULONG c BL_REG(d0))
{
    return paladdr[colindex(c)];
}
BLITZ_THUNK(agapalred, agapalred_c, "d1/a0-a1");

/**
 * @brief AGAPalGreen(colour#): the green value (8 bit); as PalRed (fixed #686, #677).
 * @param c  d0: colour#
 * @return d0: the colour's green byte
 */
static ULONG BLITZ_ROUTINE agapalgreen_c(ULONG c BL_REG(d0))
{
    return paladdr[colindex(c) + 4];
}
BLITZ_THUNK(agapalgreen, agapalgreen_c, "d1/a0-a1");

/**
 * @brief AGAPalBlue(colour#): the blue value (8 bit); as PalRed (fixed #686, #677).
 * @param c  d0: colour#
 * @return d0: the colour's blue byte
 */
static ULONG BLITZ_ROUTINE agapalblue_c(ULONG c BL_REG(d0))
{
    return paladdr[colindex(c) + 8];
}
BLITZ_THUNK(agapalblue, agapalblue_c, "d1/a0-a1");

/* ------------------------------------------------------------ PalAdjust */

/**
 * @brief PalAdjust palette#,ratio.q,start_col,end_col: scale colours of PaletteInfo's palette into a palette.
 *
 * Target colours start..end = PaletteInfo's colours * ratio (8.8 fixed
 * point from the Quick 16.16), saturated at 255; only the top byte of
 * each channel is written.  PaletteInfo's palette is used unchecked
 * (before one: address 0), end < start runs 65536*3 channels (count 0
 * after MULU.w/SUBQ.w) and colour numbers from 2731 on index before the
 * palettes: refused by paladj2chk with runtime error checking (fixed
 * #686, #684, #677), here unchecked.
 * @param obj    a0: the target palette object (!libs #palettelib,#ia0|#pd0)
 * @param ratio  d1: the ratio, a Quick (16.16)
 * @param start  d2: the first colour
 * @param end    d3: the last colour
 */
static void BLITZ_ROUTINE paladjust2_c(struct bb_palette *obj BL_REG(a0), ULONG ratio BL_REG(d1),
                                        ULONG start BL_REG(d2), ULONG end BL_REG(d3))
{
    UWORD r = (UWORD)(((UWORD)(ratio >> 16) << 8) + ((UWORD)ratio >> 8));
    LONG off = colindex(start);         /* ADD.w d5,a0 / a1 */
    const UBYTE *s = paladdr + off;
    UBYTE *d = COLBYTES(PALDATA(obj)) + off;
    UWORD count = (UWORD)((UWORD)end - (UWORD)start + 1);
    UWORD n = (UWORD)(bl_mulu_w(count, 3) - 1);    /* DBRA */

    do {
        ULONG p = bl_mulu_w(*s, r);
        *d = p > 0xffff ? 0xff : (UBYTE)(p >> 8);
        s += 4;
        d += 4;
    } while (n-- != 0);
}
BLITZ_THUNK(paladjust2, paladjust2_c, "d0-d1/a0-a1");

/**
 * @brief PalAdjust palette#,ratio.q: c_paladjust2() for the colours 0 .. n-1.
 *
 * n is the number of colours of PaletteInfo's palette, not of the target:
 * a smaller target is refused by paladjchk with runtime error checking
 * (fixed #685), here unchecked; the upper word of `end` is the caller's
 * d3 (SUB.w), unused.
 * @param obj    a0: the target palette object
 * @param ratio  d1: the ratio, a Quick (16.16)
 * @param end    d3: the caller's d3 (its low word is replaced)
 */
static void BLITZ_ROUTINE paladjust_c(struct bb_palette *obj BL_REG(a0), ULONG ratio BL_REG(d1),
                                       ULONG end BL_REG(d3))
{
    BL_SETW(end, PALOF(paladdr)->numcols - 1);
    paladjust2_c(obj, ratio, 0, end);
}
BLITZ_THUNK(paladjust, paladjust_c, "d0-d1/a0-a1");

/* ---------------------------------------------------------- FillPalette */

/* r, g, b = the top bytes (AGA: the low bytes of the arguments);
   end = 0 (its word: fixed #683, the original tested the whole register):
   the last colour */
static void fill(struct bb_palette *obj, ULONG r, ULONG g, ULONG b, ULONG start, ULONG end)
{
    struct paldata *data = PALDATA(obj);
    struct palcol *p;
    UWORD n;

    r = (r & 0xff) << 24;               /* ANDI.l #$ff:ROR.l #8 */
    g = (g & 0xff) << 24;
    b = (b & 0xff) << 24;
    if (!(UWORD)end)                    /* TST.w d5 - fixed #683 */
        BL_SETW(end, data->numcols - 1);
    n = (UWORD)((UWORD)end - (UWORD)start);
    if ((WORD)n < 0)                    /* CMP.w d4,d5:BPL */
        return;
    p = (struct palcol *)(COLBYTES(data) + bl_mulu_w((UWORD)start, 12));
    do {
        p->r = r;
        p->g = g;
        p->b = b;
        p++;
    } while (n-- != 0);
}

/* 4 bit values: ANDI.b #$f:ASL.b #4 */
static ULONG nib(ULONG v)
{
    return (v & 0xf) << 4;
}

/**
 * @brief AGAFillPalette palette#,r,g,b,start_col,end_col: fill colours with an 8 bit r,g,b.
 *
 * The low bytes of r, g, b become the top bytes of the channels.  end =
 * 0 means the last colour; that test is on the word, as the comparison
 * with start (fixed #683: the original tested the whole register, so an
 * end whose upper word was not 0 was colour 0).  Nothing if end < start.
 * @param obj    a0: the palette object (!libs #palettelib,#ia0|#pd0)
 * @param r      d1: red
 * @param g      d2: green
 * @param b      d3: blue
 * @param start  d4: the first colour
 * @param end    d5: the last colour (0: the palette's last)
 */
static void BLITZ_ROUTINE agafillpalette2_c(struct bb_palette *obj BL_REG(a0), ULONG r BL_REG(d1),
    ULONG g BL_REG(d2), ULONG b BL_REG(d3), ULONG start BL_REG(d4), ULONG end BL_REG(d5))
{
    fill(obj, r, g, b, start, end);
}
BLITZ_THUNK(agafillpalette2, agafillpalette2_c, "d0-d1/a0-a1");

/**
 * @brief AGAFillPalette palette#,r,g,b: fill the whole palette with an 8 bit r,g,b.
 * @param obj  a0: the palette object
 * @param r    d1: red
 * @param g    d2: green
 * @param b    d3: blue
 */
static void BLITZ_ROUTINE agafillpalette_c(struct bb_palette *obj BL_REG(a0), ULONG r BL_REG(d1),
    ULONG g BL_REG(d2), ULONG b BL_REG(d3))
{
    fill(obj, r, g, b, 0, 0);
}
BLITZ_THUNK(agafillpalette, agafillpalette_c, "d0-d1/a0-a1");

/**
 * @brief FillPalette palette#,r,g,b,start_col,end_col: fill colours with a 4 bit r,g,b.
 *
 * As AGAFillPalette with the low nibbles of r, g, b as the top nibbles
 * of the channel bytes (ANDI.b #$f:ASL.b #4) (the end test fixed, #683).
 * @param obj    a0: the palette object (!libs #palettelib,#ia0|#pd0)
 * @param r      d1: red
 * @param g      d2: green
 * @param b      d3: blue
 * @param start  d4: the first colour
 * @param end    d5: the last colour (0: the palette's last)
 */
static void BLITZ_ROUTINE fillpalette2_c(struct bb_palette *obj BL_REG(a0), ULONG r BL_REG(d1),
    ULONG g BL_REG(d2), ULONG b BL_REG(d3), ULONG start BL_REG(d4), ULONG end BL_REG(d5))
{
    fill(obj, nib(r), nib(g), nib(b), start, end);
}
BLITZ_THUNK(fillpalette2, fillpalette2_c, "d0-d1/a0-a1");

/**
 * @brief FillPalette palette#,r,g,b: fill the whole palette with a 4 bit r,g,b.
 * @param obj  a0: the palette object
 * @param r    d1: red
 * @param g    d2: green
 * @param b    d3: blue
 */
static void BLITZ_ROUTINE fillpalette_c(struct bb_palette *obj BL_REG(a0), ULONG r BL_REG(d1),
    ULONG g BL_REG(d2), ULONG b BL_REG(d3))
{
    fill(obj, nib(r), nib(g), nib(b), 0, 0);
}
BLITZ_THUNK(fillpalette, fillpalette_c, "d0-d1/a0-a1");

/* ----------------------------------------------------------- CopyColour */

/**
 * @brief CopyColour(sourcepal#,destpal#,colsource#,coldest#): copy one colour between palettes.
 *
 * The three channel longs of colsource# of the source palette go to
 * coldest# of the target.  The colour numbers are compared with the
 * palettes' number of colours as unsigned words (fixed #678: the
 * original compared them signed, so negative ones passed and indexed up
 * to 786 KB behind the palette, MULU.w).
 * @param src  a0: the source palette object (#ia0)
 * @param dst  a1: the target palette object (#ia1)
 * @param cs   d2: the source colour
 * @param cd   d3: the target colour
 * @return d0: BB_TRUE, BB_FALSE if a colour number is not below its
 *         palette's number of colours
 */
static BB_BOOL BLITZ_ROUTINE copycolour_c(struct bb_palette *src BL_REG(a0),
                                          struct bb_palette *dst BL_REG(a1),
                                          ULONG cs BL_REG(d2), ULONG cd BL_REG(d3))
{
    struct palcol *s, *d;

    if ((UWORD)cs >= (UWORD)src->numcols)    /* CMP.w : BCC - fixed #678 */
        return BB_FALSE;
    if ((UWORD)cd >= (UWORD)dst->numcols)
        return BB_FALSE;
    s = (struct palcol *)(COLBYTES(PALDATA(src)) + bl_mulu_w((UWORD)cs, 12));
    d = (struct palcol *)(COLBYTES(PALDATA(dst)) + bl_mulu_w((UWORD)cd, 12));
    d->r = s->r;
    d->g = s->g;
    d->b = s->b;
    return BB_TRUE;
}
BLITZ_THUNK(copycolour, copycolour_c, "d1/a0-a1");

/* --------------------------------------------------------------- CPUCls */

/**
 * @brief CPUCls bitmap#: clear every plane of a bitmap with the CPU.
 *
 * Nothing without plane 0 (fixed #680: the original's test left through
 * the wrong exit, see the file's head).  BytesPerRow*Rows bytes per
 * plane, cleared from the end down; the original's register arithmetic
 * for the block count (DIVU #40, the rest as words).  Blocks of 40 bytes
 * (MOVEM.l of ten zero registers), two per DBRA (the original one; an odd
 * number enters at the second), as many as the quotient; a plane of less
 * than 40 bytes has no block (fixed #682: the original's counter was
 * $FFFF, 65536 blocks, 2.6 MB below the plane); then the words of the
 * rest (ASR.w #1), DBRA from their number - 1 unless that is $FFFF; the
 * last byte of an odd rest, the plane's first, is cleared as well (fixed
 * #681: the original cleared the rest as words and left it).  Both
 * decided once per call.  The depth is the byte Depth (fixed #679: the
 * original read the word Flags<<8|Depth); depth 0 gives the DBRA counter
 * $FFFF, 65536 planes, a depth above 8 plane pointers behind the 8 - an
 * invalid argument, refused by cpuclschk with runtime error checking
 * (fixed #679), here unchecked.
 *
 * An assembler entry in the original's form (#1393: in C, the blocks as
 * ten stores and a call per plane, 2.58 times the original's cycles;
 * with the original's loop of one block per DBRA 1.00 times).
 * It changes d0-d7 and a0-a3 like the original (which keeps a4-a6),
 * which the register rule allows; the plane pointer runs in a6 (saved),
 * the size, the counts and the two flags are on the stack: 0(sp) the
 * size, 4(sp) the counts (high word the words - 1, low word the blocks -
 * 1: the original's movenum), 8(sp) the planes - 1, 10(sp) the odd byte,
 * 11(sp) the blocks.
 *
 * In:  a0 the bitmap object (!libs #bitmaplib,#ia0|#pd0)
 */
BLITZ_ASM_ROUTINE(cpucls,
"   tst.l   8(a0)\n"
"   bne.s   0f\n"
"   rts\n"                             /* no plane 0: fixed #680 */
"0: move.l  a6,-(sp)\n"
"   lea     -12(sp),sp\n"
"   moveq   #0,d0\n"
"   move.w  (a0),d0\n"
"   mulu.w  2(a0),d0\n"
"   move.l  d0,(sp)\n"                  /* the size of a plane */
"   moveq   #40,d1\n"
"   cmp.l   d1,d0\n"
"   scc     11(sp)\n"                   /* blocks: 40 bytes or more (#682) */
"   divu.w  #40,d0\n"                   /* the rest : the blocks */
"   subq.w  #1,d0\n"
"   swap    d0\n"
"   moveq   #1,d1\n"
"   and.w   d0,d1\n"
"   move.b  d1,10(sp)\n"                /* an odd rest: fixed #681 */
"   asr.w   #1,d0\n"
"   subq.w  #1,d0\n"
"   swap    d0\n"
"   move.l  d0,4(sp)\n"
"   moveq   #0,d0\n"
"   move.b  5(a0),d0\n"                 /* the byte Depth: fixed #679 */
"   subq.w  #1,d0\n"
"   move.w  d0,8(sp)\n"
"   lea     8(a0),a6\n"
"1: move.l  (a6)+,a0\n"                 /* planeloop */
"   add.l   (sp),a0\n"
"   moveq   #0,d0\n"
"   moveq   #0,d1\n"
"   moveq   #0,d2\n"
"   moveq   #0,d3\n"
"   moveq   #0,d4\n"
"   moveq   #0,d5\n"
"   moveq   #0,d6\n"
"   move.l  d0,a1\n"
"   move.l  d0,a2\n"
"   move.l  d0,a3\n"
"   move.l  4(sp),d7\n"
"   tst.b   11(sp)\n"
"   beq.s   3f\n"
"   lsr.w   #1,d7\n"                   /* two blocks per DBRA */
"   bcc.s   7f\n"                       /* an odd number: one first */
"2: movem.l d0-d6/a1-a3,-(a0)\n"        /* loop1 */
"7: movem.l d0-d6/a1-a3,-(a0)\n"
"   dbra    d7,2b\n"
"3: swap    d7\n"
"   cmp.w   #-1,d7\n"
"   beq.s   5f\n"
"4: move.w  d0,-(a0)\n"                 /* loop2 */
"   dbra    d7,4b\n"
"5: tst.b   10(sp)\n"
"   beq.s   6f\n"
"   move.b  d0,-1(a0)\n"
"6: subq.w  #1,8(sp)\n"
"   jcc     1b\n"
"   lea     12(sp),sp\n"
"   move.l  (sp)+,a6\n"
"   rts");

/* ------------------------------------------------------------- SaveCMAP */

/**
 * @brief SaveCMAP(palette#,filename$): save a palette as an IFF ILBM with a CMAP.
 *
 * Builds FORM ILBM with an empty BMHD (20 zero bytes: no defect, a
 * palette file) and the CMAP (3 bytes per colour, the channels' top
 * bytes) in memory (memlib globalloc, MEMF_CLEAR), writes it with
 * RIAmosFuncLib's BSave (form 1: d0 name, d1 address, d2 length) and
 * frees it.  A CMAP of odd length gets its pad byte (the cleared memory;
 * the file and the FORM length rounded up to even, the CMAP length not:
 * fixed #687, the original wrote none).  A palette of 0 colours gives a
 * CMAP of length 0, a file of 48 bytes (fixed #688: the original's DBRA
 * from numcols - 1 copied 65536 colours, 196608 bytes behind the block).
 * @param obj   a0: the palette object (!libs #palettelib,#ia0|#pd0)
 * @param name  d1: the file name
 * @return d0: BSave's result, 0 if the palette has no data or there is
 *         no memory
 */
static ULONG BLITZ_ROUTINE savecmap_c(struct bb_palette *obj BL_REG(a0), ULONG name BL_REG(d1))
{
    struct bl_regs r;
    const struct paldata *data = PALDATA(obj);
    const UBYTE *s;
    ULONG colsize, size, res;
    struct cmapfile *h;
    UBYTE *p;
    UWORD n;

    if (!data)
        return 0;
    colsize = bl_mulu_w(data->numcols, 3);
    size = (colsize + 8 + 12 + 28 + 1) & ~1UL;     /* the pad byte: fixed #687 */
    r = (struct bl_regs){ .d0 = size, .d1 = MEMF_CLEAR };
    h = (struct cmapfile *)BLITZ_ALIBJSR(TOK_globalloc, r);
    if (!h)
        return 0;
    h->form = ID_FORM;
    h->formlen = size - 8;
    h->ilbm = ID_ILBM;
    h->bmhd = ID_BMHD;
    h->bmhdlen = sizeof(struct BitMapHeader);   /* 20 bytes, left 0 */
    h->cmap = ID_CMAP;
    h->cmaplen = colsize;
    p = h->colours;
    s = COLBYTES(data);                 /* the top bytes of r, g, b */
    n = data->numcols;                  /* 0: no pass, fixed #688 */
    while (n-- != 0) {
        p[0] = s[0];
        p[1] = s[4];
        p[2] = s[8];
        p += 3;
        s += 12;
    }
    res = BL_JSR_D4_(BL_TOKVAL(TOK_bsave, 1), name, (ULONG)h, size, 0);
    r = (struct bl_regs){ .d0 = size, .a1 = (ULONG)h };
    BLITZ_ALIBJSR(TOK_globfree, r);
    return res;
}
BLITZ_THUNK(savecmap, savecmap_c, "d1/a0-a1");

/* ------------------------------------------------------- MergeBitplanes */

/**
 * @brief MergeBitplanes srcbitmap,srcbitmap,destbitmap,numplanes: a bitmap of the planes of two others.
 *
 * The plane pointers of src1, then of src2, go into dest (numplanes of
 * them; 0 = all of both, DBRA from -1); dest gets src1's BytesPerRow,
 * Rows, width and height, numplanes as its Flags<<8|Depth word, +52 = 0
 * and +62 = 1.  Nothing if a source has word 62 = 0, dest not, or
 * numplanes > the sum of the depths (signed words, CMP.w:BGT).  The
 * original's code as an assembler entry (#1393: the C function behind
 * its thunk took 1.37 times the original's cycles); it changes d0, d1,
 * d3 and a0-a2 like the original, which the register rule allows.
 *
 * In:  a0 the first source bitmap object (#ia0), a1 the second (#ia1),
 *      a2 the target bitmap object (#ia2), d3.w numplanes
 */
BLITZ_ASM_ROUTINE(mergebitplanes,
"   tst.w   62(a0)\n"
"   beq.s   9f\n"
"   tst.w   62(a1)\n"
"   beq.s   9f\n"
"   tst.w   62(a2)\n"
"   bne.s   9f\n"
"   move.w  4(a0),d0\n"
"   add.w   4(a1),d0\n"
"   cmp.w   d0,d3\n"
"   bgt.s   9f\n"                       /* more planes than both have */
"   move.w  d3,4(a2)\n"
"   move.l  (a0),(a2)\n"                /* BytesPerRow, Rows */
"   clr.l   52(a2)\n"
"   move.l  56(a0),56(a2)\n"            /* width, height */
"   move.w  #1,62(a2)\n"
"   subq.w  #1,d3\n"
"   move.w  4(a0),d0\n"
"   move.w  4(a1),d1\n"
"   addq.l  #8,a0\n"
"   addq.l  #8,a1\n"
"   addq.l  #8,a2\n"
"1: subq.w  #1,d0\n"                    /* the planes of src1 */
"   bmi.s   2f\n"
"   move.l  (a0)+,(a2)+\n"
"   dbra    d3,1b\n"
"   rts\n"
"2: subq.w  #1,d1\n"                    /* then those of src2 */
"   bmi.s   9f\n"
"   move.l  (a1)+,(a2)+\n"
"   dbra    d3,2b\n"
"9: rts");

/* ------------------------------------------- error checks (debugger only) */

BLITZ_ERRCHK_MESSAGE(baddepth, "Illegal BitMap Depth");          /* fixed, #679 */
BLITZ_ERRCHK_MESSAGE(endbefore, "PalAdjust end colour before the start colour");  /* fixed, #684 */
BLITZ_ERRCHK_MESSAGE(noinfo, "No palette selected with PaletteInfo");   /* fixed, #686 */
BLITZ_ERRCHK_MESSAGE(badcol, "Colour number outside the PaletteInfo palette");  /* fixed, #677 */
BLITZ_ERRCHK_MESSAGE(pasttarget, "PalAdjust colours outside the target palette");  /* fixed, #685 */

/**
 * @brief The error check of CPUCls (debugger only).
 *
 * Fixed (#679), not in the original (rigfxlib had no error check area):
 * CPUCls counts the planes with SUBQ.w #1 ... DBRA on the depth, so a
 * bitmap of depth 0 clears 65536 "planes" through the longs behind the
 * object's 8 plane pointers, and a depth above 8 takes the longs behind
 * them as plane addresses as well.  The release code is unchanged (an
 * invalid argument, D-005).
 *
 * Errors: "Illegal BitMap Depth" (bitmaplib's text) for a depth of 0 or
 * above 8 (as bitmaplib's checks; the depth above 8 by the user's
 * decision "rigfxlib" of W6, as #674 in rifxlib).
 * @param bm  a0: the bitmap object (!libs #bitmaplib,#ia0|#pd0)
 */
static void BLITZ_ERRCHK cpuclschk_c(const struct bb_bitmap *bm BL_REG(a0))
{
    if (!bm->depth || bm->depth > 8)
        BLITZ_RUNERR(baddepth);
}

/* the PaletteInfo palette: fixed (#686), the commands that read it used
   address 0 before the first PaletteInfo */
static void BLITZ_ERRCHK infochk(void)
{
    if (!paladdr)
        BLITZ_RUNERR(noinfo);
}

/* a colour number (its word) of the PaletteInfo palette: fixed (#677),
   the commands indexed with the low word of 12 * c as a signed offset
   and checked nothing */
static void BLITZ_ERRCHK colnumchk(ULONG c)
{
    if ((UWORD)c >= PALOF(paladdr)->numcols)
        BLITZ_RUNERR(badcol);
}

/**
 * @brief The error check of PalRed ... AGAPalBlue (debugger only).
 *
 * Fixed (#686, #677), not in the original: the colour functions read the
 * palette of the last PaletteInfo without a test, before the first one
 * from address 0 (the exception vectors), and index it with the low word
 * of 12 * colour as a signed offset, so a colour number from 2731 on read
 * before the palette, and any number past the palette's colours behind
 * it.  The release code is unchanged (a command before its setup
 * command, a programming error, as #176; an invalid argument, D-005).
 *
 * Errors: "No palette selected with PaletteInfo"; "Colour number outside
 * the PaletteInfo palette" (the colour's word not below the number of
 * colours of that palette).
 * @param c  d0: colour#
 */
static void BLITZ_ERRCHK colchk_c(ULONG c BL_REG(d0))
{
    infochk();
    colnumchk(c);
}

/**
 * @brief The error check of PalAdjust's short form (debugger only).
 *
 * Fixed (#686, #685), not in the original: PalAdjust takes the colours and
 * their number from the palette of the last PaletteInfo, before the first
 * one from address 0 and the count from address -4, and writes that many
 * colours into the target without a look at the target's number: a target
 * smaller than the source was written behind its colours.  The release
 * code is unchanged (a programming error as #176; an invalid argument,
 * D-005; the manual: the target "should be AT LEAST as big [as] the
 * source palette").
 *
 * Errors: "No palette selected with PaletteInfo"; "PalAdjust colours
 * outside the target palette" (the target's colour data have fewer
 * colours than PaletteInfo's palette).
 * @param obj  a0: the target palette object (!libs #palettelib,#ia0|#pd0)
 */
static void BLITZ_ERRCHK paladjchk_c(const struct bb_palette *obj BL_REG(a0))
{
    infochk();
    if (PALDATA(obj)->numcols < PALOF(paladdr)->numcols)
        BLITZ_RUNERR(pasttarget);
}

/**
 * @brief The error check of PalAdjust's long form (debugger only).
 *
 * Fixed (#684, #686, #677, #685), not in the original: PalAdjust reads
 * the palette of the last PaletteInfo without a test (before the first
 * one: address 0); it takes the count end - start + 1 as a word, * 3
 * (MULU.w) - 1 as the DBRA counter, so end = start - 1 wrote 65536
 * channels (256 KB) from colour start on, and a smaller end about as many;
 * it indexes both palettes with the low word of 12 * start as a signed
 * offset, so a start from 2731 on wrote before the target palette, a
 * range past PaletteInfo's colours read behind them; and a range past the
 * target's colours wrote behind them.  The release code is unchanged
 * (invalid arguments, D-005; FillPalette refuses end < start in its
 * release code, PalAdjust has no such test).
 *
 * Errors: "No palette selected with PaletteInfo"; "PalAdjust end colour
 * before the start colour" (end < start as signed words, FillPalette's
 * compare); "Colour number outside the PaletteInfo palette" (the word of
 * start or end not below the number of colours of that palette);
 * "PalAdjust colours outside the target palette" (the word of end not
 * below the number of colours of the target's colour data).
 * @param obj    a0: the target palette object (!libs #palettelib,#ia0|#pd0)
 * @param start  d2: the first colour
 * @param end    d3: the last colour
 */
static void BLITZ_ERRCHK paladj2chk_c(const struct bb_palette *obj BL_REG(a0),
                                      ULONG start BL_REG(d2), ULONG end BL_REG(d3))
{
    infochk();
    if ((WORD)end < (WORD)start)
        BLITZ_RUNERR(endbefore);
    colnumchk(start);
    colnumchk(end);
    if ((UWORD)end >= PALDATA(obj)->numcols)
        BLITZ_RUNERR(pasttarget);
}

/* the thunks of the check functions */
BLITZ_ERRCHK_THUNK(cpuclschk, cpuclschk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(colchk, colchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(paladjchk, paladjchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(paladj2chk, paladj2chk_c, "d0-d1/a0-a1");
