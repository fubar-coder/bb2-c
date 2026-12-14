/*
 * rifxlib - RWE userlib 66 (Stephen McNamara, Reflective Images,
 * 1994-96): effects on planar bitmaps.
 *
 *   ClearBitmap / FadeInBitmap   line by line with an alternating dither
 *       mask ($AAAA/$5555) and a busy-wait delay per line: the masked
 *       line runs 19 lines ahead of the cleared/copied one
 *   ZoomX2 / ZoomX4 (x+y, x only, y only) / ZoomX8 / ZoomyZoom / ReduceX2
 *       through lookup tables that init builds (1856 bytes, memlib
 *       globalloc: reduce 256 bytes, x2 256 words, x4 256 longs, x8 16
 *       longs); GetZoomTables = the address of the four table pointers
 *   Derez, ZoomXY (after InitZoomXY) and their ScreenCopy: lores bitmaps
 *       of 40 bytes per line
 *   ADDValue(bitmap,x,y) = y * bytes per row + x/8
 *
 * C translation of rwelibsrc/FXLib/FX-Library13.bb; reference BSS2
 * RIFXLIB.OBJ (the source builds to it byte for byte with blitz2 2.10,
 * docs/rwelibs/README.md 3.1).  Notes: docs/rwelibs/port/rifxlib.md.
 *
 * Arguments as the compiler passes them (!libs {#bitmaplib,#ia0|#pd0}):
 * a0/a1 = the bitmap (struct BitMap) of the first/second parameter, the
 * parameters in d0-d5; ZoomX4's seventh, xy_select (a byte), is on the
 * argument stack, -1(a2).  The routines are C with the original's
 * arithmetic (word arithmetic and DBRA counts kept: `do ... while (n-- !=
 * 0)` runs n+1 times, 65536 for n = 0xFFFF); addresses are ULONGs as in
 * the registers.  The routines that keep every register in the original
 * sit behind thunks (BLITZ_THUNK) that keep d0/d1/a0/a1 too.  For speed
 * (#1393) ZoomX2, ZoomX4, ZoomX8 and ReduceX2 are assembler entries in
 * the original's form (they keep every register), and the line loops of
 * ClearBitmap, FadeInBitmap, Derez and ZoomXY are assembler blocks in
 * their C functions (docs/rwelibs/port/rifxlib.md, "Assembler").
 *
 * Fixed (intended deviations):
 *   - ClearBitmap, FadeInBitmap and ZoomyZoom read the depth as the byte
 *     bm_Depth; the original read the word at 4 (bm_Flags:bm_Depth),
 *     right only while bm_Flags is 0 (#670);
 *   - ClearBitmap starts at the last word of the area (end-2, as its
 *     comment says); the original started at end-4, so every pass was one
 *     word too low, the last word of the area stayed and the last pass
 *     cleared the word before the area (before the bitplane for offset 0)
 *     (#668);
 *   - With runtime error checking every command that counts the planes of
 *     a bitmap (ClearBitmap, FadeInBitmap, ZoomX2, ZoomX4, ZoomX8,
 *     ReduceX2, ZoomyZoom, Derez, ZoomXY) refuses a bitmap of depth 0 or
 *     more than 8: "Illegal BitMap Depth" (the original has no error check
 *     area).  The release code is unchanged (invalid arguments, D-005;
 *     the manual: "the maximum bitmap depth for these functions is 8"):
 *     depth 0 runs the DBRA loops 65536 times (a word: ClearBitmap,
 *     FadeInBitmap, ZoomyZoom, Derez and ZoomXY, whose store_bitplanes
 *     writes 65536 plane pointers over bit_add/dest_add and what follows
 *     them) or 256 times (a byte: the zooms and ReduceX2, through the plane
 *     pointers behind the bitmap object) (#947); the pointer arrays
 *     bit_add/dest_add hold 16 longs each: FadeInBitmap (two pointers per
 *     plane in each) runs from bit_add into dest_add and from dest_add
 *     over the four variables behind it from 9 planes on, and from 11
 *     planes on over what follows them; ClearBitmap, Derez and ZoomXY (one
 *     pointer per plane) reach the variables from 17 planes on and what
 *     follows from 21 on.  What follows is the code of InitZoomXY in the
 *     original, other variables here (one array pa[] with the four
 *     variables in the same order) (#674);
 *   - With runtime error checking ClearBitmap and FadeInBitmap refuse a
 *     delay of 0: "Delay must not be 0".  The release code is unchanged
 *     (the manual: "don't pass 0"; D-005): the busy loop decrements before
 *     its test (SUBQ.l #1 / BNE), so 0 means 2^32 turns per line (#669);
 *   - With runtime error checking ZoomyZoom refuses a bitmap smaller than
 *     640 x 32 (fewer than 80 bytes per row or 32 rows): "ZoomyZoom needs
 *     a bitmap of at least 640 x 32".  The release code is unchanged
 *     (D-005): ZoomyZoom ignores the bitmap's size and always doubles 32
 *     lines of 80 bytes in place (the left 40 bytes of each), so it fits
 *     640 x 32 only: on a narrower bitmap the lines are not its rows, on a
 *     smaller one it writes behind the plane (#676);
 *   - Derez with a value >= 3 builds its mask table myline with 20 words
 *     (21 for some values); the source reserves 18, so in the original
 *     the 19th went over myflag and its pad byte and the 20th (21st) over
 *     the first instruction(s) of ZoomXY (_AsmZoom: TST.w d0, BEQ ...),
 *     which then ran a mask word (for 5: CLR.b (a0), and the BEQ behind it
 *     left ZoomXY at once).  Here myline has room for 21 words (DIFF) and
 *     ZoomXY stays intact - code that overwrites code cannot be
 *     translated; the mask words read back are the same (#671: the port
 *     never had the defect, W6 decision Q6);
 *   - Derez, declared with a result (!acommand{#long}), returns -1 when it
 *     worked and 0 when it did nothing (derez value 0); the original set
 *     none, d0 was what the routine left there (its d0 on entry for 0, the
 *     upper word of it and $FFFF for 1, the last long of UnrezX2 for 2, a
 *     mask or source word for the others) (#672; W6 decision Q3);
 *   - With runtime error checking ZoomXY refuses to run without an
 *     InitZoomXY: "ZoomXY needs InitZoomXY".  The release code is
 *     unchanged (D-005): with no bitmaps stored ZoomXY reads a struct
 *     BitMap at address 0 and writes through its "plane pointers", the
 *     exception vectors (#1131);
 *   - init clears the InitZoomXY state (source and destination bitmap, the
 *     two offsets), as at the first load; the original kept the values of
 *     the run before, so a second run of a program from the editor (the
 *     library stays loaded) used the bitmaps of the run before, perhaps
 *     freed, with a ZoomXY before its InitZoomXY (#1127);
 *   - Derez and ZoomXY load the depth into sbitdepth as a whole word; the
 *     original set only its low byte (MOVE.b into sbitdepth+1), so after a
 *     depth 0 the upper byte stayed $FF for every later call (#675; seen
 *     only after a depth-0 call, which itself overruns the arrays).
 * Not bugs but limits the source names: ZoomXY, Derez (and their
 * ScreenCopy) only for lores bitmaps (40 bytes per line).
 * Not a defect (#673): finit frees the tables but keeps the pointers;
 * every init sets them anew, because memlib's globalloc never returns 0
 * (without memory it ends the program with "Out of Memory!"), so the
 * stale pointers are never used and finit never frees twice.
 */
#include "blitzlib.h"
#include <stddef.h>
#include <graphics/gfx.h>

/* entry points (C functions and thunks, defined below) */
static void BLITZ_ROUTINE clearbitmap2(ULONG delay BL_REG(d1), ULONG bm BL_REG(a0));
static void BLITZ_ROUTINE clearbitmap(ULONG delay BL_REG(d1), ULONG h BL_REG(d2),
                                      ULONG off BL_REG(d3), ULONG bm BL_REG(a0));
static void BLITZ_ROUTINE fadeinbitmap2(ULONG delay BL_REG(d2), ULONG src BL_REG(a0),
                                        ULONG dst BL_REG(a1));
static void BLITZ_ROUTINE fadeinbitmap(ULONG delay BL_REG(d2), ULONG h BL_REG(d3),
                                       ULONG off1 BL_REG(d4), ULONG off2 BL_REG(d5),
                                       ULONG src BL_REG(a0), ULONG dst BL_REG(a1));
void zoomxy_no_xy(void), zoomx4_xy(void), asmderez(void), AsmZoom(void);
void InitZoomxy(void), zoomx2(void), zoomtables(void), zoomx8(void);
void ADDValue(void), ReduceX2(void), dozoomy(void), rifxlib_libinit(void);
void rifxlib_libfinit(void);
void clearchk(void), fadechk(void), bm2chk(void), zoomxychk(void), zoomychk(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* #ia0|#pd0: the bitmap that parameter `p` names, into address register
   a`r` (the source's macro !bmap{r,p}) */
#define RI_BMAP(r, p) LIB_bitmaplib, BL_LA(r) | BL_ITEM | BL_PD(p)
/* source# and dest#: the bitmaps of parameters 0 and 1 into a0 and a1 */
#define RI_BMAPS() BLITZ_LIBS(RI_BMAP(0, 0), RI_BMAP(1, 1))

/* !libheader {#rifxlib,init,0,finit,0}; error field: the error check
   area of the depth checks (fixed, #947, #674) */
BLITZ_LIBHEADER(LIB_rifxlib, init, BL_NORET, finit, BLITZ_ERROR_AREA);

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS(RI_BMAP(0, 0));
BLITZ_SUBS(clearbitmap2, clearchk, 0);           /* check: fixed #947 #674 #669 */
BLITZ_ARGS(BL_LONG, BL_LONG, BL_WORD, BL_WORD);
BLITZ_LIBS(RI_BMAP(0, 0));
BLITZ_SUBS(clearbitmap, clearchk, 0);            /* check: fixed #947 #674 #669 */
BLITZ_NAME("ClearBitmap", "bitmap#,delay[,height,offset]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG);
RI_BMAPS();
BLITZ_SUBS(fadeinbitmap2, fadechk, 0);           /* check: fixed #947 #674 #669 */
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG, BL_WORD, BL_WORD, BL_WORD);
RI_BMAPS();
BLITZ_SUBS(fadeinbitmap, fadechk, 0);            /* check: fixed #947 #674 #669 */
BLITZ_NAME("FadeInBitmap", "bitmapsource#,bitmapdest#,delay[,height,offset1,offset2]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_BYTE, BL_BYTE, BL_LONG, BL_LONG, BL_WORD, BL_WORD);
RI_BMAPS();
BLITZ_SUBS(zoomxy_no_xy, bm2chk, 0);             /* check: fixed #947 #674 */
BLITZ_ARGS(BL_BYTE, BL_BYTE, BL_LONG, BL_LONG, BL_WORD, BL_WORD, BL_BYTE);
RI_BMAPS();
BLITZ_SUBS(zoomx4_xy, bm2chk, 0);                /* check: fixed #947 #674 */
BLITZ_NAME("ZoomX4", "source#,dest#,sourceadd,destadd,width,height[,xy_select]");

/* the result: -1 when it worked, 0 for derez value 0 (fixed #672: the
   original declared a result and set none, see asmderez) */
BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG, BL_LONG, BL_WORD, BL_WORD);
RI_BMAPS();
BLITZ_SUBS(asmderez, bm2chk, 0);                 /* check: fixed #947 #674 */
BLITZ_NAME("Derez", "source#,dest#,sourceadd,destadd,derez_value,height");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(AsmZoom, zoomxychk, 0);                /* check: fixed #947 #674 #1131 */
BLITZ_NAME("ZoomXY", "xzoom,yzoom,height");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG, BL_LONG);
RI_BMAPS();
BLITZ_SUBS(InitZoomxy, 0, 0);
BLITZ_NAME("InitZoomXY", "source#,dest#,sourceadd,destadd");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG, BL_LONG, BL_WORD, BL_WORD);
RI_BMAPS();
BLITZ_SUBS(zoomx2, bm2chk, 0);                    /* check: fixed #947 #674 */
BLITZ_NAME("ZoomX2", "source#,dest#,sourceadd,destadd,width,height");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(zoomtables, 0, 0);
BLITZ_NAME("GetZoomTables", "- return pointer to array of tables");

BLITZ_NULLSUB(0, 0, 0);

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_BYTE, BL_BYTE, BL_LONG, BL_LONG, BL_WORD, BL_WORD);
RI_BMAPS();
BLITZ_SUBS(zoomx8, bm2chk, 0);                    /* check: fixed #947 #674 */
BLITZ_NAME("ZoomX8", "source#,dest#,sourceadd,destadd,width,height");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_BYTE, BL_WORD, BL_WORD);
BLITZ_LIBS(RI_BMAP(0, 0));
BLITZ_SUBS(ADDValue, 0, 0);
BLITZ_NAME("ADDValue", "(bitmap#,x,y)");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_BYTE, BL_BYTE, BL_LONG, BL_LONG, BL_WORD, BL_WORD);
RI_BMAPS();
BLITZ_SUBS(ReduceX2, bm2chk, 0);                  /* check: fixed #947 #674 */
BLITZ_NAME("ReduceX2", "source#,dest#,sourceadd,destadd,width,height");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(RI_BMAP(0, 0));
BLITZ_SUBS(dozoomy, zoomychk, 0);                 /* check: fixed #947 #674 #676 */
BLITZ_NAME("ZoomyZoom", "bitmap#");

BLITZ_NULLSUB_AT(finit, rifxlib_libfinit, 0, 0);
BLITZ_NULLSUB_AT(init, rifxlib_libinit, 0, 0);
BLITZ_LIBFIN();

/* ------------------------------------------------------------ memory */

/* memory as the registers see it: addresses are ULONGs */
#define B_(a) (*(UBYTE *)(a))
#define W_(a) (*(UWORD *)(a))
#define L_(a) (*(ULONG *)(a))
/* the bitmap (a0/a1, an address): struct BitMap - BytesPerRow +0, Rows
   +2, Flags +4, Depth +5, Planes +8 */
#define BM(bm)        ((struct BitMap *)(bm))
#define BM_BPR(bm)    (BM(bm)->BytesPerRow)
#define BM_ROWS(bm)   (BM(bm)->Rows)
/* Depth as a byte at its offset: as a member access GCC orders the loads
   of Derez/ZoomXY differently (the code must stay the same) */
#define BM_DEPTH(bm)  B_((bm) + offsetof(struct BitMap, Depth))
#define BM_PLANES(bm) ((ULONG)BM(bm)->Planes)
static_assert(sizeof(struct BitMap) == 40);

/* ------------------------------------------------------------ variables */

static UWORD EWWidth, BHeight, BDepth;
static ULONG delay_timer;

static ULONG tableaddress;
/* the original's longs reducex2table, zoomx2table, zoomx4table,
   zoomx8table: GetZoomTables returns the address of the four; the zooms
   (assembler) read them as _tables+0/4/8/12 */
static struct {
    ULONG reducex2, zoomx2, zoomx4, zoomx8;
} tables __attribute__((used));
static_assert(sizeof tables == 4 * 4);

static ULONG add_value = 1;
static UWORD res_value, res_value2, res_value3;
/* myline: 18 words in the source, written with up to 21: room for 21
   here (DIFF; fixed #671, see the head of the file) */
static UWORD myline[21] = {
    0x6db6, 0xdb6d, 0xb6db, 0x6db6, 0xdb6d, 0xb6db,
    0x6db6, 0xdb6d, 0xb6db, 0x6db6, 0xdb6d, 0xb6db,
    0x6db6, 0xdb6d, 0xb6db, 0x6db6, 0xdb6d, 0xb6db,
};

static UWORD yzoom_value = 1, yzoom_value2 = 1, xzoom_value = 1;
static UWORD sbitdepth, yvalue, height;

/* bit_add (16 longs), dest_add (16 longs), source_address, dest_address,
   add_source, add_dest - one block: the stores of the plane pointers do
   not check the depth in the release code and run from one into the next
   (the error checks refuse such a depth: fixed #674, #947), so they go
   through `all`, the block as one array */
static union {
    ULONG all[36];
    struct {
        ULONG bit_add[16], dest_add[16];
        ULONG source_address, dest_address, add_source, add_dest;
    } v;
} pa;
static_assert(sizeof pa == 36 * 4);
#define bit_add        (&pa.all[0])
#define dest_add       (&pa.all[16])
#define source_address pa.v.source_address
#define dest_address   pa.v.dest_address
#define add_source     pa.v.add_source
#define add_dest       pa.v.add_dest

/* ------------------------------------------------------------ init/finit */

#define TABLESIZE 1856

/**
 * @brief finit: frees the zoom tables (1856 bytes, memlib globfree).
 *
 * Nothing without tables.  The table pointers stay set after the free,
 * as in the original: not a defect, the next init sets them anew (#673,
 * see the head of the file).
 */
static void BLITZ_ROUTINE libfinit_c(void)
{
    struct bl_regs r;

    if (!tableaddress)
        return;
    r = (struct bl_regs){ .d0 = TABLESIZE, .a1 = tableaddress };
    BLITZ_ALIBJSR(TOK_globfree, r);     /* the pointers stay (#673: no defect) */
}
BLITZ_THUNK(rifxlib_libfinit, libfinit_c, "d1/a0-a1");

/**
 * @brief init: allocates the zoom tables (memlib globalloc, 1856 bytes
 * MEMF_PUBLIC) and fills them.
 *
 * reducex2: 256 bytes, bits 7,5,3,1 to bits 3-0; zoomx2: 256 words, every
 * bit twice; zoomx4: 256 longs, every bit four times; zoomx8: 16 longs,
 * four bits eight times each.  The test of globalloc's result is the
 * original's: globalloc does not return without memory (memlib ends the
 * program with "Out of Memory!"), so init always sets the pointers; they
 * are 0 only before the first init, when the zooms do nothing.  Then it
 * clears the InitZoomXY state, as at the first load: fixed (#1127), the
 * original kept the bitmaps and offsets of the run before.
 */
static void BLITZ_ROUTINE libinit_c(void)
{
    struct bl_regs r = { .d0 = TABLESIZE, .d1 = MEMF_PUBLIC };
    ULONG table, bits;
    UWORD index;

    source_address = 0;                 /* fixed (#1127): the run before's */
    dest_address = 0;
    add_source = 0;
    add_dest = 0;

    table = BLITZ_ALIBJSR(TOK_globalloc, r);
    if (!table)
        return;
    tableaddress = table;

    /* CreateReduceX2: bits 7,5,3,1 -> bits 3,2,1,0 */
    tables.reducex2 = table;
    for (index = 0; index != 256; index++) {
        bits = 0;
        if (index & 0x80) bits |= 8;
        if (index & 0x20) bits |= 4;
        if (index & 0x08) bits |= 2;
        if (index & 0x02) bits |= 1;
        B_(table) = (UBYTE)bits;
        table += 1;
    }
    /* CreateZoomX2: every bit twice */
    tables.zoomx2 = table;
    for (index = 0; index != 256; index++) {
        UWORD v = 0;
        int b;
        for (b = 0; b < 8; b++)
            if (index & (1 << b))
                v |= (UWORD)(3 << (2 * b));
        W_(table) = v;
        table += 2;
    }
    /* CreateZoomX4: every bit four times */
    tables.zoomx4 = table;
    for (index = 0; index != 256; index++) {
        ULONG v = 0;
        int b;
        for (b = 0; b < 8; b++)
            if (index & (1 << b))
                v |= 0xfUL << (4 * b);
        L_(table) = v;
        table += 4;
    }
    /* CreateZoomX8: four bits, every bit eight times */
    tables.zoomx8 = table;
    for (index = 0; index != 16; index++) {
        ULONG v = 0;
        int b;
        for (b = 0; b < 4; b++)
            if (index & (1 << b))
                v |= 0xffUL << (8 * b);
        L_(table) = v;
        table += 4;
    }
}
BLITZ_THUNK(rifxlib_libinit, libinit_c, "d1/a0-a1");

/**
 * @brief GetZoomTables: the address of the four table pointers.
 *
 * The longs reducex2, zoomx2, zoomx4, zoomx8 (0 before init or if init
 * found no memory).
 * @return d0: the address of the pointer block
 */
static ULONG BLITZ_ROUTINE zoomtables_c(void)
{
    return (ULONG)&tables;
}
BLITZ_THUNK(zoomtables, zoomtables_c, "d1/a0-a1");

/* ------------------------------------------------- ClearBitmap/FadeIn */

/* ClearBitmap bitmap#,delay,height,offset - d1 = delay, d2 = height,
   d3 = offset, a0 = bitmap.  Clears backwards from the end of the area:
   lines are first masked with the alternating mask, 19 lines later
   cleared. */
static void clearbitmap_c(ULONG delay, UWORD h, UWORD off, ULONG bm)
{
    ULONG areaend, *ptrs, *ptr;
    UWORD n;

    delay_timer = delay;
    EWWidth = (UWORD)(((WORD)BM_BPR(bm) >> 1) - 1);
    BDepth = (UWORD)(BM_DEPTH(bm) - 1);         /* the byte; fixed (#670) */
    BHeight = (UWORD)(h - 1);
    areaend = bl_mulu_w((UWORD)(h + off), BM_BPR(bm));
    areaend -= 2;                               /* fixed (#668): the original 4 */

    ptr = (ULONG *)BM_PLANES(bm);
    ptrs = bit_add;
    {
        ULONG *destptr = dest_add;
        n = BDepth;
        do {
            ULONG v = *ptr++ + areaend;
            *ptrs++ = v;
            *destptr++ = v;
        } while (n-- != 0);
    }

    /* The lines, assembler (#1393; in the form of FadeInBitmap's below).
       maskline d5 (from BHeight down to -20), clearline d4 (from -19), the
       mask d3 ($AAAA, then NOT per masked line).  A masked line
       (Mask_a_line, bit_add) ANDs every word with the mask, a cleared line
       (Clear_a_line, dest_add) clears it (a write of 0, as the original
       MOVE.w #0, not CLR): per word of the line (EWWidth +
       1, backwards) the planes (BDepth + 1) in turn, as the original.  The
       original took 2 from each pointer after each word (SUBQ.l
       #2,(a0)+); here the word's offset (d1, 0, -2, ...) indexes them and
       every pointer gets it at the line's end: the same words in the same
       order.  Then the busy wait (delay_timer turns, SUBQ.l:BNE; 0 = 2^32,
       refused by clearchk: fixed #669). */
    __asm__ volatile(
        "   moveq   #0,d5\n"
        "   move.w  %a[bh],d5\n"
        "   move.w  #-19,d4\n"
        "   move.w  #0xaaaa,d3\n"
        "   move.w  %a[bd],d7\n"
        "0: tst.w   d5\n"
        "   bmi.s   4f\n"
        "   lea     %a[ba],a0\n"        /* Mask_a_line */
        "   move.w  %a[ew],d0\n"
        "   moveq   #0,d1\n"
        "1: move.l  a0,a1\n"
        "   move.w  d7,d2\n"
        "2: move.l  (a1)+,a2\n"
        "   and.w   d3,0(a2,d1.l)\n"
        "   dbra    d2,2b\n"
        "   subq.l  #2,d1\n"
        "   dbra    d0,1b\n"
        "   move.w  d7,d2\n"
        "3: add.l   d1,(a0)+\n"
        "   dbra    d2,3b\n"
        "   not.w   d3\n"
        "4: tst.w   d4\n"
        "   bmi.s   8f\n"
        "   lea     %a[da],a0\n"        /* Clear_a_line */
        "   moveq   #0,d6\n"
        "   move.w  %a[ew],d0\n"
        "   moveq   #0,d1\n"
        "5: move.l  a0,a1\n"
        "   move.w  d7,d2\n"
        "6: move.l  (a1)+,a2\n"
        "   move.w  d6,0(a2,d1.l)\n"
        "   dbra    d2,6b\n"
        "   subq.l  #2,d1\n"
        "   dbra    d0,5b\n"
        "   move.w  d7,d2\n"
        "7: add.l   d1,(a0)+\n"
        "   dbra    d2,7b\n"
        "8: move.l  %a[dt],d6\n"        /* End_loop: the delay */
        "9: subq.l  #1,d6\n"
        "   bne.s   9b\n"
        "   addq.w  #1,d4\n"
        "   subq.w  #1,d5\n"
        "   cmp.w   #-20,d5\n"
        "   jne     0b\n"
        :
        : [ba] "i"(&pa.all[0]), [da] "i"(&pa.all[16]), [bh] "i"(&BHeight),
          [bd] "i"(&BDepth), [ew] "i"(&EWWidth), [dt] "i"(&delay_timer)
        : "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "a0", "a1", "a2", "a6",
          "cc", "memory");
}

/* the two forms: without height/offset the whole bitmap (bm_Rows, 0).
   The original keeps a4-a6 only: the C functions are the entries. */

/**
 * @brief ClearBitmap bitmap#,delay: clears the whole bitmap line by line
 * with a dither fade (see clearbitmap_c).
 *
 * Height bm_Rows, offset 0.  Delay 0 = 2^32 turns, more than 16 planes
 * overrun the pointer arrays, depth 0 runs 65536 planes: refused by
 * clearchk (fixed #669, #674, #947).  Fixed: the
 * depth is the byte bm_Depth (#670); the passes start at the last word
 * of the area, not one word lower (#668).
 * @param delay  d1: turns of the busy loop per line
 * @param bm     a0: the bitmap (struct BitMap) of bitmap# (d0)
 * Returns nothing (keeps a4-a6 only).
 */
static void BLITZ_ROUTINE clearbitmap2(ULONG delay BL_REG(d1), ULONG bm BL_REG(a0))
{
    clearbitmap_c(delay, BM_ROWS(bm), 0, bm);
}

/**
 * @brief ClearBitmap bitmap#,delay,height,offset: clears `height` lines
 * from line `offset` on with a dither fade.
 *
 * Backwards from the end of the area: each line is first ANDed with the
 * alternating mask $AAAA/$5555, 19 lines later cleared.  Delay 0 (2^32
 * turns), depth 0 or more than 8: refused by clearchk (fixed #669, #947,
 * #674).  Fixed: the passes start at the last word of the area (end-2);
 * the original started at end-4, one word too low: the last word of the
 * area stayed and the word before the area was cleared (#668).  Fixed
 * (#670): the depth is the byte bm_Depth (the original read the word
 * bm_Flags:bm_Depth).
 * @param delay  d1: turns of the busy loop per line
 * @param h      d2.w: the number of lines
 * @param off    d3.w: the first line
 * @param bm     a0: the bitmap of bitmap# (d0)
 * Returns nothing (keeps a4-a6 only).
 */
static void BLITZ_ROUTINE clearbitmap(ULONG delay BL_REG(d1), ULONG h BL_REG(d2),
                                      ULONG off BL_REG(d3), ULONG bm BL_REG(a0))
{
    clearbitmap_c(delay, (UWORD)h, (UWORD)off, bm);
}

/* FadeInBitmap source#,dest#,delay,height,offset1,offset2 - d2 = delay,
   d3 = height, d4/d5 = line offsets (both times the SOURCE's bytes per
   row), a0/a1 = bitmaps.  Copies forwards: lines are first copied
   through the mask, 19 lines later copied whole. */
static void fadein_c(ULONG delay, UWORD h, UWORD off1, UWORD off2, ULONG src, ULONG dst)
{
    ULONG srcoff, dstoff, *ptr, *ptrs, *bitptr, *destptr;
    UWORD n;

    delay_timer = delay;
    EWWidth = (UWORD)(((WORD)BM_BPR(src) >> 1) - 1);
    BDepth = (UWORD)(BM_DEPTH(src) - 1);        /* the byte; fixed (#670) */
    BHeight = (UWORD)(h - 1);
    srcoff = bl_mulu_w(off1, BM_BPR(src));
    dstoff = bl_mulu_w(off2, BM_BPR(src));

    ptr = (ULONG *)BM_PLANES(src);
    ptrs = (ULONG *)BM_PLANES(dst);
    bitptr = bit_add;
    destptr = dest_add;
    n = BDepth;
    do {                                        /* pairs source, dest */
        ULONG v = *ptr++ + srcoff;
        *bitptr++ = v;
        *destptr++ = v;
        v = *ptrs++ + dstoff;
        *bitptr++ = v;
        *destptr++ = v;
    } while (n-- != 0);

    /* The lines, assembler (#1393: in C 1.15 times the original's
       cycles).  maskline d5 (from BHeight down to -20), copyline d4 (from
       -19), the mask d3 ($AAAA, then NOT per masked line).  A masked line
       (Mask_a_line, bit_add) copies every word through the mask, a copied
       line (Clear_a_line, dest_add) copies it whole: per word of the line
       (EWWidth + 1) the planes (BDepth + 1) in turn, as the original.  The
       original added 2 to both pointers of a plane after each word (ADDQ.l
       #2,(a0)+); here the word's offset in the line (d1) indexes them and
       every pointer gets the line's length at its end: the same words in
       the same order.  Then the busy wait (delay_timer turns, SUBQ.l:BNE;
       0 = 2^32, refused by fadechk: fixed #669). */
    __asm__ volatile(
        "   moveq   #0,d5\n"
        "   move.w  %a[bh],d5\n"
        "   move.w  #-19,d4\n"
        "   move.w  #0xaaaa,d3\n"
        "   move.w  %a[bd],d7\n"
        "0: tst.w   d5\n"
        "   bmi.s   4f\n"
        "   lea     %a[ba],a0\n"         /* Mask_a_line */
        "   move.w  %a[ew],d0\n"
        "   moveq   #0,d1\n"
        "1: move.l  a0,a1\n"
        "   move.w  d7,d2\n"
        "2: move.l  (a1)+,a2\n"
        "   move.l  (a1)+,a6\n"
        "   move.w  0(a2,d1.l),d6\n"
        "   and.w   d3,d6\n"
        "   move.w  d6,0(a6,d1.l)\n"
        "   dbra    d2,2b\n"
        "   addq.l  #2,d1\n"
        "   dbra    d0,1b\n"
        "   move.w  d7,d2\n"
        "3: add.l   d1,(a0)+\n"
        "   add.l   d1,(a0)+\n"
        "   dbra    d2,3b\n"
        "   not.w   d3\n"
        "4: tst.w   d4\n"
        "   bmi.s   8f\n"
        "   lea     %a[da],a0\n"         /* Clear_a_line: the copy */
        "   move.w  %a[ew],d0\n"
        "   moveq   #0,d1\n"
        "5: move.l  a0,a1\n"
        "   move.w  d7,d2\n"
        "6: move.l  (a1)+,a2\n"
        "   move.l  (a1)+,a6\n"
        "   move.w  0(a2,d1.l),0(a6,d1.l)\n"
        "   dbra    d2,6b\n"
        "   addq.l  #2,d1\n"
        "   dbra    d0,5b\n"
        "   move.w  d7,d2\n"
        "7: add.l   d1,(a0)+\n"
        "   add.l   d1,(a0)+\n"
        "   dbra    d2,7b\n"
        "8: move.l  %a[dt],d6\n"         /* End_loop: the delay */
        "9: subq.l  #1,d6\n"
        "   bne.s   9b\n"
        "   addq.w  #1,d4\n"
        "   subq.w  #1,d5\n"
        "   cmp.w   #-20,d5\n"
        "   jne     0b\n"
        :
        : [ba] "i"(&pa.all[0]), [da] "i"(&pa.all[16]), [bh] "i"(&BHeight),
          [bd] "i"(&BDepth), [ew] "i"(&EWWidth), [dt] "i"(&delay_timer)
        : "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "a0", "a1", "a2", "a6",
          "cc", "memory");
}

/* the two forms (bm_Rows of the source, offsets 0); entries as above */

/**
 * @brief FadeInBitmap bitmapsource#,bitmapdest#,delay: fades the whole
 * source into the destination line by line (see fadein_c).
 *
 * Height bm_Rows of the source, offsets 0.  Delay 0 = 2^32 turns, more
 * than 8 planes overrun the pointer arrays, depth 0 runs 65536 planes:
 * refused by fadechk (fixed #669, #674, #947).
 * Fixed (#670): the depth is the byte bm_Depth.
 * @param delay  d2: turns of the busy loop per line
 * @param src    a0: the source bitmap (bitmapsource#, d0)
 * @param dst    a1: the destination bitmap (bitmapdest#, d1)
 * Returns nothing (keeps a4-a6 only).
 */
static void BLITZ_ROUTINE fadeinbitmap2(ULONG delay BL_REG(d2), ULONG src BL_REG(a0),
                                        ULONG dst BL_REG(a1))
{
    fadein_c(delay, BM_ROWS(src), 0, 0, src, dst);
}

/**
 * @brief FadeInBitmap bitmapsource#,bitmapdest#,delay,height,offset1,offset2:
 * fades `height` source lines into the destination with a dither.
 *
 * Forwards: each line is first copied through the alternating mask
 * $AAAA/$5555, 19 lines later copied whole.  Width, depth and both line
 * offsets come from the source bitmap (offsets times the SOURCE's bytes
 * per row).  Fixed (#670): the depth is the byte bm_Depth (the original
 * read the word bm_Flags:bm_Depth).  Delay 0 = 2^32 turns, from 9 planes
 * on the two pointers per plane overrun bit_add/dest_add, depth 0 runs
 * 65536 planes: refused by fadechk (fixed #669, #674, #947).
 * @param delay  d2: turns of the busy loop per line
 * @param h      d3.w: the number of lines
 * @param off1   d4.w: the first source line
 * @param off2   d5.w: the first destination line
 * @param src    a0: the source bitmap (d0)
 * @param dst    a1: the destination bitmap (d1)
 * Returns nothing (keeps a4-a6 only).
 */
static void BLITZ_ROUTINE fadeinbitmap(ULONG delay BL_REG(d2), ULONG h BL_REG(d3),
                                       ULONG off1 BL_REG(d4), ULONG off2 BL_REG(d5),
                                       ULONG src BL_REG(a0), ULONG dst BL_REG(a1))
{
    fadein_c(delay, (UWORD)h, (UWORD)off1, (UWORD)off2, src, dst);
}

/* ------------------------------------------------------------ the zooms */

/* ZoomX2, ZoomX4, ZoomX8 and ReduceX2 are assembler entries in the
   original's form (#1393: in C, with a3-a5 out of GCC's reach, the line
   pointers went to the stack and the loops took 1.5 to 2.1 times the
   original's cycles).  Like the original they keep every register
   (MOVEM.l d0-d7/a0-a6) and do nothing without their table (init found
   no memory), with a width below 8 (ReduceX2: 16) or a height below 1
   (ReduceX2: 2): the DBRA counts width/8 - 1 and height - 1 (ReduceX2:
   width/16 - 1, height/2 - 1) as words (ASR.w), negative = nothing.  The
   number of planes is the source's bm_Depth, a byte (SUBQ.b, DBRA: 0 =
   256 planes; bm2chk refuses 0 and more than 8: fixed #947, #674).  The
   modulos are words, zero-extended (the original's MOVEQ #0:MOVE.w, and
   its longs bytesperline/bytesperline2 of which only the low word was
   written), the offsets sourceadd and destadd (d2, d3) are added to every
   plane pointer; they are read from the saved registers on the stack
   (8(sp) and 12(sp) after the MOVEM, 16(sp) and 20(sp) below ZoomX4's 8
   bytes of work space, 20(sp) and 24(sp) below ZoomX8's 12).  Differences in form, not in result:
   a table index is doubled by ADD.w instead of ASL (4 cycles instead of
   8 to 10), the counts of a plane are in registers, not in the
   variables xzoom/yzoom, and ReduceX2's line runs two bytes per DBRA.

   Arguments (all four): d2 sourceadd, d3 destadd, d4.w width in pixels,
   d5.w height (source lines), a0 the source bitmap (source#, d0), a1 the
   destination bitmap (dest#, d1); ZoomX4's xy_select at -1(a2). */

/* ZoomX2 source#,dest#,sourceadd,destadd,width,height: every source pixel
   becomes 2x2 pixels (zoomx2 table, a word per byte).  d0 bytes of the
   line, d1 lines, d2 planes, d3 the destination modulo (2 lines less the
   doubled width), d5 the source modulo, d6/d7 the counts, a3 the
   destination's bytes per row, a4 the table, a5/a6 the plane pointers. */
BLITZ_ASM_ROUTINE(zoomx2,
"   tst.l   _tables+4\n"
"   bne.s   0f\n"
"   rts\n"
"0: movem.l d0-d7/a0-a6,-(sp)\n"
"   moveq   #0,d2\n"
"   move.b  5(a0),d2\n"
"   subq.b  #1,d2\n"                    /* the planes (byte: 0 = 256) */
"   lea     8(a0),a5\n"
"   lea     8(a1),a6\n"
"   move.l  _tables+4,a4\n"
"   asr.w   #3,d4\n"                    /* whole bytes */
"   move.w  d4,d3\n"
"   move.w  d4,d6\n"
"   subq.w  #1,d6\n"
"   jmi     9f\n"
"   move.w  d5,d7\n"
"   subq.w  #1,d7\n"
"   jmi     9f\n"
"   moveq   #0,d5\n"
"   move.w  -8(a5),d5\n"
"   sub.w   d3,d5\n"                    /* the source modulo */
"   moveq   #0,d4\n"
"   move.w  -8(a6),d4\n"
"   move.l  d4,a3\n"                    /* the destination's bytes per row */
"   sub.w   d3,d4\n"
"   sub.w   d3,d4\n"
"   add.w   -8(a6),d4\n"
"   move.l  d4,d3\n"                    /* the destination modulo */
"1: move.l  (a5)+,a0\n"
"   add.l   8(sp),a0\n"
"   move.l  (a6)+,a1\n"
"   add.l   12(sp),a1\n"
"   lea     0(a1,a3.l),a2\n"            /* the line below */
"   move.w  d7,d1\n"
"2: move.w  d6,d0\n"
"3: moveq   #0,d4\n"
"   move.b  (a0)+,d4\n"
"   add.w   d4,d4\n"
"   move.w  0(a4,d4.w),d4\n"
"   move.w  d4,(a1)+\n"
"   move.w  d4,(a2)+\n"
"   dbra    d0,3b\n"
"   add.l   d5,a0\n"
"   add.l   d3,a1\n"
"   add.l   d3,a2\n"
"   dbra    d1,2b\n"
"   dbra    d2,1b\n"
"9: movem.l (sp)+,d0-d7/a0-a6\n"
"   rts");

/* ZoomX4 source#,dest#,sourceadd,destadd,width,height[,xy_select]: every
   source pixel becomes 4x4 pixels (zoomx4 table, a long per byte);
   xy_select 1 = only x (4 times as wide), 2 = only y (4 times as high,
   the bytes copied), anything else (and the form without it) both.  Two
   entries: the form without xy_select (CLR.b d7 in the original) and the
   one with it (-1(a2)); the selector goes to d0 after the registers are
   saved, so both keep every register.  d0 bytes, d1 lines, d2 planes, d3
   the destination modulo, d5 the source modulo, d6/d7 the counts, a1,
   a2, a3, a5 the four destination lines, a4 the table, a6 the
   destination's plane pointers; on the stack the source's plane pointer
   (the original's sourcebitplanes; a5 is a line) and the destination's
   bytes per row. */
BLITZ_ASM_BLOCK(zoomx4,
"   .globl  _zoomxy_no_xy\n"
"_zoomxy_no_xy:\n"
"   tst.l   _tables+8\n"
"   beq.s   8f\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"
"   moveq   #0,d0\n"                    /* both directions */
"   bra.s   0f\n"
"8: rts\n"
"   .globl  _zoomx4_xy\n"
"_zoomx4_xy:\n"
"   tst.l   _tables+8\n"
"   beq.s   8b\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"
"   move.b  -1(a2),d0\n"                /* xy_select */
"0: moveq   #0,d2\n"
"   move.b  5(a0),d2\n"
"   subq.b  #1,d2\n"
"   lea     8(a0),a5\n"
"   lea     8(a1),a6\n"
"   move.l  _tables+8,a4\n"
"   asr.w   #3,d4\n"
"   move.w  d4,d3\n"
"   move.w  d4,d6\n"
"   subq.w  #1,d6\n"
"   jmi     9f\n"
"   move.w  d5,d7\n"
"   subq.w  #1,d7\n"
"   jmi     9f\n"
"   moveq   #0,d5\n"
"   move.w  -8(a5),d5\n"
"   sub.w   d3,d5\n"                    /* the source modulo */
"   moveq   #0,d4\n"
"   move.w  -8(a6),d4\n"
"   subq.l  #8,sp\n"
"   move.l  d4,4(sp)\n"                 /* the destination's bytes per row */
"   move.l  a5,(sp)\n"
"   cmp.b   #1,d0\n"
"   jeq     6f\n"
"   asl.w   #2,d4\n"
"   cmp.b   #2,d0\n"
"   jeq     4f\n"
/* x and y: 4 lines of longs, modulo 4 rows less 4 times the width */
"   asl.w   #2,d3\n"
"   sub.w   d3,d4\n"
"   move.l  d4,d3\n"
"1: move.l  (sp),a5\n"
"   move.l  (a5)+,a0\n"
"   move.l  a5,(sp)\n"
"   add.l   16(sp),a0\n"
"   move.l  (a6)+,a1\n"
"   add.l   20(sp),a1\n"
"   move.l  4(sp),d4\n"
"   lea     0(a1,d4.l),a2\n"
"   lea     0(a2,d4.l),a3\n"
"   lea     0(a3,d4.l),a5\n"
"   move.w  d7,d1\n"
"2: move.w  d6,d0\n"
"3: moveq   #0,d4\n"
"   move.b  (a0)+,d4\n"
"   add.w   d4,d4\n"
"   add.w   d4,d4\n"
"   move.l  0(a4,d4.w),d4\n"
"   move.l  d4,(a1)+\n"
"   move.l  d4,(a2)+\n"
"   move.l  d4,(a3)+\n"
"   move.l  d4,(a5)+\n"
"   dbra    d0,3b\n"
"   add.l   d5,a0\n"
"   add.l   d3,a1\n"
"   add.l   d3,a2\n"
"   add.l   d3,a3\n"
"   add.l   d3,a5\n"
"   dbra    d1,2b\n"
"   dbra    d2,1b\n"
"   jra     7f\n"
/* X4_y: 4 lines of the bytes, modulo 4 rows less the width */
"4: sub.w   d3,d4\n"
"   move.l  d4,d3\n"
"1: move.l  (sp),a5\n"
"   move.l  (a5)+,a0\n"
"   move.l  a5,(sp)\n"
"   add.l   16(sp),a0\n"
"   move.l  (a6)+,a1\n"
"   add.l   20(sp),a1\n"
"   move.l  4(sp),d4\n"
"   lea     0(a1,d4.l),a2\n"
"   lea     0(a2,d4.l),a3\n"
"   lea     0(a3,d4.l),a5\n"
"   move.w  d7,d1\n"
"2: move.w  d6,d0\n"
"3: move.b  (a0)+,d4\n"
"   move.b  d4,(a1)+\n"
"   move.b  d4,(a2)+\n"
"   move.b  d4,(a3)+\n"
"   move.b  d4,(a5)+\n"
"   dbra    d0,3b\n"
"   add.l   d5,a0\n"
"   add.l   d3,a1\n"
"   add.l   d3,a2\n"
"   add.l   d3,a3\n"
"   add.l   d3,a5\n"
"   dbra    d1,2b\n"
"   dbra    d2,1b\n"
"   jra     7f\n"
/* X4_x: one line of longs, modulo a row less 4 times the width */
"6: asl.w   #2,d3\n"
"   sub.w   d3,d4\n"
"   move.l  d4,d3\n"
"1: move.l  (a5)+,a0\n"
"   add.l   16(sp),a0\n"
"   move.l  (a6)+,a1\n"
"   add.l   20(sp),a1\n"
"   move.w  d7,d1\n"
"2: move.w  d6,d0\n"
"3: moveq   #0,d4\n"
"   move.b  (a0)+,d4\n"
"   add.w   d4,d4\n"
"   add.w   d4,d4\n"
"   move.l  0(a4,d4.w),(a1)+\n"
"   dbra    d0,3b\n"
"   add.l   d5,a0\n"
"   add.l   d3,a1\n"
"   dbra    d1,2b\n"
"   dbra    d2,1b\n"
"7: addq.l  #8,sp\n"
"9: movem.l (sp)+,d0-d7/a0-a6\n"
"   rts");

/* one pass of ZoomX8 over a source line: every byte becomes two longs
   (zoomx8 table, a long per nibble) in each of the four lines; the high
   nibble's index (B >> 2) & $3C, the low one's (B & 15) * 4 */
#define ZOOMX8_PASS(l)                                                      \
"   move.w  d6,d0\n"                                                        \
l ":move.b  (a0)+,d4\n"                                                     \
"   move.b  d4,d7\n"                                                        \
"   lsr.b   #2,d4\n"                                                        \
"   and.w   #0x3c,d4\n"                                                     \
"   move.l  0(a4,d4.w),d4\n"                                                \
"   move.l  d4,(a1)+\n"                                                     \
"   move.l  d4,(a2)+\n"                                                     \
"   move.l  d4,(a3)+\n"                                                     \
"   move.l  d4,(a5)+\n"                                                     \
"   and.w   #15,d7\n"                                                       \
"   add.w   d7,d7\n"                                                        \
"   add.w   d7,d7\n"                                                        \
"   move.l  0(a4,d7.w),d4\n"                                                \
"   move.l  d4,(a1)+\n"                                                     \
"   move.l  d4,(a2)+\n"                                                     \
"   move.l  d4,(a3)+\n"                                                     \
"   move.l  d4,(a5)+\n"                                                     \
"   dbra    d0," l "b\n"                                                    \
"   add.l   d3,a1\n"                                                        \
"   add.l   d3,a2\n"                                                        \
"   add.l   d3,a3\n"                                                        \
"   add.l   d3,a5\n"

/* ZoomX8 source#,dest#,sourceadd,destadd,width,height: every source pixel
   becomes 8x8 pixels: each source line twice (ZOOMX8_PASS) into 4 lines,
   8 lines in all, modulo 4 rows less 8 times the width.  d0 bytes, d1
   lines, d2 planes, d3 the destination modulo, d5 the source modulo, d6
   the count of bytes, a1, a2, a3, a5 the lines, a4 the table, a6 the
   destination's plane pointers; on the stack the source's plane pointer,
   the destination's bytes per row and the count of lines (d4 and d7 hold
   the nibbles). */
BLITZ_ASM_ROUTINE(zoomx8,
"   tst.l   _tables+12\n"
"   bne.s   0f\n"
"   rts\n"
"0: movem.l d0-d7/a0-a6,-(sp)\n"
"   moveq   #0,d2\n"
"   move.b  5(a0),d2\n"
"   subq.b  #1,d2\n"
"   lea     8(a0),a5\n"
"   lea     8(a1),a6\n"
"   move.l  _tables+12,a4\n"
"   asr.w   #3,d4\n"
"   move.w  d4,d3\n"
"   move.w  d4,d6\n"
"   subq.w  #1,d6\n"
"   jmi     9f\n"
"   subq.w  #1,d5\n"
"   jmi     9f\n"
"   lea     -12(sp),sp\n"
"   move.w  d5,8(sp)\n"                 /* the count of lines */
"   moveq   #0,d5\n"
"   move.w  -8(a5),d5\n"
"   sub.w   d3,d5\n"                    /* the source modulo */
"   moveq   #0,d4\n"
"   move.w  -8(a6),d4\n"
"   move.l  d4,4(sp)\n"                 /* the destination's bytes per row */
"   asl.w   #2,d4\n"
"   asl.w   #3,d3\n"
"   sub.w   d3,d4\n"
"   move.l  d4,d3\n"                    /* the destination modulo */
"   move.l  a5,(sp)\n"
"1: move.l  (sp),a5\n"
"   move.l  (a5)+,a0\n"
"   move.l  a5,(sp)\n"
"   add.l   20(sp),a0\n"
"   move.l  (a6)+,a1\n"
"   add.l   24(sp),a1\n"
"   move.l  4(sp),d4\n"
"   lea     0(a1,d4.l),a2\n"
"   lea     0(a2,d4.l),a3\n"
"   lea     0(a3,d4.l),a5\n"
"   move.w  8(sp),d1\n"
"2: move.l  a0,-(sp)\n"
ZOOMX8_PASS("3")
"   move.l  (sp)+,a0\n"
ZOOMX8_PASS("4")
"   add.l   d5,a0\n"
"   dbra    d1,2b\n"
"   dbra    d2,1b\n"
"   lea     12(sp),sp\n"
"9: movem.l (sp)+,d0-d7/a0-a6\n"
"   rts");

/* one source byte of ReduceX2: bits 7,5,3,1 of two bytes (the reducex2
   table) to one */
#define REDUCEX2_BYTE                                                       \
"   move.b  (a0)+,d4\n"                                                     \
"   move.b  0(a4,d4.w),d3\n"                                                \
"   asl.b   #4,d3\n"                                                        \
"   move.b  (a0)+,d4\n"                                                     \
"   or.b    0(a4,d4.w),d3\n"                                                \
"   move.b  d3,(a1)+\n"

/* ReduceX2 source#,dest#,sourceadd,destadd,width,height: halves the size
   (reducex2 table): every second line, two source bytes -> one.  The
   source modulo is 2 rows less width/8, the destination modulo a row less
   width/16.  The line runs two bytes per DBRA (d0 = (bytes - 1) / 2, an
   odd count enters at the second byte).  d0 bytes, d1 lines, d2 planes,
   d3 the byte, d4 the index (upper bits 0), d5 and a2 the modulos, d6/d7
   the counts, a4 the table, a5/a6 the plane pointers. */
BLITZ_ASM_ROUTINE(ReduceX2,
"   tst.l   _tables\n"
"   bne.s   0f\n"
"   rts\n"
"0: movem.l d0-d7/a0-a6,-(sp)\n"
"   moveq   #0,d2\n"
"   move.b  5(a0),d2\n"
"   subq.b  #1,d2\n"
"   moveq   #0,d0\n"
"   move.w  (a0),d0\n"
"   add.w   d0,d0\n"                    /* 2 rows */
"   moveq   #0,d1\n"
"   move.w  (a1),d1\n"
"   lea     8(a0),a5\n"
"   lea     8(a1),a6\n"
"   move.l  _tables,a4\n"
"   asr.w   #3,d4\n"
"   sub.w   d4,d0\n"                    /* the source modulo */
"   asr.w   #1,d4\n"
"   sub.w   d4,d1\n"                    /* the destination modulo */
"   subq.w  #1,d4\n"
"   jmi     9f\n"
"   asr.w   #1,d5\n"
"   subq.w  #1,d5\n"
"   jmi     9f\n"
"   move.w  d4,d6\n"
"   move.w  d5,d7\n"
"   move.l  d0,d5\n"
"   move.l  d1,a2\n"
"   moveq   #0,d4\n"
"1: move.l  (a5)+,a0\n"
"   add.l   8(sp),a0\n"
"   move.l  (a6)+,a1\n"
"   add.l   12(sp),a1\n"
"   move.w  d7,d1\n"
"2: move.w  d6,d0\n"
"   lsr.w   #1,d0\n"
"   bcc.s   4f\n"                       /* an odd count: one byte first */
"3:\n"
REDUCEX2_BYTE
"4:\n"
REDUCEX2_BYTE
"   dbra    d0,3b\n"
"   add.l   d5,a0\n"
"   add.l   a2,a1\n"
"   dbra    d1,2b\n"
"   dbra    d2,1b\n"
"9: movem.l (sp)+,d0-d7/a0-a6\n"
"   rts");

/**
 * @brief ZoomyZoom bitmap#: doubles the left half of the bitmap in x, in
 * place (zoomx2 table).
 *
 * Fixed 32 lines of 80 bytes whatever the bitmap's size; the left 40
 * bytes of a line are doubled in place (from the right, so nothing is
 * read after it is written).  A bitmap smaller than 640 x 32 is refused
 * by zoomychk (fixed #676; the original's size is kept in the release
 * code).  Nothing without the table.  Fixed (#670): the depth is the
 * byte bm_Depth (the original read the word bm_Flags:bm_Depth); depth 0
 * (65536 planes) and more than 8 are refused by zoomychk (fixed #947,
 * #674).
 * @param bm  a0: the bitmap of bitmap# (d0)
 * Returns nothing (all registers kept).
 */
static void BLITZ_ROUTINE dozoomy_c(ULONG bm BL_REG(a0))
{
    ULONG planes = BM_PLANES(bm), line, tab = tables.zoomx2;
    UWORD plane, y;
    WORD srcx, dstx;

    if (!tab)
        return;
    plane = (UWORD)(BM_DEPTH(bm) - 1);          /* the byte; fixed (#670) */
    do {
        line = L_(planes);
        planes += 4;
        y = 31;
        do {
            dstx = 78;
            for (srcx = 39; srcx >= 0; srcx--, dstx -= 2)
                W_(line + dstx) = W_(tab + ((ULONG)B_(line + srcx) << 1));
            line += 80;
        } while (y-- != 0);
    } while (plane-- != 0);
}
/* the original keeps everything if there is no table: keep d0/d1/a0/a1 */
BLITZ_THUNK(dozoomy, dozoomy_c, "d0-d1/a0-a1");

/* ------------------------------------------------------- Derez, ZoomXY */

/* 40 bytes (10 longs) from s to d, ascending: MOVE.l (a1)+,(a2)+ x 10
   (assembler: in C GCC copied through an index, #1393) */
#define COPY40_ASM(s, d)                                                \
    "   move.l  (" s ")+,(" d ")+\n   move.l  (" s ")+,(" d ")+\n"      \
    "   move.l  (" s ")+,(" d ")+\n   move.l  (" s ")+,(" d ")+\n"      \
    "   move.l  (" s ")+,(" d ")+\n   move.l  (" s ")+,(" d ")+\n"      \
    "   move.l  (" s ")+,(" d ")+\n   move.l  (" s ")+,(" d ")+\n"      \
    "   move.l  (" s ")+,(" d ")+\n   move.l  (" s ")+,(" d ")+\n"
#define COPY40(s, d)                                                    \
    __asm__ volatile(COPY40_ASM("%0", "%1")                             \
                     : "+a"(s), "+a"(d) : : "memory")

/* the plane pointers + offsets into bit_add/dest_add (sbitdepth+1) */
static void store_bitplanes(ULONG src, ULONG dst, ULONG sadd, ULONG dadd)
{
    ULONG srcplane = BM_PLANES(src), dstplane = BM_PLANES(dst);
    ULONG *bitptr = bit_add, *destptr = dest_add;
    UWORD n = sbitdepth;

    do {
        *bitptr++ = L_(srcplane) + sadd;
        srcplane += 4;
        *destptr++ = L_(dstplane) + dadd;
        dstplane += 4;
    } while (n-- != 0);
}

/* ScreenCopy: height+1 lines of 40 bytes per plane */
static void screencopy(void)
{
    ULONG *bitptr = bit_add, *destptr = dest_add, from, to;
    UWORD plane = sbitdepth, y;

    do {
        from = *bitptr++;
        to = *destptr++;
        y = height;
        do
            COPY40(from, to);
        while (y-- != 0);
    } while (plane-- != 0);
}

/* UnrezX2: every second pixel doubled, every second line doubled */
static void unrezx2(void)
{
    ULONG *bitptr = bit_add, *destptr = dest_add, from, to, pixels;
    UWORD lines, plane = sbitdepth, y, x;

    lines = (UWORD)(((WORD)(height + 1) >> 1) - 1);
    do {
        from = *bitptr++;
        to = *destptr++;
        y = lines;
        do {
            x = 9;
            do {
                pixels = L_(from) & 0xaaaaaaaaUL;
                from += 4;
                pixels |= (ULONG)((LONG)pixels >> 1); /* ASR.l */
                L_(to) = pixels;
                to += 4;
                L_(to + 36) = pixels;           /* the line below */
            } while (x-- != 0);
            from += 40;
            to += 40;
        } while (y-- != 0);
    } while (plane-- != 0);
}

/**
 * @brief Derez source#,dest#,sourceadd,destadd,derez_value,height: lowers
 * the resolution of a lores bitmap (40 bytes per line).
 *
 * Blocks of derez_value pixels and lines get the colour of their first
 * pixel (1 = ScreenCopy, 2 = UnrezX2, up to 17 through the mask table
 * myline, above that bit by bit); derez_value 0 does nothing.  The
 * result: -1, 0 for derez_value 0 (fixed #672: the original set none, d0
 * was what the routine left there - the input for 0, its upper word and
 * $FFFF for 1, the last long for 2, else the last mask/source word).
 * Values >= 3 write 20 (21) words of myline, which has room for 21 here
 * (the original's 18 words were followed by ZoomXY's code: fixed #671,
 * DIFF).  A
 * depth-0 source gives 65536 planes, more than 16 planes overrun the
 * pointer arrays: refused by bm2chk (fixed #947, #674).  sbitdepth is
 * set as a whole word (fixed #675: the original set its low byte only).
 * @param sadd      d2: byte offset added to every source plane
 * @param dadd      d3: byte offset added to every destination plane
 * @param rez       d4.w: derez_value, the block size
 * @param h         d5.w: the number of lines
 * @param src       a0: the source bitmap (d0)
 * @param dst       a1: the destination bitmap (d1)
 * @return d0: -1 when it worked, 0 for derez_value 0
 */
static ULONG BLITZ_ROUTINE asmderez_c(ULONG sadd BL_REG(d2),
                                      ULONG dadd BL_REG(d3), ULONG rez BL_REG(d4),
                                      ULONG h BL_REG(d5), ULONG src BL_REG(a0),
                                      ULONG dst BL_REG(a1))
{
    /* bitptr a0, destptr a6, copysrc a1, pos a2 (the source line),
       nextline a2, dstline a3, carry d1, mask/rot/dstword d2, maskptr a5,
       count d4, plane d6, lines d7, bitno d3.b, cols d5.b, value d0 */
    ULONG *bitptr, *destptr, copysrc, pos, nextline, dstline, carry;
    ULONG mask;                                 /* d2: a myline word being built */
    ULONG rot;                                  /* d2: the rotated copy of value */
    ULONG dstword;                              /* d2: the destination word */
    ULONG value;                                /* d0: the source word */
    UWORD *maskptr, count, plane, rv;
    WORD c, b, lines;
    BYTE bitno, cols;

    if (!(UWORD)rez)
        return 0;                       /* fixed (#672): the caller's d0 */
    res_value = (UWORD)rez;
    res_value2 = (UWORD)(rez - 1);
    res_value3 = (UWORD)(rez - 2);
    height = (UWORD)(h - 1);
    sbitdepth = BM_DEPTH(src);          /* the whole word: fixed (#675) */
    sbitdepth--;                        /* depth 0 = $FFFF: bm2chk (#947) */
    store_bitplanes(src, dst, sadd, dadd);

    if (!res_value2) {
        screencopy();
        return (ULONG)-1;               /* fixed (#672): no result set */
    }
    if (res_value == 2) {
        unrezx2();
        return (ULONG)-1;
    }

    add_value = bl_mulu_w(40, res_value);
    yvalue = height;

    /* myline: one word per 16 pixels, a bit at the first pixel of every
       block: 20 (21) words, room for 21 (fixed #671, see the head of the
       file). */
    maskptr = myline;
    c = 19;
    b = 15;
    rv = res_value;
    mask = 0;
widthloop:
    mask |= 1UL << (b & 31);                    /* BSET d1,d2 */
    b = (WORD)(b - rv);
    if (b >= 0)
        goto widthloop;
    *maskptr++ = (UWORD)mask;
    mask = 0;
    b = (WORD)(b + 16);
    if (b < 0)
        goto moretodo;
    if (c-- != 0)
        goto widthloop;
    goto yloop;
moretodo:
    *maskptr++ = 0;
    c = (WORD)(c - 1);
    if (c < 0)
        goto yloop;
    b = (WORD)(b + 16);
    if (b < 0)
        goto moretodo;
    if (c-- != 0)
        goto widthloop;

yloop:
    value = (UWORD)c;                           /* d0 = $0000FFFF */
    for (;;) {
        bitptr = bit_add;
        destptr = dest_add;
        plane = sbitdepth;
        do {                                    /* bitplane_loop */
            lines = (WORD)yvalue;
            pos = *bitptr;
            dstline = *destptr;
            carry = 0;
            if (res_value2 <= 16) {
                const UWORD *ps = (const UWORD *)pos;
                UWORD *pd = (UWORD *)dstline;
                ULONG word;                     /* d0 here: value stays as it
                                                   is (the bit mode, which never
                                                   runs in the same call, reads
                                                   only its low word) */
                UWORD col;

                /* xloop, 20 words: the source word masked with myline, ORed
                   with itself rotated right res_value3 + 1 times (ROR.l
                   #1: the bits that leave the word go to its upper word),
                   the low word ORed with the upper word of the word before
                   (carry) is stored.  Assembler in the original's form
                   (#1393: in C 1.4 times its cycles with the copy) */
                maskptr = myline;
                __asm__ volatile(
                    "   moveq   #19,%[col]\n"
                    "1: moveq   #0,%[w]\n"
                    "   move.w  (%[ps])+,%[w]\n"
                    "   and.w   (%[mp])+,%[w]\n"
                    "   move.l  %[w],%[rot]\n"
                    "   move.w  %[rv3],%[cnt]\n"
                    "2: ror.l   #1,%[rot]\n"
                    "   or.l    %[rot],%[w]\n"
                    "   dbra    %[cnt],2b\n"
                    "   or.w    %[carry],%[w]\n"
                    "   move.w  %[w],(%[pd])+\n"
                    "   swap    %[w]\n"
                    "   move.w  %[w],%[carry]\n"
                    "   dbra    %[col],1b\n"
                    : [ps] "+a"(ps), [pd] "+a"(pd), [mp] "+a"(maskptr),
                      [carry] "+d"(carry), [w] "=&d"(word), [rot] "=&d"(rot),
                      [cnt] "=&d"(count), [col] "=&d"(col)
                    : [rv3] "d"(res_value3)
                    : "cc", "memory");
                goto done_line;
            }
            /* bit mode: every block bit by bit */
            bitno = 15;
            cols = 19;
        bitxloop:
            count = res_value2;
            value = (value & 0xffff0000UL) | W_(pos);
            if (!(value & (1UL << (bitno & 31))))
                goto clearbits;
            dstword = W_(dstline);
        setbits_loop:
            dstword |= 1UL << (bitno & 31);
            bitno = (BYTE)(bitno - 1);
            if (bitno < 0)
                goto setbits_word;
            if (count-- != 0)
                goto setbits_loop;
            goto next_bit;
        setbits_word:
            pos += 2;
            W_(dstline) = (UWORD)dstword;
            dstline += 2;
            dstword = W_(dstline);
            bitno = 15;
            cols = (BYTE)(cols - 1);
            if (cols < 0)
                goto done_line;
            if (count-- != 0)
                goto setbits_loop;
            goto next_bit;
        clearbits:
            dstword = W_(dstline);
        clearbits_loop:
            dstword &= ~(1UL << (bitno & 31));
            bitno = (BYTE)(bitno - 1);
            if (bitno < 0)
                goto clearbits_word;
            if (count-- != 0)
                goto clearbits_loop;
            goto next_bit;
        clearbits_word:
            pos += 2;
            W_(dstline) = (UWORD)dstword;
            dstline += 2;
            dstword = W_(dstline);
            bitno = 15;
            cols = (BYTE)(cols - 1);
            if (cols < 0)
                goto done_line;
            if (count-- != 0)
                goto clearbits_loop;
        next_bit:
            W_(dstline) = (UWORD)dstword;
            goto bitxloop;

        done_line:                              /* the line downwards */
            count = res_value3;
            copysrc = *destptr;
            nextline = copysrc + 40;
            for (;;) {
                lines = (WORD)(lines - 1);
                if (lines < 0)
                    goto out_of_screen;
                COPY40(copysrc, nextline);
                if (count-- == 0)
                    break;
            }
            *bitptr += add_value;
        out_of_screen:
            bitptr++;
            *destptr++ = nextline;
        } while (plane-- != 0);
        yvalue = (UWORD)(yvalue - res_value);
        if ((WORD)yvalue < 0)
            break;
    }
    return (ULONG)-1;
}
/* the original keeps d1-d7/a0-a6 */
BLITZ_THUNK(asmderez, asmderez_c, "d1/a0-a1");

/**
 * @brief InitZoomXY source#,dest#,sourceadd,destadd: stores the bitmaps
 * and offsets for ZoomXY.
 * @param sadd  d2: byte offset added to every source plane
 * @param dadd  d3: byte offset added to every destination plane
 * @param src   a0: the source bitmap (source#, d0)
 * @param dst   a1: the destination bitmap (dest#, d1)
 * Returns nothing (all registers kept).
 */
static void BLITZ_ROUTINE initzoomxy_c(ULONG sadd BL_REG(d2), ULONG dadd BL_REG(d3),
                                       ULONG src BL_REG(a0), ULONG dst BL_REG(a1))
{
    source_address = src;
    dest_address = dst;
    add_source = sadd;
    add_dest = dadd;
}
BLITZ_THUNK(InitZoomxy, initzoomxy_c, "d0-d1/a0-a1");

/**
 * @brief ZoomXY xzoom,yzoom,height: zooms the bitmaps of InitZoomXY
 * (lores, 40 bytes per line) by whole factors.
 *
 * Every source pixel becomes xzoom pixels wide, every line yzoom lines
 * high; 1,1 = ScreenCopy; a factor 0 does nothing.  A depth-0 source
 * gives 65536 planes, more than 16 planes overrun the pointer arrays:
 * refused by zoomxychk (fixed #947, #674), as is a ZoomXY before any
 * InitZoomXY (fixed #1131: the bitmaps at address 0).  sbitdepth is set
 * as a whole
 * word (fixed #675: the original set its low byte only).
 * @param xz  d0.w: xzoom
 * @param yz  d1.w: yzoom
 * @param h   d2.w: the number of lines
 * Returns nothing (keeps d1-d7/a0-a6, and d0 if it does nothing).
 */
static void BLITZ_ROUTINE asmzoom_c(ULONG xz BL_REG(d0), ULONG yz BL_REG(d1), ULONG h BL_REG(d2))
{
    if (!(UWORD)xz || !(UWORD)yz)
        return;
    xzoom_value = (UWORD)(xz - 1);
    yzoom_value2 = (UWORD)yz;
    yzoom_value = (UWORD)(yz - 1);
    height = (UWORD)(h - 1);
    sbitdepth = BM_DEPTH(source_address); /* the whole word: fixed (#675) */
    sbitdepth--;                        /* depth 0 = $FFFF: zoomxychk (#947) */
    store_bitplanes(source_address, dest_address, add_source, add_dest);
    if (!xzoom_value && !yzoom_value) {
        screencopy();
        return;
    }
    yvalue = height;
    /* The lines, assembler in the original's form (#1393: in C 1.16 times
       its cycles).  Per plane (bitplane_loop): a source line of 10 longs
       bit by bit (srcbit d1, from 31), every bit set or cleared xzoom
       times in the destination line (dstbit d3, from 31; dstbits d2, the
       long at a1), 10 destination longs at most (cols d5, a byte); then
       the line is copied yzoom - 1 times below itself while lines remain
       (lines d7, from yvalue), the source pointer of the plane moves one
       line, the destination pointer behind the copies.  Then yvalue goes
       down by yzoom until it is negative.  bitptr a0, destptr a6, the
       source a2, srcbits d0, count d4, plane d6; xzoom - 1 is in d7 for
       the line (the original read xzoom_value per source bit). */
    __asm__ volatile(
        "0: lea     %a[ba],a0\n"
        "   lea     %a[da],a6\n"
        "   move.w  %a[sbd],d6\n"
        "1: move.w  %a[xzv],d7\n"
        "   move.l  (a0),a2\n"
        "   move.l  (a6),a1\n"
        "   moveq   #9,d5\n"
        "   moveq   #31,d3\n"
        "   moveq   #31,d1\n"
        "2: move.w  d7,d4\n"            /* xloop */
        "   move.l  (a1),d2\n"
        "   move.l  (a2),d0\n"
        "   btst    d1,d0\n"
        "   beq.s   5f\n"
        "3: bset    d3,d2\n"            /* setbits_loop */
        "   subq.b  #1,d3\n"
        "   bmi.s   4f\n"
        "   dbra    d4,3b\n"
        "   bra.s   7f\n"
        "4: move.l  d2,(a1)+\n"         /* setbits_word */
        "   move.l  (a1),d2\n"
        "   moveq   #31,d3\n"
        "   subq.b  #1,d5\n"
        "   bmi.s   8f\n"
        "   dbra    d4,3b\n"
        "   bra.s   7f\n"
        "5: bclr    d3,d2\n"            /* clearbits_loop */
        "   subq.b  #1,d3\n"
        "   bmi.s   6f\n"
        "   dbra    d4,5b\n"
        "   bra.s   7f\n"
        "6: move.l  d2,(a1)+\n"         /* clearbits_word */
        "   move.l  (a1),d2\n"
        "   moveq   #31,d3\n"
        "   subq.b  #1,d5\n"
        "   bmi.s   8f\n"
        "   dbra    d4,5b\n"
        "7: move.l  d2,(a1)\n"          /* next_bit */
        "   subq.b  #1,d1\n"
        "   bpl.s   2b\n"
        "   moveq   #31,d1\n"
        "   addq.l  #4,a2\n"
        "   bra.s   2b\n"
        "8: move.w  %a[yzv],d4\n"        /* done_line */
        "   beq.s   10f\n"
        "   subq.w  #1,d4\n"
        "   move.w  %a[yv],d7\n"
        "   move.l  (a6),a1\n"
        "   lea     40(a1),a2\n"
        "9: subq.w  #1,d7\n"            /* copy_line */
        "   bmi.s   11f\n"
        COPY40_ASM("a1", "a2")
        "   dbra    d4,9b\n"
        "   bra.s   11f\n"
        "10:move.l  (a6),a2\n"          /* yzoom1 */
        "   lea     40(a2),a2\n"
        "11:moveq   #40,d0\n"           /* out_of_screen */
        "   add.l   d0,(a0)+\n"
        "   move.l  a2,(a6)+\n"
        "   dbra    d6,1b\n"
        "   move.w  %a[yzv2],d6\n"
        "   sub.w   d6,%a[yv]\n"
        "   jpl     0b\n"
        :
        : [yv] "i"(&yvalue), [ba] "i"(&pa.all[0]), [da] "i"(&pa.all[16]),
          [sbd] "i"(&sbitdepth), [xzv] "i"(&xzoom_value), [yzv] "i"(&yzoom_value),
          [yzv2] "i"(&yzoom_value2)
        : "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "a0", "a1", "a2", "a6",
          "cc", "memory");
}
/* the original keeps d1-d7/a0-a6, and d0 if it does nothing */
BLITZ_THUNK(AsmZoom, asmzoom_c, "d0-d1/a0-a1");

/**
 * @brief ADDValue(bitmap#,x,y): the byte offset of pixel x,y in a plane.
 * @param x   d1.w: x (ASR.w #3: signed)
 * @param y   d2.w: the line
 * @param bm  a0: the bitmap of bitmap# (d0)
 * @return d0: y * bm_BytesPerRow + x/8 (changes d1)
 */
static ULONG BLITZ_ROUTINE addvalue_c(ULONG x BL_REG(d1), ULONG y BL_REG(d2),
                                      ULONG bm BL_REG(a0))
{
    return bl_mulu_w(BM_BPR(bm), (UWORD)y) + (UWORD)((WORD)x >> 3);
}
BLITZ_THUNK(ADDValue, addvalue_c, "a0-a1");

/* ------------------------------------------- error checks (debugger only) */

BLITZ_ERRCHK_MESSAGE(baddepth, "Illegal BitMap Depth");     /* fixed, #947 #674 */
BLITZ_ERRCHK_MESSAGE(baddelay, "Delay must not be 0");      /* fixed, #669 */
BLITZ_ERRCHK_MESSAGE(noinitxy, "ZoomXY needs InitZoomXY");  /* fixed, #1131 */
BLITZ_ERRCHK_MESSAGE(badzoomy, "ZoomyZoom needs a bitmap of at least 640 x 32"); /* fixed, #676 */

/* the depth of the bitmap `bm`: 1 to 8 (bitmaplib's checks and text) */
static void BLITZ_ERRCHK depthchk(ULONG bm)
{
    UBYTE depth = BM_DEPTH(bm);

    if (depth == 0 || depth > 8)
        BLITZ_RUNERR(baddepth);
}

/**
 * @brief The error check of ClearBitmap (both forms; debugger only).
 *
 * Fixed (#947, #674), not in the original (rifxlib had no error check
 * area): the depth of the bitmap was not checked - depth 0 ran the plane
 * loops 65536 times (DBRA on depth - 1 as a word), over the 16-entry
 * plane pointer arrays and what follows them, and so did more than 16
 * planes.  The manual: "the maximum bitmap depth for these functions is
 * 8".  Fixed (#669): the delay was not checked - 0 ran the busy loop
 * 2^32 times per line (SUBQ.l #1 before its test); the manual: "don't
 * pass 0".  The release code is unchanged (invalid arguments, D-005).
 *
 * Errors: "Illegal BitMap Depth" (depth 0 or more than 8), "Delay must
 * not be 0".
 * @param delay  d1: the delay (a long)
 * @param bm     a0: the bitmap of bitmap#
 */
static void BLITZ_ERRCHK clearchk_c(ULONG delay BL_REG(d1), ULONG bm BL_REG(a0))
{
    depthchk(bm);
    if (!delay)
        BLITZ_RUNERR(baddelay);
}

/**
 * @brief The error check of FadeInBitmap (both forms; debugger only).
 *
 * Fixed (#947, #674), not in the original: as clearchk_c for both
 * bitmaps; FadeInBitmap stores two pointers per plane in each array, so
 * the original overran them from 9 planes on; the delay as there (#669).
 *
 * Errors: "Illegal BitMap Depth" (depth 0 or more than 8, either bitmap),
 * "Delay must not be 0".
 * @param delay  d2: the delay (a long)
 * @param src    a0: the source bitmap
 * @param dst    a1: the destination bitmap
 */
static void BLITZ_ERRCHK fadechk_c(ULONG delay BL_REG(d2), ULONG src BL_REG(a0),
                                   ULONG dst BL_REG(a1))
{
    depthchk(src);
    depthchk(dst);
    if (!delay)
        BLITZ_RUNERR(baddelay);
}

/**
 * @brief The error check of ZoomX2, ZoomX4 (both forms), ZoomX8,
 * ReduceX2 and Derez (debugger only).
 *
 * Fixed (#947, #674), not in the original: the source's depth was not
 * checked - the zooms count it as a byte (depth 0 = 256 planes, through
 * the plane pointers behind the bitmap object), Derez as a word (65536
 * planes over the 16-entry plane pointer arrays and the 256 KB behind
 * them); more than 16 planes overran Derez's arrays.  The release code is
 * unchanged (D-005).
 *
 * Errors: "Illegal BitMap Depth" (depth 0 or more than 8, either bitmap).
 * @param src  a0: the source bitmap (source#)
 * @param dst  a1: the destination bitmap (dest#)
 */
static void BLITZ_ERRCHK bm2chk_c(ULONG src BL_REG(a0), ULONG dst BL_REG(a1))
{
    depthchk(src);
    depthchk(dst);
}

/**
 * @brief The error check of ZoomXY (debugger only): the bitmaps of
 * InitZoomXY.
 *
 * Fixed (#1131), not in the original: ZoomXY did not look whether
 * InitZoomXY stored any bitmaps; before it (also after init, #1127) both
 * are 0, and ZoomXY read a struct BitMap at address 0 (its depth a byte of
 * the ExecBase pointer, its planes the exception vectors) and wrote
 * through it.  Fixed (#947, #674): as bm2chk_c for the bitmaps InitZoomXY
 * stored (ZoomXY takes no bitmap itself).  The release code is unchanged
 * (a command before its setup command, D-005).
 *
 * Errors: "ZoomXY needs InitZoomXY" (no bitmap stored), "Illegal BitMap
 * Depth" (depth 0 or more than 8, either bitmap).
 */
static void BLITZ_ERRCHK zoomxychk_c(void)
{
    if (!source_address || !dest_address)
        BLITZ_RUNERR(noinitxy);
    depthchk(source_address);
    depthchk(dest_address);
}

/**
 * @brief The error check of ZoomyZoom (debugger only).
 *
 * Fixed (#947, #674), not in the original: the depth was not checked
 * (depth 0: 65536 planes through the plane pointers behind the bitmap
 * object).  Fixed (#676): nor was the size - ZoomyZoom works on 32 lines
 * of 80 bytes per plane whatever the bitmap is; a narrower bitmap is
 * garbled (the lines are not its rows), a smaller one overwritten behind
 * the plane.  The release code is unchanged (D-005; W6 decision Q5).
 *
 * Errors: "Illegal BitMap Depth" (depth 0 or more than 8), "ZoomyZoom
 * needs a bitmap of at least 640 x 32" (fewer than 80 bytes per row or
 * fewer than 32 rows).
 * @param bm  a0: the bitmap of bitmap#
 */
static void BLITZ_ERRCHK zoomychk_c(ULONG bm BL_REG(a0))
{
    depthchk(bm);
    if (BM_BPR(bm) < 80 || BM_ROWS(bm) < 32)
        BLITZ_RUNERR(badzoomy);
}

/* the thunks of the check functions: they keep every register */
BLITZ_ERRCHK_THUNK(clearchk, clearchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(fadechk, fadechk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(bm2chk, bm2chk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(zoomxychk, zoomxychk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(zoomychk, zoomychk_c, "d0-d1/a0-a1");
