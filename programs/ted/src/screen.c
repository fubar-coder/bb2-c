/*
 * screen.c - chunk 05, Amiga part (ted.s 4198-5252): see screen.h.
 *
 * Blitter scrolling of the text area, screen/window open and close, user
 * copper list, colours, cls, horizontal scrolling and the own text output.
 * The chmap halves of the blits are chmap_* in the core (tokit.c, DIFF:
 * CPU instead of blitter, docs/ted/deviations.md); the bitplane blits stay
 * on the blitter with the same register writes as the asm.
 */
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <hardware/custom.h>
#include <graphics/gfxmacros.h>
#include <dos/dosextens.h>
#include <string.h>
#include "ted.h"

struct Screen FAR_BSS scdata;           /* ted.s:4617 ds.b 84 (GetScreenData) */
UWORD blitmod;                          /* ted.s:4666 */
APTR oldmywindow;                       /* ted.s:4811 */
UWORD screensopen;                      /* ted.s:4812 */
struct UCopList *coplist;               /* ted.s:4814 */
UWORD cols[12] = {                      /* ted.s:4816 + col2 (4819) */
    0x357, 0x469, 0x58b, 0x59d, 0x6af,
    0x59d, 0x58c, 0x47a, 0x469, 0x357,
    0x246, 0
};
UWORD copok;                            /* ted.s:4821 */
ULONG pixrows22;                        /* ted.s:5017 */

/* asm a5 = $DFF000 between getblitter and putblitter */
#define hw (*(volatile struct Custom *)0xDFF000)

/* NEW: TED's own interleaved bitmap (screenopen): the pixel row of plane 1
   follows that of plane 0, so one blit covers both planes, and the screen
   never shows one plane moved and the other not (one blit per plane gave
   dark shadows while the text scrolled, docs/ted/deviations.md).
   blitmod2 = the modulo of such a blit */
static struct BitMap scbitmap;
static UBYTE *scplanes;
static ULONG scplanesize;
static UWORD blitmod2;
static UWORD wbwidth;                   /* the Workbench's width (calcscreen) */

/* NEW: the blit of `size` (height << 6 | words, as for one plane) over
   both planes: D from d (A from a if not NULL), modulos and bltcon set by
   the caller; in bands of 511 rows (the blitter's 1024 lines).  desc
   (bltcon1 bit 1): d and a are the last word of plane 1 */
static void blit2(UBYTE *d, UBYTE *a, UWORD size, BOOL desc)
{
    UWORD rows = (UWORD)(size >> 6), words = (UWORD)(size & 63);

    while (rows) {
        UWORD n = rows > 511 ? 511 : rows;
        LONG step = desc ? -(LONG)n * bmapmul : (LONG)n * bmapmul;

        hw.bltdpt = d;
        if (a)
            hw.bltapt = a;
        hw.bltsize = (UWORD)((UWORD)(n << 7) | words);
        WaitBlit();
        d += step;
        if (a)
            a += step;
        rows = (UWORD)(rows - n);
    }
}

/* ----------------------------------------------- vertical scrolling */

/* ted.s:4407 scup2 - one plane (asm a0): rows up (if the height is not
   0), then the last row filled with 0, or $FFFF if that screen row is in
   the block (whole width, survey-05 I.9).  DIFF: both planes (blit2) */
static void scup2(UBYTE *plane, ULONG rowoff, UWORD size, ULONG lastoff, UWORD rowsize)
{
    if (size >= 64) {                           /* cmp #64,d4 / bcs .skip0 */
        UBYTE *dst = plane + rowoff;

        blit2(dst, dst + (WORD)fontmul, size, FALSE);
    }
    /* .skip0 */
    hw.bltadat = 0;
    if (bboty != (UWORD)-1) {
        UWORD lastline = (UWORD)(curstop + edrows - 1);

        if (lastline >= btopy && lastline <= bboty)
            hw.bltadat = 0xFFFF;
    }
    /* .skip */
    hw.bltcon0 = 0x1F0;
    blit2(plane + lastoff, NULL, rowsize, FALSE);   /* a1; jmp waitblit(a6) */
}

/* ted.s:4346 scrollup - screen up from d7 to bottom */
void scrollup(UWORD row)
{
    WORD rows = (WORD)(edrows - row - 1);       /* rows to scroll */
    ULONG rowoff, lastoff;
    UWORD size, rowsize, words;

    getblitter();
    hw.bltcon0 = 0x9F0;
    /* the chmap blits (rows up, last row = $2020): CPU, DIFF */
    chmap_scrollup(row);
    /* .skip */
    rowoff = (ULONG)row * fontmul;              /* mulu */
    hw.bltamod = blitmod2;
    hw.bltdmod = blitmod2;
    size = (UWORD)((UWORD)((ULONG)(UWORD)rows * fonthite) << 6);
    words = (UWORD)(edcols >> 1);               /* blit width in words */
    size |= words;
    rowsize = (UWORD)((UWORD)(fonthite << 6) | words);
    lastoff = (ULONG)(UWORD)(edrows - 1) * fontmul;
    scup2(bitmaps[0], rowoff, size, lastoff, rowsize);  /* DIFF: once */
    putblitter();
}

/* ted.s:4345 scrupall */
void scrupall(void)
{
    scrollup(0);                                /* moveq #0,d7, falls through */
}

/* ted.s:4523 scdown2 - one plane (asm a0) down (descending).  DIFF: both
   planes (blit2) */
static void scdown2(UBYTE *plane, ULONG off, UWORD size)
{
    UBYTE *dst = plane + off;

    blit2(dst, dst - (WORD)fontmul, size, TRUE);
}

/* ted.s:4434 scrolldown - scroll screen down from d7 to bottom */
void scrolldown(UWORD row)
{
    WORD rows;
    UWORD size;
    ULONG off;

    getblitter();
    rows = (WORD)(edrows - row - 1);            /* rows to scroll */
    if (rows != 0) {
        hw.bltcon0 = 0x9F0;
        hw.bltcon1 = 2;
        /* the chmap blit (descending, one row too many for even rows,
           survey-05 I.4): CPU, DIFF.  chmap_scrolldown also erases chmap
           row `row`, which eraseline below does again (same bytes). */
        chmap_scrolldown(row);
        hw.bltamod = blitmod2;
        hw.bltdmod = blitmod2;
        size = (UWORD)((UWORD)((ULONG)(UWORD)rows * fonthite) << 6);
        size |= (UWORD)(edcols >> 1);           /* bltsize */
        off = pixrows22 - (ULONG)(UWORD)(blitmod + 2);  /* moveq #0 / move / addq.w #2 / sub.l */
        scdown2(bitmaps[1], off, size);         /* DIFF: once, from plane 1 */
    }
    eraseline(row);                             /* falls through into eraseline */
}

/* ted.s:4433 scrdownall */
void scrdownall(void)
{
    scrolldown(0);
}

/* NEW (#1378): hooks.h.  The blits of scrollup (ted.s:4346) and
   scrolldown (ted.s:4434) by n rows: A = D +- n * fontmul, the height
   edrows - n rows; the new rows erased by eraseline */
void scrupn(UWORD n)
{
    UWORD size = (UWORD)((UWORD)((ULONG)(UWORD)(edrows - n) * fonthite) << 6) | (edcols >> 1);
    UWORD r;

    getblitter();
    chmap_scrollupn(n);
    hw.bltcon0 = 0x9F0;
    hw.bltamod = blitmod2;
    hw.bltdmod = blitmod2;
    blit2(bitmaps[0], bitmaps[0] + (ULONG)n * fontmul, size, FALSE);
    eraseline((UWORD)(edrows - n));             /* ends with putblitter */
    for (r = (UWORD)(edrows - n + 1); r < edrows; r++)
        eraserow(r);
}

void scrdownn(UWORD n)
{
    UWORD size = (UWORD)((UWORD)((ULONG)(UWORD)(edrows - n) * fonthite) << 6) | (edcols >> 1);
    ULONG off = pixrows22 - (ULONG)(UWORD)(blitmod + 2);   /* the last word */
    UWORD r;

    getblitter();
    chmap_scrolldownn(n);
    hw.bltcon0 = 0x9F0;
    hw.bltcon1 = 2;                             /* descending */
    hw.bltamod = blitmod2;
    hw.bltdmod = blitmod2;
    blit2(bitmaps[1] + off, bitmaps[1] + off - (ULONG)n * fontmul, size, TRUE);
    eraseline(0);                               /* bltcon1 = 0; putblitter */
    for (r = 1; r < n; r++)
        eraserow(r);
}

/* ted.s:4479 eraseline.  DIFF: one blit over both planes (blit2) */
void eraseline(UWORD row)
{
    ULONG rowoff;
    UWORD size;

    hw.bltamod = blitmod2;
    hw.bltdmod = blitmod2;
    hw.bltcon0 = 0x1F0;                         /* move.l #$1f00000,$040 */
    hw.bltcon1 = 0;
    rowoff = (ULONG)row * fontmul;
    size = (UWORD)((UWORD)(fonthite << 6) | (edcols >> 1)); /* bltsize */
    hw.bltadat = 0;
    if (bboty != (UWORD)-1) {
        UWORD line = (UWORD)(row + curstop);

        if (line >= btopy && line <= bboty)
            hw.bltadat = 0xFFFF;
    }
    /* .skip0 */
    blit2(bitmaps[0] + rowoff, NULL, size, FALSE);
    /* chmap row d7 = $2020: CPU, DIFF */
    chmap_eraseline(row);
    putblitter();
}

/* NEW (#1377): eraseline on its own (it ends with putblitter, its entry
   from scrolldown owns the blitter) */
void eraserow(UWORD row)
{
    getblitter();
    eraseline(row);
}

/* ------------------------------------------------------------ screen */

/* ted.s:4619 calcscreen */
void calcscreen(void)
{
    UWORD width, columns, winheight;

    GetScreenData(&scdata, 84, WBENCHSCREEN, NULL);
    wbwidth = (UWORD)scdata.Width;              /* NEW: for screenopen's bitmap */
    scdata.Width &= 0xFFF0;                     /* "multiple of 8" (really 16) */
    topskip = 12;
    botskip = 8;
    newwindow.TopEdge = topskip;
    viewmode = scdata.ViewPort.Modes;           /* scdata+44+32 */
    width = (UWORD)scdata.Width;
    newscreen.Width = width;                    /* use width for screen! */
    newwindow.Width = width;                    /* and window! */
    columns = (UWORD)(width >> 3);
    totsccols = columns;
    edcols = (UWORD)(columns - mousecols - 2);
    /* edrows, pixrows, the window height (core: calcrows).  Fixed (#351):
       the screen is never taller than the Workbench (the original's was
       one row taller when Height - 20 is a multiple of fonthite, e.g. font
       6 on a 512 row Workbench: OpenWindow failed, survey-05 I.1) */
    winheight = calcrows((UWORD)scdata.Height);
    newwindow.Height = winheight;
    newscreen.Height = (UWORD)(winheight + topskip);
}

/* ted.s:4661 screenopen2.  Fixed (#1007): when the screen cannot be
   reopened, the out of memory alert (DisplayAlert needs no screen; if it
   cannot be shown either, nothing) and TED ends with return code -1
   (tedfail).  The original ignored the result of screenopen, drew into
   the freed bit planes and character map and went on with the closed
   window (survey-05 I.2). */
void screenopen2(void)
{
    if (!screenopen()) {
        doalert();
        tedfail();
    }
    showvprop();
    showhprop();
    showall();                                  /* bra showall */
}

/* NEW (#1418): are the Workbench's bitplanes ones of the chipset?  Those
   of a graphics card (RTG) are not: from Kickstart 3.0 on graphics says it
   (Picasso96 does not set DIPF_IS_FOREIGN in its modes), below that they
   are not in chip memory */
static BOOL wbnative(const struct Screen *wb)
{
    struct BitMap *bm = wb->RastPort.BitMap;

    if (((struct Library *)GfxBase)->lib_Version >= 39)
        return (GetBitMapAttr(bm, BMA_FLAGS) & BMF_STANDARD) != 0;
    return (TypeOfMem(bm->Planes[0]) & MEMF_CHIP) != 0;
}

/* ted.s:4668 screenopen.  DIFF: the screen has TED's own interleaved
   bitmap (CUSTOMBITMAP, scbitmap), freed after CloseScreen */
BOOL screenopen(void)
{
    struct BitMap *bm;
    struct Process *pr;
    UBYTE *plane;
    UWORD bpr, textwidth, bottom, right, prb, bmrows;
    ULONG size, topoff;

    calcscreen();
    /* with SA_LikeWorkbench (Kickstart 2.0 on) Intuition makes the screen
       as large as the Workbench, Kickstart 1.3 as newscreen */
    prb = (UWORD)(newscreen.Width >> 3);
    bmrows = newscreen.Height;
    if (((struct Library *)IntuitionBase)->lib_Version >= 36) {
        struct Screen *wb = LockPubScreen((CONST_STRPTR)"Workbench");
        UWORD wide = wbwidth, high = (UWORD)scdata.Height;

        extnewscreen[2] = SA_LikeWorkbench;
        if (wb) {
            /* Fixed (#1418): for a Workbench on a graphics card, one in a
               mode of another monitor or one larger than its display
               GetScreenData gives substitute values: the size is the
               Workbench's own, and without SA_LikeWorkbench the screen is a
               native one of the substitute mode and size, as the blitter
               needs it */
            if (wbnative(wb)) {
                if (wide < (UWORD)wb->Width)
                    wide = (UWORD)wb->Width;
                if (high < (UWORD)wb->Height)
                    high = (UWORD)wb->Height;
            } else {
                extnewscreen[2] = TAG_IGNORE;
            }
            UnlockPubScreen(NULL, wb);
        }
        prb = (UWORD)(((UWORD)(wide + 15) >> 4) << 1);
        if (bmrows < high)
            bmrows = high;
    }
    scplanesize = (ULONG)prb * 2 * bmrows;
    scplanes = AllocMem(scplanesize, MEMF_CHIP | MEMF_CLEAR);
    if (!scplanes)
        return FALSE;
    InitBitMap(&scbitmap, 2, (UWORD)(prb << 3), bmrows);
    scbitmap.BytesPerRow = (UWORD)(prb * 2);
    scbitmap.Planes[0] = scplanes;
    scbitmap.Planes[1] = scplanes + prb;
    newscreen.Type |= CUSTOMBITMAP;
    newscreen.CustomBitMap = &scbitmap;
    myscreen = OpenScreen((struct NewScreen *)&newscreen);
    if (!myscreen)
        goto sfail;
    if (myscreen->Width > (WORD)(prb << 3) || myscreen->Height > (WORD)bmrows)
        goto cfail;                             /* larger than the bitmap */
    winscreen = myscreen;
    reqstruct[3] = (ULONG)myscreen;
    bm = myscreen->RastPort.BitMap;             /* 88(a0) */
    bpr = bm->BytesPerRow;
    bmapmul = bpr;
    blitmod = (UWORD)(bpr - edcols);
    blitmod2 = (UWORD)(prb - edcols);
    size = (ULONG)bpr * pixrows;
    pixrows2 = (UWORD)size;
    pixrows22 = size;
    fontmul = (UWORD)((ULONG)bpr * fonthite);
    topoff = (ULONG)bpr * topskip;
    plane = bm->Planes[0];
    combitmap = plane;
    bitmaps[0] = plane + topoff;
    plane = bm->Planes[1] + topoff;
    bitmaps[1] = plane;
    statsloc = plane + (ULONG)(UWORD)(pixrows + botskip + 1) * bmapmul;

    memalt = 2;
    chmap = AllocMem((ULONG)chcols * edrows, MEMF_CHIP);
    if (!chmap)
        goto cfail;
    /* NEW (literal characters): the literal map beside chmap (literal.h) */
    {
        UBYTE *map = AllocMem((ULONG)chcols * edrows, MEMF_CLEAR);

        if (!map) {
            FreeMem(chmap, (ULONG)chcols * edrows);
            goto cfail;
        }
        litmap_init(map, (ULONG)chcols * edrows);
    }

    newgads.LeftEdge = 0;                       /* clr.l newgads+4 */
    newgads.TopEdge = 0;
    newgads.Width = 10;                         /* move.l #$a0000,newgads+8 */
    newgads.Height = 0;
    newgads2.LeftEdge = 0;
    newgads2.TopEdge = 0;
    newgads2.Width = 0;                         /* move.l #4,newgads2+8 */
    newgads2.Height = 4;
    ngc3[5] = 7;
    ngc4[3] = 7;
    ngc4[5] = 7;
    newgads2.Height = 4;
    textwidth = (UWORD)(edcols << 3);
    newgads.LeftEdge = textwidth;
    newgads2.Width = textwidth;
    newgads.Height = pixrows;
    newgads2.TopEdge = pixrows;
    /* divu chcols: overflow (edcols >= chcols) leaves d0, low word 0 */
    prop2sinfo.HorizBody = (UWORD)divu_w((ULONG)edcols << 16, chcols);
    bottom = (UWORD)(newgads.Height - 1);
    ngc1[5] = bottom;
    ngc2[5] = bottom;
    ngc2[3] = bottom;
    newgadbord.LeftEdge = newgads.LeftEdge;
    nextngad.LeftEdge = newgads.LeftEdge;
    newgads.LeftEdge += 3;
    newgads.TopEdge += 2;
    newgads.Height -= 4;
    right = (UWORD)(newgads2.Width - 1);
    ngc3[0] = right;
    ngc4[0] = right;
    ngc4[2] = right;
    newgadbord2.TopEdge = newgads2.TopEdge;
    nextngad2.TopEdge = newgads2.TopEdge;
    newgads2.LeftEdge += 3;
    newgads2.TopEdge += 2;
    newgads2.Width -= 6;

    mywindow = OpenWindow(&newwindow);
    if (!mywindow)
        goto wfail;
    mywindow2 = mywindow;
    SetMenuStrip(mywindow, &menu1);
    myrast = mywindow->RPort;
    DrawBorder(myrast, &newgadbord, 0, 0);
    DrawBorder(myrast, &newgadbord2, 0, 0);
    colors();
    pstats(statstext, statsloc);
    mousealt = (UWORD)-1;
    pr = (struct Process *)FindTask(NULL);
    oldmywindow = pr->pr_WindowPtr;
    pr->pr_WindowPtr = mywindow;
    pointeron();
    screensopen = (UWORD)-1;
    makecop();
    return TRUE;                                /* d0 = 0, Z=1 */

wfail:
    freechmap();
cfail:
    /* Fixed (#382): CloseScreen.  The original's `jsr closescreen(a6)` ran
       with a6 = ExecBase (AllocMem / freechmap): exec's LVO -66 with a0 =
       myscreen, and the screen stayed open (survey-05 I.1) */
    CloseScreen(myscreen);
sfail:
    FreeMem(scplanes, scplanesize);             /* NEW: the bitmap */
    return FALSE;                               /* d0 = -1 */
}

/* ted.s:4823 makecop - make fancy copper list (colour gradient of pen 2
   in the title bar).  Fixed (#366): without memory for the UCopList the
   screen has no gradient (the original passed the unchecked AllocMem to
   UCopperListInit, survey-05 I.3).  The end CWait has no CBump (harmless,
   MrgCop ends the list). */
void makecop(void)
{
    struct UCopList *ucl;
    UWORD rgb;
    LONG line;

    if (copok)
        return;
    /* .doit: col2 = RGB4 of colour 2 (byte operations as in the asm) */
    rgb = (UWORD)(palit[6] << 8);
    rgb = (UWORD)((rgb & 0xFF00) | (UBYTE)palit[7]);
    rgb = (UWORD)((rgb & 0xFF00) | (UBYTE)(((UBYTE)rgb) << 4));
    rgb = (UWORD)(rgb | (UBYTE)palit[8]);
    col2 = rgb;
    ucl = AllocMem(12, MEMF_PUBLIC | MEMF_CLEAR);
    coplist = ucl;
    if (!ucl)
        return;
    UCopperListInit(ucl, 24);
    for (line = 0; line < 12; line++) {
        CWait(ucl, line, 0);
        CBump(ucl);
        CMove(ucl, (APTR)0x184, cols[line]);    /* COLOR02 */
        CBump(ucl);
    }
    CWait(ucl, 10000, 255);
    ucl->Next = myscreen->ViewPort.UCopIns;     /* 44+20 */
    myscreen->ViewPort.UCopIns = ucl;
    RemakeDisplay();
}

/* ted.s:4880 pstats */
void pstats(const char *text, UBYTE *at)
{
    UBYTE c;

    while ((c = (UBYTE)*text++) != 0) {
        qprint(c, at);
        at++;
    }
}

/* ted.s:4888 freechmap */
void freechmap(void)
{
    ULONG size = (ULONG)chcols * edrows;        /* d0 */

    memalt = (UWORD)size;
    FreeMem(chmap, size);
    FreeMem(litmap, size);                      /* NEW: the literal map */
    litmap_init(NULL, 0);
}

/* ted.s:4895 screenclose.  The UCopList goes with CloseScreen; `coplist`
   stays dangling (unused). */
void screenclose(void)
{
    struct Process *pr;

    screensopen = 0;
    pr = (struct Process *)FindTask(NULL);
    pr->pr_WindowPtr = oldmywindow;
    freechmap();
    flushmw();
    ClearPointer(mywindow);
    ClearMenuStrip(mywindow);
    CloseWindow(mywindow);
    CloseScreen(myscreen);
    FreeMem(scplanes, scplanesize);             /* NEW: the bitmap */
}

/* ted.s:4913 mwait - dead code (CIA-A PRA bit 7 = fire button port 2) */
void mwait(void)
{
    while (*(volatile UBYTE *)0xBFE001 & 0x80)
        ;
}

/* ted.s:4917 halfcolors.  (moveq #0,d2 twice instead of d3: harmless,
   survey-05 I.7) */
void halfcolors(void)
{
    struct ViewPort *vp = &myscreen->ViewPort;
    const UWORD *rgb = palit;
    UWORD pen;

    for (pen = 0; pen < 4; pen++) {
        UWORD r = (UWORD)(rgb[0] >> 1), g = (UWORD)(rgb[1] >> 1), b = (UWORD)(rgb[2] >> 1);

        rgb += 3;
        SetRGB4(vp, pen, r, g, b);
    }
}

/* ted.s:4940 colors: 0-3 from palit, 17-19 (pointer) from mpalit */
void colors(void)
{
    struct ViewPort *vp = &myscreen->ViewPort;
    const UWORD *rgb = palit;
    UWORD pen = 0;
    WORD n;

    for (n = 6; n >= 0; n--) {                  /* dbf d6 */
        UWORD r = rgb[0], g = rgb[1], b = rgb[2];

        rgb += 3;
        SetRGB4(vp, pen, r, g, b);
        pen++;
        if (pen == 4) {
            rgb = mpalit;
            pen = 17;
        }
    }
}

/* ------------------------------------------------ blitter / cls */

/* ted.s:4964 getblitter */
void getblitter(void)
{
    OwnBlitter();
    WaitBlit();
    hw.bltafwm = 0xFFFF;                        /* move.l #-1,$044(a5) */
    hw.bltalwm = 0xFFFF;
    hw.bltcon1 = 0;
}

/* ted.s:4973 putblitter */
void putblitter(void)
{
    WaitBlit();
    DisownBlitter();
}

/* ted.s:5006 cls2 - the clear blit of one plane.  DIFF: both planes
   (blit2), which waits */
static void cls2(UBYTE *plane)
{
    hw.bltdmod = blitmod2;
    blit2(plane, NULL, (UWORD)((UWORD)(pixrows << 6) | (edcols >> 1)), FALSE);
}

/* ted.s:4986 cls */
void cls(void)
{
    getblitter();
    hw.bltcon0 = 0x1F0;
    /* chmap = $2020 (blitter fill in the asm): CPU, DIFF */
    chmap_cls();
    hw.bltadat = 0;
    cls2(bitmaps[0]);                           /* DIFF: once */
    putblitter();
}

/* ted.s:5112 hscmods (D and A from scrite2 and scleft2).  DIFF: both
   planes (blit2) */
static void hscmods(UBYTE *d, UBYTE *a, BOOL desc)
{
    UWORD mod = (UWORD)(blitmod2 + 2);

    hw.bltamod = mod;
    hw.bltdmod = mod;
    blit2(d, a, (UWORD)((UWORD)(pixrows << 6) | ((UWORD)(edcols - 2) >> 1)), desc);
}

/* ted.s:5064 scrite2 */
static void scrite2(UBYTE *plane)
{
    hscmods(plane, plane - 2, TRUE);
}

/* ted.s:5108 scleft2 */
static void scleft2(UBYTE *plane)
{
    hscmods(plane, plane + 2, FALSE);           /* falls through into hscmods */
}

/* ted.s:5019 scrollrite - scroll the screen rite a word, then redraw the
   two left columns from chmap (cursoff already adjusted by the caller) */
void scrollrite(void)
{
    const UBYTE *src;
    ULONG endoff;
    UWORD n;

    getblitter();
    hw.bltcon0 = 0x9F0;                         /* move.l #$9f00002,$040 */
    hw.bltcon1 = 2;
    endoff = pixrows22 - (ULONG)(UWORD)(blitmod + 2); /* moveq #0 / move / addq.w #2 / sub.l */
    scrite2(bitmaps[1] + endoff);               /* DIFF: once, from plane 1 */
    putblitter();

    storepos();
    cursx = 0;                                  /* clr.l cursx */
    cursy = 0;
    scloc = 0;
    chloc = 0;
    src = chmap + cursoff;
    n = (UWORD)(edrows - 1);
    do {                                        /* .loop ... dbf d2 */
        print3at(src++);                        /* NEW: print3at (literal.h) */
        cursx = 1;
        print3at(src);
        cursx = 0;
        scloc += fontmul;
        src += (WORD)chcols;
        src--;
        chloc = (UWORD)(chloc + chcols);
        cursy++;
    } while (n-- != 0);
    color = normcol;
    restorepos();
}

/* ted.s:5069 scrollleft - scroll the screen a word left, redraw the two
   right columns */
void scrollleft(void)
{
    const UBYTE *src;
    UWORD col, n;

    getblitter();
    hw.bltcon0 = 0x9F0;
    scleft2(bitmaps[0]);                        /* DIFF: once */
    putblitter();

    storepos();
    col = (UWORD)(edcols - 2);
    cursx = col;
    cursy = 0;
    scloc = 0;
    chloc = 0;
    src = chmap + cursoff + (WORD)col;
    n = (UWORD)(edrows - 1);
    do {
        print3at(&src[0]);                      /* NEW: print3at (literal.h) */
        cursx++;
        print3at(&src[1]);
        cursx--;
        scloc += fontmul;
        src += (WORD)chcols;
        chloc = (UWORD)(chloc + chcols);
        cursy++;
    } while (n-- != 0);
    color = normcol;
    restorepos();
}

/* ------------------------------------------------------ text output */

/* ted.s:5125 print3 */
void print3(UBYTE c)
{
    color = normcol;
    if (c & 0x80) {
        c &= 0x7F;
        color = tokcol;
    }
    printa0(c, print4);
}

/* NEW (literal characters) */
void print3at(const UBYTE *cell)
{
    BOOL tok;
    UBYTE c = cellglyph(cell, &tok);

    color = tok ? tokcol : normcol;
    printa0(c, print4);
}

/* NEW: the chmap part of printlit (as print2), then print4 */
static void printlit2(UBYTE cc)
{
    UBYTE *cell = &chmap[(WORD)chloc + cursoff + (WORD)cursx];

    *cell = TED_LITGLYPH;
    litmap_put(cell, cc);
    print4(cc);
}

/* NEW (literal characters) */
void printlit(UBYTE cc)
{
    printa0(cc, printlit2);
}

/* ted.s:5132 print - print d0 at cursx,cursy, in color (1,2,3) */
void print(UBYTE c)
{
    printa0(c, print2);                         /* falls through into printa0 */
}

/* ted.s:5135 printa0: inverse from the block bounds (rows unsigned,
   columns signed), then the computed call jsr (a0) */
void printa0(UBYTE c, void (*out)(UBYTE))
{
    UWORD line;
    WORD col;

    if (bboty == (UWORD)-1)
        goto skip0;
    line = (UWORD)(curstop + cursy);
    if (line < btopy)
        goto skip0;
    if (line == btopy) {
        col = (WORD)(cursoff + cursx);
        if (col < btopx)
            goto skip0;
        if (line < bboty)
            goto skipdo;
        if (col > bbotx)
            goto skip0;
        goto skipdo;
    }
    /* .skip01 */
    if (line > bboty)
        goto skip0;
    if (line != bboty)
        goto skipdo;
    if ((WORD)(cursoff + cursx) <= bbotx)
        goto skipdo;
skip0:
    inverse = 0;
    goto prinv;
skipdo:
    inverse = (UWORD)-1;
prinv:
    /* ted.s:5163 prinv */
    out(c);
}

/* ted.s:5167 print2 */
void print2(UBYTE c)
{
    UBYTE mapped = c;

    if (color != normcol)
        mapped |= 128;
    chmap[(WORD)chloc + cursoff + (WORD)cursx] = mapped;
    print4(c);                                  /* falls through into print4 */
}

/* ted.s:5178 print4 - glyph into both planes (colour bits, inverse).
   In the original d0 >= 128 reads behind the font (survey-05 I.11);
   TED-C's fonts have 256 glyphs (keymap.h fontcalc). */
void print4(UBYTE c)
{
    UBYTE *p0, *p1, mask0, mask1, inv;
    const UBYTE *glyph;
    UWORD n;

    calcphys(&p0, &p1);
    glyph = fontcalc(c);
    mask0 = (color & 1) ? 0xFF : 0;
    mask1 = (color & 2) ? 0xFF : 0;
    inv = (UBYTE)inverse;
    n = fonthite2;
    do {                                        /* .loop ... dbf d3 */
        *p0 = (UBYTE)((*glyph & mask0) ^ inv);
        *p1 = (UBYTE)((*glyph & mask1) ^ inv);
        glyph += 16;
        p0 += (WORD)bmapmul;
        p1 += (WORD)bmapmul;
    } while (n-- != 0);
}

/* NEW: one plane of print4's loop (ted.s:5178): fonthite2 + 1 rows of
   the glyph g, ANDed with mask and XORed with inv, from d on */
static inline void drawplane(UBYTE *d, const UBYTE *g, WORD mul, UBYTE mask, UBYTE inv)
{
    UWORD k = fonthite2;

    do {
        *d = (UBYTE)((*g & mask) ^ inv);
        g += 16;
        d += mul;
    } while (k-- != 0);
}

/* NEW: print4 (ted.s:5178) for n >= 1 cells from p0 on (plane 1 at p0 +
   delta), all with the same `inverse` inv: one function for the run, the
   glyph address as fontcalc (ted.s:5214) gives it.  -O2: at -Os gcc
   reads mask and inv from the stack in every pass of the inner loops.
   GCC's manual calls the optimize attribute meant for debugging; here it
   is safe: drawrun is a leaf (no calls, noinline, so no code of another
   level is mixed in), the attribute changes only its register use, the
   toolchain is pinned (cmake/check-toolchain.cmake), and the TED A/B
   screen dumps (37-redraw, 38-redraw-font6) compare its pixels with the
   original's.  Without it the whole of ted would need -O2, which costs
   about 100 KB (decisions repository tasks/o2-measurement.md). */
static __attribute__((noinline, optimize("O2")))
void drawrun(UBYTE *p0, LONG delta, const UBYTE *glyph, const UBYTE *colour, UWORD n, UBYTE inv)
{
    WORD mul = (WORD)bmapmul;
    UWORD fw = fonthite == 6 ? 6 : 8;
    const UBYTE *font = fw == 6 ? font6 : font8;

    do {
        UBYTE c = *glyph++, pen = *colour++;
        const UBYTE *g = font + (c & 15) + (UWORD)(c & 0xf0) * fw;
        UBYTE *d = p0++;

        /* plane 0, then plane 1: the same bytes as print4's loop that
           writes both planes per pixel row */
        drawplane(d, g, mul, (pen & 1) ? 0xFF : 0, inv);
        drawplane(d + delta, g, mul, (pen & 2) ? 0xFF : 0, inv);
    } while (--n);
}

/* NEW: printa0 + print4 for a run of cells of one row (screen.h).  The
   block test of printa0 depends on the row and the column only: the
   columns lo..hi (cursoff + x, signed) of this row are inverse, so the
   run is drawn in up to three parts of the same `inverse` */
void drawcells(UWORD x, const UBYTE *glyph, const UBYTE *colour, UWORD n)
{
    UWORD line = (UWORD)(curstop + cursy), part;
    WORD lo = 1, hi = 0, col = (WORD)(cursoff + x);
    UBYTE *p0 = bitmaps[0] + scloc + x;
    LONG delta = (LONG)((ULONG)bitmaps[1] - (ULONG)bitmaps[0]), left;
    UBYTE inv = 0;

    if (!n)
        return;
    /* printa0 (ted.s:5135): no block, or a row outside it -> none */
    if (bboty != (UWORD)-1 && line >= btopy) {
        if (line == btopy) {
            lo = (WORD)btopx;
            hi = line < bboty ? 32767 : (WORD)bbotx;
        } else if (line <= bboty) {
            lo = -32768;
            hi = line < bboty ? 32767 : (WORD)bbotx;
        }
    }
    while (n) {
        /* the cells from col on with the inverse of col */
        inv = (col >= lo && col <= hi) ? 0xFF : 0;
        if (inv)
            left = (LONG)hi - col + 1;
        else if (col < lo)
            left = (LONG)lo - col;
        else
            left = 32768L - col;                /* up to the wrap of col */
        part = left < n ? (UWORD)left : n;
        drawrun(p0, delta, glyph, colour, part, inv);
        p0 += part;
        glyph += part;
        colour += part;
        col = (WORD)(col + part);
        n -= part;
    }
    inverse = inv ? (UWORD)-1 : 0;
}

/* ted.s:5205 qprint - print d0 to a0, 1 bitplane only, quick */
void qprint(UBYTE c, UBYTE *at)
{
    const UBYTE *glyph = fontcalc(c);
    UWORD n;

    n = fonthite2;
    do {
        *at = *glyph;
        glyph += 16;
        at += (WORD)bmapmul;
    } while (n-- != 0);
}

/* ted.s:5244 calcphys - calculate physical coords of cursor */
void calcphys(UBYTE **p0, UBYTE **p1)
{
    *p0 = bitmaps[0] + scloc + (WORD)cursx;
    *p1 = bitmaps[1] + scloc + (WORD)cursx;
}

/* Not in ted.s: the width of the progress bar for the compile, the
   columns of the window without 7 (blitz2.s:1927-1931, riteend) */
UWORD progresscols(void)
{
    return (UWORD)(((UWORD)mywindow2->Width >> 3) - 7);
}

/* Not in ted.s: the progress call of blitz2-c (comdata+102, #980).  The
   original compiler XORs the byte `column` of plane 0 in pixel row `bar`
   and in row 9 - bar itself (main bar 0: rows 0 and 9; include levels 1
   to 3: the rows inside); TED-C does the same through the screen's
   RastPort, and nothing while its screen is closed.  A cell outside the
   bitmap is ignored. */
void progress(UWORD bar, UWORD column)
{
    struct RastPort *rp;
    struct BitMap *bm;
    UBYTE mode, mask;
    WORD x;

    if (!screensopen || !myscreen || bar > 3)
        return;
    rp = &myscreen->RastPort;
    bm = rp->BitMap;
    if (column >= bm->BytesPerRow || bm->Rows < 10)
        return;
    mode = rp->DrawMode;
    mask = rp->Mask;
    SetDrMd(rp, COMPLEMENT);
    SetWrMsk(rp, 1);
    x = (WORD)(column * 8);
    RectFill(rp, x, bar, x + 7, bar);
    RectFill(rp, x, 9 - bar, x + 7, 9 - bar);
    SetDrMd(rp, mode);
    SetWrMsk(rp, mask);
}
