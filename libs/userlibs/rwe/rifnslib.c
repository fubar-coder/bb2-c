/*
 * rifnslib - RWE userlib 93 (Reflective Images, FNS Library 1.1):
 * bitmap fonts ("FNS." files) printed into a Blitz bitmap by the CPU.
 *
 * C translation of rwelibsrc/FNSLib/fns-library11.bb; reference BSS2
 * RIFNSLIB.OBJ, which is newer than the source (docs/rwelibs/README.md
 * 3.2): the binary has no `TST.w d5:BEQ exit` behind the width count (the
 * source's guard stops at a line that begins with chr$(10) and returns
 * a stale end position), two short branches (no behaviour), the corrected
 * help text of FNSShadowPrint and its own font data (below).  Notes:
 * docs/rwelibs/port/rifnslib.md.
 *
 * A font: "FNS." +4 height.w, +6 width in pixels (16, 32, 48, 64; any
 * other value is drawn as 16), +8 underline offset, +10 bytes per
 * character; the width table is indexed by the character code from +0;
 * the glyphs from +256, character c at (c - 32) * bytes per character,
 * one row after the other (1..4 words).  A font has the glyphs of the
 * codes 32 to its last code: FNSLoad takes it from the file size, the
 * new InstallFNS form from its character count, the old form takes 122
 * (the 91 glyphs of every known font, also the built-in one).
 * 16 font slots; slot 0 is the font built into the library (def_font).
 *
 *   FNSOutput bitmap[,clip]  the bitmap to print into (clip: FNSClipOutput)
 *   FNSClip xmin,ymin,xmax,ymax / FNSClipOutput   the clipping zone (x
 *                            rounded down to 16)
 *   FNSPrint font,x,y,a$[,prefs,colour]  prints; prefs bit 0 centred, 1
 *                            bold, 2 underlined, 3 right aligned; chr$(1)
 *                            + c changes the colour, chr$(9) tab,
 *                            chr$(10) a new line, chr$(0) and other codes
 *                            below 32 end the text, a code behind the
 *                            font's last is a space; a0 = the address of
 *                            the end x and y (words)
 *   FNSShadowPrint ...[,prefs,colour[,shadow]]  first in the shadow colour
 *                            at x+1,y+1, then normal
 *   FNSInk, FNSPrefs, FNSOrigin, FNSSetTab   settings
 *   InstallFNS(fontnum,address[,characters]), RemoveFNS, FNSLoad,
 *   FNSUnload, FNSSlot       font slots
 *                            (FNSLoad/FNSUnload: RIAmosFuncLib bank 55+n,
 *                            or the highest free one below BankLimit)
 *   FNSHeight, FNSWidth, FNSUnderline, FNSLength, FNSVersion
 *
 * The variables are one block in the original's order (struct fns): the
 * original's overruns stay inside it as there (bitstack written for a
 * depth above 8), and FNSPrint's a0 and FNSSlot point into it as in the
 * original.
 *
 * Assembler: the FNSPrint/FNSShadowPrint entries (the test for a bitmap,
 * the short forms' prefs and colour in d4/d5) and FNSVersion (an inline
 * routine); everything else is C behind thunks, with two inline blocks
 * in FNSPrint: the width count and the glyph rows of a 16 pixel font.
 *
 * Kept on purpose (not fixed, decision):
 *   - BUG(orig) (#658): a depth of 0 (or more than 8) overruns bitstack: 256 (depth) plane
 *     pointers are written over the variables and the font; the 16 pixel
 *     loop draws bitdepthminusone + 1 planes, the word (Flags<<8|Depth) - 1
 *     of the bitmap - with Flags set or depth 0 hundreds or 65536 planes.
 *   - BUG(orig) (#658): planes 8 and on take the colour bit of plane & 7 (BTST on memory)
 *     in the 32/48/64 pixel loops, 0 in the 16 pixel loop.
 * Fixed (#665): FNSPrint/FNSShadowPrint before FNSOutput (no bitmap)
 *   return at once (the prefs and the colour stored as on the way without
 *   a font); the original pushed 13 registers and returned with RTS - to
 *   the pushed d0, a crash.
 * Fixed (#663): InstallFNS refuses a font of height 0 (0), FNSLoad a file
 *   that is no "FNS." font or has a height of 0 (-1, the bank erased, the
 *   slot emptied if its font was the one in that bank); the original
 *   checked only the id in InstallFNS and nothing in FNSLoad, and a
 *   height of 0 drew 65536 rows per character (every row of the clip
 *   zone, the last ones below ymax).
 * Fixed (#656): the glyph rows above ymin are passed with all their words
 *   (print does it once per line); the 48 and 64 pixel loops read the
 *   third (and fourth) word only for a row they draw, so in the original
 *   every row after a row above ymin took the wrong words.
 * Fixed (#667): the underline is clipped at xmin; the original clipped it
 *   at x = 0 only.
 * Fixed (#659): an empty line (an empty text, or a line that begins with
 *   chr$(10)) is not centred, aligned or underlined; the print goes on
 *   with the next line.  The binary had no guard for a width of 0 (the
 *   source's ended the whole print there): the line counted width 1,
 *   underlined it set 1 pixel, centred the ASR.l of $0000FFFF moved x by
 *   -32767.
 * Fixed (#660): FNSLength takes the font number & 15, as every other
 *   command; the original shifted the whole word (ASL.w #2): 16 on read
 *   the built-in font's bytes as font pointers, negative numbers the
 *   variables before font_add.
 * Fixed (#661): FNSLength without prefs takes FNSPrefs' prefs, the ones
 *   FNSPrint without prefs uses (the manual: "the previously selected
 *   preferences ... See: FNSPrefs"); the original took those of the last
 *   FNSPrint.
 * Fixed (#662): FNSLength returns the width FNSPrint uses for the text
 *   (the manual: "the x size, in pixels, of the string if it were to be
 *   printed"); the original subtracted 2 (0 at least).
 * Fixed (#664): with runtime error checking FNSClip refuses an xmin or
 *   ymin below 0: "FNSClip zone must not start below 0" (clipchk; the
 *   original has no error check area).  The release code is unchanged:
 *   rows are tested signed at ymin and unsigned at ymax, the byte offset
 *   of x is ASR.w of the long x & $FFF0, so with a negative xmin or ymin
 *   a text at negative x or y is written about 64K bytes or rows away
 *   (an invalid argument, D-005).
 * Fixed (#666): with runtime error checking FNSSetTab refuses a tab size
 *   below 1: "FNSSetTab size must be at least 1" (tabchk).  The release
 *   code is unchanged: with a tab size of 0 a chr$(9) divides by 0 (an
 *   invalid argument, D-005).
 * Fixed (#984): FNSLoad uses bank 55 + slot only when it exists (below
 *   RIAmosFuncLib's BankLimit, 50 at the start); otherwise the bank the
 *   slot's font is in, or the highest free bank below the limit,
 *   remembered per slot, and FNSUnload erases that bank.  The original
 *   always used 55 + slot: with the default 50 banks BLoad took the
 *   number as an address and read the file to the address 55 + slot (a
 *   font over the vector table), and FNSLoad returned -1.
 * Fixed (#1128): ymax is the first row outside the clip zone, as xmax is
 *   the first column (the manual: "FNSClip 0,0,320,256" for a 320x256
 *   bitmap), FNSClipOutput sets it to the rows; the original drew rows up
 *   to ymax itself and set the rows - 1, so the manual's example drew a
 *   row behind the bitmap.
 * Fixed (#1130): an underline the clip zone leaves no pixel of (wholly
 *   left of xmin, or from xmax on) draws nothing; the original's loop set
 *   its first pixel before it tested the count, one at xmin or at x.
 * Fixed (#1124): init sets every variable to its start value (the output
 *   bitmap, the slots 1-15, FNSPrefs, FNSInk, FNSSetTab's 32, the clip
 *   zone); the original set slot 0 and the origin only, so a second run
 *   from the editor kept the first run's.
 * Fixed (#657): a code from 32 on that the font has no glyph for (behind
 *   its last code, see above) is printed and counted as a space (code
 *   32), in FNSPrint, FNSShadowPrint and FNSLength; codes below 32 keep
 *   their meaning.  The original took the codes from 160 on for the end
 *   of the text (a sign test after CMPI.b #32) and drew the codes behind
 *   the font from the bytes behind it (the built-in font and every known
 *   font end at 'z', 122).
 */
#include "blitzlib.h"
#include <graphics/gfx.h>
#include <stddef.h>

/* RIAmosFuncLib (75): index n-1 of its token list */
#define TOK_bload ((LIB_riamosfunclib << 7) + 15)       /* form 1: d0 name, d1 bank */
#define TOK_start ((LIB_riamosfunclib << 7) + 17)       /* d0 bank -> d0 address */
#define TOK_length ((LIB_riamosfunclib << 7) + 18)      /* d0 bank -> d0 its length */
#define TOK_erase ((LIB_riamosfunclib << 7) + 19)       /* d0 bank */
#define TOK_banklimit ((LIB_riamosfunclib << 7) + 36)   /* form 1: -> d0 the number of banks */

#define FNSID 0x464e532eUL                              /* "FNS." */
#define FONTSIZE 1712

/* entry points (thunks, below) */
void _fnsprint(void), _fnsprint2(void), _installfns(void), _installfns3(void);
void _fnsoutput2(void);
void _fnsoutput(void), _fnsink(void), _fnsprefs2(void), _fnsprefs(void);
void _fnsheight(void), _fnsclipset(void), _fnsclipoutputset(void);
void _removefns(void), _fnsunderline(void), _fnslength2(void);
void _fnslength(void), _fnsversion(void), _fnsorigin2(void), _fnsorigin(void);
void _fnswidth(void), _fnsload(void), _fnsslot(void), _fnsunload(void);
void _fnssettab(void), _fnsshadowprint(void), _fnsshadowprint2(void);
void _fnsshadowprint3(void), rifnslib_libinit(void), clipchk(void), tabchk(void);
static void _libfinit(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !libheader {#rifnslib,init,0,finit,0}; error field: the error check
   area of clipchk and tabchk (fixed, #664, #666) */
BLITZ_LIBHEADER(LIB_rifnslib, init, BL_NORET, finit, BLITZ_ERROR_AREA);

#define BMAP0 LIB_bitmaplib, BL_IA0|BL_PD0                     /* !bmap {0,0} */

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_UNKNOWN);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsprint, 0, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_UNKNOWN, BL_BYTE, BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsprint2, 0, 0);
BLITZ_NAME("FNSPrint", "fontnum,x,y,a$/string_address[,prefs,colour]");

BLITZ_ACOMMAND(BL_BYTE);
BLITZ_ARGS(BL_BYTE, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_installfns, 0, 0);
BLITZ_ARGS(BL_BYTE, BL_LONG, BL_WORD);                 /* fixed #657: the count */
BLITZ_LIBS0();
BLITZ_SUBS(_installfns3, 0, 0);
BLITZ_NAME("InstallFNS", "(fontnum,address[,characters])");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS(BMAP0);
BLITZ_SUBS(_fnsoutput2, 0, 0);
BLITZ_ARGS(BL_LONG, BL_BYTE);
BLITZ_LIBS(BMAP0);
BLITZ_SUBS(_fnsoutput, 0, 0);
BLITZ_NAME("FNSOutput", "bitmap[,clip_update (On|Off)]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsink, 0, 0);
BLITZ_NAME("FNSInk", "colour");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsprefs2, 0, 0);
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsprefs, 0, 0);
BLITZ_NAME("FNSPrefs", "prefs[,colour]");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsheight, 0, 0);
BLITZ_NAME("FNSHeight", "(fontnum)");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsclipset, clipchk, 0);                /* check: fixed #664 */
BLITZ_NAME("FNSClip", "xmin,ymin,xmax,ymax");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_fnsclipoutputset, 0, 0);
BLITZ_NAME("FNSClipOutput", "- set clipping zone to output bitmap size");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_removefns, 0, 0);
BLITZ_NAME("RemoveFNS", "fontnum");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsunderline, 0, 0);
BLITZ_NAME("FNSUnderline", "(fontnum)");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_BYTE, BL_UNKNOWN);
BLITZ_LIBS0();
BLITZ_SUBS(_fnslength2, 0, 0);
BLITZ_ARGS(BL_BYTE, BL_UNKNOWN, BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_fnslength, 0, 0);
BLITZ_NAME("FNSLength", "(fontnum,a$[,prefs])");

BLITZ_AFUNCTION(BL_QUICK);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_fnsversion, 0, 0);
BLITZ_NAME("FNSVersion", "- returns quick, lastest version=1.1");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_fnsorigin2, 0, 0);
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsorigin, 0, 0);
BLITZ_NAME("FNSOrigin", "[x,y]");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_fnswidth, 0, 0);
BLITZ_NAME("FNSWidth", "(fontnum)");

BLITZ_ACOMMAND(BL_WORD);
BLITZ_ARGS(BL_LONG, BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_fnsload), 0, 0);
BLITZ_NAME("FNSLoad", "(fontname$,fontslot)");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_fnsslot, 0, 0);
BLITZ_NAME("FNSSlot", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsunload, 0, 0);
BLITZ_NAME("FNSUnload", "fontslot");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_fnssettab, tabchk, 0);                  /* check: fixed #666 */
BLITZ_NAME("FNSSetTab", "tab_size - set tab size in pixels");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_UNKNOWN);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsshadowprint, 0, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_UNKNOWN, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsshadowprint2, 0, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_UNKNOWN, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_fnsshadowprint3, 0, 0);
/* the binary's help text (the source: "...,[prefs,[colour,shadow]]") */
BLITZ_NAME("FNSShadowPrint", "fontnum,x,y,a$/string_address,[prefs,colour[,shadow]]");

BLITZ_NULLSUB_AT(finit, _libfinit, 0, 0);
BLITZ_NULLSUB_AT(init, rifnslib_libinit, 0, 0);

BLITZ_LIBFIN();

/* ------------------------------------------------------------ the data */

/* the variables of the original, in its order (temp ... def_font) */
struct fns {
    ULONG temp;
    ULONG bitstack[8];                  /* plane pointers + y offset */
    UWORD xcord, ycord;                 /* FNSPrint's a0 points here */
    UWORD underpos, linewidth;
    UBYTE tcolour, tcolour2, textprefs, textprefs2;
    UBYTE bold, nbold, bitdepth, character;
    UWORD bitdepthminusone;
    ULONG scr_width;
    UWORD multi, height, fontwidth;
    UWORD originx, originy;
    UWORD xmin, ymin, xmax, ymax;
    UWORD tabsize;
    struct BitMap *bit_address;         /* FNSOutput's bitmap */
    ULONG font_add[16];                 /* FNSSlot */
    UBYTE def_font[FONTSIZE];           /* IncBin "FNS:Personal.FNS" */
} __attribute__((packed, aligned(2)));

/* the offsets the assembler entries use */
#define OFF_TCOLOUR 44
#define OFF_TCOLOUR2 45
#define OFF_TEXTPREFS 46
#define OFF_TEXTPREFS2 47
#define OFF_BITADDRESS 78
_Static_assert(offsetof(struct fns, xcord) == 0x24, "layout of the original");
_Static_assert(offsetof(struct fns, tcolour) == OFF_TCOLOUR, "layout");
_Static_assert(offsetof(struct fns, tcolour2) == OFF_TCOLOUR2, "layout");
_Static_assert(offsetof(struct fns, textprefs) == OFF_TEXTPREFS, "layout");
_Static_assert(offsetof(struct fns, textprefs2) == OFF_TEXTPREFS2, "layout");
_Static_assert(offsetof(struct fns, bit_address) == OFF_BITADDRESS, "layout");
_Static_assert(offsetof(struct fns, font_add) == 0x52, "layout");
_Static_assert(offsetof(struct fns, def_font) == 0x92, "layout");

/* The built-in font (IncBin "FNS:Personal.FNS"): PERSONAL.FNS as
   AmiBlitz3 publishes it (archive/amiblitz3-github/..., byte-identical to
   the CD's BSS2/REDBLITZLIBS/EXAMPLES/FNS/FONTS/PERSONAL.FNS; the path is
   relative to this file), with the 7 words at font offset $4B0-$4BC in
   the state of the library's binary (BSS2 RIFNSLIB.OBJ = AmiBlitz3
   Rifnslib.obj): an arrow glyph one pixel further left than in the file
   (0800 0C00 0E00 FF00 0E00 0C00 0800).  So the built-in font equals the
   binary's. */
#define FNS_FONT "../../../archive/amiblitz3-github/Sourcecodes/Data/fns/fonts/PERSONAL.FNS"
_Static_assert(sizeof((const UBYTE[]){
#embed FNS_FONT
    }) == FONTSIZE, "PERSONAL.FNS: 1712 bytes");
struct fns fns __asm__("_fns") = {
    .tabsize = 32,
    .def_font = {
#embed FNS_FONT limit(0x4b0)
        ,                               /* $4B0-$4BD: the binary's glyph words */
        0x10, 0x00, 0x18, 0x00, 0x1c, 0x00, 0xfe, 0x00, 0x1c, 0x00, 0x18, 0x00, 0x10, 0x00,
#embed FNS_FONT gnu::offset(0x4be)
    },
};

/* the header of an FNS font; the width table, indexed by the character
   code, starts at +0 too, the glyphs at +256 (codes 32 to the font's
   last, lastglyph) */
struct fnshead {
    ULONG id;                           /* FNSID */
    UWORD height, width, underpos;      /* 4 6 8 */
    UWORD multi;                        /* 10: bytes per character */
};
static_assert(sizeof(struct fnshead) == 12);
#define FH(font) ((const struct fnshead *)(font))

#define LONGAT(p) (*(ULONG *)(p))

/* the glyph of the last code each slot's font has, last code - 32 (fixed,
   #657): FNSLoad takes it from the file size, InstallFNS from its
   character count or 90 (code 122: the 91 glyphs of every known font, the
   built-in one too); one glyph at least, the space */
#define DEFLAST (122 - 32)
static UBYTE lastglyph[16] = { [0 ... 15] = DEFLAST };

/* the slots whose font is the one FNSLoad loaded into the slot's bank
   (bit n: slot n), so that a refused file empties the slot whose font it
   overwrote (fixed, #663) and a new FNSLoad uses that bank again (fixed,
   #984) */
static UWORD loadedslots;

/* the bank FNSLoad last loaded each slot's font into, -1: none (FNSUnload
   erases 55 + slot then, as the original) (fixed, #984) */
static LONG slotbank[16] = { [0 ... 15] = -1 };

/* a font the library takes: "FNS." and a height of at least 1 (fixed,
   #663: a height of 0 drew 65536 rows) */
static int isfont(const UBYTE *font)
{
    return FH(font)->id == FNSID && FH(font)->height;
}
#define BITSTACK ((ULONG *)((UBYTE *)&fns + offsetof(struct fns, bitstack)))

/* ------------------------------------------------------------ FNSPrint */

static void underline(UWORD x);

/* the width count of FNSPrint/FNSLength: the widths of the codes from 32
   (+ bold for every one that is not 0; a code behind the last glyph,
   32 + `lastg`, counts as a space: fixed #657), TAB skipped, chr$(1) and
   its colour skipped, every other code below 32 ends it.  Assembler (D-007:
   gcc's loop kept its arguments on the stack and took 1.42 times the
   original's time): c and cw are cleared once and then written as bytes
   only, so c.w indexes the width table and cw.w adds the byte width + bold
   (a byte, as the original's ADD.b) to the word sum */
static inline __attribute__((always_inline)) UWORD countwidth(const UBYTE *font,
                                                              const UBYTE *p, UBYTE bold,
                                                              UBYTE lastg)
{
    UWORD w;
    ULONG c, cw, t;

    __asm__(
        "   moveq   #0,%[w]\n"
        "   moveq   #0,%[c]\n"
        "   moveq   #0,%[cw]\n"
        "0: move.b  (%[p])+,%[c]\n"
        "   move.b  %[c],%[t]\n"
        "   sub.b   #32,%[t]\n"
        "   cmp.b   %[lg],%[t]\n"       /* a glyph of the font: one compare */
        "   bhi.s   5f\n"
        "1: move.b  0(%[f],%[c].w),%[cw]\n"
        "   beq.s   0b\n"
        "   add.b   %[b],%[cw]\n"
        "   add.w   %[cw],%[w]\n"
        "   move.b  (%[p])+,%[c]\n"     /* the next code: the loop's test */
        "   move.b  %[c],%[t]\n"        /* at its end (no BRA a character) */
        "   sub.b   #32,%[t]\n"
        "   cmp.b   %[lg],%[t]\n"
        "   bls.s   1b\n"
        "5: cmp.b   #32,%[c]\n"
        "   bcc.s   6f\n"
        "   cmp.b   #9,%[c]\n"          /* TAB: skipped */
        "   beq.s   0b\n"
        "   cmp.b   #1,%[c]\n"          /* chr$(1): its colour skipped */
        "   bne.s   9f\n"
        "   addq.l  #1,%[p]\n"
        "   bra.s   0b\n"
        "6: moveq   #32,%[c]\n"         /* behind the font: a space (#657) */
        "   bra.s   1b\n"
        "9:"
        : [w] "=&d"(w), [c] "=&d"(c), [cw] "=&d"(cw), [t] "=&d"(t), [p] "+a"(p)
        : [f] "a"(font), [b] "d"(bold), [lg] "d"(lastg)
        : "cc");
    return w;
}

/* the visible glyph rows of a line, computed once per line by print:
   runs of rows the clip test passes, rows + 1 rows each, at the byte
   offset off from the line's first glyph row (the first run's at 0, print
   adds the rows before it to the glyph pointer).  A row is visible as in
   the original's per-row test, signed at ymin and unsigned at ymax
   (fixed, #1128: ymax the first row outside); the rows of a character are
   drawn one below the other from the line's y, a clipped row moving
   neither the screen row nor - in a 32/48/64 pixel font - the 3rd and 4th
   word of the glyph (fixed only for the rows above ymin, #656).  With
   ymin >= 0 (FNSClip's error check, #664) there is one run at most; a
   negative ymin or a font of more than 32768 rows can give up to three
   (the visible rows are at most two arcs of the 65536 rows, the line's
   rows one arc) */
struct rowrun {
    ULONG off;
    UWORD rows;
};
static struct rowrun runs[3], *runend;

/* the glyph rows of one character: rows + 1 rows from g, rowoff = the
   offset of the row in the planes (the x offset in bytes + scr_width per
   row), s = x & 15, the font width fns.fontwidth; returns rowoff behind
   the last row.  No clip test: print draws the visible rows only.  The
   16 pixel font comes here only for a line of several runs; print draws
   one run inline */
static ULONG drawchar(const UWORD *g, ULONG rowoff, UWORD s, UWORD rows)
{
    UWORD fw = fns.fontwidth;
    ULONG *bs;
    UBYTE *p;

    do {
        UWORD w1 = *g++;
        if (fw == 32 || fw == 48 || fw == 64) {
            UWORD w2 = *g++;
            ULONG b1, b2, m1, m2, b3 = 0, b4 = 0, m3 = 0, m4 = 0;
            UBYTE pl;
            b1 = (ULONG)w1 << (16 - s);
            b2 = (ULONG)w2 << (16 - s);
            m1 = ~b1;
            m2 = ~b2;
            bs = BITSTACK;
            pl = 0;
            do {
                p = (UBYTE *)*bs++ + rowoff;
                if (fns.tcolour & (1 << (pl & 7))) {
                    LONGAT(p) |= b1;
                    LONGAT(p + 2) |= b2;
                } else {
                    LONGAT(p) &= m1;
                    LONGAT(p + 2) &= m2;
                }
            } while (++pl != fns.bitdepth);
            if (fw != 32) {             /* the 3rd (and 4th) word at +4 */
                b3 = (ULONG)*g++ << (16 - s);
                m3 = ~b3;
                if (fw == 64) {
                    b4 = (ULONG)*g++ << (16 - s);
                    m4 = ~b4;
                }
                bs = BITSTACK;
                pl = 0;
                do {
                    p = (UBYTE *)*bs++ + rowoff + 4;
                    if (fns.tcolour & (1 << (pl & 7))) {
                        LONGAT(p) |= b3;
                        if (fw == 64)
                            LONGAT(p + 2) |= b4;
                    } else {
                        LONGAT(p) &= m3;
                        if (fw == 64)
                            LONGAT(p + 2) &= m4;
                    }
                } while (++pl != fns.bitdepth);
            }
        } else {                        /* 16 pixels */
            ULONG b, m;
            UWORD col, n;
            b = (ULONG)w1 << (16 - s);  /* ROR.l d2,d3:SWAP d3 */
            m = ~b;
            bs = BITSTACK;
            col = fns.tcolour;
            n = fns.bitdepthminusone;
            do {
                p = (UBYTE *)*bs++ + rowoff;
                if (col & 1)
                    LONGAT(p) |= b;
                else
                    LONGAT(p) &= m;
                col >>= 1;
            } while (n-- != 0);
        }
        rowoff += fns.scr_width;
    } while (rows-- != 0);
    return rowoff;
}

/* the runs of a line (print's slow way: several runs, or none) */
static void drawruns(const UWORD *g, ULONG rowoff, UWORD s)
{
    const struct rowrun *r;

    for (r = runs; r != runend; r++)
        rowoff = drawchar((const UWORD *)((const UBYTE *)g + r->off), rowoff, s, r->rows);
}

/* the plane pointers of the line (BITSTACK) by the colour: the planes
   whose colour bit is set first (nset + 1 of them), then the others
   (nclr + 1); -1: none.  For print's inline loop: no colour test per
   plane and row, a plane's OR.l or AND.l in its own DBF loop */
static ULONG planelist[8];
static WORD nset, nclr;

/* the planes sorted, for fns.tcolour; bitdepthminusone below 8 */
static void sortplanes(void)
{
    UWORD col = fns.tcolour, n = fns.bitdepthminusone;
    const ULONG *bs = BITSTACK;
    WORD k = 0, e = (WORD)(n + 1);

    do {
        if (col & 1)
            planelist[k++] = *bs;
        else
            planelist[--e] = *bs;       /* from the end: order is free */
        bs++;
        col >>= 1;
    } while (n-- != 0);
    nset = (WORD)(k - 1);
    nclr = (WORD)(fns.bitdepthminusone - k);
}

/* _FNSPrint2 (behind the bitmap check of the entry): fontnum, x, y,
   string, prefs, colour; the result a0 (`result`, the caller's a0
   without a font) */
static UBYTE *print(UWORD fontnum, UWORD x0, UWORD y0, const UBYTE *str, UBYTE prefs,
                    UBYTE colour, UBYTE *result)
{
    const UBYTE *font, *s;
    UBYTE *planes;                      /* the plane pointers */
    UWORD x, y, n, width, lw;
    const UBYTE *glyphs;                /* the glyph of code 32 (+ the rows passed) */
    ULONG yoff;
    UWORD gly, glrows;                  /* the line's first glyph row, rows - 1 */
    UBYTE c, i, lastg, fast;

restart:
    fns.textprefs = prefs;
    fns.tcolour = colour;
    font = (const UBYTE *)fns.font_add[fontnum & 15];
    if (FH(font)->id != FNSID)
        return result;
    lastg = lastglyph[fontnum & 15];
    x = (UWORD)(x0 + fns.originx);
    y = (UWORD)(y0 + fns.originy);
    s = str;
    fns.height = (UWORD)(FH(font)->height - 1);
    fns.multi = FH(font)->multi;
    fns.fontwidth = FH(font)->width;
    fns.underpos = FH(font)->underpos;
    planes = (UBYTE *)fns.bit_address->Planes;
    fns.ycord = y;
    /* fixed (#656): the glyph rows above ymin are passed here, once per
       line, with all their words (drawchar's 48/64 pixel loops passed the
       3rd/4th word of a row only when they drew it); if every row is
       above ymin, the clip test below finds no visible row */
    glyphs = font + 256;
    gly = y;
    glrows = fns.height;
    if ((WORD)y < (WORD)fns.ymin) {
        UWORD k = (UWORD)(fns.ymin - y);
        if (k <= fns.height) {
            UWORD bpr = fns.fontwidth == 32 ? 4 : fns.fontwidth == 48 ? 6
                      : fns.fontwidth == 64 ? 8 : 2;
            glyphs += bl_mulu_w(k, bpr);
            gly = fns.ymin;
            glrows = (UWORD)(fns.height - k);
        }
        y = fns.ymin;
    }
    yoff = bl_mulu_w((UWORD)fns.scr_width, y);
    n = (UBYTE)(fns.bitdepth - 1);      /* DBRA on a byte count */
    i = 0;
    do
        BITSTACK[i] = LONGAT(planes + 4 * i) + yoff, i++;
    while (n-- != 0);

    /* the clip test of the glyph rows, once per line (the original tested
       every row of every character): the runs of visible rows, the glyph
       pointer moved to the first one; one run of a 16 pixel font is drawn
       inline below.  The font width and the clip zone are read here,
       behind the plane pointers (a depth above 8 writes them over the
       variables, #658), as the rows read them before */
    {
        UWORD fw = fns.fontwidth, bpr = 2, skipb = 2;
        ULONG off = 0;
        struct rowrun *r = 0;           /* the run of the last visible row */
        UBYTE in = 0;
        if (fw == 32 || fw == 48 || fw == 64) {
            skipb = 4;                  /* a clipped row: 2 words */
            bpr = (UWORD)(fw >> 3);
        }
        do {
            if ((WORD)gly >= (WORD)fns.ymin && gly < fns.ymax) {     /* fixed (#1128) */
                if (!in) {
                    if (!r) {
                        glyphs += off;
                        off = 0;
                        r = runs;
                    } else if (r == runs + 2)
                        break;          /* cannot happen (see runs) */
                    else
                        r++;
                    r->off = off;
                    r->rows = 0xffff;
                    in = 1;
                }
                r->rows++;
                off += bpr;
            } else {
                off += skipb;
                in = 0;
            }
            gly++;
        } while (glrows-- != 0);
        runend = r ? r + 1 : runs;
        glrows = runs[0].rows;
        /* the inline loop takes the planes sorted by the colour: up to 8
           planes, no two of them closer than the 4 bytes of a row's
           write (the order of their writes would matter); otherwise
           drawchar, plane by plane in their order */
        fast = 0;
        if (r == runs && skipb == 2 && fns.bitdepthminusone < 8) {
            UWORD a, b;
            fast = 1;
            for (a = 0; a < fns.bitdepthminusone; a++)
                for (b = (UWORD)(a + 1); b <= fns.bitdepthminusone; b++)
                    if (BITSTACK[a] - BITSTACK[b] + 3 < 7)
                        fast = 0;
            if (fast)
                sortplanes();
        }
    }

    fns.bold = (fns.textprefs & 2) ? 1 : 0;
    /* the binary had no TST.w d5:BEQ exit here (the source's guard ended
       the print); fixed (#659): an empty line is neither centred, aligned
       nor underlined, the print goes on with the next line */
    width = countwidth(font, s, fns.bold, lastg);
    lw = (UWORD)(width + 1);
    fns.linewidth = lw;
    if (!width)
        ;
    else if (fns.textprefs & 1) {       /* centred: ASR.l of the long */
        lw = (UWORD)(lw - 2);
        x = (UWORD)(x - (UWORD)((ULONG)lw >> 1));
    } else if (fns.textprefs & 8) {     /* right aligned */
        lw = (UWORD)(lw - 2);
        x = (UWORD)(x - lw);
    }
    fns.xcord = x;
    if (width && (fns.textprefs & 4))
        underline(x);

    for (;;) {
        UWORD xc;
        c = *s++;
        /* fixed (#657): one compare for a code of the font; a code behind
           it is a space, one below 32 a control code */
        if ((UBYTE)(c - 32) > lastg) {
            if (c >= 32)
                c = 32;
            else {                      /* testchar */
                fns.character = c;
                if (c == 0)
                    break;
                if (c == 9) {
                    xc = fns.xcord;
                    xc = (UWORD)(xc - (UWORD)(bl_divu_w(xc, fns.tabsize) >> 16)
                                 + fns.tabsize);
                    fns.xcord = xc;
                    if ((WORD)xc >= (WORD)fns.xmax)
                        break;
                    continue;
                }
                if (c == 10) {          /* a new line: _FNSPrint2 again */
                    y0 = (UWORD)(y0 + fns.height + 1);
                    str = s;
                    goto restart;
                }
                if (c != 1)
                    break;
                fns.tcolour = *s++;
                if (fast)               /* the planes sorted anew */
                    sortplanes();
                continue;
            }
        }
        fns.character = c;
        fns.nbold = fns.bold;
draw:
        xc = fns.xcord;
        if ((WORD)xc >= (WORD)fns.xmin) {
            UBYTE w = (UBYTE)(font[c] + fns.bold);
            const UWORD *g = (const UWORD *)(glyphs
                                             + bl_mulu_w(fns.multi, (UBYTE)(c - 32)));
            ULONG rowoff = (UWORD)((WORD)(xc & 0xfff0) >> 3);
            if ((WORD)(UWORD)(xc + w) >= (WORD)fns.xmax)
                break;
            if (fast) {
                /* the rows of a 16 pixel glyph (after the original's .dloop;
                   D-007: gcc kept the glyph pointer, the shift and the
                   counters on the stack, 1.6 times the original's time):
                   the row's word ROR.l s:SWAP (= << 16 - s), OR.l into the
                   planes of the colour's set bits, AND.l of its complement
                   into the others (planelist, sorted per line and colour),
                   glrows + 1 rows */
                UWORD rows = glrows, cnt;
                ULONG b, m;
                const ULONG *pl;
                UBYTE *p;
                __asm__ volatile(
                    "1: moveq   #0,%[b]\n"
                    "   move.w  (%[g])+,%[b]\n"
                    "   ror.l   %[s],%[b]\n"
                    "   swap    %[b]\n"
                    "   move.l  %[b],%[m]\n"
                    "   not.l   %[m]\n"
                    "   move.l  %[lst],%[pl]\n"
                    "   move.w  %[ns],%[cnt]\n"
                    "   bmi.s   3f\n"
                    "2: move.l  (%[pl])+,%[p]\n"
                    "   or.l    %[b],0(%[p],%[ro].l)\n"
                    "   dbf     %[cnt],2b\n"
                    "3: move.w  %[nc],%[cnt]\n"
                    "   bmi.s   5f\n"
                    "4: move.l  (%[pl])+,%[p]\n"
                    "   and.l   %[m],0(%[p],%[ro].l)\n"
                    "   dbf     %[cnt],4b\n"
                    "5: add.l   %[sw],%[ro]\n"
                    "   dbf     %[r],1b\n"
                    : [g] "+a"(g), [ro] "+d"(rowoff), [r] "+d"(rows), [b] "=&d"(b),
                      [m] "=&d"(m), [cnt] "=&d"(cnt), [pl] "=&a"(pl), [p] "=&a"(p)
                    : [s] "d"((UWORD)(xc & 15)), [lst] "a"(planelist), [ns] "d"(nset),
                      [nc] "d"(nclr), [sw] "m"(fns.scr_width)
                    : "cc", "memory");
            } else
                drawruns(g, rowoff, xc & 15);
        }
        /* add_xcord */
        c = fns.character;
        if (fns.nbold) {
            fns.nbold = 0;
            fns.xcord++;
            goto draw;
        }
        fns.xcord = (UWORD)(fns.xcord + font[c]);
    }
    return (UBYTE *)&fns.xcord;         /* exit: LEA xcord(pc),a0 */
}

/* draw_underline: from x (after centring), linewidth - 1 pixels at
   ycord + underpos, in the planes of the bitmap; clipped at xmin (fixed,
   #667: the original clipped at 0 only) and xmax */
static void underline(UWORD x)
{
    PLANEPTR *planes = fns.bit_address->Planes;
    UWORD *p;
    UWORD xend, y, cnt, left, word;
    ULONG off;
    UBYTE pl, bit, b;

    if ((WORD)x < (WORD)fns.xmin) {     /* fixed (#667): at xmin, not at 0 */
        fns.linewidth = (UWORD)(fns.linewidth + x - fns.xmin);
        x = fns.xmin;
    }
    xend = (UWORD)(x + fns.linewidth);
    if ((WORD)xend > (WORD)fns.xmax)
        fns.linewidth = (UWORD)(fns.xmax - x);
    if ((WORD)fns.linewidth <= 1)       /* fixed (#1130): no pixel left */
        return;
    y = (UWORD)(fns.ycord + fns.underpos);
    if ((WORD)y < (WORD)fns.ymin || y >= fns.ymax)     /* fixed (#1128) */
        return;
    off = bl_mulu_w((UWORD)fns.scr_width, y) + (UWORD)((WORD)(x & 0xfff0) >> 3);
    bit = (UBYTE)(~x & 15);
    cnt = (UWORD)(fns.linewidth - 2);
    pl = 0;
    do {
        int set = fns.tcolour & (1 << (pl & 7));
        p = (UWORD *)(planes[pl] + off);
        left = cnt;
        b = bit;
        word = *p;
        for (;;) {
            if (set)
                word |= (UWORD)(1 << (b & 15));
            else
                word &= (UWORD)~(1 << (b & 15));
            left--;
            if (left & 0x8000)          /* SUBQ.w #1,d2:BMI */
                break;
            if ((BYTE)--b >= 0)
                continue;
            *p++ = word;
            word = *p;
            b = 15;
        }
        *p = word;
    } while (++pl != fns.bitdepth);
}

/**
 * @brief FNSPrint fontnum,x,y,a$,prefs,colour: prints a text into the FNSOutput bitmap.
 *
 * Behind the entries _fnsprint/_fnsprint2 (below), which check the
 * bitmap.  At x,y + the origin, in the font of slot fontnum & 15 (nothing
 * if it is no "FNS." font); prefs bit 0 centred, 1 bold, 2 underlined, 3
 * right aligned; chr$(1) + c changes the colour, chr$(9) a tab
 * (FNSSetTab), chr$(10) a new line, chr$(0) and other codes below 32 end
 * the text, a code behind the font's last is printed as a space (fixed
 * #657); clipped by FNSClip; an empty line
 * is neither centred, aligned nor underlined (fixed #659).  BUG(orig):
 * depth 0 or above 8 overruns the plane stack (#658).  With a negative
 * xmin or ymin (refused by FNSClip's error check, fixed #664) text at
 * negative x or y is written about 64K bytes or rows away; with a tab
 * size of 0 (refused by FNSSetTab's error check, fixed #666) a chr$(9)
 * divides by 0.
 * @param fontnum  d0: the font slot
 * @param x        d1: x
 * @param y        d2: y
 * @param str      d3: the text (a string or an address)
 * @param prefs    d4: the prefs (a byte)
 * @param colour   d5: the colour (a byte)
 * @param result   a0: the caller's a0 (the result without a font)
 * @return a0: the address of the end x and y (words, in the variable block)
 */
static UBYTE *BLITZ_ROUTINE print_c(UWORD fontnum BL_REG(d0), UWORD x BL_REG(d1),
                                    UWORD y BL_REG(d2), const UBYTE *str BL_REG(d3),
                                    UWORD prefs BL_REG(d4), UWORD colour BL_REG(d5),
                                    UBYTE *result BL_REG(a0))
{
    return print(fontnum, x, y, str, (UBYTE)prefs, (UBYTE)colour, result);
}

/**
 * @brief FNSShadowPrint fontnum,x,y,a$,prefs,colour,shadow: prints a text with a shadow.
 *
 * Behind the entries _fnsshadowprint..3 (below).  First the text at
 * x+1,y+1 in the shadow colour, then normally, as FNSPrint.
 * @param fontnum  d0: the font slot
 * @param x        d1: x
 * @param y        d2: y
 * @param str      d3: the text
 * @param prefs    d4: the prefs (a byte)
 * @param colour   d5: the colour (a byte)
 * @param shadow   d6: the shadow colour (a byte)
 * @param result   a0: the caller's a0
 * @return a0: the address of the end x and y of the second print
 */
static UBYTE *BLITZ_ROUTINE shadow_c(UWORD fontnum BL_REG(d0), UWORD x BL_REG(d1),
                                     UWORD y BL_REG(d2), const UBYTE *str BL_REG(d3),
                                     UWORD prefs BL_REG(d4), UWORD colour BL_REG(d5),
                                     UWORD shadow BL_REG(d6), UBYTE *result BL_REG(a0))
{
    result = print(fontnum, (UWORD)(x + 1), (UWORD)(y + 1), str, (UBYTE)prefs, (UBYTE)shadow,
                   result);
    return print(fontnum, x, y, str, (UBYTE)prefs, (UBYTE)colour, result);
}

/* The FNSPrint entries (_fnsprint: FNSPrint fontnum,x,y,a$; _fnsprint2:
   with prefs,colour; _fnsshadowprint, ...2, ...3: FNSShadowPrint without
   prefs, with prefs,colour, with the shadow colour).  Without a bitmap
   (bit_address 0) they store the prefs and the colour and return, a0
   unchanged, as print does without a font (Fixed (#665): _FNSPrint2
   pushed d0-d6/a1-a6 first and returned with RTS - to the pushed d0; the
   shadow forms crashed in their first print); the work is
   print_c/shadow_c.  They keep d0-d6/a1-a6 (the original restores them),
   a0 = the result; the forms without prefs and colour take
   FNSPrefs'/FNSInk's (d4/d5 changed, as in the original), the shadow
   forms without shadow colour take 0 (d6 = 0). */
#define S_(x) BL_STR(x)
BLITZ_ASM_ROUTINE(_fnsprint,
    "   move.b  _fns+" S_(OFF_TCOLOUR2) ",d5\n"
    "   move.b  _fns+" S_(OFF_TEXTPREFS2) ",d4\n"
    "   bra.w   __fnsprint2");
BLITZ_ASM_ROUTINE(_fnsprint2,
    "   tst.l   _fns+" S_(OFF_BITADDRESS) "\n"
    "   bne.s   1f\n"
    "   move.b  d4,_fns+" S_(OFF_TEXTPREFS) "\n"
    "   move.b  d5,_fns+" S_(OFF_TCOLOUR) "\n"
    "   rts\n"                         /* fixed (#665) */
    "1: movem.l d0-d1/a1,-(sp)\n"
    "   jsr     _print_c\n"
    "   move.l  d0,a0\n"
    "   movem.l (sp)+,d0-d1/a1\n"
    "   rts");
BLITZ_ASM_ROUTINE(_fnsshadowprint,
    "   move.b  _fns+" S_(OFF_TEXTPREFS2) ",d4\n"
    "   move.b  _fns+" S_(OFF_TCOLOUR2) ",d5\n"
    "   bra.w   __fnsshadowprint2");
BLITZ_ASM_ROUTINE(_fnsshadowprint2,
    "   moveq   #0,d6\n"
    "   bra.w   __fnsshadowprint3");
BLITZ_ASM_ROUTINE(_fnsshadowprint3,
    "   tst.l   _fns+" S_(OFF_BITADDRESS) "\n"
    "   bne.s   1f\n"
    "   bra.w   __fnsprint2\n"          /* the prefs and colour stored (#665) */
    "1: movem.l d0-d1/a1,-(sp)\n"
    "   jsr     _shadow_c\n"
    "   move.l  d0,a0\n"
    "   movem.l (sp)+,d0-d1/a1\n"
    "   rts");

/**
 * @brief FNSVersion: the version of the library, 1.1 as a Quick.
 *
 * Inline: MOVE.l #65536+6553,d0.
 * @par Result
 * d0: 1.1 (a Quick)
 */
BLITZ_INLINE(_fnsversion, "move.l #65536+6553,d0");

/* ---------------------------------------------------------- the rest */

/**
 * @brief init: the variables as the library is loaded, slot 0 = the built-in font.
 *
 * Fixed (#1124): every variable in front of the built-in font back to its
 * start value (0, the tab size 32: no output bitmap, the slots 1-15
 * empty, FNSPrefs, FNSInk, the clip zone and the origin 0), the slots'
 * glyph counts 91 and no FNSLoad bank; the original set slot 0 and the
 * origin only, so a second run of a program from the editor (the library
 * stays loaded) printed with the first run's settings, and FNSPrint
 * before FNSOutput drew into the first run's freed bitmap.
 */
static void BLITZ_ROUTINE libinit_c(void)
{
    UBYTE *p = (UBYTE *)&fns;
    UWORD i;

    for (i = 0; i < offsetof(struct fns, def_font); i++)
        p[i] = 0;
    fns.tabsize = 32;
    fns.font_add[0] = (ULONG)fns.def_font;
    for (i = 0; i < 16; i++) {
        lastglyph[i] = DEFLAST;
        slotbank[i] = -1;
    }
    loadedslots = 0;
}

/**
 * @brief finit: nothing.
 */
static void BLITZ_ROUTINE _libfinit(void)
{
}

/**
 * @brief InstallFNS(fontnum,address,characters): puts a font of `characters` glyphs into a slot.
 *
 * Fixed (#657), a form the original does not have: the font has the
 * glyphs of the codes 32 to 31 + characters (1 to 224: 0 is taken as 1,
 * the space; above 224 as 224, up to code 255); a code behind them is
 * printed and counted as a space.  Only an "FNS." font with a
 * height of at least 1 (fixed, #663).
 * @param n      d0: the slot (& 15)
 * @param font   d1: the address of the font
 * @param count  d2: the number of glyphs (a word)
 * @return d0.b: the slot, 0 if it is no FNS font or its height is 0
 */
static ULONG BLITZ_ROUTINE installfns3_c(ULONG n BL_REG(d0), const UBYTE *font BL_REG(d1),
                                         UWORD count BL_REG(d2))
{
    if (!isfont(font))
        return 0;
    n &= 15;
    fns.font_add[n] = (ULONG)font;
    loadedslots &= (UWORD)~(1 << n);
    lastglyph[n] = !count ? 0 : count > 255 - 31 ? 255 - 32 : (UBYTE)(count - 1);
    return n;
}

/**
 * @brief InstallFNS(fontnum,address): puts a font in memory into a slot.
 *
 * Only an "FNS." font with a height of at least 1 (fixed, #663: the
 * original took a height of 0, which drew 65536 rows per character).
 * The font is taken to have the glyphs of the codes 32 to 122 (fixed,
 * #657: the 91 of every known font; a code behind them is a space).
 * @param n     d0: the slot (& 15)
 * @param font  d1: the address of the font
 * @return d0.b: the slot, 0 if it is no FNS font or its height is 0
 */
static ULONG BLITZ_ROUTINE installfns_c(ULONG n BL_REG(d0), const UBYTE *font BL_REG(d1))
{
    return installfns3_c(n, font, DEFLAST + 1);
}

/**
 * @brief RemoveFNS fontnum: empties a font slot.
 * @param n  d0: the slot (& 15)
 */
static void BLITZ_ROUTINE removefns_c(ULONG n BL_REG(d0))
{
    fns.font_add[n & 15] = 0;
    loadedslots &= (UWORD)~(1 << (n & 15));
    lastglyph[n & 15] = DEFLAST;
}

/**
 * @brief FNSClipOutput: the clipping zone = the whole output bitmap.
 *
 * xmin, ymin 0, xmax = the bytes per row * 8, ymax = the rows (fixed,
 * #1128: the first row outside, as xmax; the original set the rows - 1).
 */
static void BLITZ_ROUTINE clipoutput_c(void)
{
    const struct BitMap *bm = fns.bit_address;

    fns.xmin = 0;
    fns.ymin = 0;
    fns.ymax = bm->Rows;                        /* fixed (#1128) */
    fns.xmax = (UWORD)(bm->BytesPerRow << 3);
}

/**
 * @brief FNSOutput bitmap,clip_update: the bitmap to print into.
 *
 * Keeps the bitmap, its bytes per row and depth.  BUG(orig) (#658): the
 * 16 pixel loop draws (Flags<<8 | Depth) - 1 + 1 planes - with Flags set
 * or depth 0 hundreds or 65536.
 * @param clip  d1: On: also FNSClipOutput (a byte)
 * @param bm    a0: the bitmap object (!bmap)
 */
static void BLITZ_ROUTINE output_c(UWORD clip BL_REG(d1), struct BitMap *bm BL_REG(a0))
{
    UWORD fd = *(const UWORD *)&bm->Flags;      /* one word: Flags<<8 | Depth */

    fns.bit_address = bm;
    fns.scr_width = bm->BytesPerRow;
    fns.bitdepth = (UBYTE)fd;
    fns.bitdepthminusone = (UWORD)(fd - 1);
    if ((UBYTE)clip)
        clipoutput_c();
}

/**
 * @brief FNSOutput bitmap: as FNSOutput bitmap,Off (the clipping zone stays).
 * @param bm  a0: the bitmap object
 */
static void BLITZ_ROUTINE output2_c(struct BitMap *bm BL_REG(a0))
{
    output_c(0, bm);
}

/**
 * @brief FNSInk colour: the colour of FNSPrint without prefs,colour.
 * @param c  d0: the colour (its low byte)
 */
static void BLITZ_ROUTINE ink_c(UWORD c BL_REG(d0))
{
    fns.tcolour2 = (UBYTE)c;
}

/**
 * @brief FNSPrefs prefs: the prefs of FNSPrint without prefs,colour.
 * @param p  d0: the prefs (its low byte)
 */
static void BLITZ_ROUTINE prefs2_c(UWORD p BL_REG(d0))
{
    fns.textprefs2 = (UBYTE)p;
}

/**
 * @brief FNSPrefs prefs,colour: the prefs and the colour of FNSPrint without them.
 * @param p  d0: the prefs (its low byte)
 * @param c  d1: the colour (its low byte)
 */
static void BLITZ_ROUTINE prefs_c(UWORD p BL_REG(d0), UWORD c BL_REG(d1))
{
    fns.tcolour2 = (UBYTE)c;
    fns.textprefs2 = (UBYTE)p;
}

/* FNSHeight, FNSUnderline and FNSWidth: the word at 4, 8 or 6 of the
   font header of slot n & 15, -1 if the slot has no FNS font.
   Assembler entries for speed (#1396): the C function behind a thunk was
   1.87 times the original's time; without the thunk GCC takes d1 for the
   mask (which these entries keep, as the original) and addresses font_add
   absolutely.  The original's code but for the index: ADD.w twice and
   (a0,d0.w) instead of LSL.l #2 and ADD.l d0,a0.  They change d0/a0 as
   the original; d0's upper word is 0 (AND.l) unless the result is -1. */
static_assert(offsetof(struct fnshead, height) == 4);
static_assert(offsetof(struct fnshead, underpos) == 8);
static_assert(offsetof(struct fnshead, width) == 6);
#define FNSWORD_(entry, off)                                                \
"   .globl  _" #entry "\n"                                                  \
"_" #entry ":\n"                                                            \
"   and.l   #15,d0\n"                                                       \
"   add.w   d0,d0\n"                                                        \
"   add.w   d0,d0\n"                                                        \
"   lea     _fns+0x52(pc),a0\n"           /* font_add */                    \
"   move.l  0(a0,d0.w),a0\n"                                                \
"   cmp.l   #0x464e532e,(a0)\n"           /* FNSID */                       \
"   bne.s   9f\n"                                                           \
"   move.w  " #off "(a0),d0\n"                                              \
"   rts\n"
BLITZ_ASM_BLOCK(fontwords,
FNSWORD_(_fnsheight, 4)
FNSWORD_(_fnsunderline, 8)
FNSWORD_(_fnswidth, 6)
"9: moveq   #-1,d0\n"
"   rts");
#undef FNSWORD_

/**
 * @brief FNSClip xmin,ymin,xmax,ymax: the clipping zone; x rounded down to 16.
 *
 * xmax and ymax are the first column and row outside the zone (fixed,
 * #1128: the manual's "FNSClip 0,0,320,256" for a 320x256 bitmap; the
 * original drew rows up to ymax itself, one behind such a bitmap).
 * A negative xmin or ymin is the programmer's: with runtime error
 * checking clipchk refuses it (fixed #664). @param x0  d0: xmin
 * @param y0  d1: ymin
 * @param x1  d2: xmax
 * @param y1  d3: ymax
 */
static void BLITZ_ROUTINE clipset_c(UWORD x0 BL_REG(d0), UWORD y0 BL_REG(d1),
                                    UWORD x1 BL_REG(d2), UWORD y1 BL_REG(d3))
{
    fns.xmin = x0 & 0xfff0;
    fns.ymin = y0;
    fns.xmax = x1 & 0xfff0;
    fns.ymax = y1;
}

/**
 * @brief FNSLength(fontnum,a$,prefs): the width of a text in pixels.
 *
 * The widths of the characters (+ 1 for bold, prefs bit 1) up to the
 * first code that ends the text: the width FNSPrint uses (fixed, #662:
 * the original returned the width - 2, 0 at least).  Fixed (#660): the
 * font number & 15 (the original
 * shifted the whole word: 16 on read the font data, negative numbers the
 * variables before font_add).
 * @param n      d0: the slot (& 15)
 * @param str    d1: the text
 * @param prefs  d2: the prefs (a byte)
 * @return d0.w: the width, -1 if the slot has no FNS font
 */
static ULONG BLITZ_ROUTINE length_c(UWORD n BL_REG(d0), const UBYTE *str BL_REG(d1),
                                    UWORD prefs BL_REG(d2))
{
    const UBYTE *font = (const UBYTE *)fns.font_add[n & 15];     /* fixed (#660) */

    if (FH(font)->id != FNSID)
        return (ULONG)-1;
    return countwidth(font, str, (prefs & 2) ? 1 : 0, lastglyph[n & 15]);  /* fixed (#662) */
}

/**
 * @brief FNSLength(fontnum,a$): as FNSLength with FNSPrefs' prefs.
 *
 * Fixed (#661): the prefs FNSPrint without prefs uses; the original took
 * those of the last FNSPrint.
 * @param n    d0: the slot (& 15)
 * @param str  d1: the text
 * @return d0.w: as FNSLength
 */
static ULONG BLITZ_ROUTINE length2_c(UWORD n BL_REG(d0), const UBYTE *str BL_REG(d1))
{
    return length_c(n, str, fns.textprefs2);    /* fixed (#661) */
}

/**
 * @brief FNSOrigin: the origin of FNSPrint back to 0,0.
 */
static void BLITZ_ROUTINE origin2_c(void)
{
    fns.originx = 0;
    fns.originy = 0;
}

/**
 * @brief FNSOrigin x,y: the origin added to FNSPrint's x,y.
 * @param x  d0: x
 * @param y  d1: y
 */
static void BLITZ_ROUTINE origin_c(UWORD x BL_REG(d0), UWORD y BL_REG(d1))
{
    fns.originx = x;
    fns.originy = y;
}

/* the last glyph (code - 32) of a font file of `size` bytes: its glyphs,
   (size - 256) / bytes per character, - 1; 0 (the space) at least, 223
   (code 255) at most (fixed, #657) */
static UBYTE filelast(const UBYTE *font, ULONG size)
{
    UWORD multi = FH(font)->multi, n;

    if (size <= 256)
        return 0;
    if (!multi || size - 256 >= bl_mulu_w(multi, 255 - 31))
        return 255 - 32;
    n = (UWORD)bl_divu_w(size - 256, multi);
    return n ? (UBYTE)(n - 1) : 0;
}

/**
 * @brief FNSLoad(fontname$,fontslot): loads a font file into a slot.
 *
 * RIAmosFuncLib BLoad into a bank, then its Start into the slot.  Fixed
 * (#984): bank 55 + slot when it exists (below BankLimit); else the bank
 * the slot's font is in, or the highest free bank below the limit (-1
 * when every bank is in use), remembered for FNSUnload.  The original
 * always used 55 + slot: with RIAmosFuncLib's default of 50 banks BLoad
 * took the number as an address and read the file to the address
 * 55 + slot, Start returned 0 and FNSLoad -1.  Fixed (#657): the font
 * has the glyphs of the codes 32 to 31 + (the bank's length - 256) /
 * bytes per character (Length of the bank, the file's size).  Fixed (#663): a file that is no "FNS." font or has a height of 0 is
 * refused: -1, the bank erased, and the slot emptied if its font was the
 * one FNSLoad had put in that bank (BLoad overwrote it); the original
 * stored whatever Start returned (FNSPrint then drew nothing, a font of
 * height 0 65536 rows per character).  Amiga mode only.
 * @param name  d0: the file name
 * @param slot  d1: the slot (& 15)
 * @return d0.w: the slot, -1 if the load failed
 */
static ULONG BLITZ_ROUTINE load_c(ULONG name BL_REG(d0), ULONG slot BL_REG(d1))
{
    struct bl_regs r;
    ULONG start;
    LONG bank, limit;

    slot &= 15;
    r = (struct bl_regs){ 0 };
    limit = (LONG)BLITZ_ALIBJSR_FORM(TOK_banklimit, 1, r);
    bank = 55 + slot;
    if (bank >= limit) {                        /* fixed (#984) */
        bank = slotbank[slot];
        if (bank >= 0 && bank < limit && (loadedslots & (1 << slot))) {
            r = (struct bl_regs){ .d0 = (ULONG)bank };
            if (BLITZ_ALIBJSR(TOK_start, r) != fns.font_add[slot])
                bank = -1;
        } else
            bank = -1;
        if (bank < 0)
            for (bank = limit - 1; bank >= 0; bank--) {
                r = (struct bl_regs){ .d0 = (ULONG)bank };
                if (!BLITZ_ALIBJSR(TOK_start, r))
                    break;
            }
        if (bank < 0)
            return (ULONG)-1;
    }
    if (!BL_JSR_D4_(BL_TOKVAL(TOK_bload, 1), name, bank, 0, 0))
        return (ULONG)-1;
    r = (struct bl_regs){ .d0 = bank };
    start = BLITZ_ALIBJSR(TOK_start, r);
    if (!start)
        return (ULONG)-1;
    if (!isfont((const UBYTE *)start)) {        /* fixed (#663) */
        r = (struct bl_regs){ .d0 = (ULONG)bank };
        BLITZ_ALIBJSR(TOK_erase, r);
        if (slotbank[slot] == bank) {
            if (loadedslots & (1 << slot))
                fns.font_add[slot] = 0;
            loadedslots &= (UWORD)~(1 << slot);
            slotbank[slot] = -1;
        }
        return (ULONG)-1;
    }
    fns.font_add[slot] = start;
    loadedslots |= (UWORD)(1 << slot);
    slotbank[slot] = bank;
    r = (struct bl_regs){ .d0 = (ULONG)bank };
    lastglyph[slot] = filelast((const UBYTE *)start, BLITZ_ALIBJSR(TOK_length, r));
    return slot;
}

/**
 * @brief FNSUnload fontslot: empties the slot and erases its bank.
 *
 * The bank FNSLoad last loaded the slot's font into (fixed, #984), bank
 * 55 + slot if there is none (the original's always).
 * @param slot  d0: the slot (& 15)
 */
static void BLITZ_ROUTINE unload_c(ULONG slot BL_REG(d0))
{
    struct bl_regs r;
    LONG bank;

    slot &= 15;
    fns.font_add[slot] = 0;
    loadedslots &= (UWORD)~(1 << slot);
    lastglyph[slot] = DEFLAST;
    bank = slotbank[slot] >= 0 ? slotbank[slot] : (LONG)(55 + slot);
    slotbank[slot] = -1;
    r = (struct bl_regs){ .d0 = (ULONG)bank };
    BLITZ_ALIBJSR(TOK_erase, r);
}

/**
 * @brief FNSSlot: the address of the 16 font slots (longs).
 * @return d0: the address (in the variable block)
 */
static ULONG BLITZ_ROUTINE slot_c(void)
{
    return (ULONG)fns.font_add;
}

/**
 * @brief FNSSetTab tab_size: the tab size in pixels (32 at first).
 *
 * A size of 0 makes chr$(9) divide by 0: with runtime error checking
 * tabchk refuses a size below 1 (fixed #666).
 * @param t  d0: the tab size
 */
static void BLITZ_ROUTINE settab_c(UWORD t BL_REG(d0))
{
    fns.tabsize = t;
}

/* Registers: the original changes d0 (and a0, d1, d2, d7 in places, the
   RIAmosFuncLib calls more); the thunks keep d1/a0/a1, FNSLength all
   but d0 as the original. */
BLITZ_THUNK(rifnslib_libinit, libinit_c, "d0-d1/a0-a1");
BLITZ_THUNK(_installfns, installfns_c, "d1/a0-a1");
BLITZ_THUNK(_installfns3, installfns3_c, "d1/a0-a1");
BLITZ_THUNK(_removefns, removefns_c, "d0-d1/a0-a1");
BLITZ_THUNK(_fnsoutput, output_c, "d0-d1/a0-a1");
BLITZ_THUNK(_fnsoutput2, output2_c, "d0-d1/a0-a1");
BLITZ_THUNK(_fnsclipoutputset, clipoutput_c, "d0-d1/a0-a1");
BLITZ_THUNK(_fnsink, ink_c, "d0-d1/a0-a1");
BLITZ_THUNK(_fnsprefs, prefs_c, "d0-d1/a0-a1");
BLITZ_THUNK(_fnsprefs2, prefs2_c, "d0-d1/a0-a1");
BLITZ_THUNK(_fnsclipset, clipset_c, "d0-d1/a0-a1");
BLITZ_THUNK(_fnslength, length_c, "d1/a0-a1");
BLITZ_THUNK(_fnslength2, length2_c, "d1/a0-a1");
BLITZ_THUNK(_fnsorigin, origin_c, "d0-d1/a0-a1");
BLITZ_THUNK(_fnsorigin2, origin2_c, "d0-d1/a0-a1");
BLITZ_THUNK(_fnsload, load_c, "d1/a0-a1");
BLITZ_THUNK(_fnsunload, unload_c, "d0-d1/a0-a1");
BLITZ_THUNK(_fnsslot, slot_c, "d1/a0-a1");
BLITZ_THUNK(_fnssettab, settab_c, "d0-d1/a0-a1");

/* ------------------------------------------- error checks (debugger only) */

BLITZ_ERRCHK_MESSAGE(badclip, "FNSClip zone must not start below 0");  /* fixed, #664 */
BLITZ_ERRCHK_MESSAGE(badtab, "FNSSetTab size must be at least 1");     /* fixed, #666 */

/**
 * @brief The error check of FNSClip (debugger only).
 *
 * Fixed (#664), not in the original (rifnslib had no error check area):
 * FNSPrint tests the rows signed at ymin and unsigned at ymax and takes
 * the byte offset of x as ASR.w of the long x & $FFF0; with a negative
 * xmin or ymin a text at negative x or y was written about 64K bytes or
 * rows away.  The release code is unchanged (an invalid argument, D-005).
 *
 * Errors: "FNSClip zone must not start below 0" (xmin or ymin below 0).
 * @param x0  d0: xmin
 * @param y0  d1: ymin
 */
static void BLITZ_ERRCHK clipchk_c(UWORD x0 BL_REG(d0), UWORD y0 BL_REG(d1))
{
    if ((WORD)x0 < 0 || (WORD)y0 < 0)
        BLITZ_RUNERR(badclip);
}

/**
 * @brief The error check of FNSSetTab (debugger only).
 *
 * Fixed (#666), not in the original: a chr$(9) in a printed text moves
 * x to the next tab stop with DIVU tabsize; a size of 0 divided by 0.
 * The release code is unchanged (an invalid argument, D-005).
 *
 * Errors: "FNSSetTab size must be at least 1" (the size, a signed word,
 * below 1).
 * @param t  d0: the tab size
 */
static void BLITZ_ERRCHK tabchk_c(UWORD t BL_REG(d0))
{
    if ((WORD)t < 1)
        BLITZ_RUNERR(badtab);
}

/* the thunks of the check functions */
BLITZ_ERRCHK_THUNK(clipchk, clipchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(tabchk, tabchk_c, "d0-d1/a0-a1");
