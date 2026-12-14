/*
 * printlib - command library 187: Print NPrint Str$ Format FloatMode UStr$.
 *
 * C translation of bblibsrc/printlib (binary of the CD's acidlibs checked:
 * same as the source).  The source INCLUDEs libincs:ffptoascii, which is
 * not on the CD; that routine (FFP -> ASCII with its table of powers of
 * ten) is translated from the binary (offsets $658-$9D3 of ref/printlib.obj).
 *
 * Output goes through inputoutputlib (164): every string is passed to
 * dooutstring1 (a0 = characters, d0 = length, token $5208), the newline
 * of NPrint to dooutsingle ($5207).  inputoutputlib calls the current
 * output handler (DefaultOutput, FileOutput, WindowOutput ...).  Str$ and
 * UStr$ install their own handler (strprint, below) that copies the
 * characters to a3, print the value as Print would, and restore the old
 * handler - with Format active, Str$ formats like Print.
 *
 * Arguments of #unknown type (!args{8}, !repargs{0,1,8}): the compiler
 * pushes the value and then its type as a word; the routine pops the type
 * (MOVE -(a2),d0) and the value (MOVE.l -(a2) for long/quick/float, MOVE
 * -(a2) for byte/word, length then address for a string).  Print/NPrint
 * get the number of arguments in d7 (move.w #numreps,d7).  Str$/UStr$
 * have the value in d0 and pop only the type.
 * DIFF: a2 is a register parameter (const UBYTE *args BL_REG(a2)), read
 * through a local cursor and left unchanged; the original returns with a2
 * decremented by everything it popped (see notes/cmdlibs-port.md).
 *
 * Number formats (Format string empty):
 *   byte/word   decimal, "-" for negative values (DIVU loop, 3/5 digits)
 *   long        decimal by repeated subtraction of powers of ten
 *   quick       integer part, "." and up to 4 decimals (fraction * 10000,
 *               rounded), trailing zeros and a leading "0" removed
 *   float       ffptoascii: 7 significant digits, FloatMode 0 = fixed
 *               point for 1E-9 <= |x| < 1E+7 (decimal exponent -9..6),
 *               else exponent form (1.234567E+7); 1 = always exponent
 *               form; -1 = always fixed point (also whenever a Format
 *               string is set)
 * Format: "#" = digit or space, "0" = digit or zero, "." decimal point,
 * "-" = "-" if negative else space, "+" = "+"/"-", "," = "," (space in
 * the leading pad), other characters literally.  Too many integer digits
 * give "?" and the lowest digits; rounding at the last decimal.
 *
 * Fixed original bugs (intended deviations, docs/libs/deviations.md):
 *   - Quick: a fraction that rounds to 0 left the point: 1+1/65536 ->
 *     "1.", 1/65536 -> ".", -1/65536 -> "-." (#234); now "1", "0", "0".
 *   - Quick: a fraction that rounds to 10000 (x.99995 and more) lost the
 *     carry: Print 2.99999 -> "2." (#233); now "3".
 *   - Format: the original rounds after formatting, in the formatted
 *     characters: a carry out of the first digit was lost (999.96 with
 *     "####.#" -> " 000.0") (#235), and numbers without an integer digit
 *     (|x| < 1: the condition d3 != 0 is then false) were never rounded
 *     (0.567 with ".##" or "###.##" -> ".56") (#236).  Now the digits are
 *     rounded before formatting (fmtround): "1000.0", ".57".
 *   - Format: too many integer digits gave "?" and then only padding for
 *     the whole integer part (1234.5 with "##" -> "?  ") (#238); now "?"
 *     and the lowest digits ("?35").
 *   - Format: the sign was lost when the format has no "-"/"+" (-7 with
 *     "###" -> "  7") (#237); now the "-" takes a leading place in front
 *     of the number and of the zeros of "0" places (" -7", "000" ->
 *     "-07"), or counts as an excess character of the overflow.
 *   - ffptoascii, fixed point with FloatMode -1 (or a Format string) and
 *     |x| < 1E-17: the digits were written past the end of the 50 byte
 *     buffer into the first entry (1E19) of the table of powers of ten,
 *     which changed later conversions of numbers >= 1E18 (#241); the
 *     buffer has 52 bytes now, the output is the same.
 *   - Str$ and UStr$ of a string printed it as a byte (the low byte of
 *     the address) (#242); now the result is the string itself.
 *
 * BUG(orig):
 *   - By design (#240): Format with more than 32 characters (no check
 *     without the debugger): the copy runs over formlen/formlead/
 *     formtrail/decpos and further into the conversion buffers (the
 *     layout of the variables below is that of the original so that this
 *     goes the same way).
 *   - BUG(orig) (#1412): Str$ and UStr$ install their
 *     handler with dosetout and take it away with dosetout again, so
 *     every Str$ leaves two entries on inputoutputlib's output stack,
 *     the channel it replaced and then strprint.  A PopOutput after a
 *     Str$ makes strprint the output: what is printed afterwards is
 *     copied to a3 (the string work area) and never shown (bug-orig
 *     test printlib-strstr-popoutput).
 * Not bugs:
 *   - the output style of Blitz 2, the same for Quick and Float: numbers
 *     below 1 have no leading 0 (".5"); 0 is "0".
 *   - strprint, the handler of Str$, has the same code for single
 *     characters (JSR (a6)) as for strings (a0, d0) - inputoutputlib's
 *     dooutsingle would copy d0 characters from a0.  printlib never
 *     outputs single characters to it.
 *
 * Registers: the original changes d0-d7/a0-a2 (Print), d0-d1/a0-a2/d4-d6
 * (Str$, d2-d3 kept), d1-d5/a0-a1 (Format, d0 kept); C keeps d2-d7/a2/a6
 * (the register rule), init keeps everything like the original.  a3 only changes where the original changes it
 * (string result of Str$/UStr$).
 *
 * Error check (debugger only): formatchk - Format string longer than 32
 * characters -> "Format String too long".  Fixed (intended deviation,
 * #43): printctrlc after Print and NPrint, Ctrl-C on the console ends
 * the program (inputoutputlib ctrlcout; not in the original).
 */
#include "blitzlib.h"
#include <stddef.h>

/* entry points (aliases / thunks / C routines, defined below) */
void doformat(void), dofloatmode(void), printlib_codeinit(void);
void formatchk(void), printctrlc(void);
void BLITZ_ROUTINE doprint(UWORD n BL_REG(d7), const UBYTE *args BL_REG(a2));
void BLITZ_ROUTINE donprint(UWORD n BL_REG(d7), const UBYTE *args BL_REG(a2));
ULONG BLITZ_ROUTINE dostrstr(ULONG v BL_REG(d0), const UBYTE *args BL_REG(a2));
ULONG BLITZ_ROUTINE doustrstr(ULONG v BL_REG(d0), const UBYTE *args BL_REG(a2));

BLITZ_ENTRY_DECL(init);

/* !libheader{#printlib,init,0,0,errors} */
BLITZ_LIBHEADER(LIB_printlib, init, BL_NORET, 0, BLITZ_ERROR_AREA);

BLITZ_ASTATEMENT();
BLITZ_REPARGS(0, 1, BL_UNKNOWN);
BLITZ_LIBS(LIB_ffplib, BL_LA6);
BLITZ_SUBS(doprint, 0, printctrlc);
BLITZ_NAME("Print", "Expression[,Expression...]");

BLITZ_ASTATEMENT();
BLITZ_REPARGS(0, 1, BL_UNKNOWN);
BLITZ_LIBS(LIB_ffplib, BL_LA6);
BLITZ_SUBS(donprint, 0, printctrlc);
BLITZ_NAME("NPrint", "Expression[,Expression...]");

BLITZ_AFUNCTION(BL_STRING);
BLITZ_ARGS(BL_UNKNOWN);
BLITZ_LIBS(LIB_ffplib, BL_LA6);
BLITZ_SUBS(dostrstr, 0, 0);
BLITZ_NAME("Str$", "(Expression)");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_STRING);
BLITZ_LIBS0();
BLITZ_SUBS(doformat, formatchk, 0);
BLITZ_NAME("Format", "FormatString");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(dofloatmode, 0, 0);
BLITZ_NAME("FloatMode", "Mode : -1=standard, 0=guess, 1=exp");

BLITZ_AFUNCTION(BL_STRING);
BLITZ_ARGS(BL_UNKNOWN);
BLITZ_LIBS(LIB_ffplib, BL_LA6);
BLITZ_SUBS(doustrstr, 0, 0);
BLITZ_NAME("UStr$", "(Expression)");

BLITZ_NULLSUB_AT(init, printlib_codeinit, 0, 0);

BLITZ_LIBFIN();

/* ------------------------------------------------------------ variables */

/* The variables in the order of the original (offsets $1C6-$233 of the
   binary): a Format string longer than 32 characters overwrites the ones
   behind `form` (By design (#240), see above), and ezchar reads the byte before
   `chars` ($20) for a "," at the start.  All accesses that may leave a
   member go through pointers into the whole struct. */
static struct BL_PACKED printvars {
    UBYTE form[32];         /* the Format string */
    UWORD formlen;          /* its length (0 = no Format) */
    UWORD formlead;         /* number of digit places before the point */
    UWORD formtrail;        /* ... after the point */
    UWORD decpos;           /* pos of decimal point (always 0/-1, unused) */
    UWORD space2;           /* Dc $2020 */
    UBYTE chars[32];        /* converted format string */
    UBYTE numbuff[32];      /* makelong; makeval/quick write backwards */
    UWORD numbufff;         /*   from here (and the 0 here ends them) */
    UWORD floatmode;        /* 0 = guess, + = never kludge, - = always kludge */
} pl = { .space2 = 0x2020 };
static_assert(sizeof pl == 0x234 - 0x1c6);

#define PL_BASE   ((UBYTE *)&pl)
#define PL_FORM   (PL_BASE + offsetof(struct printvars, form))
#define PL_CHARS  (PL_BASE + offsetof(struct printvars, chars))
#define PL_NUMBUFF (PL_BASE + offsetof(struct printvars, numbuff))
#define PL_NUMBUFFF (PL_BASE + offsetof(struct printvars, numbufff))

/* ffptoascii's buffers and table, in the order of the binary ($872-$9D3):
   buf1 = sign, digits and exponent form, buf2 = fixed point form (the
   point at buf2[24]), then the 48 powers of ten {binary exponent,
   mantissa} 1E19 ... 1E-28.
   Fixed (#241): buf2 has 52 bytes, the binary's 50: the fixed point form
   of the smallest FFP numbers (2.7E-20 .. 1E-17, first digit at the 18th
   to 20th decimal) writes its 7 digits and a "0" up to buf2[51]; in the
   original these bytes are the first entry (1E19) of the table, and
   numbers of 1E18 and more print wrong digits afterwards.
   Read only by ffptoascii's assembler (used: GCC sees no C access), word
   aligned for its word and long accesses. */
static struct BL_PACKED ffpvars {
    UBYTE buf1[16];
    UBYTE buf2[52];
    UWORD tab[48][3];
} fa __attribute__((used, aligned(2))) = {
    .tab = {
#define T(e, m) { (e), (UWORD)((m) >> 16), (UWORD)(m) }
        T(0x0040, 0x8ac72305), T(0x003c, 0xde0b6b3a), T(0x0039, 0xb1a2bc2f),
        T(0x0036, 0x8e1bc9bf), T(0x0032, 0xe35fa932), T(0x002f, 0xb5e620f5),
        T(0x002c, 0x9184e72a), T(0x0028, 0xe8d4a510), T(0x0025, 0xba43b740),
        T(0x0022, 0x9502f900), T(0x001e, 0xee6b2800), T(0x001b, 0xbebc2000),
        T(0x0018, 0x98968000), T(0x0014, 0xf4240000), T(0x0011, 0xc3500000),
        T(0x000e, 0x9c400000), T(0x000a, 0xfa000000), T(0x0007, 0xc8000000),
        T(0x0004, 0xa0000000), T(0x0001, 0x80000000), T(0xfffd, 0xcccccccd),
        T(0xfffa, 0xa3d70a3d), T(0xfff7, 0x83126e98), T(0xfff3, 0xd1b71759),
        T(0xfff0, 0xa7c5ac47), T(0xffed, 0x8637bd06), T(0xffe9, 0xd6bf94d6),
        T(0xffe6, 0xabcc7712), T(0xffe3, 0x89705f41), T(0xffdf, 0xdbe6fecf),
        T(0xffdc, 0xafebff0c), T(0xffd9, 0x8cbccc09), T(0xffd5, 0xe12e1342),
        T(0xffd2, 0xb424dc35), T(0xffcf, 0x901d7cf7), T(0xffcb, 0xe69594bf),
        T(0xffc8, 0xb877aa32), T(0xffc5, 0x9392ee8f), T(0xffc1, 0xec1e4a7e),
        T(0xffbe, 0xbce50865), T(0xffbb, 0x971da050), T(0xffb7, 0xf1c90081),
        T(0xffb4, 0xc16d9a01), T(0xffb1, 0x9abe14cd), T(0xffad, 0xf79687ae),
        T(0xffaa, 0xc6120625), T(0xffa7, 0x9e74d1b8), T(0xffa3, 0xfd87b5f3),
#undef T
    },
};

static_assert(sizeof fa == 0x9d4 - 0x872 + 2);

/* ------------------------------------------------------------- output */

/* ALibJsr #inputoutputlib LSL 7+8: string to the current output, d0 =
   what the handler returns (the length for strprint).  Inline in Print's
   entry and in prtype1 (formatted numbers): the call may change
   d2-d7/a2/a6, so every C function around one saves them; with the
   number conversion free of calls, the entry saves them once.  Str$ needs
   no output call (wstr). */
BL_ALWAYS_INLINE ULONG output(const UBYTE *s, ULONG len)
{
    struct bl_regs r = { .d0 = len, .a0 = (ULONG)s };

    return BLITZ_ALIBJSR(TOK_iooutstring1, r);
}

/* ------------------------------------------------------------- Format */

/* fmtchars - the number a0 (d0 characters) formatted with the Format
   string (formlen != 0, prtype2 tests it) into chars; returns the end of
   the formatted characters (the original's a1: SUB.l a0,a1:MOVE.l a1,d0
   is the length prtype2 outputs).  Word arithmetic as in the original.
   The rounding, the digit counts, the sign and the overflow in C; the
   loops over the format string in assembler, for speed (tests/perf
   bstr.strfmt, #1403: in C, ezchar a function with its state in memory,
   the Format part took 2.8 times the original's cycles): the leading
   places ('leadloop, formlead of them), the "-" (#237) and 'dotrail (a
   "." of the number skipped), the trailing places ('trailloop,
   formtrail), the excess ('doexcess: a digit place there is passed over,
   it consumes no character, as ezchar returns BEQ at it).  Each part
   takes a literal character as ezchar does (the subroutine at 50:) and
   ends with the format string used up (ezchar's SUBQ #1,d6:BMI 'noch,
   'alldone).
   Fixed (#235, #236): the digits are rounded first, to formtrail places
   after the point: the digit behind the last place decides (>= '5' rounds
   up), the carry runs to the front through the digits and, out of the
   first digit, makes a new leading "1".  The text is cut behind the last
   place (the trailing part never writes more).  The original rounds
   afterwards, in the formatted characters, only if d3 != 0 (d3 is then
   -(the number of integer digits), so a number below 1 was never
   rounded), and it loses a carry out of the first digit (999.96 with
   "####.#" -> " 000.0").  The rounding is done in place: the text is one
   of printlib's own buffers (numbuff, ffptoascii's buf2), which the next
   conversion writes anew; only a carry out of the first digit copies it
   behind the new "1". */
static __attribute__((noinline)) UBYTE *fmtchars(const UBYTE *numtext, ULONG len)
{
    UBYTE rounded[64];                          /* "1" and the rounded digits */
    UBYTE *out = PL_CHARS;                      /* a1 */
    const UBYTE *form = PL_FORM;                /* a2 */
    UWORD nchars = len;
    UWORD left = pl.formlen;                    /* d6: characters left */
    UWORD ldigits;                              /* the leading digits */
    UWORD trail;                                /* the trailing digits */
    UWORD lpad;                                 /* d3: leading spaces/zeros to write */
    UWORD count;
    UWORD neg = 0;                              /* the original's d2 = 0 */
    UWORD sign = 0;                             /* 1: a "-" of our own to place */
    UWORD point, cut;
    UBYTE c;

    if (*numtext == '-') {
        neg = 1;
        numtext++;
        nchars--;
    }
    for (point = 0; point < nchars && numtext[point] != '.'; point++)
        ;
    cut = point + 1 + pl.formtrail;             /* the first digit not printed */
    if (point < nchars && cut < nchars && cut < sizeof rounded) {
        UBYTE *q = (UBYTE *)numtext + cut;

        nchars = cut;
        if (*q >= '5') {
            for (;;) {
                if (q == numtext) {             /* the carry out of the first digit */
                    q = rounded;
                    *q++ = '1';
                    for (count = 0; count < cut; count++)
                        *q++ = numtext[count];
                    numtext = rounded;
                    nchars++;
                    point++;
                    break;
                }
                c = *--q;
                if (c < '0' || c > '9')
                    continue;
                if (++c <= '9') {
                    *q = c;
                    break;
                }
                *q = '0';
            }
        }
    }
    /* the digits before and after the point ('loop: DBF d6 over all) */
    ldigits = nchars;
    trail = 0;
    if (point < nchars) {
        ldigits = point;
        trail = nchars - point - 1;
    }

    /* Fixed (#237): a negative number and a format without "-" or "+"
       (which write the sign as literal characters): the "-" needs one
       leading place (the original drops it: -7 with "###" -> "  7").  The
       places are filled as for the magnitude, then the "-" replaces the
       first zero of a "0" place or else the space in front of the number
       (" -7", "-07" with "000", " -300" with "#,###").  If it does not
       fit, it counts as the first excess character of the overflow. */
    if (neg) {
        sign = 1;
        for (count = 0; count < pl.formlen; count++)
            if (PL_FORM[count] == '-' || PL_FORM[count] == '+')
                sign = 0;
    }

    lpad = pl.formlead - ldigits;
    if ((WORD)(lpad - sign) < 0) {              /* Overflow! */
        UWORD over = sign - lpad;               /* d5 */

        *out++ = '?';
        if (sign) {                             /* the "-" is dropped first */
            sign = 0;
            over--;
        }
        numtext += (WORD)over;                  /* ADD d5,a0 (sign extended) */
        nchars -= over;
        /* Fixed (#238): no padding, the places take the lowest digits (the
           original sets d5 = formlead, so every place became padding:
           1234.5 with "##" -> "?  ") */
        lpad = 0;
    }

    {
        register const UBYTE *a0 __asm("a0") = numtext;
        register UBYTE *a1 __asm("a1") = out;
        register const UBYTE *a2 __asm("a2") = form;
        register UWORD d1 __asm("d1") = nchars;
        register UWORD d2 __asm("d2") = neg | sign << 8;
        register UWORD d3 __asm("d3") = lpad;
        register UWORD d4 __asm("d4") = trail;
        register UWORD d5 __asm("d5") = pl.formlead;
        register UWORD d6 __asm("d6") = left;

        __asm volatile(
            "   moveq   #0,%%d7\n"              /* zero: the first "0" pad */
            "   suba.l  %%a6,%%a6\n"            /* first: the first digit */
            "   tst.w   %%d5\n"
            "   jeq     20f\n"
            /* 'leadloop */
            "1: subq.w  #1,%%d6\n"              /* ezchar: SUBQ #1,d6:BMI 'noch */
            "   jmi     40f\n"
            "   move.b  (%%a2)+,%%d0\n"
            "   cmp.b   #35,%%d0\n"             /* "#" */
            "   jeq     2f\n"
            "   cmp.b   #48,%%d0\n"             /* "0" */
            "   jeq     5f\n"
            "   jbsr    50f\n"                  /* a literal character */
            "   jra     1b\n"
            "2: subq.w  #1,%%d3\n"
            "   jpl     4f\n"
            "   subq.w  #1,%%d1\n"
            "   jmi     4f\n"
            "3: cmpa.w  #0,%%a6\n"              /* a digit */
            "   jne     31f\n"
            "   movea.l %%a1,%%a6\n"
            "31:move.b  (%%a0)+,(%%a1)+\n"
            "   jra     7f\n"
            "4: move.b  #32,(%%a1)+\n"          /* 'putspc */
            "   jra     7f\n"
            "5: subq.w  #1,%%d3\n"              /* 'iszero */
            "   jmi     6f\n"
            "   tst.l   %%d7\n"
            "   jne     51f\n"
            "   move.l  %%a1,%%d7\n"
            "51:move.b  #48,(%%a1)+\n"          /* 'putzero */
            "   jra     7f\n"
            "6: subq.w  #1,%%d1\n"
            "   jmi     4b\n"
            "   jra     3b\n"
            "7: subq.w  #1,%%d5\n"
            "   jne     1b\n"
            /* Fixed (#237): the "-" (a6 = q) */
            "20:cmp.w   #0x100,%%d2\n"
            "   jcs     25f\n"
            "   move.l  %%a6,%%d0\n"
            "   jne     21f\n"
            "   movea.l %%a1,%%a6\n"            /* q = first ? first : out */
            "21:tst.l   %%d7\n"
            "   jeq     22f\n"
            "   movea.l %%d7,%%a6\n"            /* q = zero + 1 */
            "   addq.w  #1,%%a6\n"
            "   jra     23f\n"
            "22:cmpa.l  #_pl+%c[chars],%%a6\n"  /* back to the space before */
            "   jls     23f\n"
            "   cmp.b   #32,-1(%%a6)\n"
            "   jeq     23f\n"
            "   subq.w  #1,%%a6\n"
            "   jra     22b\n"
            "23:cmpa.l  #_pl+%c[chars],%%a6\n"
            "   jls     25f\n"
            "   move.b  #45,-1(%%a6)\n"
            /* 'dotrail: a "." of the number is skipped */
            "25:subq.w  #1,%%d1\n"
            "   jmi     26f\n"
            "   cmp.b   #46,(%%a0)+\n"
            "   jeq     27f\n"
            "   subq.w  #1,%%a0\n"
            "26:addq.w  #1,%%d1\n"              /* 'askip2 */
            "27:move.w  _pl+%c[ftrail],%%d5\n"
            "   jeq     30f\n"
            /* 'trailloop */
            "28:subq.w  #1,%%d6\n"
            "   jmi     40f\n"
            "   move.b  (%%a2)+,%%d0\n"
            "   cmp.b   #35,%%d0\n"
            "   jeq     29f\n"
            "   cmp.b   #48,%%d0\n"
            "   jeq     29f\n"
            "   jbsr    50f\n"
            "   jra     28b\n"
            "29:subq.w  #1,%%d4\n"
            "   jmi     291f\n"
            "   subq.w  #1,%%d1\n"
            "   jmi     291f\n"
            "   move.b  (%%a0)+,(%%a1)+\n"
            "   jra     292f\n"
            "291:cmp.b  #35,%%d0\n"             /* 'putspc2 / 'putzero2 */
            "   jne     293f\n"
            "   moveq   #32,%%d0\n"
            "293:move.b %%d0,(%%a1)+\n"
            "292:subq.w #1,%%d5\n"
            "   jne     28b\n"
            /* 'doexcess: a digit place is not consumed */
            "30:subq.w  #1,%%d6\n"
            "   jmi     40f\n"
            "   move.b  (%%a2),%%d0\n"
            "   cmp.b   #35,%%d0\n"
            "   jeq     30b\n"
            "   cmp.b   #48,%%d0\n"
            "   jeq     30b\n"
            "   addq.w  #1,%%a2\n"
            "   jbsr    50f\n"
            "   jra     30b\n"
            /* ezchar's literal character d0: "-" ('dominus), "+"
               ('doplus), "," ('docomma: a space in the leading pad) */
            "50:cmp.b   #45,%%d0\n"
            "   jeq     52f\n"
            "   cmp.b   #43,%%d0\n"
            "   jeq     53f\n"
            "   cmp.b   #44,%%d0\n"
            "   jeq     54f\n"
            "55:move.b  %%d0,(%%a1)+\n"
            "   rts\n"
            "52:moveq   #32,%%d0\n"
            "   tst.b   %%d2\n"
            "   jeq     55b\n"
            "   moveq   #45,%%d0\n"
            "   jra     55b\n"
            "53:tst.b   %%d2\n"
            "   jeq     55b\n"
            "   moveq   #45,%%d0\n"
            "   jra     55b\n"
            "54:cmp.b   #32,-1(%%a1)\n"
            "   jne     55b\n"
            "   moveq   #32,%%d0\n"
            "   jra     55b\n"
            "40:\n"                             /* 'alldone */
            : "+a"(a0), "+a"(a1), "+a"(a2), "+d"(d1), "+d"(d2), "+d"(d3),
              "+d"(d4), "+d"(d5), "+d"(d6)
            : [chars] "i"(offsetof(struct printvars, chars)),
              [ftrail] "i"(offsetof(struct printvars, formtrail))
            : "d0", "d7", "a6", "cc", "memory");
        return a1;
    }
}

/* prtype1 - fmtchars, then the formatted characters to the output (the
   original returns their length and prtype2 outputs).  The output is here
   and not in prtype2 so that the address of chars is not in the argument
   loop of doprint: gcc keeps it there in a register and builds the
   address of numbuff from it in two instructions (move.w #32,a0 / add.l
   #pl+42,a0) instead of one lea (#1255). */
static __attribute__((noinline)) ULONG prtype1(const UBYTE *numtext, ULONG len)
{
    UBYTE *end = fmtchars(numtext, len);

    return output(PL_CHARS, end - PL_CHARS);    /* SUB.l a0,a1:MOVE.l a1,d0 */
}

/* prtype2 - a0 = buffer, null terminated: its length, then output,
   formatted with the Format string if there is one (prtype1) */
BL_ALWAYS_INLINE ULONG prtype2(const UBYTE *buf)
{
    const UBYTE *p = buf;
    ULONG n = (ULONG)-1;

    do
        n++;
    while (*p++);
    if (pl.formlen)                             /* MOVE formlen(pc),d1:BEQ 'done */
        return prtype1(buf, n);
    return output(buf, n);
}

/**
 * @brief Format FormatString - the format of numbers for Print, NPrint and
 * Str$ ("" = none).
 *
 * doformat - copy the string to form, count the digit places before and
 * after the point.  "#" = digit or space, "0" = digit or zero, "."
 * decimal point, "-" = "-" if negative else space, "+" = "+"/"-", "," =
 * "," (space in the leading pad), other characters literally.  With a
 * Format string floats are always fixed point.  The original keeps d0
 * (MOVE.l d0,a0).
 *
 * By design (#240): a Format string longer than 32 characters (no check
 * without the debugger) runs over formlen/formlead/formtrail/decpos and
 * further into the conversion buffers.  (The bugs of the formatting
 * itself, #235-#238, are fixed.)
 *
 * Errors (debugger only, formatchk): "Format String too long" (> 32).
 *
 * @param s d0: the characters.
 * @param args a2: the argument stack: the length is popped with
 *        MOVE.l -(a2),d1, only its low word is used.
 */
static void BLITZ_ROUTINE doformat_c(const UBYTE *s BL_REG(d0),
                                     const UBYTE *args BL_REG(a2))
{
    const UBYTE *sp = args;
    UBYTE *out = PL_FORM;
    UWORD n = BL_POPL(sp), point, lead, trail, count;

    pl.formlen = n;
    if (!n)
        return;
    n--;
    point = 0xffff;                             /* pos of decimal point */
    lead = 0;                                   /* number of leading chars */
    trail = 0;                                  /* number of trailing... */
    count = 0;                                  /* counter (never counted) */
    do {
        UBYTE c = *s++;

        *out++ = c;                             /* may run over formlen ... */
        if (c == '.')
            point = count;
        else if (c == '#' || c == '0') {
            lead++;
            if ((WORD)point >= 0) {
                lead--;
                trail++;
            }
        }
    } while (--n != 0xffff);
    /* MOVE d2,decpos:MOVE d3,formlead:MOVE d4,formtrail (through the
       struct: the loop may have written over them) */
    *(volatile UWORD *)&pl.decpos = point;
    *(volatile UWORD *)&pl.formlead = lead;
    *(volatile UWORD *)&pl.formtrail = trail;
}
BLITZ_ALIAS(doformat, doformat_c);

/**
 * @brief FloatMode Mode - how floats are printed: -1 = always fixed point
 * ("standard"), 0 = guess (fixed point for 1E-9 <= |x| < 1E+7, else
 * exponent form), 1 = always exponent form.
 *
 * Keeps all registers like the original.
 *
 * Fixed (#241): fixed point with FloatMode -1 (or a Format string) and
 * |x| < 1E-17 wrote past the 50 byte buffer into the table of powers of
 * ten; the buffer has 52 bytes.
 *
 * @param m d0: the mode.
 */
static void BLITZ_ROUTINE dofloatmode_c(UWORD m BL_REG(d0))
{
    pl.floatmode = m;                           /* MOVE d0,floatmode */
}
BLITZ_ALIAS(dofloatmode, dofloatmode_c);

/** @brief Library init - no Format, FloatMode 0.  Keeps all registers. */
static void BLITZ_ROUTINE codeinit_c(void)
{
    pl.formlen = 0;
    pl.floatmode = 0;
}
BLITZ_THUNK(printlib_codeinit, codeinit_c, "d0-d1/a0-a1");

/* --------------------------------------------------- integer -> ASCII */

/* makeval3 - d1+1 digits of d0 backwards before a0: the original's loop
   (DIVU #10:SWAP:OR #48:MOVE.b -(a0):CLR:SWAP:DBF), in assembler and
   inline (#1403: in C a function of its own, its value through memory) */
BL_ALWAYS_INLINE UBYTE *makeval3(UBYTE *dst, ULONG value, UWORD n)
{
    __asm("0: divu    #10,%0\n"
          "   swap    %0\n"
          "   or.w    #48,%0\n"
          "   move.b  %0,-(%1)\n"
          "   clr.w   %0\n"
          "   swap    %0\n"
          "   dbf     %2,0b"
          : "+d"(value), "+a"(dst), "+d"(n) : : "cc", "memory");
    return dst;
}

/* makeval2 - makeval3 without leading zeros ("0" if all are zero; the
   string behind the digits ends the scan) */
static UBYTE *makeval2(UBYTE *dst, ULONG value, UWORD n)
{
    dst = makeval3(dst, value, n);
    while (*dst++ == '0')
        ;
    if (!*--dst)
        *--dst = '0';
    return dst;
}

/* makeval - signed d0 with at most d1+1 digits; the text for prtype2 */
static UBYTE *makeval(ULONG value, UWORD n)
{
    UBYTE *dst = PL_NUMBUFFF;

    if ((LONG)value < 0) {
        dst = makeval2(dst, -value, n);
        *--dst = '-';
        return dst;
    }
    return makeval2(dst, value, n);
}

/* from the highest down (the original has them the other way round and
   walks them from the end): the walk from the start of the table gets one
   lea from gcc, the start address of a walk from the end two instructions
   (move.w #40,a2 / add.l #divisors,a2, #1255) */
static const ULONG divisors[10] = {
    1000000000, 100000000, 10000000, 1000000, 100000,
    10000, 1000, 100, 10, 1,
};

/* makelong - decimal of a long to numbuff (-$80000000 stays negative
   after NEG and is printed unsigned: "-2147483648") */
static void makelong(ULONG value)
{
    UBYTE *dst = PL_NUMBUFF;
    int started = 0;
    WORD i;

    if ((LONG)value < 0) {
        *dst++ = '-';
        value = -value;
    }
    for (i = 0; i < 10; i++) {
        UBYTE ch = '0';

        while (value >= divisors[i]) {          /* CMP.l:BCS (unsigned) */
            value -= divisors[i];
            ch++;
        }
        if (ch != '0' || started) {
            *dst++ = ch;
            started = 1;
        }
    }
    if (!started)
        *dst++ = '0';
    *dst = 0;
}

/* plong2, pbyte2, pword2, pquick2, pfloat2 - the text of a value for
   prtype2 */
static UBYTE *plong2(ULONG value)
{
    makelong(value);
    return PL_NUMBUFF;
}

static UBYTE *pbyte2(ULONG value)
{
    return makeval((LONG)(BYTE)value, 2);       /* EXT d0:EXT.l d0 */
}

static UBYTE *pword2(ULONG value)
{
    return makeval((LONG)(WORD)value, 4);       /* EXT.l d0 */
}

/* 'quick3 - d2 = what to print (not negative, except $80000000): fraction
   "." + 4 digits with trailing zeros removed, then the integer part */
static UBYTE *quick3(ULONG value)
{
    UBYTE *dst = PL_NUMBUFFF;
    ULONG frac = (UWORD)value;

    if (frac) {
        UBYTE *p;

        frac = (ULONG)(UWORD)frac * 10000;      /* MULU #10000,d0 */
        if ((UWORD)frac >= 0x8000)              /* CMP #$8000,d1:BCS */
            frac = (frac >> 16) + 1;
        else
            frac >>= 16;
        /* Fixed (#233): a fraction that rounds to 10000 carries into the
           integer part (the original prints the four digits "0000" and
           keeps the integer part: 2.99999 -> "2.") */
        if (frac >= 10000) {
            frac = 0;
            value += 0x10000;
        }
        dst = makeval3(PL_NUMBUFFF, frac, 3);
        *--dst = '.';
        p = PL_NUMBUFFF;
        /* 'f0l: strip the trailing zeros, then the point if nothing is
           left behind it.  Fixed (#234): the original compares the point
           with the '0' it has just tested, so it never stops at the point
           ("x." for .0000). */
        while (p[-1] == '0')
            p--;
        if (p[-1] == '.')
            p--;
        *p = 0;                                 /* 'skip2 */
    }
    return makeval2(dst, value >> 16, 4);       /* 'skip3 */
}

static UBYTE *pquick2(ULONG value)
{
    ULONG quick = value;
    UBYTE *str;

    if ((LONG)quick < 0) {
        str = quick3(-quick);
        /* Fixed (#234): no "-" in front of a value that rounds to 0 */
        if (str[0] != '0' || str[1])
            *--str = '-';
    } else
        str = quick3(quick);
    return str;
}

/* ------------------------------------------------------- ffptoascii */

/* ffptoascii (libincs:ffptoascii, from the binary $658-$871) - FFP number
   d0 to a null terminated string; mode = FloatMode (<0 fixed point, 0
   guess, >0 exponent form).  Integer arithmetic only (no mathffp): 7
   digits from the table of powers of ten, rounding with $80 below the
   mantissa.
   In assembler as the original's, for speed (tests/perf bstr.strfmt,
   #1403): in C the digit loop (SUB.l:DBCS) and the fill of buf2 with
   "0000" longs took 1.4 times the original's cycles.  Not taken over: the
   "E+00" the original writes to buf1+10 before the digits and never uses
   (the exponent form writes its own behind the digits; nothing reads
   buf1 behind the string's end).  The offsets into fa are operands, so
   buf2 keeps its 52 bytes (#241) and the table its place behind it. */
static UBYTE *ffptoascii(ULONG value, UWORD mode)
{
    register ULONG d0 __asm("d0") = value;
    register ULONG d1 __asm("d1") = mode;
    register UBYTE *a0 __asm("a0");

    __asm volatile(
        "   lea     _fa,%%a0\n"                 /* buf1 */
        "   tst.b   %%d0\n"
        "   jne     0f\n"
        "   moveq   #65,%%d0\n"
        "0: move.w  #0x2b2e,(%%a0)\n"           /* "+." */
        "   move.w  %%d1,-(%%sp)\n"             /* the mode */
        "   move.b  %%d0,%%d1\n"
        "   jpl     1f\n"
        "   addq.b  #2,(%%a0)\n"                /* "-" */
        "1: add.b   %%d1,%%d1\n"
        "   move.b  #0x80,%%d0\n"
        "   eor.b   %%d0,%%d1\n"
        "   ext.w   %%d1\n"
        "   asr.w   #1,%%d1\n"                  /* d1 = binary exponent */
        /* the power of ten <= the number: a2 -> entry, d3 = exponent+1 */
        "   moveq   #1,%%d3\n"
        "   lea     _fa+%c[one],%%a2\n"
        "   cmp.w   (%%a2),%%d1\n"
        "   jlt     5f\n"
        "   jgt     4f\n"
        "2: cmp.l   2(%%a2),%%d0\n"
        "   jcc     6f\n"
        "3: addq.w  #6,%%a2\n"
        "   subq.w  #1,%%d3\n"
        "   jra     6f\n"
        "4: subq.w  #6,%%a2\n"
        "   addq.w  #1,%%d3\n"
        "   cmp.w   (%%a2),%%d1\n"
        "   jgt     4b\n"
        "   jeq     2b\n"
        "   jra     3b\n"
        "5: addq.w  #6,%%a2\n"
        "   subq.w  #1,%%d3\n"
        "   cmp.w   (%%a2),%%d1\n"
        "   jlt     5b\n"
        "   jeq     2b\n"
        /* 7 digits: subtract the power of ten, shifted to the number's
           exponent, until it borrows */
        "6: moveq   #6,%%d2\n"
        "   lea     2(%%a0),%%a1\n"
        "   tst.l   %%d0\n"
        "   jpl     7f\n"
        "   tst.b   5(%%a2)\n"
        "   jne     8f\n"
        "7: clr.b   %%d0\n"                     /* exact power: no rounding */
        "8: move.w  %%d1,%%d4\n"
        "   sub.w   (%%a2)+,%%d4\n"
        "   move.l  (%%a2)+,%%d5\n"
        "   lsr.l   %%d4,%%d5\n"
        "   moveq   #9,%%d4\n"
        "9: sub.l   %%d5,%%d0\n"
        "   dbcs    %%d4,9b\n"
        "   jcs     10f\n"
        "   clr.b   %%d4\n"
        "10:add.l   %%d5,%%d0\n"
        "   sub.b   #9,%%d4\n"
        "   neg.b   %%d4\n"
        "   or.b    #48,%%d4\n"
        "   move.b  %%d4,(%%a1)+\n"
        "   dbf     %%d2,8b\n"
        "   move.b  #48,(%%a1)+\n"
        "   move.w  (%%sp)+,%%d1\n"
        "   jmi     20f\n"
        "   jne     11f\n"
        "   cmp.w   #8,%%d3\n"
        "   jcs     20f\n"
        "   cmp.w   #-8,%%d3\n"
        "   jcc     20f\n"
        /* exponent form: d.dddddd without trailing zeros, E+-n */
        "11:move.b  2(%%a0),1(%%a0)\n"
        "   move.b  #46,2(%%a0)\n"
        "12:cmp.b   #48,-(%%a1)\n"
        "   jeq     12b\n"
        "   cmp.b   #46,(%%a1)+\n"
        "   jne     13f\n"
        "   subq.w  #1,%%a1\n"
        "   cmp.b   #48,1(%%a0)\n"
        "   jeq     15f\n"
        "13:subq.w  #1,%%d3\n"
        "   move.b  #69,(%%a1)+\n"
        "   move.b  #43,(%%a1)+\n"
        "   tst.w   %%d3\n"
        "   jpl     14f\n"
        "   move.b  #45,-1(%%a1)\n"
        "   neg.w   %%d3\n"
        "14:moveq   #0,%%d2\n"
        "   move.w  %%d3,%%d2\n"
        "   divu    #10,%%d2\n"
        "   tst.w   %%d2\n"
        "   jeq     141f\n"
        "   move.w  %%d2,%%d1\n"
        "   add.w   #48,%%d1\n"
        "   move.b  %%d1,(%%a1)+\n"
        "141:lsl.w  #1,%%d2\n"
        "   move.w  %%d2,%%d1\n"
        "   lsl.w   #2,%%d2\n"
        "   add.w   %%d1,%%d2\n"
        "   sub.w   %%d2,%%d3\n"
        "   add.w   #48,%%d3\n"
        "   move.b  %%d3,(%%a1)+\n"
        "15:clr.b   (%%a1)\n"
        "   cmp.b   #45,(%%a0)\n"
        "   jeq     29f\n"
        "   addq.w  #1,%%a0\n"
        "   jra     29f\n"
        /* fixed point: the digits into "000...000.000...000" */
        "20:lea     _fa+%c[b2],%%a0\n"
        "   lea     _fa+%c[b2]+26,%%a1\n"
        "   moveq   #5,%%d1\n"
        "   move.l  #0x30303030,%%d2\n"
        "   move.b  %%d2,-1(%%a1)\n"
        "21:move.l  %%d2,(%%a0)+\n"
        "   move.l  %%d2,(%%a1)+\n"
        "   dbf     %%d1,21b\n"
        "   move.b  #46,(%%a0)\n"               /* the point at buf2+24 */
        "   tst.w   %%d3\n"
        "   jpl     22f\n"
        "   addq.w  #1,%%a0\n"
        "22:suba.w  %%d3,%%a0\n"
        "   lea     _fa+2,%%a1\n"
        "   move.l  %%a0,-(%%sp)\n"             /* the start */
        "   moveq   #7,%%d1\n"
        "23:cmp.b   #46,(%%a0)\n"
        "   jne     24f\n"
        "   addq.w  #1,%%a0\n"
        "24:move.b  (%%a1)+,(%%a0)+\n"
        "   dbf     %%d1,23b\n"
        "   cmpa.l  #_fa+%c[b2]+25,%%a0\n"
        "   jcs     27f\n"                      /* integer only */
        "25:cmp.b   #48,-(%%a0)\n"              /* strip trailing zeros */
        "   jne     26f\n"
        "   clr.b   (%%a0)\n"
        "   jra     25b\n"
        "26:cmp.b   #46,(%%a0)\n"
        "   jeq     261f\n"
        "   addq.w  #1,%%a0\n"
        "   clr.b   (%%a0)\n"
        "   jra     28f\n"
        "261:cmpa.l (%%sp),%%a0\n"
        "   jhi     27f\n"
        "   addq.w  #4,%%sp\n"                  /* 0: "0" without sign */
        "   move.b  #48,(%%a0)\n"
        "   clr.b   1(%%a0)\n"
        "   jra     29f\n"
        "27:clr.b   _fa+%c[b2]+24\n"
        "28:move.l  (%%sp)+,%%a0\n"             /* the sign */
        "   cmpa.l  #_fa+%c[b2]+24,%%a0\n"
        "   jcs     281f\n"
        "   lea     _fa+%c[b2]+24,%%a0\n"       /* nothing before the point */
        "281:move.b _fa,-(%%a0)\n"
        "   cmp.b   #45,(%%a0)\n"
        "   jeq     29f\n"
        "   addq.w  #1,%%a0\n"
        "29:\n"
        : "+d"(d0), "+d"(d1), "=a"(a0)
        : [one] "i"(offsetof(struct ffpvars, tab[19])),
          [b2] "i"(offsetof(struct ffpvars, buf2))
        : "d2", "d3", "d4", "d5", "a1", "a2", "cc", "memory");
    return a0;
}

/* pfloat2 - FloatMode, or always fixed point with a Format string */
static UBYTE *pfloat2(ULONG value)
{
    UWORD mode = pl.floatmode;

    if (pl.formlen)
        mode = 0xffff;
    return ffptoascii(value, mode);
}

/* numtext - the text of a number of type `type` (wstr, ptype: 4 quick,
   3/6 long, 2 word, 5 float, else byte) */
BL_ALWAYS_INLINE UBYTE *numtext(UWORD type, ULONG value)
{
    switch (type) {
    case 4:
        return pquick2(value);
    case 3:
    case 6:
        return plong2(value);
    case 2:
        return pword2(value);
    case 5:
        return pfloat2(value);
    default:
        return pbyte2(value);
    }
}

/* ------------------------------------------------------- Print, NPrint */

/* ptype - one argument of type t, value(s) from the a2 stack: a long
   for quick, long and float (types 3-6), a word for word and byte */
BL_ALWAYS_INLINE ULONG ptype(UWORD type, const UBYTE **sp)
{
    ULONG v;

    if (type == 7) {                            /* 'pstring */
        ULONG len = BL_POPL(*sp);
        const UBYTE *s = (const UBYTE *)BL_POPL(*sp);

        return output(s, len);
    }
    if (type >= 3 && type <= 6)
        v = BL_POPL(*sp);
    else
        v = BL_POPW(*sp);                       /* 'pbyte, 'pword */
    return prtype2(numtext(type, v));
}

/**
 * @brief Print Expression[,Expression...] - output the values to the
 * current output (inputoutputlib, dooutstring1 $5208).
 *
 * The arguments are of #unknown type: for each the type word and then
 * the value are popped from the a2 stack (MOVE.l for long/quick/float,
 * MOVE for byte/word, length then address for a string).  Number formats
 * (see the top): byte/word/long decimal, quick with up to 4 decimals,
 * float as FloatMode says; with a Format string all numbers formatted.
 * DIFF: a2 is left unchanged (the original returns it decremented by
 * everything it popped).
 *
 * @param n d7: the number of arguments (move.w #numreps,d7).
 * @param args a2: the argument stack.
 */
void BLITZ_ROUTINE doprint(UWORD n BL_REG(d7), const UBYTE *args BL_REG(a2))
{
    const UBYTE *sp = args;

    n--;                                        /* SUBQ #1,d7 */
    do {
        UWORD type = BL_POPW(sp);

        ptype(type, &sp);
    } while (--n != 0xffff);                    /* DBF d7,'loop */
}

/**
 * @brief NPrint Expression[,Expression...] - Print, then a newline
 * (dooutsingle $5207 with 10).
 *
 * @param n d7: the number of arguments.
 * @param args a2: the argument stack.
 */
void BLITZ_ROUTINE donprint(UWORD n BL_REG(d7), const UBYTE *args BL_REG(a2))
{
    struct bl_regs r = { .d0 = 10 };

    doprint(n, args);
    BLITZ_ALIBJSR(TOK_iooutsingle, r);
}

/* ---------------------------------------------------------- Str$, UStr$ */

/* strprint - output handler of Str$: entries -8 (null terminated string,
   stprint3), -4 (string a0, d0 = length, stprint2) and 0 (single
   character - in the original the same code as stprint2; not a bug, never
   used for single characters).
   The characters go to a3, d0 = length.  The original's code: it changes
   d1 and a0 (and d0 for -8), which its only callers, the output calls of
   printlib between the two dosetout of Str$, take as changed. */
void strprint(void);
BLITZ_ASM_BLOCK(strprint,
        "   bra.w   2f\n"                       /* -8: stprint3 */
        "   bra.w   _strprint\n"                /* -4: stprint2 */
        "   .globl  _strprint\n"
        "_strprint:\n"                          /*  0: = stprint2 */
        "   move.l  d0,d1\n"
        "   beq.s   1f\n"
        "0: move.b  (a0)+,(a3)+\n"
        "   subq.l  #1,d1\n"
        "   bne.s   0b\n"
        "1: rts\n"
        "2: moveq   #-1,d0\n"                   /* stprint3 */
        "3: addq.l  #1,d0\n"
        "   move.b  (a0)+,(a3)+\n"
        "   bne.s   3b\n"
        "   subq.l  #1,a3\n"
        "   rts\n");

/* setout - inputoutputlib's dosetout: a0 = the handler, d0 = the previous
   one.  It changes d0 only (the original's code; the port's keeps d1/a0/a1
   and, as C, d2-d7/a2-a6), so the call declares d1/a0/a1 changed and not
   the registers BLITZ_ALIBJSR assumes for any library: Str$ then saves
   no registers around it (#1403). */
BL_ALWAYS_INLINE ULONG setout(void (*handler)(void))
{
#ifndef BL_CODE_MODEL
    register ULONG d0 __asm("d0");
    register void (*a0)(void) __asm("a0") = handler;

    __asm volatile("jsr _blitz_tok+%c2"
        : "=d"(d0), "+a"(a0) : "i"(BL_TOKVAL(TOK_setout, 0))
        : "d1", "a1", "cc", "memory");
    return d0;
#else
    struct bl_regs r = { .a0 = (ULONG)handler };

    return BLITZ_ALIBJSR(TOK_setout, r);
#endif
}

/* wstr - the value d2 of type (popped) as Print would output it.  The
   characters go to a3 here, as dooutstring1 would pass them to strprint,
   the handler Str$ has installed (stprint2: the length, then the
   characters): #1403, no output call, so only the registers of the
   conversion are saved */
BL_ALWAYS_INLINE ULONG wstr(ULONG value, const UBYTE *args)
{
    const UBYTE *sp = args;
    UWORD type = BL_POPW(sp);
    const UBYTE *s, *e;
    UBYTE *d, c;

    if (type == 7) {
        /* Fixed (#242): a string (its length popped after the type) is
           the result itself, in place, as a string function returns its
           first string argument: d0 = the length, a3 = its end (the
           original has no case 7 and prints the low byte of the address
           as a byte) */
        ULONG len = BL_POPL(sp);

        blitz_string = (UBYTE *)value + len;
        return len;
    }
    s = numtext(type, value);
    d = blitz_string;
    if (pl.formlen) {                           /* prtype2, prtype1 */
        e = s;
        while (*e++)
            ;
        e = fmtchars(s, e - s - 1);
        s = PL_CHARS;
        while (s < e)
            *d++ = *s++;
    } else
        while ((c = *s++))
            *d++ = c;
    value = d - blitz_string;
    blitz_string = d;
    return value;
}

/**
 * @brief Str$(Expression) - the value as Print would output it, as a
 * string.
 *
 * Redirects the output to strprint (inputoutputlib dosetout), prints,
 * restores: with Format active, Str$ formats like Print.  The characters
 * go to a3.  BUG(orig) (#1412): dosetout is called twice,
 * so every Str$ pushes two entries on inputoutputlib's output stack, the
 * second one strprint: a PopOutput after a Str$ makes strprint the
 * output.
 *
 * Fixed (#242): Str$ of a string is the string itself (the original
 * printed it as a byte, the low byte of the address).
 *
 * @param v d0: the value (for a string: its address).
 * @param args a2: the argument stack: the type word is popped (for a
 *        string then its length).
 * @return d0: the length of the string.
 */
ULONG BLITZ_ROUTINE dostrstr(ULONG v BL_REG(d0), const UBYTE *args BL_REG(a2))
{
    ULONG old, len;

    old = setout(strprint);
    len = wstr(v, args);
    setout((void (*)(void))old);
    return len;
}

/**
 * @brief UStr$(Expression) - Str$ without Format (the Format string is
 * switched off meanwhile).
 *
 * Fixed (#242) as Str$: a string is the result itself.
 *
 * @param v d0: the value (for a string: its address).
 * @param args a2: the argument stack: the type word is popped (for a
 *        string then its length).
 * @return d0: the length of the string.
 */
ULONG BLITZ_ROUTINE doustrstr(ULONG v BL_REG(d0), const UBYTE *args BL_REG(a2))
{
    UWORD save = pl.formlen;
    ULONG len;

    pl.formlen = 0;
    len = dostrstr(v, args);
    pl.formlen = save;
    return len;
}

/* ------------------------------------------- error check (debugger only) */

BLITZ_ERRCHK_MESSAGE(mess1, "Format String too long");

/* formatchk - CMP.l #32,-4(a2):BHI err1 */
static void BLITZ_ERRCHK formatchk_c(const ULONG *lens BL_REG(a2))
{
    if (lens[-1] > 32)
        BLITZ_RUNERR(mess1);
}
BLITZ_ERRCHK_THUNK(formatchk, formatchk_c, "d0-d1/a0-a1");

/* printctrlc - fixed (#43), not in the original: the check after Print
   and NPrint, once per statement.  Ctrl-C received and the output on the
   console ends the program ("***Break", return code 20: inputoutputlib's
   ctrlcout, which keeps every register) */
BLITZ_ERRCHK_ASM(printctrlc,
"   .globl  _printctrlc\n"
"_printctrlc:\n"
"   jmp     _blitz_tok+" BL_ASMTOK(LIB_inputoutputlib, 12));
