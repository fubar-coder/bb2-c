/*
 * rwe rianimlib - RIAnimLib: the C build or the CD binary BSS2
 * RIANIMLIB.OBJ (rianimlib.orig; = Anim-Library3 without RIDiskAnimInit),
 * one set as LIBSET says, observed as cases (rwecmp.h; the
 * expected data libs/tests/expected/rwe_rianimlib.txt).
 *
 *   rianimlib DIR        (DIR with rianimlib.obj/.orig)
 *
 * The test builds small ANIMs in memory (64x8, 2 planes; frames with
 * ANHD operations 5, 65 and 7, a CMAP, an unknown operation) and gives
 * the set a copy, a bitmap object (ebwidth 8, plane pointers into
 * guarded buffers) and register markers.  RIPackLib is not loaded: its
 * UnpackIFF (form 1) and ILBMPalette, which RIAnimInit and
 * RINextAnimFrame call through ALibJsr, are stubs (sysload_stubs) that
 * log their arguments (the source address relative to the copy of the
 * ANIM).  Observed after every call: d0, the stub log, the planes (with
 * the bytes around them) and the kept registers.
 *
 * Covered: RIAnimDepth/Width/Height (an ANIM, no FORM, a FORM ILBM, an
 * ANIM whose first chunk is no FORM, an ANIM without BMHD);
 * RIAnimFrameCount before and after RIAnimInit; RIAnimInit in all three
 * forms (offset 0, an offset, x,y with a marker in y's upper word, the
 * bitmap# * 64 of #pd1 and one whose DIVU overflows), failing (no ANIM,
 * no ILBM, no BMHD: fixed #512, RIAnimFrameCount then 0), a BMHD
 * chunk of the ANIM behind the first frame (fixed #511: not taken), one and
 * two frame anims (the safety nets); RINextAnimFrame through every
 * frame (ANIM5, ANIM5 with CMAP, ANIM7 long, operation 65, an unknown
 * operation), past the end with AnimLoop on (the third frame) and off,
 * before RIAnimInit;
 * AnimLoop with on, off and a value whose low byte is 0; a second run
 * (init if the set has one, the C build since #1107; as from the editor
 * with the library still loaded): RIAnimFrameCount and RINextAnimFrame
 * before RIAnimInit, the AnimLoop of the run before; a second width (an
 * ANIM5 of 32 x 256 on a bitmap of ebwidth 6) with the run counts 1, 127,
 * 255 and 0 (256 rows, BUG(orig) #508 as the original), the copy counts
 * 1, 2, 127 and 0 (256 values), skips up to 127 and columns of 256 rows.
 * Not covered: a frame with other chunks before its DLTA (fixed #515; the
 * original returns through its saved d1 - a crash), a chunk with the ID at +8 that is no
 * FORM (fixed #513: -1 instead of a return through a1), odd chunk lengths (fixed #505), depth 0
 * (256 planes), widths below 8 (ANIM5, fixed #507)
 * or 32 (ANIM7: 65536 columns in the original, fixed #1115; bug-orig tests
 * rianimlib-delta-columns and rianimlib-anim7-long-columns).
 */
#include "rwecmp.h"

#define LIB "rianimlib"

enum { E_INIT, E_NEXT, E_LOOP, E_COUNT, E_DEPTH, E_WIDTH, E_HEIGHT,
       E_LIBINIT };                     /* init: a nullsub behind them (none in the original) */

/* ------------------------------------------------------------ RIPackLib */

#define TOK_unpackiff   ((73 << 7) + 3)
#define TOK_ilbmpalette ((73 << 7) + 4)

#define ANIMSZ 8192
static UBYTE anim[ANIMSZ];              /* the copy of the ANIM */

static struct { ULONG fn, d0, d1, d2, d3; } plog[16];
static int nplog;                       /* the calls since the last same_state() */

static ULONG rel(ULONG a)
{
    return a - (ULONG)anim;
}

static void plogit(ULONG fn, ULONG d0, ULONG d1, ULONG d2, ULONG d3)
{
    if (nplog < 16) {
        plog[nplog].fn = fn;
        plog[nplog].d0 = rel(d0);
        plog[nplog].d1 = d1;
        plog[nplog].d2 = d2;
        plog[nplog].d3 = d3;
    }
    nplog++;
}

static void __attribute__((used)) st_unpackiff_c(ULONG d0, ULONG d1, ULONG d2, ULONG d3)
{
    plogit(1, d0, d1, d2, d3);
}

static void __attribute__((used)) st_ilbmpalette_c(ULONG d0, ULONG d1)
{
    plogit(2, d0, d1, 0, 0);
}

/* the routines' register interface; they return d0 = -1 and keep the
   others (what they return is not used) */
void st_unpackiff(void), st_ilbmpalette(void);
__asm__(
"   .text\n"
"   .even\n"
"_st_unpackiff:\n"
"   movem.l d1-d7/a0-a6,-(sp)\n"
"   movem.l d0-d3,-(sp)\n"
"   jsr     _st_unpackiff_c\n"
"   lea     16(sp),sp\n"
"   movem.l (sp)+,d1-d7/a0-a6\n"
"   moveq   #-1,d0\n"
"   rts\n"
"_st_ilbmpalette:\n"
"   movem.l d1-d7/a0-a6,-(sp)\n"
"   movem.l d0-d1,-(sp)\n"
"   jsr     _st_ilbmpalette_c\n"
"   addq.l  #8,sp\n"
"   movem.l (sp)+,d1-d7/a0-a6\n"
"   moveq   #-1,d0\n"
"   rts\n");

static const struct stub stubs[] = {
    { TOK_unpackiff, (APTR)st_unpackiff },
    { TOK_ilbmpalette, (APTR)st_ilbmpalette },
    { 0, NULL }
};

/* ------------------------------------------------------------ the ANIM */

static UBYTE tpl[ANIMSZ];               /* built here, copied to the sets */
static ULONG tlen;

static void put1(ULONG v) { tpl[tlen++] = (UBYTE)v; }
static void put2(ULONG v) { put1(v >> 8); put1(v); }
static void put4(ULONG v) { put2(v >> 16); put2(v); }
static void putid(const char *id) { put1(id[0]); put1(id[1]); put1(id[2]); put1(id[3]); }

/* a chunk/FORM: its ID and the place of its length */
static ULONG begin(const char *id)
{
    putid(id);
    put4(0);
    return tlen - 4;
}

static void end(ULONG at)
{
    ULONG n = tlen - at - 4;

    tpl[at] = (UBYTE)(n >> 24);
    tpl[at + 1] = (UBYTE)(n >> 16);
    tpl[at + 2] = (UBYTE)(n >> 8);
    tpl[at + 3] = (UBYTE)n;
}

static void bmhd(UWORD w, UWORD h, UBYTE depth)
{
    ULONG c = begin("BMHD");
    put2(w); put2(h); put2(0); put2(0);
    put1(depth); put1(0); put1(0); put1(0);
    put2(0); put1(10); put1(11); put2(320); put2(200);
    end(c);
}

static void cmap(UBYTE seed)
{
    ULONG c = begin("CMAP"), i;
    for (i = 0; i < 12; i++)
        put1(seed + i * 17);
    end(c);
}

/* the first frame: BMHD (if withbmhd: w x h, 2 planes), CMAP, BODY */
static void frame1w(BOOL withbmhd, UWORD w, UWORD h)
{
    ULONG f = begin("FORM"), c, i;

    putid("ILBM");
    if (withbmhd)
        bmhd(w, h, 2);
    cmap(0x10);
    c = begin("BODY");
    for (i = 0; i < 128; i++)
        put1(i * 3);
    end(c);
    end(f);
}

static void frame1(BOOL withbmhd)
{
    frame1w(withbmhd, 64, 8);
}

static void anhd(UBYTE op)
{
    ULONG c = begin("ANHD"), i;
    put1(op); put1(0); put2(64); put2(8); put2(0); put2(0);
    put4(0); put4(1); put1(0); put1(0);
    put4(op == 7 ? 1 : 0);              /* bits: long data */
    for (i = 0; i < 16; i++)
        put1(0);
    end(c);
}

/* ANIM5 DLTA: plane 0 and 1, 8 byte columns */
static void dlta5(UBYTE v)
{
    static const UBYTE p0[] = {
        2, 0x01, 0x82, 0xaa, 0xbb,      /* skip 1, copy 2 */
        1, 0x00, 3, 0x5a,               /* run 3 */
        0,
        1, 0x81, 0xcc,
        0, 0, 0, 2, 0x02, 0x00, 2, 0x77,
    };
    static const UBYTE p1[] = { 1, 0x00, 8, 0xff, 0, 0, 0, 0, 0, 0, 3, 0x81, 0x11, 0x03, 0x81, 0x22, 0x82, 0x33, 0x44 };
    ULONG c = begin("DLTA"), i;

    put4(64);
    put4(64 + sizeof p0);
    for (i = 2; i < 16; i++)
        put4(0);
    for (i = 0; i < sizeof p0; i++)
        put1(p0[i] == 0x5a ? v : p0[i]);
    for (i = 0; i < sizeof p1; i++)
        put1(p1[i]);
    end(c);
}

/* ANIM7 DLTA (long data): 2 long columns per plane */
static void dlta7(void)
{
    static const UBYTE o0[] = { 2, 0x00, 2, 0x01, 1, 0x82 };   /* run 2, skip 1 | copy 2 */
    static const UBYTE o1[] = { 0, 2, 0x02, 0x00, 1 };          /* - | skip 2, run 1 */
    ULONG c = begin("DLTA"), i;
    ULONG ops0 = 64, ops1 = ops0 + sizeof o0, dat0 = 76, dat1 = dat0 + 12;

    put4(ops0);
    put4(ops1);
    for (i = 2; i < 8; i++)
        put4(0);
    put4(dat0);
    put4(dat1);
    for (i = 10; i < 16; i++)
        put4(0);
    for (i = 0; i < sizeof o0; i++)
        put1(o0[i]);
    for (i = 0; i < sizeof o1; i++)
        put1(o1[i]);
    put1(0);                            /* to 76 */
    put4(0x11223344);
    put4(0x55667788);
    put4(0x99aabbcc);
    put4(0xdeadbeef);
    end(c);
}

/* ANIM5 DLTA of the wide ANIM (32 pixels: 4 byte columns): the run
   counts 1, 127, 255 and 0 (256 rows, BUG(orig) #508 as the original),
   the copy counts 1, 2, 127 and 0 ($80: 256 values), skips of 1, 3 and
   127, an empty column and columns of 256 rows */
static void dlta5w(void)
{
    ULONG c = begin("DLTA"), i, p1;

    put4(64);
    put4(0);                            /* plane 1's offset, below */
    for (i = 2; i < 16; i++)
        put4(0);
    /* plane 0 */
    put1(4);                            /* run 1, copy 1, skip 127, run 127 */
    put1(0x00); put1(1); put1(0xa1);
    put1(0x81); put1(0xb1);
    put1(0x7f);
    put1(0x00); put1(127); put1(0xa2);
    put1(2);                            /* run 255, copy 1 */
    put1(0x00); put1(255); put1(0xa3);
    put1(0x81); put1(0xb2);
    put1(1);                            /* run 0 (256) */
    put1(0x00); put1(0); put1(0xa4);
    put1(1);                            /* copy 0 (256) */
    put1(0x80);
    for (i = 0; i < 256; i++)
        put1(i * 5 + 3);
    /* plane 1 */
    p1 = tlen - (c + 4);                /* from the DLTA's body */
    put1(3);                            /* copy 127, skip 3, run 2 */
    put1(0xff);
    for (i = 0; i < 127; i++)
        put1(i * 3 + 0x40);
    put1(0x03);
    put1(0x00); put1(2); put1(0xa5);
    put1(0);                            /* empty */
    put1(2);                            /* skip 1, copy 2 */
    put1(0x01);
    put1(0x82); put1(0xc1); put1(0xc2);
    put1(3);                            /* skip 127, skip 127, run 1 */
    put1(0x7f);
    put1(0x7f);
    put1(0x00); put1(1); put1(0xa6);
    put1(0);                            /* to an even length (no pad byte) */
    tpl[c + 8] = (UBYTE)(p1 >> 24);
    tpl[c + 9] = (UBYTE)(p1 >> 16);
    tpl[c + 10] = (UBYTE)(p1 >> 8);
    tpl[c + 11] = (UBYTE)p1;
    end(c);
}

static void deltaframe(UBYTE op, BOOL withcmap, UBYTE v)
{
    ULONG f = begin("FORM");

    putid("ILBM");
    anhd(op);
    if (withcmap)
        cmap(0x40);
    if (op == 7)
        dlta7();
    else
        dlta5(v);
    end(f);
}

/* the frame of the wide ANIM: ANHD operation 5, dlta5w() */
static void deltaframew(void)
{
    ULONG f = begin("FORM");

    putid("ILBM");
    anhd(5);
    dlta5w();
    end(f);
}

/* the ANIMs the test uses (offsets in tpl) */
static ULONG a_full, a_one, a_two, a_nobmhd, a_late, a_noform, a_ilbm, a_noilbm, a_wide;

static void build(void)
{
    ULONG a, c;

    tlen = 0;
    a_full = tlen;                      /* six frames */
    a = begin("FORM");
    putid("ANIM");
    frame1(TRUE);
    deltaframe(5, FALSE, 0x5a);
    deltaframe(5, TRUE, 0x6b);
    deltaframe(7, FALSE, 0);
    deltaframe(65, FALSE, 0x7c);
    deltaframe(3, FALSE, 0);
    end(a);

    a_one = tlen;                       /* one frame */
    a = begin("FORM");
    putid("ANIM");
    frame1(TRUE);
    end(a);

    a_two = tlen;                       /* two frames */
    a = begin("FORM");
    putid("ANIM");
    frame1(TRUE);
    deltaframe(5, FALSE, 0x3c);
    end(a);

    a_nobmhd = tlen;                    /* no BMHD anywhere */
    a = begin("FORM");
    putid("ANIM");
    frame1(FALSE);
    deltaframe(5, FALSE, 0x5a);
    end(a);

    a_late = tlen;                      /* a BMHD in the ANIM behind frame 1 */
    a = begin("FORM");
    putid("ANIM");
    frame1(FALSE);
    bmhd(48, 6, 1);
    deltaframe(5, FALSE, 0x2d);
    end(a);

    a_noilbm = tlen;                    /* the first chunk no FORM */
    a = begin("FORM");
    putid("ANIM");
    c = begin("ANNO");
    putid("text");
    putid("XXXX");
    end(c);
    frame1(TRUE);
    end(a);

    a_ilbm = tlen;                      /* a FORM ILBM, not ANIM */
    frame1(TRUE);

    a_noform = tlen;                    /* no FORM, no ID at +8 */
    putid("JUNK");
    put4(8);
    putid("NONE");
    put4(0);

    a_wide = tlen;                      /* 32 x 256, two delta frames */
    a = begin("FORM");
    putid("ANIM");
    frame1w(TRUE, 32, 256);
    deltaframew();
    deltaframew();
    end(a);
}

/* ------------------------------------------------------------ bitmaps */

#define PLANESZ 256
#define PLANEAT 32                      /* the plane in its buffer */
static UBYTE planes[2][PLANESZ];
static union { ULONG l[16]; UWORD w[32]; } bmobj;      /* the bitmap object */

static void resetbitmap(void)
{
    int p, i;

    for (p = 0; p < 2; p++)
        for (i = 0; i < PLANESZ; i++)
            planes[p][i] = (UBYTE)(0x80 ^ (i * 7 + p));
    memset(&bmobj, 0, sizeof bmobj);
    bmobj.w[0] = 8;           /* ebwidth */
    bmobj.w[1] = 8;           /* height */
    bmobj.w[2] = 2;           /* depth */
    bmobj.l[2] = (ULONG)&planes[0][PLANEAT];
    bmobj.l[3] = (ULONG)&planes[1][PLANEAT];
}

/* the second bitmap: ebwidth 6 (the wide ANIM's 4 byte columns and 2
   bytes more), 256 rows, 2 planes */
#define WMOD 6
#define WROWS 256
#define WPLANEAT 32
#define WPLANESZ (WPLANEAT + WMOD * WROWS + 32)
static UBYTE wplanes[2][WPLANESZ];
static union { ULONG l[16]; UWORD w[32]; } wbmobj;

static void resetwide(void)
{
    int p, i;

    for (p = 0; p < 2; p++)
        for (i = 0; i < WPLANESZ; i++)
            wplanes[p][i] = (UBYTE)(0x80 ^ (i * 7 + p));
    memset(&wbmobj, 0, sizeof wbmobj);
    wbmobj.w[0] = WMOD;
    wbmobj.w[1] = WROWS;
    wbmobj.w[2] = 2;
    wbmobj.l[2] = (ULONG)&wplanes[0][WPLANEAT];
    wbmobj.l[3] = (ULONG)&wplanes[1][WPLANEAT];
}

/* the wide planes whole (the bytes around them, the 2 bytes behind the
   columns), then each of the 4 columns of each plane */
static void wide_state(void)
{
    static UBYTE col[WROWS];
    char buf[32];
    int p, c, r;

    for (p = 0; p < 2; p++) {
        sprintf(buf, "wide plane %d", p);
        OBSBYTES(buf, wplanes[p], WPLANESZ);
        for (c = 0; c < 4; c++) {
            for (r = 0; r < WROWS; r++)
                col[r] = wplanes[p][WPLANEAT + r * WMOD + c];
            sprintf(buf, "wide plane %d column %d", p, c);
            OBSBYTES(buf, col, WROWS);
        }
    }
    OBS("RIPackLib calls", nplog);
    nplog = 0;
}

static void same_state(void)
{
    int i;
    char buf[30];

    OBSBYTES("planes", planes, sizeof planes);
    OBS("RIPackLib calls", nplog);
    for (i = 0; i < nplog && i < 16; i++) {
        sprintf(buf, "RIPackLib call %d", i);
        OBS(buf, plog[i].fn);
        OBS(buf, plog[i].d0);
        OBS(buf, plog[i].d1);
        OBS(buf, plog[i].d2);
        OBS(buf, plog[i].d3);
    }
    nplog = 0;
}

/* ------------------------------------------------------------ calls */

static ULONG at(ULONG off)
{
    return (ULONG)anim + off;
}

static void info(const char *what, ULONG off)
{
    static const char *const r[] = { "RIAnimDepth", "RIAnimWidth", "RIAnimHeight" };
    int i;

    for (i = 0; i < 3; i++) {
        ROUT = r[i];
        sprintf(VEC, "%s", what);
        DO1(ENT(LIB, E_DEPTH + i, 0), R.d[0] = at(off));
        OBS("d0", R.d[0]);
        same_state();
    }
}

static void count(void)
{
    ROUT = "RIAnimFrameCount";
    DO1(ENT(LIB, E_COUNT, 0), (void)0);
    OBS("d0", R.d[0]);
}

static void next(void)
{
    ROUT = "RINextAnimFrame";
    DO1(ENT(LIB, E_NEXT, 0), R.d[0] = 0x5a5a5a03; R.a[0] = (ULONG)bmobj.l);
    OBS("d0", R.d[0]);
    same_state();
}

/* RINextAnimFrame on the second bitmap */
static void nextwide(const char *what)
{
    ROUT = "RINextAnimFrame";
    sprintf(VEC, "%s", what);
    DO1(ENT(LIB, E_NEXT, 0), R.d[0] = 0x5a5a5a03; R.a[0] = (ULONG)wbmobj.l);
    OBS("d0", R.d[0]);
    wide_state();
}

static void loop(ULONG on)
{
    ROUT = "AnimLoop";
    sprintf(VEC, "$%08lX", on);
    DO1(ENT(LIB, E_LOOP, 0), R.d[0] = on);
}

/* RIAnimInit form 0 (address,bitmap#,palette#) */
static void init0(const char *what, ULONG off)
{
    ROUT = "RIAnimInit";
    sprintf(VEC, "%s", what);
    DO1(ENT(LIB, E_INIT, 0), R.d[0] = at(off); R.d[1] = 3; R.d[2] = 4);
    OBS("d0", R.d[0]);
    same_state();
}

int main(int argc, char **argv)
{
    static const char *names[] = { LIB, NULL };
    int i;

    if (argc < 2) {
        printf("usage: rianimlib DIR\n");
        return 20;
    }
    sysload_stubs = stubs;
    if (!load_set(argv[1], names)) {
        sysload_stubs = NULL;
        return 20;
    }
    sysload_stubs = NULL;
    KEEPS("RIAnimFrameCount", d1-d7|a2|a3|a6);
    KEEPS("RINextAnimFrame", d1-d7|a0-a3|a6);
    KEEPS("RIAnimDepth", d1-d7|a1|a3|a6);
    KEEPS("RIAnimWidth", d1-d7|a1|a3|a6);
    KEEPS("RIAnimHeight", d1-d7|a1|a3|a6);
    KEEPS("RIAnimInit", d4-d6|a1|a3|a6);
    KEEPS("AnimLoop", d0-d7|a0-a3|a6);
    KEEPS("RIAnimInit offset", d3-d6|a1|a3|a6);
    KEEPS("RIAnimInit x,y", d4|d5|a1|a3|a6);
    KEEPS("init", d0-d7|a0-a3|a6);      /* the C build only (the original has none) */
    build();
    if (tlen > ANIMSZ) {
        check("rianimlib: the ANIMs fit", FALSE);
        return 20;
    }
    memcpy(anim, tpl, tlen);
    resetbitmap();
    DONTCARE = 1;                       /* d0: the result, compared */
    strcpy(VEC, "");

    /* before RIAnimInit */
    count();
    next();
    info("ANIM", a_full);
    info("no FORM", a_noform);
    info("FORM ILBM", a_ilbm);
    info("first chunk no FORM", a_noilbm);
    info("no BMHD", a_nobmhd);
    info("BMHD behind frame 1", a_late);

    /* failing */
    init0("no FORM", a_noform);
    count();
    init0("FORM ILBM", a_ilbm);
    count();
    init0("first chunk no FORM", a_noilbm);
    count();                            /* fixed #512: 0 (the original: the ANIM is kept) */
    init0("no BMHD", a_nobmhd);
    count();
    init0("BMHD behind frame 1", a_late);
    count();
    next();

    /* the six frames, AnimLoop on (the default) */
    resetbitmap();
    init0("six frames", a_full);
    count();
    for (i = 0; i < 9; i++)
        next();
    loop(0x5a5a5a00);                   /* off: the low byte */
    for (i = 0; i < 5; i++)
        next();
    loop(0x00000101);                   /* on */
    next();
    loop(0);
    next();

    /* an offset; x,y */
    resetbitmap();
    ROUT = "RIAnimInit offset";
    strcpy(VEC, "offset 9");
    DO1(ENT(LIB, E_INIT, 1), R.d[0] = at(a_full); R.d[1] = 0x5a5a5a01;
        R.d[2] = 0x5a5a5a02; R.d[3] = 9);
    OBS("d0", R.d[0]);
    same_state();
    loop(1);
    for (i = 0; i < 6; i++)
        next();
    resetbitmap();
    ROUT = "RIAnimInit x,y";
    strcpy(VEC, "x 17 y 1");
    DO1(ENT(LIB, E_INIT, 2), R.d[0] = at(a_full); R.d[1] = 5 * 64;
        R.d[2] = 6; R.d[3] = 17; R.d[4] = 0x5a5a0001;
        R.a[0] = (ULONG)bmobj.l);
    OBS("d0", R.d[0]);
    same_state();
    for (i = 0; i < 6; i++)
        next();
    ROUT = "RIAnimInit x,y";
    strcpy(VEC, "DIVU overflow, x -24");
    DO1(ENT(LIB, E_INIT, 2), R.d[0] = at(a_full); R.d[1] = 0x01000007;
        R.d[2] = 6; R.d[3] = (ULONG)-24; R.d[4] = 3;
        R.a[0] = (ULONG)bmobj.l);
    OBS("d0", R.d[0]);
    same_state();

    /* short anims: the safety nets */
    resetbitmap();
    init0("one frame", a_one);
    count();
    next();
    next();
    init0("two frames", a_two);
    count();
    for (i = 0; i < 4; i++)
        next();
    loop(0);                            /* AnimLoop Off at the end of the run */

    /* a second run of a program with the library still loaded (from the
       editor): init (if the set has one), then RIAnimFrameCount and
       RINextAnimFrame before any RIAnimInit (the animation of the run
       before is still in the buffer), then the six frames past the end
       (AnimLoop not set in this run) */
    ROUT = "init";
    strcpy(VEC, "second run");
    if (ENT(LIB, E_LIBINIT, 0))
        DO1(ENT(LIB, E_LIBINIT, 0), (void)0);
    count();
    next();
    resetbitmap();
    init0("second run", a_full);
    for (i = 0; i < 6; i++)
        next();

    /* a second width: the wide ANIM on a bitmap of 6 bytes per row, the
       counts 1, 127, 255 and 0 (256); the second frame plays the same
       DLTA again; the first bitmap reset (the second run leaves it as
       fixed #1107 plays it, unlike the original) */
    resetbitmap();
    resetwide();
    init0("wide", a_wide);
    nextwide("wide frame 2");
    nextwide("wide frame 3");

    return rwe_done("rianimlib");
}
