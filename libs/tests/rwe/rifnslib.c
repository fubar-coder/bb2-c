/*
 * rwe rifnslib - the FNS library: the C build or the CD original
 * (BSS2 RIFNSLIB.OBJ), one set as LIBSET says, observed as cases
 * (rwecmp.h; the expected data
 * libs/tests/expected/rwe_rifnslib.txt).
 *
 *   rifnslib DIR     (DIR with rifnslib .obj or .orig)
 *
 * Text is printed into a bitmap in memory (one buffer with the
 * planes and guards): observed after every call are
 * the whole buffer, FNSPrint's end position (the words at a0), d0 and the
 * kept registers.  Fonts: the built-in one (slot 0) and
 * fonts made here, 16, 32, 48 and 64 pixels wide (random glyphs, widths
 * 0..width).  RIAmosFuncLib is not loaded: stubs (sysload_stubs) take
 * the place of BLoad, Start, Length, Erase and BankLimit (a bank table,
 * 50 banks unless a case sets 80) and record the calls.
 *
 * Covered: FNSOutput both forms, depths 1..8; FNSClip/FNSClipOutput;
 * FNSPrint/FNSShadowPrint all forms with all 16 prefs (centred, bold,
 * underlined, right aligned), colours, chr$(1) colour changes, planes on
 * shared memory (the order of their writes), tabs
 * (FNSSetTab), new lines (also leading and double ones: the binary's
 * missing guard), zero-width characters, codes from 160 (fixed #657: a
 * space; the original ended the text) and behind the font, x on every
 * bit position, near xmax, below xmin, rows clipped at ymin/ymax (the
 * 48/64 pixel fonts: fixed #656), an empty text (fixed #659: in the
 * original underline 1 pixel, the centring by -32767), FNSOrigin;
 * FNSLength both forms (the short one: FNSPrefs' prefs, fixed #661; the
 * original took the last FNSPrint's) and its font number 16, 17, -1, -2
 * (fixed #660: & 15; the original read the variables and the font of the
 * block); FNSHeight/Width/Underline, InstallFNS (and a non-FNS address;
 * the form with a character count, which the original does not have, if
 * the set's library has it), RemoveFNS, FNSSlot, FNSInk, FNSPrefs,
 * FNSVersion (inline), FNSLoad (ok, BLoad fails, Start 0, a file without
 * "FNS.", one of height 0, one of 40 glyphs printed with later codes,
 * BankLimit 80) and FNSUnload (also of a slot never loaded); a second run
 * (init, as from the editor with the library still loaded): the slots,
 * FNSPrint before FNSOutput (the bitmap of the run before), the short
 * forms of FNSPrint and FNSLength with the prefs, ink and tab size the
 * run before left.  Not covered: FNSPrint without a bitmap in the first
 * run (a crash), depth 0 or above 8 and bitmaps with flags (the bitstack
 * overrun), FNSSetTab 0 (division by zero), x below 0 with xmin below 0
 * (writes 64 KB away).
 */
#include "rwecmp.h"
#include <exec/memory.h>

#define LIB "rifnslib"
#define BPR 40                          /* 320 pixels */
#define ROWS 64
#define PLANE (BPR * ROWS)
#define GUARD 256
#define BMSZ (GUARD + 8 * PLANE + GUARD)
/* The loaded files' buffer.  The original draws 65536 rows of a font of
   height 0 (#663), 6 bytes each for the 48 pixel font at 10000, so it reads
   that far behind the file: 0 there, whatever the memory's layout */
#define BANKSZ (20000 + 6 * 65536UL)

enum { PRINT, INSTALL, OUTPUT, INK, PREFS, HEIGHT, CLIP, CLIPOUT, REMOVE, UNDERL, LENGTH,
       VERSION, ORIGIN, WIDTH, LOAD, SLOT, UNLOAD, SETTAB, SHADOW, FINIT, INIT };

static UBYTE *bmbuf;              /* the planes */
static UWORD bm[4 + 16];          /* struct BitMap */
static UBYTE *font[5];             /* the test fonts */
static ULONG fontsz[5];
static const char *VECSTR;

/* -------------------------------------------------------- RIAmosFuncLib */

/* A bank table as RIAmosFuncLib keeps it: BLoad (form 1) puts the file
   (`loadsrc`, `loadsz`: font[1] unless a case says otherwise) into the
   one buffer `bank` and enters it as bank b; Start/Length read the table,
   Erase clears the entry; BankLimit (both forms: one token) returns
   `banklimit`.  Every call is recorded. */
enum { BLOAD = 1, START, ERASE, LENGTH_, BANKLIMIT };
#define NBANKS 80
#define NFLOG 16
static struct { int fn; ULONG d0, d1; } flog[NFLOG];
static int nflog, bloadfail, startnull;
static UBYTE *bank;
static const UBYTE *loadsrc;
static ULONG loadsz, banklimit = 50;
static ULONG bankstart[NBANKS], banklen[NBANKS];

static void flogit(int fn, ULONG d0, ULONG d1)
{
    if (nflog < NFLOG) {
        flog[nflog].fn = fn;
        flog[nflog].d0 = d0;
        flog[nflog].d1 = d1;
        nflog++;
    }
}

static ULONG __attribute__((used)) st_bload(ULONG name __asm("d0"), ULONG b __asm("d1"))
{
    flogit(BLOAD, strcmp((const char *)name, "RAM:font"), b);
    if (bloadfail)
        return 0;
    memcpy(bank, loadsrc, loadsz);
    if (b < NBANKS) {
        bankstart[b] = (ULONG)bank;
        banklen[b] = loadsz;
    }
    return (ULONG)-1;
}

static ULONG __attribute__((used)) st_start(ULONG b __asm("d0"))
{
    flogit(START, b, 0);
    if (startnull || b >= NBANKS)
        return 0;
    return bankstart[b];
}

static ULONG __attribute__((used)) st_length(ULONG b __asm("d0"))
{
    flogit(LENGTH_, b, 0);
    return b < NBANKS ? banklen[b] : 0;
}

static void __attribute__((used)) st_erase(ULONG b __asm("d0"))
{
    flogit(ERASE, b, 0);
    if (b < NBANKS)
        bankstart[b] = banklen[b] = 0;
}

static ULONG __attribute__((used)) st_banklimit(void)
{
    flogit(BANKLIMIT, banklimit, 0);
    return banklimit;
}

static const struct stub stubs[] = {
    { (75 << 7) + 15, (APTR)st_bload },
    { (75 << 7) + 17, (APTR)st_start },
    { (75 << 7) + 18, (APTR)st_length },
    { (75 << 7) + 19, (APTR)st_erase },
    { (75 << 7) + 36, (APTR)st_banklimit },
    { 0, NULL }
};

/* ------------------------------------------------------------- helpers */

static ULONG fnsslot(void)
{
    struct regs r;
    ULONG popped;
    markregs(&r);
    callstk(entry_form(getlib(&loaded, LIB), SLOT, 0), &r, NULL, 0, &popped);
    return r.d[0];
}

/* a font: width fw, height h, random glyphs and widths 0..fw */
static ULONG mkfont(UBYTE *f, UWORD fw, UWORD h, UWORD under)
{
    UWORD multi = (UWORD)(fw / 8 * h);
    ULONG i, n = 256 + 128UL * multi;
    for (i = 0; i < n; i++)
        f[i] = (UBYTE)rnd();
    memcpy(f, "FNS.", 4);
    *(UWORD *)(f + 4) = h;
    *(UWORD *)(f + 6) = fw;
    *(UWORD *)(f + 8) = under;
    *(UWORD *)(f + 10) = multi;
    for (i = 32; i < 160; i++)
        f[i] = (UBYTE)(rnd() % 4 == 0 ? 0 : rnd() % (fw + 1));
    f[' '] = (UBYTE)(fw / 2);
    return n;
}

static void same_bitmap(void)
{
    OBSBYTES("bitmap", bmbuf, BMSZ);
}

static void output(int depth, int form)
{
    int i;
    bm[0] = BPR;
    bm[1] = ROWS;
    bm[2] = (UWORD)depth;               /* Flags 0, Depth */
    bm[3] = 0;
    for (i = 0; i < 8; i++)
    {
        ULONG pa = (ULONG)(bmbuf + GUARD + i * PLANE);
        bm[4 + 2 * i] = (UWORD)(pa >> 16);
        bm[5 + 2 * i] = (UWORD)pa;
    }
    ROUT = "FNSOutput";
    sprintf(VEC, "depth %d form %d", depth, form);
    DO1(ENT(LIB, OUTPUT, form), R.a[0] = (ULONG)bm; R.d[0] = 0x5a000003;
        R.d[1] = form ? 0x5a000001 : 0x5a000000);
}

static void clip(WORD x0, WORD y0, WORD x1, WORD y1)
{
    ROUT = "FNSClip";
    sprintf(VEC, "%d,%d,%d,%d", x0, y0, x1, y1);
    DO1(ENT(LIB, CLIP, 0), R.d[0] = 0x5a000000 | (UWORD)x0;
        R.d[1] = 0x5a000000 | (UWORD)y0; R.d[2] = 0x5a000000 | (UWORD)x1;
        R.d[3] = 0x5a000000 | (UWORD)y1);
}

static void stmt1(int e, int form, const char *name, ULONG d0)
{
    ROUT = name;
    sprintf(VEC, "%lX", d0);
    DO1(ENT(LIB, e, form), R.d[0] = d0);
}

/* the end position at a0 (relative to the block), or a0 itself */
static void endpos(ULONG a0in)
{
    OBS("a0", R.a[0] == a0in ? 1 : R.a[0] - fnsslot());
    if (R.a[0] != a0in) {
        OBS("end x", *(UWORD *)R.a[0]);
        OBS("end y", *(UWORD *)(R.a[0] + 2));
    }
}

/* FNSPrint (form 0/1) or FNSShadowPrint (form 0/1/2 as 10/11/12) */
static void print(int form, UWORD fnt, WORD x, WORD y, const char *str, UWORD prefs,
                  UWORD colour, UWORD shadow)
{
    int e = form >= 10 ? SHADOW : PRINT, f = form % 10;
    ROUT = e == SHADOW ? "FNSShadowPrint" : "FNSPrint";
    snprintf(VEC, sizeof VEC, "f%d font %u %d,%d \"%.20s\" prefs %X col %u/%u", f, fnt, x, y,
             str, prefs, colour, shadow);
    VECSTR = str;
    DO1(ENT(LIB, e, f), R.d[0] = 0x5a000000 | fnt; R.d[1] = 0x5a000000 | (UWORD)x;
        R.d[2] = 0x5a000000 | (UWORD)y; R.d[3] = (ULONG)str;
        if (f >= 1) { R.d[4] = 0x5a000000 | prefs; R.d[5] = 0x5a000000 | colour; }
        if (f >= 2) R.d[6] = 0x5a000000 | shadow);
    endpos(MARK(8));
    same_bitmap();
}

static void clear(void)
{
    memset(bmbuf, 0x5a, BMSZ);
}

static void install(int slot, int f)
{
    ROUT = "InstallFNS";
    sprintf(VEC, "slot %d font %d", slot, f);
    DO1(ENT(LIB, INSTALL, 0), R.d[0] = (ULONG)slot; R.d[1] = (ULONG)font[f]);
    OBS("d0", R.d[0]);
}

static void fontfuncs(void)
{
    static const ULONG n[] = { 0, 1, 2, 3, 4, 5, 9, 15, 0x5a000010, 0x5a000005 };
    static const char *rn[] = { "FNSHeight", "FNSWidth", "FNSUnderline" };
    static const int en[] = { HEIGHT, WIDTH, UNDERL };
    unsigned i, k;
    for (k = 0; k < 3; k++)
        for (i = 0; i < sizeof n / sizeof n[0]; i++) {
            ROUT = rn[k];
            sprintf(VEC, "%lX", n[i]);
            DO1(ENT(LIB, en[k], 0), R.d[0] = n[i]);
            OBS("d0", R.d[0]);
        }
}

static void length(int form, ULONG n, const char *str, UWORD prefs)
{
    ROUT = "FNSLength";
    snprintf(VEC, sizeof VEC, "f%d font %lX \"%.20s\" prefs %X", form, n, str, prefs);
    DO1(ENT(LIB, LENGTH, form), R.d[0] = n; R.d[1] = (ULONG)str;
        if (form) R.d[2] = 0x5a000000 | prefs);
    OBS("d0", R.d[0]);
}

/* FNSLoad("RAM:font",slot) through the stubs (case n), its calls, the
   slots, a print with font pslot */
static void load(unsigned n, ULONG slot, UWORD pslot)
{
    static const char name[] = "RAM:font";
    int t;
    nflog = 0;
    ROUT = "FNSLoad";
    sprintf(VEC, "case %u", n);
    DO1(ENT(LIB, LOAD, 0), R.d[0] = (ULONG)name; R.d[1] = slot);
    OBS("d0", R.d[0]);
    OBS("calls", nflog);
    for (t = 0; t < nflog; t++) {
        OBS("call", flog[t].fn);
        OBS("call d0", flog[t].d0);
        OBS("call d1", flog[t].d1);
    }
    fontfuncs();
    print(1, pslot, 30, 30, "loaded", 0, 1, 0);
}

/* FNSUnload slot through the stubs: the bank it erases */
static void unload(ULONG slot)
{
    int t;
    nflog = 0;
    stmt1(UNLOAD, 0, "FNSUnload", slot);
    OBS("calls", nflog);
    OBS("erase bank", nflog ? flog[0].d0 : 0xffffffffUL);
    for (t = 1; t < nflog; t++) {
        OBS("call", flog[t].fn);
        OBS("call d0", flog[t].d0);
    }
    fontfuncs();
}

static const char *texts[] = {
    "Hello, World!",
    "",
    "\n",
    "a\n\nb",
    "\nleading",
    "tab\there\t!",
    "col\001\003our\001\005s",
    "high \240 ends",
    "ctrl \002 ends",
    "line one\nline two\nthree",
    "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
    "!\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz",
    /* ALLCODES (the last): the codes behind 'z' too - the built-in font
       has glyphs up to 'z' only, the others are read behind it (the
       original's code: the DIFF), so not with font 0 */
    "{|}~\177\200\217\237 the codes up to 159",
};
#define NTEXTS (sizeof texts / sizeof texts[0])

int main(int argc, char **argv)
{
    static const char *names[] = { LIB, NULL };
    static const UWORD fws[5] = { 16, 32, 48, 64, 24 };
    static const UWORD fhs[5] = { 9, 12, 7, 10, 8 };
    unsigned i, t;
    int f, d;

    if (argc < 2) {
        printf("usage: rifnslib DIR\n");
        return 20;
    }
    sysload_stubs = stubs;
    if (!load_set(argv[1], names)) {
        sysload_stubs = NULL;
        return 20;
    }
    sysload_stubs = NULL;
    KEEPS("init", d0-d7|a1-a3|a6);
    KEEPS("finit", d0-d7|a0-a3|a6);
    KEEPS("FNSVersion", d1-d7|a0-a3|a6);
    KEEPS("FNSHeight", d1-d7|a1-a3|a6);
    KEEPS("FNSWidth", d1-d7|a1-a3|a6);
    KEEPS("FNSUnderline", d1-d7|a1-a3|a6);
    KEEPS("InstallFNS", d1-d7|a1-a3|a6);
    KEEPS("RemoveFNS", d1-d7|a1-a3|a6);
    KEEPS("FNSOutput", d2-d6|a0-a3|a6);
    KEEPS("FNSClipOutput", d1-d7|a1-a3|a6);
    KEEPS("FNSClip", d1|d3-d7|a0-a3|a6);
    KEEPS("FNSPrint", d0|d1|d6|a1-a3|a6);
    KEEPS("FNSShadowPrint", a1-a3|a6);
    KEEPS("FNSInk", d0-d7|a0-a3|a6);
    KEEPS("FNSPrefs", d0-d7|a0-a3|a6);
    KEEPS("FNSOrigin", d0-d7|a0-a3|a6);
    KEEPS("FNSSetTab", d0-d7|a0-a3|a6);
    KEEPS("FNSLength", d1|d3-d7|a0-a3|a6);
    KEEPS("FNSLoad", d2|d3|d6|d7|a2|a3|a6);
    KEEPS("FNSUnload", d2|d3|d5-d7|a1-a3|a6);
    bmbuf = AllocMem(BMSZ, MEMF_PUBLIC);
    bank = AllocMem(BANKSZ, MEMF_PUBLIC | MEMF_CLEAR);
    for (f = 0; f < 5; f++) {
        font[f] = AllocMem(20000, MEMF_PUBLIC | MEMF_CLEAR);  /* behind the glyphs: 0 */
        fontsz[f] = mkfont(font[f], fws[f], fhs[f], (UWORD)(fhs[f] - 2 + f % 2 * 4));
    }
    clear();

    ROUT = "init";
    strcpy(VEC, "");
    DO1(ENT(LIB, INIT, 0), (void)0);
    BOTH("slot 0 = the built-in font", *(ULONG *)fnsslot() == fnsslot() + 64);
    OBSBYTES("built-in font", (const UBYTE *)(fnsslot() + 64), 1712);
    {   /* FNSVersion: inline, the code behind $A000,len */
        ROUT = "FNSVersion";
        BOTH("inline", W(ENT(LIB, VERSION, 0)) == 0xa000);
        OBS("inline length", W(ENT(LIB, VERSION, 0) + 2));
        DO1(ENT(LIB, VERSION, 0) + 4, (void)0);
        OBS("d0", R.d[0]);
    }

    fontfuncs();
    install(1, 0);
    install(2, 1);
    install(3, 2);
    install(4, 3);
    install(5, 4);
    install(0x5a000017, 0);             /* slot 7 */
    ROUT = "InstallFNS";
    strcpy(VEC, "no FNS");
    DO1(ENT(LIB, INSTALL, 0), R.d[0] = 6; R.d[1] = (ULONG)bmbuf);
    OBS("d0", R.d[0]);
    fontfuncs();
    stmt1(REMOVE, 0, "RemoveFNS", 0x5a000017);
    fontfuncs();

    /* depths, both FNSOutput forms, every font and text */
    for (d = 1; d <= 8; d++) {
        output(d, d & 1);
        if (!(d & 1)) {
            ROUT = "FNSClipOutput";
            strcpy(VEC, "");
            DO1(ENT(LIB, CLIPOUT, 0), (void)0);
        }
        for (f = 0; f <= 5; f++) {
            clear();
            for (t = 0; t < NTEXTS; t++) {
                if (f == 0 && t == NTEXTS - 1)  /* see ALLCODES */
                    continue;
                print(t & 1, (UWORD)f, (WORD)(t * 7 + d), (WORD)(t * 3 + f), texts[t],
                      (UWORD)((t + d) & 15), (UWORD)(d * 3 + t), 0);
            }
        }
    }

    /* prefs and colours on one font each, x on every bit position */
    output(4, 1);
    for (f = 0; f <= 5; f++)
        for (i = 0; i < 16; i++) {
            clear();
            print(1, (UWORD)f, (WORD)(100 + i * 3), (WORD)(10 + i), "Prefs AbC\tx", (UWORD)i,
                  (UWORD)(i ^ 5), 0);
            print(1, (UWORD)f, (WORD)(i * 5), 30, "", (UWORD)i, 3, 0);
            print(1, (UWORD)f, 300, 40, "near the edge", (UWORD)i, 15, 0);
        }

    /* clipping: rows at ymin/ymax, x below xmin (x rounded to 16) */
    for (f = 0; f <= 5; f++) {
        clear();
        clip(37, 20, 250, 30);
        print(1, (UWORD)f, 20, 15, "clipped top AND left", 4, 7, 0);
        print(1, (UWORD)f, 20, 26, "clipped bottom\nnext", 4, 6, 0);
        print(1, (UWORD)f, 240, 22, "right", 0, 5, 0);
        clip(0, 0, 320, 63);
        print(1, (UWORD)f, 3, 58, "below the bitmap", 0, 5, 0);
        ROUT = "FNSClipOutput";
        strcpy(VEC, "");
        DO1(ENT(LIB, CLIPOUT, 0), (void)0);
    }

    /* settings: ink, prefs, origin, tab size; the forms without them */
    clear();
    stmt1(INK, 0, "FNSInk", 0x5a000006);
    stmt1(PREFS, 0, "FNSPrefs", 0x5a000005);
    print(0, 0, 10, 10, "ink and prefs", 0, 0, 0);
    ROUT = "FNSPrefs";
    DO1(ENT(LIB, PREFS, 1), R.d[0] = 0x5a00000a; R.d[1] = 0x5a000003);
    print(0, 2, 200, 10, "prefs 2", 0, 0, 0);
    ROUT = "FNSOrigin";
    DO1(ENT(LIB, ORIGIN, 1), R.d[0] = 0x5a000011; R.d[1] = 0x5a000007);
    print(0, 1, 10, 20, "origin", 0, 0, 0);
    stmt1(SETTAB, 0, "FNSSetTab", 0x5a000050);
    print(1, 3, 10, 30, "a\tb\tc\td", 1, 2, 0);
    stmt1(SETTAB, 0, "FNSSetTab", 7);
    print(1, 0, 5, 40, "\ta\t\tb\t", 4, 3, 0);
    ROUT = "FNSOrigin";
    DO1(ENT(LIB, ORIGIN, 0), (void)0);
    print(1, 1, 10, 50, "origin 0", 2, 1, 0);

    /* FNSShadowPrint, three forms */
    for (f = 0; f <= 5; f++) {
        clear();
        print(10, (UWORD)f, 10, 5, "shadow 0", 0, 0, 0);
        print(11, (UWORD)f, 10, 20, "shadow 1\nnew line", 7, 3, 0);
        print(12, (UWORD)f, 100, 40, "shadow 2", 13, 2, 5);
        print(12, (UWORD)f, 100, 50, "", 4, 2, 5);
    }

    /* FNSLength: both forms (form 0 takes the last print's prefs), the
       unmasked number reading the block */
    for (t = 0; t < NTEXTS; t++)
        for (f = 0; f <= 6; f++) {
            length(1, 0x5a000000 | (ULONG)f, texts[t], (UWORD)(t * 3));
            length(0, 0x5a000000 | (ULONG)f, texts[t], 0);
        }
    print(1, 0, 10, 10, "bold", 2, 1, 0);
    length(0, 2, "bold?", 0);
    length(1, 0x10, "x", 0);
    length(1, 0x11, "x", 0);
    length(1, 0xffff, "x", 0);
    length(1, 0xfffe, "x", 0);

    /* FNSLoad / FNSUnload through the stubs */
    {
        static const ULONG slots[] = { 9, 0x5a000019, 3 };
        loadsrc = font[1];
        loadsz = fontsz[1];
        for (i = 0; i < 5; i++) {
            bloadfail = i == 3;
            startnull = i == 4;
            load(i, slots[i % 3], 9);
        }
        bloadfail = startnull = 0;
        unload(0x5a000019);

        /* files that are no font: no "FNS.", a height of 0; a font
           file of 40 glyphs (codes 32..71: a text with later codes);
           BankLimit 80 (bank 55 + slot exists); the slots unloaded,
           one that was never loaded */
        memcpy(bank + 10000, font[2], fontsz[2]);
        memcpy(bank + 10000, "FNX.", 4);
        loadsrc = bank + 10000;
        loadsz = fontsz[2];
        load(5, 4, 4);
        memcpy(bank + 10000, font[2], fontsz[2]);
        *(UWORD *)(bank + 10000 + 4) = 0;
        load(6, 0x5a000006, 6);
        loadsrc = font[1];
        loadsz = 256 + 40UL * *(const UWORD *)(font[1] + 10);
        load(7, 0x5a000007, 7);
        print(1, 7, 30, 40, "abc FGH xyz", 0, 2, 0);
        length(1, 7, "abc FGH xyz", 0);
        loadsz = fontsz[1];
        banklimit = 80;
        load(8, 0x5a00000b, 11);
        banklimit = 50;
        unload(4);
        unload(6);
        unload(7);
        unload(11);
        unload(12);
    }

    /* InstallFNS(fontnum,address,characters): a form the original does
       not have (the set's library may lack it): font 1 (128 glyphs) as
       40, 0 and 300 characters, printed and measured with codes behind
       the 40th */
    if (ENT(LIB, INSTALL, 1)) {
        static const ULONG nchars[] = { 40, 0, 300 };
        for (i = 0; i < 3; i++) {
            ROUT = "InstallFNS";
            sprintf(VEC, "slot 8 font 1 characters %lu", nchars[i]);
            DO1(ENT(LIB, INSTALL, 1), R.d[0] = 8; R.d[1] = (ULONG)font[1];
                R.d[2] = 0x5a000000 | nchars[i]);
            OBS("d0", R.d[0]);
            clear();
            print(1, 8, 10, 10 + 10 * i, "abc FGH xyz \240\377", 0, 3, 0);
            length(1, 8, "abc FGH xyz \240\377", 0);
        }
        stmt1(REMOVE, 0, "RemoveFNS", 8);
    }

    /* planes on shared memory: plane 1 = plane 0, then plane 2 = plane 0
       + 2 bytes (a row's long writes overlap): the planes of a row are
       written in their order, so the last plane's write stays; colours
       whose bits differ between those planes, a colour change inside the
       line */
    for (i = 0; i < 2; i++) {
        static const UWORD cols[] = { 1, 2, 5, 6 };
        ULONG pa = (ULONG)(bmbuf + GUARD) + (i ? 2 : 0);
        int k = i ? 2 : 1, c;
        output(3, 1);
        bm[4 + 2 * k] = (UWORD)(pa >> 16);
        bm[5 + 2 * k] = (UWORD)pa;
        for (f = 0; f <= 1; f++)
            for (c = 0; c < 4; c++) {
                clear();
                print(1, (UWORD)f, (WORD)(5 + 3 * c), (WORD)(10 + c),
                      i ? "near planes \001\002Ab" : "shared planes \001\005Ab", 0,
                      cols[c], 0);
            }
    }
    output(4, 1);                       /* the bitmap of the sections before */

    /* the settings the run leaves: prefs, ink, tab size, clip zone, the
       output bitmap and fonts in slots 1-15 */
    install(1, 0);
    stmt1(INK, 0, "FNSInk", 3);
    stmt1(PREFS, 0, "FNSPrefs", 5);
    stmt1(SETTAB, 0, "FNSSetTab", 7);
    clip(16, 8, 200, 40);

    ROUT = "finit";
    strcpy(VEC, "");
    DO1(ENT(LIB, FINIT, 0), (void)0);

    /* a second run of a program with the library still loaded (from the
       editor): init, then the slots, a print before FNSOutput (the
       bitmap of the run before is still allocated here), the short forms
       of FNSPrint and FNSLength with a tab, and the same after
       FNSOutput */
    ROUT = "init";
    strcpy(VEC, "second run");
    DO1(ENT(LIB, INIT, 0), (void)0);
    fontfuncs();
    clear();
    print(0, 1, 10, 10, "second\trun", 0, 0, 0);
    length(0, 1, "second\trun", 0);
    print(0, 0, 10, 20, "second\trun", 0, 0, 0);
    output(2, 1);
    clear();
    print(0, 0, 10, 20, "second\trun", 0, 0, 0);
    length(0, 0, "second\trun", 0);
    ROUT = "finit";
    strcpy(VEC, "second run");
    DO1(ENT(LIB, FINIT, 0), (void)0);
    FreeMem(bmbuf, BMSZ);
    FreeMem(bank, BANKSZ);
    for (f = 0; f < 5; f++)
        FreeMem(font[f], 20000);
    (void)VECSTR;
    return rwe_done(LIB);
}
