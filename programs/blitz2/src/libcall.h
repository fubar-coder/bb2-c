/*
 * libcall.h - chunk 07, blitz2.s 10684-12135:
 * number fetch (fetchdata/fetchnum), code push/pull, library call / init
 * code generation, compile-time constant evaluation, include file reader,
 * Data poking, CNIF/CSIF compare helpers.
 *
 * Type codes (asm d2) are the T_xxx enum of structs.h: 0 = any/unknown,
 * 1 b, 2 w, 3 l, 4 q (16.16 fixed), 5 f (FFP), 7 string.
 * Floats are raw Motorola FFP bit patterns (ULONG), computed with ffpcall().
 */
#ifndef BLITZ2_LIBCALL_H
#define BLITZ2_LIBCALL_H

#include <exec/types.h>
#include "structs.h"
#include <stdint.h>

/* ---------------------------------------------------- register results */

/* DIFF: the asm leaves results in d3/d6 that callers in other chunks read
   after a number fetch or evalconst (Data checks d3 < 65536, docnif/numcom
   tests d3; the evalconst callers' d6 test "was a float" -> error is not
   kept, #1355).
   C hands them over explicitly: fetchdata's *raw (d3: the value before
   the type conversion and before Data '-'), evalconst's return value (d3).
   Inside libcall.c the two registers stay (numval, numfloat; see there). */

/* No asm counterpart (#1360): the state of the number fetch (asm d3, d5,
   d6; the port's digit string and its flags) that a fetch routine holds
   while it reads the next character.  getchar's constant maker `~expr~`
   evaluates a constant in the middle of that read (1~2~ is the number
   12); the asm saves all registers around it (blitz2.s:7080 movem.l
   d0-d7/a0-a6), the port saves these (numsave) and puts them back after
   it (numrestore).  getchar's CNIF evaluates its condition there as well
   (x = 5 CNIF 1=1); the asm saves nothing around it, the port saves the
   same state (#1363). */
#define NUMSTATE_DECBUF 40
struct numstate {
    uint64_t decsig;
    ULONG numval;
    WORD numfloat;
    BOOL litneg, litbig, decrest, decshift, deccarry, decbufrest;
    int litdigits, litexp, decdigits, decsigdigits, decdropped;
    int decbufn, decbufdropped;
    UBYTE decbuf[NUMSTATE_DECBUF];
};
void numsave(struct numstate *s);
void numrestore(const struct numstate *s);

/* ------------------------------------------------------- number fetch */

/* The fetch routines below share one result convention (asm: they all end
   in fetchnum3):
     *type in: wanted type (d2), out: final type (may be promoted: b->w->l,
           q with int out of +-32767 -> l, q with bad fraction -> f)
     data:   TRUE only for Data (asm: the flag dfetch, 10854);
     return: data -> the value (asm d0: int, q as int<<16|frac, or FFP);
             !data -> `move.w/.l #value,D(regat)` has been emitted and
             the next char/token is returned (asm reget: use eos()).
   Errors: overerr, syntaxerr, mismatcherr (never return).
   A float literal in a type w or type 0 expression is a float constant
   (f), as in the original 1.95, whose jump to `.quick2` without makeint
   always ended there (#12, a port regression: the port made some of them
   a Quick by chance).
   Fixed (#13): a quick with a fraction of 0 after *65536 is the quick
   integer (the original made it a float), the integer part is rounded
   down so that the fraction is never negative. */

/* blitz2.s:10686 fetchdata - fetch a (optionally negative) number for Data:
   reads its first char itself (getchar3) and fetches with data = TRUE, so
   it always returns the value.  Negative: int neg.l, FFP sign bit flipped
   (*raw = asm d3: the value before the conversion, un-negated).  Hex ($) /
   binary (%) go to fetchhex/fetchbin (chunk 06), which end in fetchnum2. */
ULONG fetchdata(UWORD *type, ULONG *raw);

/* No asm counterpart: the value fetchdata read last was sized as a Byte
   (Data.b) from a literal with a point whose fraction is not zero, which
   the Byte cuts: the warning datafrac (dodata) */
extern BOOL datafrac;

/* No asm counterpart (#1328): the value fetchdata read last is written in
   decimal and its written value is a whole number up to 2^47-1 in
   magnitude (with or without a point): that value, signed, in datadec
   (dodata: a Data.l value beyond the Long range keeps its low 32 bits
   with the warning decwrap, Data.b, .w and .q refuse it) */
extern BOOL datadecset;
extern int64_t datadec;

/* No asm counterpart (#1366): with datadecset, the value was written with a
   point or an exponent (dodata takes it as the whole literal of that value) */
extern BOOL datapoint;

/* blitz2.s:10709 fetchfrac - number starting with '.', c = '.'
   (a point alone is a syntax error; "1." is the float 1, Fixed (#10);
   the E exponent counts after a zero fraction too, "1.0e5", Fixed (#11)). */
ULONG fetchfrac(UWORD c, UWORD *type, BOOL data);

/* blitz2.s:10712 fetchnum - decimal number, c = first digit; handles '.'
   and 'e'/'E' exponent (0..18) */
ULONG fetchnum(UWORD c, UWORD *type, BOOL data);

/* blitz2.s:10902 fetchnum2 - integer constant num is ready (asm d6 := 0):
   size it to *type and emit/return it.  Common tail of fetchhex, fetchbin,
   fetchconst, fetchsize, fetchon/off, domaximum, fetchqasm, fetchasm. */
ULONG fetchnum2(ULONG num, UWORD *type, BOOL data);

/* Fixed (#1070), no asm counterpart: TRUE if the decimal literal fetched
   next is negated (a '-' in front of it in an expression, an odd number of
   them, or a negative Data value); consttype2 takes it and clears it.  A
   Quick literal that rounds to 32768.0 is then -32768 ($80000000, which
   the negation keeps), else 32767.99998 ($7FFFFFFF). */
extern BOOL litneg;
/* No asm counterpart (the warning quickwrap, type-system-rework): the
   constant fetched next is written as a bit pattern ($ or %; fetchhex,
   fetchbin); fetchnum3 hands it to the typing pass and clears it */
extern BOOL litpattern;
/* No asm counterpart (the warning quickwrap and the notation of a whole
   constant, #1321; the user's decision of 2026-12-10, round
   first-release, Q20 of decimal-constant-intent): at least one $ or %
   number or pattern #constant (fetchconst sets litpattern) took part in
   the last evalconst2, also beside a decimal number ($7FFF+1): its
   #constant counts as a pattern (handleconst, parse.h constpattern); an
   evaluation of decimal numbers only is decimal */
extern BOOL evalconstpat;
/* Fixed (#1179): the last constant built is a Word value (a move.l of
   0..32767), for getelement2 */
extern BOOL constword;

/* ---------------------------------------------------- code generation */

/* blitz2.s:11106 muld1 - emit D(regat) *= #mul: lsl.l for a power of two,
   else mulu.w #mul (x256 is one lsl #8, Fixed (#15)).  (asm clobbered
   d1-d4) */
void muld1(UWORD mul);

/* blitz2.s:11140 makeinits - emit the init calls of all used libs
   (highest lib# first) as a subroutine; patches a `jsr` to it at pcat and
   sets noinits low word (8 = no init code, 0 = there is some) */
void makeinits(void);
/* blitz2.s:11327 makefinits - emit the finit calls (lowest lib# first),
   including the per-item free loops of "maximum" libs */
void makefinits(void);

/* blitz2.s:11416 chkstak - if debugga && !makeexec: tokejsr(stchk) */
void chkstak(void);

/* blitz2.s:11434 tokejsr - make a jsr (or inline code / register gets) for
   lib token `token` (findtoke + makelibsub).  Returns the lib (asm a2).
   tokejsr2 (11427) = lasta6 = -1, then tokejsr. */
struct blitzlib *tokejsr(UWORD token);
struct blitzlib *tokejsr2(UWORD token);

/* no asm counterpart: what tokejsr(token) and userjsr(bl, params) use
   (the libraries, the blitz mode flag) and the mode errors they raise, in
   their order, without code: an expression's calls use them while it is
   built (exprtree.h), its code is written after */
void tokuse(UWORD token);
void userjsruse(struct blitzlib *bl, UBYTE *params);

/* blitz2.s:11466 makelibsub - generate a call of lib sub `off` (entry =
   (UBYTE*)lib + 6 + off): parameter register loads (fetchregs/toreg),
   error-check routines (debugga), blitz/amiga mode checks, then jsr or
   inline copy.  The lib is passed down (asm: global libisat).  Returns lib
   (asm a2).  Uses uselib (asm a1 clobbered).
   Original: toreg's max-count/used forms (spec low byte 3/4) test bit 7
   of the register byte for "address register" while makeregop tests
   bit 4, so the a6 check there is unreachable (no library needs it).
   Original: doajsr2's global `inline` length is cleared when a nested
   makebtst (debug mode check) recurses into doajsr2 (at worst jsr instead of inline). */
struct blitzlib *makelibsub(struct blitzlib *bl, ULONG off);

/* blitz2.s:11444 userjsr - like makelibsub, `params` = sub entry starting
   with a word whose low byte is the number of parameter format bytes to
   skip (then word aligned) */
struct blitzlib *userjsr(struct blitzlib *bl, UBYTE *params);

/* blitz2.s:11459 cutejsr - like makelibsub, `sub` = the sub's register
   list directly (asm a3).  Also used as a callback by chunk 04 (6100). */
struct blitzlib *cutejsr(struct blitzlib *bl, UBYTE *sub);

/* blitz2.s:11619 getbbase - a5 offset of the runtime blitzmode flag word;
   allocates it (word aligned, 2 bytes at varoff) when blitzoff == -1 */
WORD getbbase(void);

/* blitz2.s:11636 blitzoff - var offset of the blitzmode flag, -1 = none
   (setcvars sets -1) */
extern WORD blitzoff;
/* blitz2.s:11637 blitzmode - >= 0 Amiga mode, < 0 Blitz mode */
extern WORD blitzmode;

/* -------------------------------------------------- code templates */
/* Writable copies of the original bytes (defined in libcall.c, verified
   against the shipped binary). */

/* blitz2.s:11263-11267 (16 bytes):
   prepd1 222D 0000  move.l 0(a5),d1        (unused)
   putidata1 23CD 0000 0000  move.l a5,abs.l (opcode word used; long =
                                             intdata1, relocated)
   prepint 247C 0000 0000  move.l #0,a2     (unused) */
extern UWORD prepd1[];
#define putidata1      (&prepd1[2])
#define prepint        (&prepd1[5])

/* blitz2.s:11407-11414 (16 bytes): free loop of a max lib (makefinits)
   freemax  3F3C 0000       move.w #max,-(a7)
   freemax2 5357 6600 FFFC  subq #1,(a7) / bne.w (disp computed)
   freemax4 544F            addq #2,a7
   freemax3 47EB 0000       lea size(a3),a3 */
extern UWORD freemax[];
#define freemax2       (&freemax[2])
#define freemax4       (&freemax[5])
#define freemax3       (&freemax[6])

/* blitz2.s:11633 tstmode 4A6D 0000  tst.w blitzoff(a5) */
extern UWORD tstmode[];

/* blitz2.s:11829-11839 (20 bytes):
   lsldn  E148                     lsl.w #8,d0 (OR count<<9 | Dn)
   maxchk 6500 0008 4EB9 0000 0000  bcs.w +8 / jsr 0  (only the first long
          is poked, the jsr comes from tokejsr(maxerr); also used by 08)
   maxdo  D0C0                     adda.w d0,a0 (OR Dn | An<<9)
   stackopuse 0000                 dc 0 (unused data word)
   stackop 2F2D 0000               move.l 0(a5),-(a7) */
extern UWORD lsldn[];
#define maxchk         (&lsldn[1])
#define maxdo          (&lsldn[6])
#define stackopuse     (&lsldn[7])
#define stackop        (&lsldn[8])

/* ----------------------------------------------------- misc parsing */

/* blitz2.s:11861 ifchar - asm: Z=1 if d0 is '<','=','>' and then d0-=60.
   Returns TRUE and *c = 0/1/2 for those, else FALSE (*c unchanged). */
BOOL ifchar(UWORD *c);

/* blitz2.s:11880 evalconst2 / evalconst3 (11881, same address) - evaluate
   a constant expression at srcptr: builds it (arreval, cfetchmode = -1)
   and takes the value the typing pass folded (constknown, constvalue); no
   code is written or run, and a value the pass does not know is
   "Illegal Constant Expression" (evalunit).  pc, libat, regat, nomemleft,
   lasta6, cfetchmode are restored afterwards.  Returns the value (asm
   d3); *c (may be NULL) = next
   char/token from reget (eos(*c) = asm Z).
   Errors: conmemerr and anything from the evaluator; the error handler
   restores libat from oldlibat. */
ULONG evalconst2(UWORD *c);
ULONG evalconst3(UWORD *c);
/* blitz2.s:11871 evalconst - bakup, then evalconst2 */
ULONG evalconst(UWORD *c);

/* blitz2.s:11934 oldlibat - libat saved by the outermost evalconst2 */
extern ULONG oldlibat;

/* ---------------------------------------------------------- includes */

/* blitz2.s:11936 doincdir - IncDir "path" statement handler: copies the
   chars (without '"') into incdir up to end of line; token -> syntaxerr.
   Fixed (#16): a path longer than 95 characters is "Path too Long".
   Fixed (#17): a path that starts with '"' ends at the closing quote;
   after it only ':' (next statement), a comment or the line end.  An
   unquoted path is the rest of the line (also after ':'), as in blitz2.s. */
void doincdir(UWORD c);

/* blitz2.s:11947 makeiname - namebuff = incdir + file name from the
   source (bakup first, '"' skipped); returns the total length (asm d2,
   used by addhere for the node); 0 -> syntaxerr.
   Fixed (#325): more than 127 characters -> "Path too Long".
   Fixed (#341): a name with a device or assign (':') is used without
   incdir (blitz2.s puts it in front of every name, e.g. "BlitzLibs:" +
   "blitzlibs:libnums.bb").
   Fixed (#17): a name that starts with '"' ends at the closing quote;
   after it a comment or the line end, with colon (IncBin) also ':' that
   starts the next statement; anything else is a syntax error.  An
   unquoted name is the rest of the line (also after ':'), as in
   blitz2.s. */
WORD makeiname(BOOL colon);

/* blitz2.s:11972 readinc - next line of the current include (firstinc).
   asm: Z=0 -> a5 = line.  Returns TRUE with srcptr = the 0-terminated line,
   FALSE when the last include got closed (numincs == 0; srcptr unchanged).
   Closes finished includes and continues with the outer one. */
BOOL readinc(void);

/* blitz2.s:12037 freexincs / 12050 freeincs - free the XInclude list /
   close and free all open includes */
void freexincs(void);
void freeincs(void);

/* The includes of the host program: implemented by ext_bb2ed.c (ted,
   tedstub-c: read as blitz2.s reads them) and by compargs.c and cliinc.c
   (blitz2-compiler: the lines of every include counted, an include of
   text tokenised first). */
struct include;

/** @brief doinc2 (tokens1.c) opened the include inc (its name in
 *         namebuff); may stop the compile with err(). */
void ext_incopen(struct include *inc);

/**
 * @brief readinc (libcall.c): read up to len bytes of inc into dst.
 * @param got  the bytes read if handled (-1: error)
 * @return TRUE if handled: the file is not read
 */
BOOL ext_readinc(struct include *inc, UBYTE *dst, LONG len, LONG *got);

/** @brief readinc took the next line of inc. */
void ext_incline(struct include *inc);

/** @brief The include inc is closed or freed (closeinc, freeincs). */
void ext_incdone(struct include *inc);

/* ------------------------------------------------------------- data */

/* blitz2.s:12074 pokedata2l / 12081 pokedata2 / 12094 pokedata2b - append
   a long / word / byte to the Data area (data2); past allat only data2 is
   advanced and nomemleft = -1 */
void pokedata2l(ULONG l);
void pokedata2(UWORD w);
void pokedata2b(UBYTE b);

/* --------------------------------------------------- CNIF / CSIF */

/* blitz2.s:12104 getsp - c must be '"' (else syntaxerr); copies the quoted
   string to buf, NUL terminated; end of line inside -> syntaxerr */
void getsp(UWORD c, UBYTE *buf);

/* compare callbacks for `compare` (chunk 08); asm: return CCR tested by
   signed Bcc (cifeq..cifge).  Return <0 / 0 / >0. */
/* blitz2.s:12118 numcom - sign of (LONG)value (asm: tst.l d3 after
   evalconst) */
int numcom(ULONG value);
/* blitz2.s:12121 strcom - namebuff vs namebuff2, signed byte compare;
   shorter first string = less */
int strcom(void);

#endif
