/*
 * scrolllib - command library 100: Scroll Plot Point Cls BlockScroll on
 * Blitz bitmaps ("Mark and Simons 2d Lib").
 *
 * C translation of bblibsrc/scrolllib.  The CD binary is a little newer
 * than the source in one place: clsnotint (Cls of a normal bitmap) splits
 * the plane size with long operations (MOVE.l d4,d3:BEQ:LSR.l #1,d3:AND
 * #$FFC0,d3 ... ADD.l d3,d3:SUB.l d3,d4:BEQ ... LSR.l #1,d4); this file
 * follows the binary.  Everything else is the source.
 *
 * Bitmap object (struct bb_bitmap, blitzobj.h): 0 bytes per row, 2 rows, 4 depth, 8 planes[8],
 * 48/50 origin x/y, 52 flags (< 0 interleaved), 54 bytes per line of
 * one plane (interleaved), 56/58 clip width/height, 62 "is real".
 *
 * Plot/Point: origin added, clipped against 56/58 (unsigned), colour -1
 * (any negative) = complement.  Cls / Scroll / BlockScroll use the blitter
 * directly (a1 = chip base from chipbaselib); they are Blitz/Amiga
 * variants ($A001): the Amiga version owns the blitter around the Blitz
 * version (graphics OwnBlitter/DisownBlitter, base from !libs) and waits
 * for it at the end.
 * Scroll copies an area with the blitter (ascending or descending
 * depending on the overlap, masks through a 144 byte chip "cookie"
 * buffer allocated by init), areas wider than 960 pixels in two blits
 * (the width word on the caller's argument stack is changed for that,
 * as in the original); BlockScroll copies whole bytes (x / 8).
 *
 * Fixed (#393): a bitmap of depth 0 runs the plane loops 65536 times; such
 * a bitmap is an invalid argument, refused in the error check area by
 * BitMap and CludgeBitMap (the loops stay).
 * Not a bug: Scroll writes the clipped width back to the argument stack (it
 * belongs to this call and is discarded by the compiler afterwards).
 * Error checks (debugger only): Plot/Point/Cls "Uninitialized BitMap";
 * Scroll/BlockScroll area inside both bitmaps ("Illegal Scroll Area"),
 * height <= 1024 ("Scroll area to large").
 */
#include "blitzlib.h"
#include "blitzobj.h"
#define __NOLIBBASE__
#define GRAPHICS_BASE_NAME gfx
#include <proto/graphics.h>
#undef __NOLIBBASE__

/* entry points (C routines / aliases / thunks / prefixes, defined below) */
void doscroll(void), b_doscroll(void), docls(void), docls2(void);
void doblockscroll(void), scrolllib_codeinit(void), doplot(void);
void dopoint(void), scchk1(void), scchk2(void), bmchk(void);

BLITZ_ENTRY_DECL(init);

/* !libheader{#scrolllib,init,0,0,errors} */
BLITZ_LIBHEADER(LIB_scrolllib, init, BL_NORET, 0, BLITZ_ERROR_AREA);

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, 0x42, 0x42, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_bitmaplib, BL_UA3, LIB_bitmaplib, BL_UA0, LIB_chipbaselib, BL_LA1,
           LIB_graphicslib, BL_IFAMIGA|BL_LD6);
BLITZ_SUBS(doscroll, scchk1, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, 0x42, 0x42, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_bitmaplib, BL_UA3, LIB_bitmaplib, BL_IA0|BL_PD4, LIB_chipbaselib, BL_LA1,
           LIB_graphicslib, BL_IFAMIGA|BL_LD6);
BLITZ_SUBS(doscroll, scchk2, 0);
BLITZ_NAME("Scroll", "X1,Y1,Width,Height,X2,Y2[,BitMap#]");

BLITZ_NULLSUB(b_doscroll, 0, 0);

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_bitmaplib, BL_UA2);
BLITZ_SUBS(doplot, bmchk, 0);
BLITZ_NAME("Plot", "X,Y,Colour");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_bitmaplib, BL_UA2);
BLITZ_SUBS(dopoint, bmchk, 0);
BLITZ_NAME("Point", "X,Y,Colour");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS(LIB_bitmaplib, BL_UA2, LIB_chipbaselib, BL_LA1, LIB_graphicslib, BL_IFAMIGA|BL_LA6);
BLITZ_SUBS(docls, bmchk, 0);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(LIB_bitmaplib, BL_UA2, LIB_chipbaselib, BL_LA1, LIB_graphicslib, BL_IFAMIGA|BL_LA6);
BLITZ_SUBS(docls2, bmchk, 0);
BLITZ_NAME("Cls", "[Colour]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, 0x42, 0x42, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_bitmaplib, BL_UA3, LIB_bitmaplib, BL_UA0, LIB_chipbaselib, BL_LA1,
           LIB_graphicslib, BL_IFAMIGA|BL_LD6);
BLITZ_SUBS(doblockscroll, scchk1, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, 0x42, 0x42, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_bitmaplib, BL_UA3, LIB_bitmaplib, BL_IA0|BL_PD4, LIB_chipbaselib, BL_LA1,
           LIB_graphicslib, BL_IFAMIGA|BL_LD6);
BLITZ_SUBS(doblockscroll, scchk2, 0);
BLITZ_NAME("BlockScroll", "X1,Y1,Width,Height,X2,Y2[,BitMap#]");

BLITZ_NULLSUB_AT(init, scrolllib_codeinit, 0, 0);

BLITZ_LIBFIN();

/* ------------------------------------------------------------ helpers */

#define CWIDTH 144

static UWORD *cookie;           /* 144 bytes in chip memory, masks */
static UWORD offset;
static UWORD scminiterm = 0xfe2;

#define CW(cb, o) (*(volatile UWORD *)((UBYTE *)(cb) + (o)))
#define CL(cb, o) (*(volatile ULONG *)((UBYTE *)(cb) + (o)))
#define BUSY(cb)  (*(volatile UBYTE *)((UBYTE *)(cb) + 2) & 0x40)
/* !blitwait: BTST #6,2(a1) twice (the first test only syncs) */
#define BLITWAIT(cb) do { (void)BUSY(cb); while (BUSY(cb)) ; } while (0)
#define MW(p, o)  (*(UWORD *)((UBYTE *)(p) + (o)))
#define ML(p, o)  (*(ULONG *)((UBYTE *)(p) + (o)))

static const UWORD masks[17] = {
    0xffff, 0x7fff, 0x3fff, 0x1fff, 0x0fff, 0x07ff, 0x03ff, 0x01ff,
    0x00ff, 0x007f, 0x003f, 0x001f, 0x000f, 0x0007, 0x0003, 0x0001, 0x0000,
};

extern const char mess1[], mess2[], mess3[];

/* --------------------------------------------------------- Plot, Point */

/**
 * @brief Plot X,Y,Colour - set a pixel of the used bitmap.
 *
 * The bitmap's origin (+48/+50) is added; outside the clip size (+56/+58,
 * unsigned compare) nothing happens.  A negative colour complements the
 * pixel in all planes (BCHG).  The planes are counted with the word +4
 * (flags and depth, as the original).
 *
 * The original's code (ADD 48(a2),d0 ... MULU (a2),d1 ... BCLR/BSET
 * d0,(a1) per plane); it changes d0-d3, a0 and a1 like the original, so
 * no caller can rely on d2 or d3 (MikesSpaceFXLib saves d0-d2 itself
 * around its calls from the starfield loop, and nothing else of it is
 * live).  Assembler: the C function cost about 160 cycles more per call.
 *
 * Fixed (#393): a bitmap of depth 0 runs the plane loop 65536 times (an
 * invalid argument, refused at its creation in the error check area).
 * Errors: "Uninitialized BitMap" (bmchk, debugger only).
 *
 * In:  d0.w x, d1.w y, d2.w the colour (< 0 = complement), a2 the used
 *      bitmap (struct bb_bitmap).
 */
BLITZ_ASM_ROUTINE(doplot,
"   add.w   48(a2),d0\n"               /* xorigin */
"   add.w   50(a2),d1\n"               /* yorigin */
"   cmp.w   56(a2),d0\n"               /* width */
"   bcc.s   9f\n"
"   cmp.w   58(a2),d1\n"               /* height */
"   bcc.s   9f\n"
"   mulu.w  (a2),d1\n"                 /* bpr */
"   moveq   #0,d3\n"
"   move.w  d0,d3\n"
"   lsr.w   #3,d3\n"
"   add.l   d3,d1\n"                   /* d1 = the byte offset */
"   not.w   d0\n"                      /* the bit (mod 8) */
"   lea     8(a2),a0\n"                /* planes */
"   move.w  4(a2),d3\n"                /* flags and depth */
"   subq.w  #1,d3\n"
"   tst.w   d2\n"
"   bmi.s   3f\n"
"1: move.l  (a0)+,a1\n"
"   add.l   d1,a1\n"
"   bclr    d0,(a1)\n"
"   lsr.w   #1,d2\n"
"   bcc.s   2f\n"
"   bset    d0,(a1)\n"
"2: dbf     d3,1b\n"
"9: rts\n"
"3: move.l  (a0)+,a1\n"                /* complement */
"   bchg    d0,0(a1,d1.l)\n"
"   dbf     d3,3b\n"
"   rts");

/**
 * @brief Point(X,Y) - the colour of a pixel of the used bitmap.
 *
 * Origin and clipping as in Plot.  The original's code; it changes d1-d3,
 * a0 and a1 (the register rule keeps a3-a7 for a function).  Assembler:
 * the C function cost about 290 cycles more per call.
 *
 * Errors: "Uninitialized BitMap" (bmchk, debugger only).
 *
 * In:  d0.w x, d1.w y, a2 the used bitmap (struct bb_bitmap).
 * Out: d0.w the colour, 0 outside the bitmap (MOVEQ #0,d0); the upper
 *      word is the one of the x argument (MOVE d2,d0)
 */
BLITZ_ASM_ROUTINE(dopoint,
"   add.w   48(a2),d0\n"               /* xorigin */
"   add.w   50(a2),d1\n"               /* yorigin */
"   cmp.w   56(a2),d0\n"               /* width */
"   bcc.s   9f\n"
"   cmp.w   58(a2),d1\n"               /* height */
"   bcc.s   9f\n"
"   mulu.w  (a2),d1\n"                 /* bpr */
"   moveq   #0,d3\n"
"   move.w  d0,d3\n"
"   lsr.w   #3,d3\n"
"   add.l   d3,d1\n"                   /* d1 = the byte offset */
"   not.w   d0\n"                      /* the bit (mod 8) */
"   lea     8(a2),a0\n"                /* planes */
"   moveq   #0,d3\n"                   /* the plane */
"   moveq   #0,d2\n"                   /* the colour */
"1: move.l  (a0)+,a1\n"
"   btst    d0,0(a1,d1.l)\n"
"   beq.s   2f\n"
"   bset    d3,d2\n"
"2: addq.w  #1,d3\n"
"   cmp.w   4(a2),d3\n"                /* flags and depth */
"   bcs.s   1b\n"
"   move.w  d2,d0\n"
"   rts\n"
"9: moveq   #0,d0\n"
"   rts");

/* ------------------------------------------------------------------ Cls */

/* clsdepth - d0/d1 colour, d2 bltsize, d3 dest modulo, d4 offset */
static void clsdepth(UBYTE *cb, const struct bb_bitmap *bm, UWORD col, UWORD size, UWORD mod, ULONG off)
{
    UWORD n = bm->flagsdepth;
    const ULONG *pl = (const ULONG *)bm->planes;

    do {
        UWORD fill = (col & 1) ? 0xffff : 0;   /* LSR #1,d1:SCS:EXT */

        col >>= 1;
        BLITWAIT(cb);
        CW(cb, 0x74) = fill;
        CL(cb, 0x54) = *pl++ + off;
        CW(cb, 0x66) = mod;
        CW(cb, 0x58) = size;
    } while (--n);                              /* SUBQ #1,(a7):BNE */
}

/* clswidth - one band of height d2 (interleaved bitmap) */
static void clswidth(UBYTE *cb, const struct bb_bitmap *bm, UWORD col, UWORD h, ULONG off)
{
    UWORD size = h << 6, w = bm->planedist, mod;

    for (;;) {
        mod = bm->bpr;
        if ((WORD)w <= 128)
            break;
        clsdepth(cb, bm, col, size, mod - 128, off);    /* full width (64 words) */
        off += 128;
        w -= 128;
        if (!w)
            return;
    }
    mod -= w;
    size |= w >> 1;
    clsdepth(cb, bm, col, size, mod, off);
}

static void b_cls(UBYTE *cb, const struct bb_bitmap *bm, UWORD col)
{
    BLITWAIT(cb);
    CL(cb, 0x40) = 0x01f00000;
    CL(cb, 0x44) = 0xffffffff;
    if ((WORD)bm->ilword < 0) {                 /* interleaved */
        ULONG off = 0;
        UWORD h = bm->height;

        for (;;) {
            if ((WORD)h <= 1024) {
                clswidth(cb, bm, col, h, off);
                return;
            }
            clswidth(cb, bm, col, 1024, off);
            h -= 1024;
            if (!h)
                return;
            off += (ULONG)bm->bpr << 10;
        }
    }
    {                                           /* clsnotint (binary) */
        ULONG size = (ULONG)bm->bpr * bm->height;
        UWORD n = bm->flagsdepth - 1;
        const ULONG *pl = (const ULONG *)bm->planes;

        CW(cb, 0x66) = 0;
        do {
            UWORD fill = (col & 1) ? 0xffff : 0;
            ULONG left = size, part;

            col >>= 1;
            BLITWAIT(cb);
            CW(cb, 0x74) = fill;
            CL(cb, 0x54) = *pl++;
            while ((LONG)left >= 131072) {
                BLITWAIT(cb);
                CW(cb, 0x58) = 0;
                left -= 131072;
            }
            part = left;
            if (!part)
                continue;
            part >>= 1;
            part &= 0xffffffc0UL;               /* AND #$ffc0 (.w) */
            if ((UWORD)part) {
                BLITWAIT(cb);
                CW(cb, 0x58) = part;
                part += part;
                left -= part;
                if (!left)
                    continue;
            }
            left >>= 1;                         /* skip2 */
            /* OR #64 (.w); this form gives or.w, left |= 64 moveq + or.l */
            left = (left & 0xffff0000UL) | (UWORD)(left | 64);
            BLITWAIT(cb);
            CW(cb, 0x58) = left;
        } while (n-- != 0);                     /* DBF d2 */
    }
}

/**
 * @brief Cls - clear the used bitmap to colour 0 (Blitz mode).
 *
 * The blitter fills every plane (D only, BLTCDAT = the colour's bit); an
 * interleaved bitmap in bands of up to 1024 rows and 64 words, a normal
 * one plane by plane in blits of up to 128K (clsnotint, as in the CD
 * binary).
 *
 * Fixed (#393): a bitmap of depth 0 runs the plane loop 65536 times (an
 * invalid argument, refused at its creation in the error check area).
 * Errors: "Uninitialized BitMap" (bmchk, debugger only).
 *
 * @param cb a1: the chip base ($DFF000, chipbaselib)
 * @param bm a2: the used bitmap
 */
static void BLITZ_ROUTINE b_docls_c(UBYTE *cb BL_REG(a1), const struct bb_bitmap *bm BL_REG(a2))
{
    b_cls(cb, bm, 0);
}

/**
 * @brief Cls Colour - fill the used bitmap with a colour (Blitz mode).
 *
 * As b_docls_c with the colour's bits.
 *
 * @param col d0.w: the colour
 * @param cb  a1: the chip base ($DFF000)
 * @param bm  a2: the used bitmap
 */
static void BLITZ_ROUTINE b_docls2_c(UWORD col BL_REG(d0), UBYTE *cb BL_REG(a1),
                                     const struct bb_bitmap *bm BL_REG(a2))
{
    b_cls(cb, bm, col);
}

/**
 * @brief Cls in Amiga mode: b_docls_c between OwnBlitter and
 * DisownBlitter, waiting for the blitter at the end.
 *
 * @param cb  a1: the chip base ($DFF000)
 * @param bm  a2: the used bitmap
 * @param gfx a6: graphics.library
 */
static void BLITZ_ROUTINE a_docls_c(UBYTE *cb BL_REG(a1), const struct bb_bitmap *bm BL_REG(a2),
                                    struct GfxBase *gfx BL_REG(a6))
{
    OwnBlitter();
    b_cls(cb, bm, 0);
    BLITWAIT(cb);
    DisownBlitter();
}

/**
 * @brief Cls Colour in Amiga mode: b_docls2_c between OwnBlitter and
 * DisownBlitter, waiting for the blitter at the end.
 *
 * @param col d0.w: the colour
 * @param cb  a1: the chip base ($DFF000)
 * @param bm  a2: the used bitmap
 * @param gfx a6: graphics.library
 */
static void BLITZ_ROUTINE a_docls2_c(UWORD col BL_REG(d0), UBYTE *cb BL_REG(a1),
                                     const struct bb_bitmap *bm BL_REG(a2), struct GfxBase *gfx BL_REG(a6))
{
    OwnBlitter();
    b_cls(cb, bm, col);
    BLITWAIT(cb);
    DisownBlitter();
}

BLITZ_ALIAS(b_docls, b_docls_c);
BLITZ_AB_ROUTINE(docls, b_docls, "   jmp     _a_docls_c");
BLITZ_ALIAS(b_docls2, b_docls2_c);
BLITZ_AB_ROUTINE(docls2, b_docls2, "   jmp     _a_docls2_c");

/* ---------------------------------------------------------- init */

/**
 * @brief Library init: allocate the 144 byte cookie buffer (memlib
 * globalloc, CHIP, not checked) and fill it with $FFFFFFFF.
 */
static void BLITZ_ROUTINE codeinit_c(void)
{
    struct bl_regs r = { .d0 = CWIDTH, .d1 = MEMF_CHIP };
    ULONG *p;
    int i;

    p = (ULONG *)BLITZ_ALIBJSR(TOK_globalloc, r);
    cookie = (UWORD *)p;
    for (i = 0; i < CWIDTH / 4; i++)
        *p++ = 0xffffffff;
    offset = 0;
}
BLITZ_THUNK(scrolllib_codeinit, codeinit_c, "d1/a0-a1");

/* -------------------------------------------------------------- Scroll */

/* cookwait - wait, restore the cookie words of the last scroll to $FFFF */
static UWORD *cookwait(UBYTE *cb)
{
    UWORD *cook = cookie;

    BLITWAIT(cb);
    cook[0] = 0xffff;
    MW(cook, CWIDTH - 2) = 0xffff;
    ML(cook, (WORD)offset) = 0xffffffff;
    MW(cook, (WORD)offset + 4) = 0xffff;
    return cook;
}

/* doit - the blit for all planes (d6 src / d7 dest offset, d5 words) */
static UBYTE *doit(UBYTE *cb, const struct bb_bitmap *src, const struct bb_bitmap *dst, const UWORD *args,
                   ULONG srcoff, ULONG dstoff, UWORD words)
{
    UWORD n, bw, size;
    const ULONG *ps = (const ULONG *)src->planes, *pd = (const ULONG *)dst->planes;

    CL(cb, 0x44) = 0xffffffff;
    n = src->flagsdepth;
    if (n > dst->flagsdepth)
        n = dst->flagsdepth;
    n--;
    bw = words + words;
    CW(cb, 0x64) = src->bpr - bw;
    CW(cb, 0x60) = dst->bpr - bw;
    CW(cb, 0x66) = dst->bpr - bw;
    CW(cb, 0x62) = -bw;
    size = (args[-2] << 6) | words;
    for (;;) {
        ULONG d;

        CL(cb, 0x50) = *ps++ + srcoff;
        d = *pd++ + dstoff;
        CL(cb, 0x48) = d;
        CL(cb, 0x54) = d;
        CW(cb, 0x58) = size;
        if (n-- == 0)
            break;
        BLITWAIT(cb);
    }
    return (UBYTE *)pd;                         /* a3 after the loop */
}

static UBYTE *doasc(UWORD x1, UWORD y1, UWORD x2, UWORD y2, const struct bb_bitmap *src,
                    const struct bb_bitmap *dst, UBYTE *cb, const UWORD *args)
{
    ULONG srcoff = (ULONG)y1 * src->bpr + (LONG)((WORD)x1 >> 3);
    ULONG dstoff = (ULONG)y2 * dst->bpr + (LONG)((WORD)x2 >> 3);
    UWORD *cook = cookwait(cb), words, w = args[-1];
    UWORD shift;                                /* d4: the BLTCON shift */
    UWORD mask;                                 /* d4: the right edge mask */
    UWORD cookoff;                              /* d3: the cookie offset */

    words = (UWORD)(((x1 + w) & 0xfff0) - (x1 & 0xfff0));
    words = (words >> 4) + 3;
    shift = (x2 & 15) - (x1 & 15);
    if ((WORD)shift < 0) {
        shift &= 15;
        dstoff -= 2;
    }
    shift = (UWORD)(shift >> 4 | shift << 12);  /* ROR #4 */
    CW(cb, 0x42) = shift;
    CW(cb, 0x40) = shift | scminiterm;
    cook[0] = masks[x1 & 15];
    cookoff = words + words - 6;
    offset = cookoff;
    mask = ~masks[(x1 + w) & 15];
    MW(cook, (WORD)cookoff) &= mask;
    ML(cook, (WORD)cookoff + 2) = 0;
    CL(cb, 0x4c) = (ULONG)cook;
    return doit(cb, src, dst, args, srcoff, dstoff, words);
}

static UBYTE *dodesc(UWORD x1, UWORD y1, UWORD x2, UWORD y2, const struct bb_bitmap *src,
                     const struct bb_bitmap *dst, UBYTE *cb, const UWORD *args)
{
    UWORD w = args[-1], h = args[-2], words;
    UWORD shift;                                /* d4: the BLTCON shift */
    UWORD dstbits;                              /* d3: the dest x bits */
    UWORD cookoff;                              /* d3: the cookie offset */
    ULONG srcoff = (ULONG)(UWORD)(y1 + h - 1) * src->bpr
             + (LONG)((WORD)(UWORD)(x1 + w - 1) >> 3);
    ULONG dstoff = (ULONG)(UWORD)(y2 + h - 1) * dst->bpr
             + (LONG)((WORD)(UWORD)(x2 + w - 1) >> 3);
    UWORD *cook = cookwait(cb);

    words = (UWORD)(((x1 + w - 1) & 0xfff0) - ((x1 - 1) & 0xfff0));
    words = (words >> 4) + 3;
    dstbits = (x2 + w - 1) & 15;
    shift = ((x1 + w - 1) & 15) - dstbits;
    if ((WORD)shift < 0) {
        shift &= 15;
        dstoff += 2;
    }
    shift = (UWORD)(shift >> 4 | shift << 12);
    CW(cb, 0x42) = shift | 2;
    CW(cb, 0x40) = shift | scminiterm;
    MW(cook, CWIDTH - 2) = ~masks[((x1 + w - 1) & 15) + 1];
    cookoff = CWIDTH - (words + words);
    offset = cookoff;
    ML(cook, (WORD)cookoff) = 0;
    MW(cook, (WORD)cookoff + 4) &= masks[((x1 - 1) & 15) + 1];
    CL(cb, 0x4c) = (ULONG)((UBYTE *)cook + CWIDTH - 2);
    return doit(cb, src, dst, args, srcoff, dstoff, words);
}

/* returns a3 as the original leaves it (dest bitmap planes + 4 * planes;
   the 960 pixel split restores a3 in between) */
static UBYTE *scroll(UWORD x1, UWORD y1, UWORD x2, UWORD y2, const struct bb_bitmap *src,
                     UBYTE *cb, UWORD *args)
{
    /* a3 = dest bitmap */
    const struct bb_bitmap *dst = (const struct bb_bitmap *)blitz_string;

    if ((WORD)(args[-1] - 961) >= 0) {          /* CMP #961,-2(a2):BMI simon */
        UWORD w = args[-1];

        args[-1] = 960;
        scroll(x1, y1, x2, y2, src, cb, args);  /* both parts with the same d0-d3 */
        args[-1] = w - 960;
        x1 += 960;
        x2 += 960;
    }
    if (y2 > y1 || (y2 == y1 && x2 > x1))       /* simon */
        return dodesc(x1, y1, x2, y2, src, dst, cb, args);
    return doasc(x1, y1, x2, y2, src, dst, cb, args);
}

#define SCROLL_REGS UWORD x1 BL_REG(d0), UWORD y1 BL_REG(d1), UWORD x2 BL_REG(d2), \
    UWORD y2 BL_REG(d3), const struct bb_bitmap *src BL_REG(a0), UBYTE *cb BL_REG(a1), \
    UWORD *args BL_REG(a2)

/**
 * @brief Scroll X1,Y1,Width,Height,X2,Y2[,BitMap#] - copy an area with the
 * blitter (Blitz mode).
 *
 * From the source bitmap (the used one, or BitMap#) to the used bitmap;
 * ascending or descending depending on the overlap, the edges masked
 * through the cookie buffer, as many planes as the shallower bitmap has.
 * Areas wider than 960 pixels are copied in two blits: the width word on
 * the caller's argument stack is changed for that, as in the original
 * (not a bug: it belongs to this call and is discarded by the compiler
 * afterwards).  a3 is left as the original leaves it (dest bitmap planes
 * + 4 * planes).
 *
 * Errors (scchk1/scchk2, debugger only): "Illegal Scroll Area" (an area
 * outside a bitmap), "Uninitialized BitMap", "Scroll area to large"
 * (height > 1024).
 *
 * @param x1   d0.w: source x
 * @param y1   d1.w: source y
 * @param x2   d2.w: destination x
 * @param y2   d3.w: destination y
 * @param src  a0: the source bitmap
 * @param cb   a1: the chip base ($DFF000)
 * @param args a2: the argument stack: -2(a2) width, -4(a2) height
 */
static void BLITZ_ROUTINE b_doscroll_c(SCROLL_REGS)
{
    blitz_string = scroll(x1, y1, x2, y2, src, cb, args);
}

/* The Blitz mode code of the command: the original's code (assembler:
   the C was 17 % slower than the original; with its helpers inline and
   no register saved GCC still kept the offsets on the stack in the plane
   loop, as it needs more address registers than it has free - the
   original saves a4/a5 for the masks and the cookie buffer).  The same
   results as b_doscroll_c, which the nullsub b_doscroll keeps for other
   libraries */
void b_doscroll_blitz(void);
BLITZ_ASM_ROUTINE(b_doscroll_blitz,
"   cmp.w   #961,-2(a2)\n"
"   bmi.s   1f\n"                       /* simon */
"   move.w  -2(a2),-(sp)\n"             /* wider than 960: two parts */
"   move.w  #960,-2(a2)\n"
"   movem.l d0-d7/a0-a3,-(sp)\n"
"   bsr.s   1f\n"
"   movem.l (sp)+,d0-d7/a0-a3\n"
"   move.w  (sp)+,-2(a2)\n"
"   sub.w   #960,-2(a2)\n"
"   add.w   #960,d0\n"
"   add.w   #960,d2\n"
"1: cmp.w   d1,d3\n"                    /* simon */
"   bhi     3f\n"
"   bne.s   2f\n"
"   cmp.w   d0,d2\n"
"   bhi     3f\n"
/* doasc: ascending */
"2: movem.l a4-a5,-(sp)\n"
"   move.w  d1,d6\n"                    /* the source offset */
"   mulu.w  (a0),d6\n"
"   move.w  d0,d4\n"
"   asr.w   #3,d4\n"
"   ext.l   d4\n"
"   add.l   d4,d6\n"
"   move.w  d3,d7\n"                    /* the destination offset */
"   mulu.w  (a3),d7\n"
"   move.w  d2,d4\n"
"   asr.w   #3,d4\n"
"   ext.l   d4\n"
"   add.l   d4,d7\n"
"   bsr     9f\n"                       /* cookwait */
"   move.w  d0,d4\n"                    /* the words of the blit */
"   and.w   #0xfff0,d4\n"
"   move.w  d0,d5\n"
"   add.w   -2(a2),d5\n"
"   and.w   #0xfff0,d5\n"
"   sub.w   d4,d5\n"
"   lsr.w   #4,d5\n"
"   addq.w  #3,d5\n"
"   move.w  d2,d4\n"                    /* the shift */
"   move.w  d0,d3\n"
"   and.w   #15,d4\n"
"   and.w   #15,d3\n"
"   sub.w   d3,d4\n"
"   bpl.s   4f\n"
"   and.w   #15,d4\n"
"   subq.l  #2,d7\n"
"4: ror.w   #4,d4\n"
"   move.w  d4,0x42(a1)\n"
"   or.w    _scminiterm(pc),d4\n"
"   move.w  d4,0x40(a1)\n"
"   move.w  d0,d4\n"                    /* the masks into the cookie */
"   and.w   #15,d4\n"
"   add.w   d4,d4\n"
"   lea     _masks(pc),a4\n"
"   move.w  0(a4,d4.w),(a5)\n"
"   move.w  d0,d4\n"
"   add.w   -2(a2),d4\n"
"   and.w   #15,d4\n"
"   add.w   d4,d4\n"
"   move.w  d5,d3\n"
"   add.w   d3,d3\n"
"   subq.w  #6,d3\n"
"   move.w  d3,_offset\n"
"   move.w  0(a4,d4.w),d4\n"
"   not.w   d4\n"
"   and.w   d4,0(a5,d3.w)\n"
"   clr.l   2(a5,d3.w)\n"
"   move.l  a5,0x4c(a1)\n"
"   bra     5f\n"
/* dodesc: descending */
"3: movem.l a4-a5,-(sp)\n"
"   move.w  d1,d6\n"
"   add.w   -4(a2),d6\n"
"   subq.w  #1,d6\n"
"   mulu.w  (a0),d6\n"
"   move.w  d0,d4\n"
"   add.w   -2(a2),d4\n"
"   subq.w  #1,d4\n"
"   asr.w   #3,d4\n"
"   ext.l   d4\n"
"   add.l   d4,d6\n"
"   move.w  d3,d7\n"
"   add.w   -4(a2),d7\n"
"   subq.w  #1,d7\n"
"   mulu.w  (a3),d7\n"
"   move.w  d2,d4\n"
"   add.w   -2(a2),d4\n"
"   subq.w  #1,d4\n"
"   asr.w   #3,d4\n"
"   ext.l   d4\n"
"   add.l   d4,d7\n"
"   bsr     9f\n"                       /* cookwait */
"   move.w  d0,d4\n"                    /* the words of the blit */
"   subq.w  #1,d4\n"
"   and.w   #0xfff0,d4\n"
"   move.w  d0,d5\n"
"   add.w   -2(a2),d5\n"
"   subq.w  #1,d5\n"
"   and.w   #0xfff0,d5\n"
"   sub.w   d4,d5\n"
"   lsr.w   #4,d5\n"
"   addq.w  #3,d5\n"
"   move.w  d2,d3\n"                    /* the shift */
"   move.w  d0,d4\n"
"   add.w   -2(a2),d3\n"
"   subq.w  #1,d3\n"
"   add.w   -2(a2),d4\n"
"   subq.w  #1,d4\n"
"   and.w   #15,d4\n"
"   and.w   #15,d3\n"
"   sub.w   d3,d4\n"
"   bpl.s   6f\n"
"   and.w   #15,d4\n"
"   addq.l  #2,d7\n"
"6: ror.w   #4,d4\n"
"   move.w  d4,d3\n"
"   or.w    #2,d3\n"
"   move.w  d3,0x42(a1)\n"
"   or.w    _scminiterm(pc),d4\n"
"   move.w  d4,0x40(a1)\n"
"   lea     _masks(pc),a4\n"            /* the masks into the cookie */
"   move.w  d0,d4\n"
"   add.w   -2(a2),d4\n"
"   subq.w  #1,d4\n"
"   and.w   #15,d4\n"
"   add.w   d4,d4\n"
"   move.w  2(a4,d4.w),d4\n"
"   not.w   d4\n"
"   move.w  d4,142(a5)\n"               /* CWIDTH - 2 */
"   move.w  d5,d4\n"
"   add.w   d4,d4\n"
"   move.w  #144,d3\n"                  /* CWIDTH */
"   sub.w   d4,d3\n"
"   move.w  d3,_offset\n"
"   move.w  d0,d4\n"
"   subq.w  #1,d4\n"
"   and.w   #15,d4\n"
"   add.w   d4,d4\n"
"   move.w  2(a4,d4.w),d4\n"
"   clr.l   0(a5,d3.w)\n"
"   and.w   d4,4(a5,d3.w)\n"
"   lea     142(a5),a5\n"
"   move.l  a5,0x4c(a1)\n"
/* doit: d6 source / d7 destination offset, d5 words */
"5: moveq   #-1,d4\n"
"   move.l  d4,0x44(a1)\n"              /* first/last word masks */
"   move.w  4(a0),d4\n"                 /* the planes of the shallower bitmap */
"   cmp.w   4(a3),d4\n"
"   bls.s   7f\n"
"   move.w  4(a3),d4\n"
"7: subq.w  #1,d4\n"
"   move.w  d5,d3\n"
"   add.w   d3,d3\n"
"   move.w  (a0),d2\n"
"   sub.w   d3,d2\n"
"   move.w  d2,0x64(a1)\n"
"   move.w  (a3),d2\n"
"   sub.w   d3,d2\n"
"   move.w  d2,0x60(a1)\n"
"   move.w  d2,0x66(a1)\n"
"   neg.w   d3\n"
"   move.w  d3,0x62(a1)\n"
"   move.w  -4(a2),d2\n"
"   lsl.w   #6,d2\n"
"   or.w    d5,d2\n"
"   addq.l  #8,a0\n"
"   addq.l  #8,a3\n"
"   bra.s   8f\n"
"10:btst    #6,2(a1)\n"                 /* the blitter */
"11:btst    #6,2(a1)\n"
"   bne.s   11b\n"
"8: move.l  (a0)+,d0\n"
"   add.l   d6,d0\n"
"   move.l  d0,0x50(a1)\n"
"   move.l  (a3)+,d0\n"
"   add.l   d7,d0\n"
"   move.l  d0,0x48(a1)\n"
"   move.l  d0,0x54(a1)\n"
"   move.w  d2,0x58(a1)\n"
"   dbf     d4,10b\n"
"   movem.l (sp)+,a4-a5\n"
"   rts\n"
/* cookwait: wait, the cookie words of the last scroll back to $FFFF */
"9: btst    #6,2(a1)\n"
"12:btst    #6,2(a1)\n"
"   bne.s   12b\n"
"   move.l  _cookie(pc),a5\n"
"   moveq   #-1,d5\n"
"   move.w  d5,(a5)\n"
"   move.w  d5,142(a5)\n"
"   move.w  _offset(pc),d4\n"
"   move.l  d5,0(a5,d4.w)\n"
"   move.w  d5,4(a5,d4.w)\n"
"   rts");
static_assert(CWIDTH == 144);

/**
 * @brief Scroll in Amiga mode: b_doscroll_c between OwnBlitter and
 * DisownBlitter, waiting for the blitter at the end.
 *
 * @param gfx d6: graphics.library (!libs)
 */
static void BLITZ_ROUTINE a_doscroll_c(SCROLL_REGS, struct GfxBase *gfx BL_REG(d6))
{
    UBYTE *end;

    OwnBlitter();
    end = scroll(x1, y1, x2, y2, src, cb, args);
    BLITWAIT(cb);
    DisownBlitter();
    blitz_string = end;
}
BLITZ_THUNK(b_doscroll, b_doscroll_c, "d1/a0-a1");
BLITZ_AB_ROUTINE(doscroll, b_doscroll_blitz, "   jmp     _a_doscroll_c");

/* --------------------------------------------------------- BlockScroll */

static UBYTE *blockscroll(UWORD x1, UWORD y1, UWORD x2, UWORD y2, const struct bb_bitmap *src,
                        UBYTE *cb, const UWORD *args)
{
    const struct bb_bitmap *dst = (const struct bb_bitmap *)blitz_string;
    UWORD srcmod = src->bpr, dstmod = dst->bpr, n;
    UWORD bytes;                                /* d2: the byte width */
    UWORD size;                                 /* d2: BLTSIZE */
    ULONG srcoff = (ULONG)y1 * srcmod + (LONG)((WORD)x1 >> 3);
    ULONG dstoff = (ULONG)y2 * dstmod + (LONG)((WORD)x2 >> 3);
    const ULONG *ps = (const ULONG *)src->planes, *pd = (const ULONG *)dst->planes;
    UWORD h = args[-2], w = args[-1];           /* MOVEM -4(a2),d0/d2 */

    bytes = w >> 3;
    srcmod -= bytes;
    dstmod -= bytes;
    size = ((WORD)bytes >> 1) | (UWORD)(h << 6);
    BLITWAIT(cb);
    CL(cb, 0x40) = 0x09f00000;
    CL(cb, 0x44) = 0xffffffff;
    CW(cb, 0x64) = srcmod;
    CW(cb, 0x66) = dstmod;
    n = src->flagsdepth;
    if (n > dst->flagsdepth)
        n = dst->flagsdepth;
    n--;
    for (;;) {
        CL(cb, 0x50) = *ps++ + srcoff;
        CL(cb, 0x54) = *pd++ + dstoff;
        CW(cb, 0x58) = size;
        if (n-- == 0)
            break;
        BLITWAIT(cb);
    }
    return (UBYTE *)pd;                         /* a3 after the loop */
}

/**
 * @brief BlockScroll X1,Y1,Width,Height,X2,Y2[,BitMap#] - copy whole bytes
 * with the blitter (Blitz mode).
 *
 * As Scroll, but x / 8 and width / 8: no shift, no masks, ascending only.
 * a3 is left behind the destination's plane pointers as in the original.
 *
 * Errors: as Scroll (scchk1/scchk2, debugger only).
 *
 * @param x1   d0.w: source x
 * @param y1   d1.w: source y
 * @param x2   d2.w: destination x
 * @param y2   d3.w: destination y
 * @param src  a0: the source bitmap
 * @param cb   a1: the chip base ($DFF000)
 * @param args a2: the argument stack: -2(a2) width, -4(a2) height
 */
static void BLITZ_ROUTINE b_doblockscroll_c(SCROLL_REGS)
{
    blitz_string = blockscroll(x1, y1, x2, y2, src, cb, args);
}

/**
 * @brief BlockScroll in Amiga mode: b_doblockscroll_c between OwnBlitter
 * and DisownBlitter, waiting for the blitter at the end.
 *
 * @param gfx d6: graphics.library (!libs)
 */
static void BLITZ_ROUTINE a_doblockscroll_c(SCROLL_REGS, struct GfxBase *gfx BL_REG(d6))
{
    UBYTE *end;

    OwnBlitter();
    end = blockscroll(x1, y1, x2, y2, src, cb, args);
    BLITWAIT(cb);
    DisownBlitter();
    blitz_string = end;
}
void b_doblockscroll(void);
BLITZ_ALIAS(b_doblockscroll, b_doblockscroll_c);
BLITZ_AB_ROUTINE(doblockscroll, b_doblockscroll, "   jmp     _a_doblockscroll_c");

/* ------------------------------------------- error checks (debugger only) */

/* scchk - d4 = x, d5 = y, a0 = bitmap */
static void BLITZ_ERRCHK scchk(UWORD x, UWORD y, const struct bb_bitmap *bm, const UWORD *args)
{
    if (args[-2] > 1024)
        BLITZ_RUNERR(mess3);
    if (!bm->isreal)
        BLITZ_RUNERR(mess2);
    if (y >= bm->height)
        BLITZ_RUNERR(mess1);
    if ((UWORD)(y + args[-2]) > bm->height)
        BLITZ_RUNERR(mess1);
    if (x >= bm->width)
        BLITZ_RUNERR(mess1);
    if ((UWORD)(x + args[-1]) > bm->width)
        BLITZ_RUNERR(mess1);
}

static void BLITZ_ERRCHK scchk1_c(SCROLL_REGS)
{
    (void)cb;
    scchk(x1, y1, src, args);
    scchk(x2, y2, src, args);
}

static void BLITZ_ERRCHK scchk2_c(SCROLL_REGS)
{
    (void)cb;
    scchk(x1, y1, src, args);
    scchk(x2, y2, (const struct bb_bitmap *)blitz_string, args);
}

static void BLITZ_ERRCHK bmchk_c(const struct bb_bitmap *bm BL_REG(a2))
{
    if (!bm->isreal)
        BLITZ_RUNERR(mess2);
}

BLITZ_ERRCHK_THUNK(scchk1, scchk1_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(scchk2, scchk2_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(bmchk, bmchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_MESSAGE(mess1, "Illegal Scroll Area");
BLITZ_ERRCHK_MESSAGE(mess2, "Uninitialized BitMap");
BLITZ_ERRCHK_MESSAGE(mess3, "Scroll area to large");
