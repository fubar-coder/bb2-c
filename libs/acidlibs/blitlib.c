/*
 * blitlib - command library 150: blitting shapes into the used bitmap -
 * Blit, BlitMode, CookieMode, EraseMode, InvMode, SolidMode, Block,
 * BlitColl.
 *
 * C translation of bblibsrc/blitlib (+ the include bliterrs; binary
 * checked: same as the source).  The routines program the blitter
 * directly (a1 = chipbaselib's $DFF000).  Blit/Block/BlitColl have
 * Blitz/Amiga variants (`Dc $a001`): the Amiga mode one takes the blitter
 * with OwnBlitter, waits for the last blit and gives it back
 * (DisownBlitter), the Blitz mode one only blits.
 *   Blit: per shape plane A = cookie, B = shape data (one pointer for all
 *         planes), C = D = bitmap plane; BLTCON0 = shift | bcon0 (BlitMode,
 *         default $FCA cookie cut).  With Excessonoff the bitmap planes
 *         beyond the shape's depth get A = cookie, minterm $0A (cleared
 *         where the cookie is) or $FA (set), one bit per plane.
 *   Block: A -> D copy of the shape data (no shift, x / 8 bytes, bltsize
 *         - 1 = without the extra word).
 *   BlitColl: A = cookie, C = bitmap plane, no D: -1 if any plane has a
 *         set pixel under the cookie (BZERO clear), else 0.
 *
 * Shapes (shapeslib): +0.w width (0 = none), +2.w height, +4.w depth,
 * +6.w even byte width, +8.w bltsize, +10/+12.w handle, +14 data, +18
 * cookie.  Bitmaps (bitmaplib): +0.w bytes per row, +4.w depth, +8
 * planes, +56/+58.w width/height, +62.w set up.
 *
 * Kept from the original, not a bug: Block works on byte positions (x >>
 * 3, the blitter ignores bit 0 of the address; Block is documented as word
 * boundary blitting); BlitColl tests all planes of the bitmap, not of the
 * shape (a collision with any non-zero bitmap pixel needs all planes); the
 * mode functions are inline MOVE.w (upper word of d0 stays; word results,
 * the compiler uses only d0.w).
 */
#include "blitzlib.h"
#include "blitzobj.h"
#define __NOLIBBASE__
#define GRAPHICS_BASE_NAME gfx
#include <proto/graphics.h>
#undef __NOLIBBASE__

/* entry points (aliases / thunks / C / asm, defined below) */
void blitlib_doblit(void), blitlib_doblitex(void), b_doblitex(void);
void doblock(void), doblitcoll(void), blitlib_doblitmode(void);
void docookiemode(void), doerasemode(void), doinvmode(void), dosolidmode(void);
void blitlib_codeinit(void), blitchk(void), blitchknc(void), blitchk3(void);

BLITZ_ENTRY_DECL(init);

/* !libheader{#blitlib,init,0,0,errors} */
BLITZ_LIBHEADER(LIB_blitlib, init, BL_NORET, 0, BLITZ_ERROR_AREA);

#define BLIT_LIBS BLITZ_LIBS(LIB_shapeslib, BL_IA3|BL_PD0, LIB_graphicslib, BL_IFAMIGA|BL_LA6, \
                             LIB_bitmaplib, BL_UA2, LIB_chipbaselib, BL_LA1)

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD);
BLIT_LIBS;
BLITZ_SUBS(blitlib_doblit, blitchk, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLIT_LIBS;
BLITZ_SUBS(blitlib_doblitex, blitchk, 0);
BLITZ_NAME("Blit", "Shape#,X,Y[,Excessonoff]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(blitlib_doblitmode, 0, 0);
BLITZ_NAME("BlitMode", "BLTCON0");

#define MODE_FN(code, name)                     \
    BLITZ_AFUNCTION(BL_WORD);                   \
    BLITZ_ARGS0();                              \
    BLITZ_LIBS0();                              \
    BLITZ_SUBS(code, 0, 0);                     \
    BLITZ_NAME(name, "")

MODE_FN(docookiemode, "CookieMode");
MODE_FN(doerasemode, "EraseMode");
MODE_FN(doinvmode, "InvMode");
MODE_FN(dosolidmode, "SolidMode");

BLITZ_NULLSUB(b_doblitex, 0, 0);

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD);
BLIT_LIBS;
BLITZ_SUBS(doblock, blitchknc, 0);
BLITZ_NAME("Block", "Shape#,X,Y");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD);
BLIT_LIBS;
BLITZ_SUBS(doblitcoll, blitchk3, 0);
BLITZ_NAME("BlitColl", "(Shape#,x,y)");

BLITZ_NULLSUB_AT(init, blitlib_codeinit, 0, 0);

BLITZ_LIBFIN();

/* ******************* CODE BELOW **************** */

static UWORD bcon0 = 0xfca;

/* custom chip registers relative to the chip base */
/* BTST #6,$002(a1):'w:BTST #6,$002(a1):BNE 'w */

/* the objects: struct bb_shape, struct bb_bitmap (blitzobj.h) */

/* what the set-up of b_doblit leaves for the plane loops */
struct blitstate {
    ULONG cookie;               /* d0 */
    UWORD shift;                /* d4 */
    UWORD size;                 /* d6 */
    ULONG off;                  /* d2 */
    UBYTE **plane;              /* a0: the first bitmap plane */
    UWORD depth;                /* the shape's depth */
};

/* the shift for BLTCON0/1: (x & 15) << 12, as GCC makes ROR #4:ANDI */
#define SHIFT(x) ((UWORD)(((UWORD)(x) >> 4 | (UWORD)(x) << 12) & 0xf000))
/* the destination offset: MULS bpr,y + x ASR 3 */
BL_ALWAYS_INLINE ULONG offset(const struct bb_bitmap *bm, WORD x, WORD y)
{
    return bl_blitoff(&bm->bpr, x, y);
}

/* the modulos: C = D = bpr - ebwidth - 2, A = B = -2 (mods_cb = d6 for
   BLTCMOD/BLTBMOD, mods_ad = d7 for BLTAMOD/BLTDMOD) */
BL_ALWAYS_INLINE void setmods(const struct bb_shape *shape, const struct bb_bitmap *bm, UBYTE *cb)
{
    ULONG mods_ad, mods_cb;

    /* MOVEQ #-2:SWAP:MOVE (a2):SUB 6(a3):SUBQ #2 (GCC builds the pair
       with a long constant) */
    __asm__("moveq #-2,%0\n\tswap %0\n\tmove.w %1,%0\n\tsub.w %2,%0\n\tsubq.w #2,%0"
            : "=&d"(mods_ad) : "m"(bm->bpr), "m"(shape->ebwidth) : "cc");
    mods_cb = mods_ad << 16 | mods_ad >> 16;
    BL_BLITWAIT(cb);
    BL_CUSTOML(cb, 0x60) = mods_cb;                     /* MOVEM.l d6-d7,$060 */
    BL_CUSTOML(cb, 0x64) = mods_ad;
}

/* the set-up of b_doblit - a3 = shape, a2 = used bitmap, a1 = chip base,
   d1/d2 = x/y: everything up to the plane loop */
BL_ALWAYS_INLINE void blitsetup(const struct bb_shape *shape, const struct bb_bitmap *bm,
                                UBYTE *cb, WORD x, WORD y, struct blitstate *st)
{
    UWORD shiftbits, con;

    x -= shape->handlex;
    y -= shape->handley;
    setmods(shape, bm, cb);
    shiftbits = SHIFT(x);
    st->shift = shiftbits;
    BL_CUSTOMW(cb, 0x42) = shiftbits;
    /* OR bcon0(pc),d0 (GCC: absolute, 4 cycles more; one hunk) */
    con = shiftbits;
    __asm__("or.w _bcon0(pc),%0" : "+d"(con) : "m"(bcon0) : "cc");
    BL_CUSTOMW(cb, 0x40) = con;
    BL_CUSTOML(cb, 0x44) = 0xffff0000UL;
    BL_CUSTOML(cb, 0x4c) = (ULONG)shape->data;
    st->cookie = (ULONG)shape->cookie;
    st->off = offset(bm, x, y);
    st->plane = (UBYTE **)bm->planes;
    st->size = shape->bltsize;
    st->depth = shape->depth;
}

/* the plane loop of b_doblit: A = cookie, C = D = plane, for `n` planes
   from `plane`; the next plane's address is computed while the blitter
   runs.  Returns the plane after the last one. */
BL_ALWAYS_INLINE UBYTE **blitplanes(UBYTE *cb, UBYTE **plane, UWORD n, ULONG cookie,
                                    ULONG off, UWORD size)
{
    ULONG d;

    if (!n)
        return plane;
    n--;
    d = (ULONG)*plane++ + off;
    goto first;
    do {
        d = (ULONG)*plane++ + off;
        /* the pointer opaque: GCC would compute the plane after the loop
           from the count again instead of keeping the (A0)+ */
        __asm__("" : "+a"(plane));
        BL_BLITWAIT_TST(cb);
first:
        BL_CUSTOML(cb, 0x50) = cookie;
        BL_CUSTOML(cb, 0x48) = d;
        BL_CUSTOML(cb, 0x54) = d;
        BL_CUSTOMW(cb, 0x58) = size;
    } while (n-- != 0);
    return plane;
}

/* b_doblit */
BL_ALWAYS_INLINE void blit(const struct bb_shape *shape, const struct bb_bitmap *bm, UBYTE *cb,
                           WORD x, WORD y)
{
    struct blitstate st;

    blitsetup(shape, bm, cb, x, y, &st);
    blitplanes(cb, st.plane, st.depth, st.cookie, st.off, st.size);
}

/* b_doblitex - and the excess planes: d3 = one bit per plane, set =
   minterm $FA, clear = $0A */
BL_ALWAYS_INLINE void blitex(const struct bb_shape *shape, const struct bb_bitmap *bm, UBYTE *cb,
                             WORD x, WORD y, UWORD bits)
{
    struct blitstate st;
    UBYTE **plane;
    UWORD n, end;

    blitsetup(shape, bm, cb, x, y, &st);
    plane = blitplanes(cb, st.plane, st.depth, st.cookie, st.off, st.size);
    /* the bitmap's depth read once (the original: CMP 4(a2),d7:BCC each
       plane), as a count down */
    end = bm->flagsdepth;
    if (st.depth >= end)
        return;
    n = end - st.depth - 1;
    do {
        UWORD con = (bits & 1) ? 0xbfa : 0xb0a;
        ULONG d;

        bits >>= 1;
        con |= st.shift;
        d = (ULONG)*plane++ + st.off;
        BL_BLITWAIT_TST(cb);
        BL_CUSTOMW(cb, 0x40) = con;
        BL_CUSTOML(cb, 0x50) = st.cookie;
        BL_CUSTOML(cb, 0x48) = d;
        BL_CUSTOML(cb, 0x54) = d;
        BL_CUSTOMW(cb, 0x58) = st.size;
    } while (n-- != 0);
}

/* b_doblock - A -> D copy, without the extra word */
BL_ALWAYS_INLINE void block(const struct bb_shape *shape, const struct bb_bitmap *bm, UBYTE *cb,
                            WORD x, WORD y)
{
    UWORD n = shape->depth, size;
    UBYTE **plane = (UBYTE **)bm->planes;
    ULONG off;

    if (!n)
        return;
    n--;
    x -= shape->handlex;
    y -= shape->handley;
    off = offset(bm, x, y);
    size = shape->bltsize - 1;
    BL_BLITWAIT(cb);
    BL_CUSTOML(cb, 0x40) = 0x09f00000;
    BL_CUSTOMW(cb, 0x66) = bm->bpr - shape->ebwidth;
    BL_CUSTOML(cb, 0x44) = 0xffffffff;
    BL_CUSTOMW(cb, 0x64) = 0;
    BL_CUSTOML(cb, 0x50) = (ULONG)shape->data;
    goto blitlib_doblit;
    do {
        BL_BLITWAIT(cb);
blitlib_doblit:
        BL_CUSTOML(cb, 0x54) = (ULONG)*plane++ + off;
        BL_CUSTOMW(cb, 0x58) = size;
        __asm__("" : "+d"(n));                  /* no DBF: see blitcoll */
    } while (n-- != 0);
}

/* b_doblitcoll - A = cookie, C = every bitmap plane, no D: BZERO */
BL_ALWAYS_INLINE LONG blitcoll(const struct bb_shape *shape, const struct bb_bitmap *bm, UBYTE *cb,
                                WORD x, WORD y)
{
    UWORD shiftbits, n, size;
    UBYTE **plane = (UBYTE **)bm->planes;
    ULONG cookie, off;

    x -= shape->handlex;
    y -= shape->handley;
    setmods(shape, bm, cb);
    shiftbits = SHIFT(x);
    BL_CUSTOMW(cb, 0x42) = shiftbits;
    BL_CUSTOMW(cb, 0x40) = shiftbits | 0xaa0;
    BL_CUSTOML(cb, 0x44) = 0xffff0000UL;
    cookie = (ULONG)shape->cookie;
    off = offset(bm, x, y);
    size = shape->bltsize;
    n = bm->flagsdepth;
    do {
        BL_CUSTOML(cb, 0x50) = cookie;
        BL_CUSTOML(cb, 0x48) = (ULONG)*plane++ + off;
        BL_CUSTOMW(cb, 0x58) = size;
        BL_BLITWAIT(cb);
        if (!(*(volatile UBYTE *)(cb + 2) & 0x20))      /* BTST #5: BZERO */
            return -1;
        /* the count stays a SUBQ:BNE after the blit: GCC's DBF needs a
           SUBQ before the loop, in front of the first blit (depth 0: 65536
           planes, as before) */
        __asm__("" : "+d"(n));
    } while (--n != 0);
    return 0;
}

/* ---------------------------------------------------- the entries */

#define REG_ARGS WORD x BL_REG(d1), WORD y BL_REG(d2), UBYTE *cb BL_REG(a1), \
                 const struct bb_bitmap *bm BL_REG(a2)

/* BLIT_CALL(ep, out, clob) - the Amiga mode entries run the Blitz mode
   entry `ep` between OwnBlitter and DisownBlitter instead of a second
   copy of its body.  `ep` is an __entrypoint routine, not a C function:
   it keeps only a3-a7, so the call is BLITZ_EP_CALL in an asm statement
   that declares everything the routine may change.  In: d1 = x, d2 = y,
   a1 = cb, a2 = bm, a3 = the shape; `out` is the operand of d3 (bits, in/out) or of d0 (the result,
   or unused), `clob` the other one of d0/d3 (a string literal); d4-d7 are
   always clobbered.  x, y, cb and bm are in/out operands whose result is
   dropped: the caller's copies stay where GCC keeps them. */
#ifndef BL_CODE_MODEL
#define BLIT_CALL(ep, out, clob) do {                                       \
        register WORD ra_x __asm("d1") = x;                                 \
        register WORD ra_y __asm("d2") = y;                                 \
        register UBYTE *ra_cb __asm("a1") = cb;                             \
        register const struct bb_bitmap *ra_bm __asm("a2") = bm;            \
        __asm__ volatile(BLITZ_EP_CALL(ep)                                  \
            : "+d"(ra_x), "+d"(ra_y), "+a"(ra_cb), "+a"(ra_bm), BL_A3_, out \
            : : clob, "d4", "d5", "d6", "d7", "a0", "cc", "memory");        \
    } while (0)
#else
#define BLIT_CALL(ep, out, clob) ((void)0)
#endif

/**
 * @brief Blit Shape#,X,Y: blit the shape into the used bitmap (Blitz
 *        mode).
 *
 * Per shape plane A = cookie, B = shape data (one pointer for all planes),
 * C = D = bitmap plane; BLTCON0 = shift | the BlitMode (default $FCA,
 * cookie cut).  Errors (debugger, blitchk): "Shape does not have a cookie
 * cut", "Unitialized BitMap", "Uninialized Shape", "Shape has too many
 * BitPlanes", "Coords outside of BitMap".
 * The shape comes in a3 (!libs {#shapeslib,$1380}, from Shape# in d0).
 *
 * @param x    d1.w: x (the shape's handle is subtracted)
 * @param y    d2.w: y
 * @param cb   a1: the custom chip base $DFF000 (chipbaselib)
 * @param bm   a2: the used bitmap (!libs {#bitmaplib,$1202})
 */
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE b_doblit_c(REG_ARGS);
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE b_doblit_c(REG_ARGS)
{
    blit((const struct bb_shape *)blitz_string, bm, cb, x, y);
}
BLITZ_EP_MARK(b_doblit_c);

/**
 * @brief Blit Shape#,X,Y (Amiga mode).
 *
 * Amiga mode: OwnBlitter, the blit, wait for the blitter, DisownBlitter.
 * Per shape plane A = cookie, B = shape data (one pointer for all planes),
 * C = D = bitmap plane; BLTCON0 = shift | the BlitMode (default $FCA,
 * cookie cut).  Errors (debugger, blitchk): "Shape does not have a cookie
 * cut", "Unitialized BitMap", "Uninialized Shape", "Shape has too many
 * BitPlanes", "Coords outside of BitMap".
 * The shape comes in a3 (!libs {#shapeslib,$1380}, from Shape# in d0).
 *
 * @param x    d1.w: x (the shape's handle is subtracted)
 * @param y    d2.w: y
 * @param cb   a1: the custom chip base $DFF000 (chipbaselib)
 * @param bm   a2: the used bitmap (!libs {#bitmaplib,$1202})
 * @param gfx  a6: graphics.library (!libs {#graphicslib,$5600})
 */
static void BLITZ_ROUTINE a_doblit_c(REG_ARGS, struct Library *gfx BL_REG(a6));
static void BLITZ_ROUTINE a_doblit_c(REG_ARGS, struct Library *gfx BL_REG(a6))
{
    register ULONG ra_d0 __asm("d0");

    OwnBlitter();
    BLIT_CALL(b_doblit_c, "=d"(ra_d0), "d3");
    BL_BLITWAIT(cb);
    DisownBlitter();
}
BLITZ_AB_ROUTINE(blitlib_doblit, b_doblit_c, "   jmp     _a_doblit_c");

/**
 * @brief Blit Shape#,X,Y,Excessonoff (Blitz mode; the nullsub b_doblitex
 *        for other libraries is the same code as a normal C function).
 *
 * Blit, then the bitmap planes beyond the shape's depth get A = cookie,
 * minterm $0A (cleared where the cookie is) or $FA (set), one bit of
 * Excessonoff per plane.  Errors (debugger, blitchk): as Blit.
 * The shape comes in a3 (!libs {#shapeslib,$1380}, from Shape# in d0).
 *
 * @param x    d1.w: x (the shape's handle is subtracted)
 * @param y    d2.w: y
 * @param cb   a1: the custom chip base $DFF000 (chipbaselib)
 * @param bm   a2: the used bitmap (!libs {#bitmaplib,$1202})
 * @param bits d3.w: Excessonoff, one bit per excess plane (set = $FA)
 */
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE b_doblitex_c(REG_ARGS, UWORD bits BL_REG(d3));
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE b_doblitex_c(REG_ARGS, UWORD bits BL_REG(d3))
{
    BLITZ_EP_KEEP_A6();
    blitex((const struct bb_shape *)blitz_string, bm, cb, x, y, bits);
    BLITZ_EP_KEEP_A6_END();
}
BLITZ_EP_MARK(b_doblitex_c);
/* the nullsub for other libraries: a normal C function (it keeps
   d2-d7/a2-a6, as before), the same code as the Blitz mode entry */
static void BLITZ_ROUTINE n_doblitex_c(REG_ARGS, UWORD bits BL_REG(d3));
static void BLITZ_ROUTINE n_doblitex_c(REG_ARGS, UWORD bits BL_REG(d3))
{
    blitex((const struct bb_shape *)blitz_string, bm, cb, x, y, bits);
}
BLITZ_THUNK(b_doblitex, n_doblitex_c, "a2");

/**
 * @brief Blit Shape#,X,Y,Excessonoff (Amiga mode).
 *
 * Amiga mode: OwnBlitter, the blit, wait for the blitter, DisownBlitter.
 * Blit, then the bitmap planes beyond the shape's depth get A = cookie,
 * minterm $0A (cleared where the cookie is) or $FA (set), one bit of
 * Excessonoff per plane.  Errors (debugger, blitchk): as Blit.
 * The shape comes in a3 (!libs {#shapeslib,$1380}, from Shape# in d0).
 *
 * @param x    d1.w: x (the shape's handle is subtracted)
 * @param y    d2.w: y
 * @param cb   a1: the custom chip base $DFF000 (chipbaselib)
 * @param bm   a2: the used bitmap (!libs {#bitmaplib,$1202})
 * @param bits d3.w: Excessonoff, one bit per excess plane (set = $FA)
 * @param gfx  a6: graphics.library (!libs {#graphicslib,$5600})
 */
static void BLITZ_ROUTINE a_doblitex_c(REG_ARGS, UWORD bits BL_REG(d3),
                                       struct Library *gfx BL_REG(a6));
static void BLITZ_ROUTINE a_doblitex_c(REG_ARGS, UWORD bits BL_REG(d3),
                                       struct Library *gfx BL_REG(a6))
{
    register UWORD ra_bits __asm("d3") = bits;

    OwnBlitter();
    BLIT_CALL(b_doblitex_c, "+d"(ra_bits), "d0");
    BL_BLITWAIT(cb);
    DisownBlitter();
}
BLITZ_AB_ROUTINE(blitlib_doblitex, b_doblitex_c, "   jmp     _a_doblitex_c");

/**
 * @brief Block Shape#,X,Y: copy the shape into the used bitmap (Blitz
 *        mode).
 *
 * A -> D copy of the shape data: no shift, x / 8 bytes, bltsize - 1 (without
 * the extra word).  Not a bug: byte positions (the blitter ignores bit 0 of
 * the address; Block is documented as word boundary blitting).  Errors
 * (debugger, blitchknc): as Blit, but no cookie needed.
 * The shape comes in a3 (!libs {#shapeslib,$1380}, from Shape# in d0).
 *
 * @param x    d1.w: x (the shape's handle is subtracted)
 * @param y    d2.w: y
 * @param cb   a1: the custom chip base $DFF000 (chipbaselib)
 * @param bm   a2: the used bitmap (!libs {#bitmaplib,$1202})
 */
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE b_doblock_c(REG_ARGS);
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE b_doblock_c(REG_ARGS)
{
    block((const struct bb_shape *)blitz_string, bm, cb, x, y);
}
BLITZ_EP_MARK(b_doblock_c);

/**
 * @brief Block Shape#,X,Y (Amiga mode).
 *
 * Amiga mode: OwnBlitter, the blit, wait for the blitter, DisownBlitter.
 * A -> D copy of the shape data: no shift, x / 8 bytes, bltsize - 1 (without
 * the extra word).  Not a bug: byte positions (the blitter ignores bit 0 of
 * the address; Block is documented as word boundary blitting).  Errors
 * (debugger, blitchknc): as Blit, but no cookie needed.
 * The shape comes in a3 (!libs {#shapeslib,$1380}, from Shape# in d0).
 *
 * @param x    d1.w: x (the shape's handle is subtracted)
 * @param y    d2.w: y
 * @param cb   a1: the custom chip base $DFF000 (chipbaselib)
 * @param bm   a2: the used bitmap (!libs {#bitmaplib,$1202})
 * @param gfx  a6: graphics.library (!libs {#graphicslib,$5600})
 */
void BLITZ_ROUTINE a_doblock_c(REG_ARGS, struct Library *gfx BL_REG(a6));
void BLITZ_ROUTINE a_doblock_c(REG_ARGS, struct Library *gfx BL_REG(a6))
{
    register ULONG ra_d0 __asm("d0");

    OwnBlitter();
    BLIT_CALL(b_doblock_c, "=d"(ra_d0), "d3");
    BL_BLITWAIT(cb);
    DisownBlitter();
}
BLITZ_AB_ROUTINE(doblock, b_doblock_c, "   jmp     _a_doblock_c");

/**
 * @brief BlitColl(Shape#,x,y): does the shape's cookie hit a set pixel of
 *        the used bitmap (Blitz mode)?
 *
 * A = cookie, C = bitmap plane, no D, for every plane of the bitmap (not a
 * bug: of the bitmap, not of the shape).  Errors (debugger, blitchk3): as
 * Blit without the depth check.
 * The shape comes in a3 (!libs {#shapeslib,$1380}, from Shape# in d0).
 *
 * @param x    d1.w: x (the shape's handle is subtracted)
 * @param y    d2.w: y
 * @param cb   a1: the custom chip base $DFF000 (chipbaselib)
 * @param bm   a2: the used bitmap (!libs {#bitmaplib,$1202})
 * @return d0: BB_TRUE if any plane has a set pixel under the cookie (BZERO
 *         clear), else BB_FALSE (a word function, MOVEQ: the full long)
 */
static BLITZ_ENTRYPOINT BB_BOOL BLITZ_ROUTINE b_doblitcoll_c(REG_ARGS);
static BLITZ_ENTRYPOINT BB_BOOL BLITZ_ROUTINE b_doblitcoll_c(REG_ARGS)
{
    /* EXT.l of the word -1/0: BB_TRUE/BB_FALSE */
    return (BB_BOOL)blitcoll((const struct bb_shape *)blitz_string,
                                         bm, cb, x, y);
}
BLITZ_EP_MARK(b_doblitcoll_c);

/**
 * @brief BlitColl(Shape#,x,y) (Amiga mode).
 *
 * OwnBlitter, the test, DisownBlitter (MOVE d0,-(a7):DisownBlitter:MOVE
 * (a7)+,d0 - only the low word of the result is set, the upper word is
 * what DisownBlitter left in d0; DIFF: here 0; BlitColl is a #word
 * function).
 * A = cookie, C = bitmap plane, no D, for every plane of the bitmap (not a
 * bug: of the bitmap, not of the shape).  Errors (debugger, blitchk3): as
 * Blit without the depth check.
 * The shape comes in a3 (!libs {#shapeslib,$1380}, from Shape# in d0).
 *
 * @param x    d1.w: x (the shape's handle is subtracted)
 * @param y    d2.w: y
 * @param cb   a1: the custom chip base $DFF000 (chipbaselib)
 * @param bm   a2: the used bitmap (!libs {#bitmaplib,$1202})
 * @param gfx  a6: graphics.library (!libs {#graphicslib,$5600})
 * @return d0.w: -1 on a collision, else 0 (upper word 0)
 */
ULONG BLITZ_ROUTINE a_doblitcoll_c(REG_ARGS, struct Library *gfx BL_REG(a6));
ULONG BLITZ_ROUTINE a_doblitcoll_c(REG_ARGS, struct Library *gfx BL_REG(a6))
{
    register ULONG ra_r __asm("d0");
    UWORD r;

    OwnBlitter();
    BLIT_CALL(b_doblitcoll_c, "=d"(ra_r), "d3");
    r = (UWORD)ra_r;
    DisownBlitter();
    return r;
}
BLITZ_AB_ROUTINE(doblitcoll, b_doblitcoll_c, "   jmp     _a_doblitcoll_c");

/**
 * @brief BlitMode BLTCON0: the minterm/channel bits of Blit's BLTCON0
 *        (ORed with the shift; CookieMode ... give the usual values).
 *
 * @param m  d0.w: the BLTCON0 value without the shift
 */
static void BLITZ_ROUTINE doblitmode_c(UWORD m BL_REG(d0))
{
    bcon0 = m;
}
BLITZ_ALIAS(blitlib_doblitmode, doblitmode_c);

/**
 * @brief init: BlitMode $FCA (cookie cut) - MOVE #$fca,d0 and on into
 *        doblitmode.
 *
 * @param caller_d0  d0: what the caller had in d0
 * @return d0: caller_d0 with $FCA in the low word
 */
static ULONG BLITZ_ROUTINE codeinit_c(ULONG caller_d0 BL_REG(d0))
{
    bcon0 = 0xfca;
    return (caller_d0 & 0xffff0000UL) | 0xfca;
}
BLITZ_THUNK(blitlib_codeinit, codeinit_c, "d1/a0-a1");

/**
 * @brief CookieMode, EraseMode, InvMode, SolidMode: the BlitMode values
 *        $FCA (cookie cut), $B0A (erase), $B5A (invert), $BFA (solid).
 *
 * Inline MOVE.w #mode,d0 (not a bug: the upper word of d0 stays; word
 * results, the compiler uses only d0.w).
 *
 * Speed: the helpers are inline (BL_ALWAYS_INLINE), so the blit state is
 * in registers as in the original, and the Blitz mode code of Blit,
 * Block and BlitColl saves no register (BLITZ_ENTRYPOINT; the original
 * changes d0-d7 and a0 too, the register rule keeps a3-a7).
 */
BLITZ_INLINE(docookiemode, "move.w #0xfca,d0");
BLITZ_INLINE(doerasemode, "move.w #0xb0a,d0");
BLITZ_INLINE(doinvmode, "move.w #0xb5a,d0");
BLITZ_INLINE(dosolidmode, "move.w #0xbfa,d0");

/* ------------------------------------------- error checks (debugger only) */

BLITZ_ERRCHK_MESSAGE(mess0, "Shape has too many BitPlanes");
BLITZ_ERRCHK_MESSAGE(mess1, "Unitialized BitMap");
BLITZ_ERRCHK_MESSAGE(mess2, "Uninialized Shape");
BLITZ_ERRCHK_MESSAGE(mess3, "Shape does not have a cookie cut");
BLITZ_ERRCHK_MESSAGE(mess4, "Coords outside of BitMap");

/* maxchk2 - bitmap set up, shape there; maxchk - and with cookie */
static int BLITZ_ERRCHK maxchk2(const struct bb_shape *shape, const struct bb_bitmap *bm)
{
    if (!bm->isreal) {
        BLITZ_RUNERR(mess1);
        return 0;
    }
    if (!shape->width) {
        BLITZ_RUNERR(mess2);
        return 0;
    }
    return 1;
}

static int BLITZ_ERRCHK maxchk(const struct bb_shape *shape, const struct bb_bitmap *bm)
{
    if (!(ULONG)shape->cookie) {
        BLITZ_RUNERR(mess3);
        return 0;
    }
    return maxchk2(shape, bm);
}

/* poschk2 - the shape (minus handle) inside the bitmap; poschk - and
   not more planes than the bitmap */
static void BLITZ_ERRCHK poschk2(const struct bb_shape *shape, const struct bb_bitmap *bm, WORD x, WORD y)
{
    x -= shape->handlex;
    y -= shape->handley;
    if (x < 0 || y < 0)
        BLITZ_RUNERR(mess4);
    else if ((UWORD)(x + shape->width) > bm->width || (UWORD)(y + shape->height) > bm->height)
        BLITZ_RUNERR(mess4);
}

static void BLITZ_ERRCHK poschk(const struct bb_shape *shape, const struct bb_bitmap *bm, WORD x, WORD y)
{
    if (shape->depth > bm->flagsdepth)
        BLITZ_RUNERR(mess0);
    else
        poschk2(shape, bm, x, y);
}

/* blitchk (Blit) - x/y in d1/d2 */
static void BLITZ_ERRCHK blitchk_c(WORD x BL_REG(d1), WORD y BL_REG(d2), const struct bb_bitmap *bm BL_REG(a2))
{
    if (maxchk((const struct bb_shape *)blitz_string, bm))
        poschk((const struct bb_shape *)blitz_string, bm, x, y);
}

/* blitchknc (Block) - no cookie needed */
static void BLITZ_ERRCHK blitchknc_c(WORD x BL_REG(d1), WORD y BL_REG(d2),
                                     const struct bb_bitmap *bm BL_REG(a2))
{
    if (maxchk2((const struct bb_shape *)blitz_string, bm))
        poschk((const struct bb_shape *)blitz_string, bm, x, y);
}

/* blitchk3 (BlitColl) - no depth check */
static void BLITZ_ERRCHK blitchk3_c(WORD x BL_REG(d1), WORD y BL_REG(d2),
                                    const struct bb_bitmap *bm BL_REG(a2))
{
    if (maxchk((const struct bb_shape *)blitz_string, bm))
        poschk2((const struct bb_shape *)blitz_string, bm, x, y);
}

/* the original checks change d5-d7 */
BLITZ_ERRCHK_THUNK(blitchk, blitchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(blitchknc, blitchknc_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(blitchk3, blitchk3_c, "d0-d1/a0-a1");
