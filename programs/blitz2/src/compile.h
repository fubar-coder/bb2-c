/*
 * compile.h - chunk 02 (blitz2.s 1912-3290): compile driver, passes,
 * per-line advance + racing stripe, macro expansion, the test for STOP,
 * end-of-pass checks, debugger trap records, statement
 * dispatch (dostatement/handle*), library statement calls (dolibtoke).
 * See notes/survey-02.md.
 */
#ifndef BLITZ2_COMPILE_H
#define BLITZ2_COMPILE_H

#include <exec/types.h>
#include <setjmp.h>
#include "structs.h"

#ifndef NORETURN
#define NORETURN __attribute__((noreturn))
#endif

/* =================================================================
 * Control-flow contracts (stack tricks of the asm)
 * ================================================================= */

/* --- (1) pass loop re-entry: asm `move.l passstack,a7 / jmp passnxt`
 * (doinc2, chunk 08, after opening an include file).
 * dopass() does setjmp(*passjmp) right before its line loop; a longjmp
 * resumes at `passnxt` (nextline / doline loop) with the C stack unwound
 * to dopass's frame, exactly like resetting a7 to passstack.
 * Usage in doinc2:   longjmp(*passjmp, 1);
 * passjmp is NULL outside dopass (direct mode: doinclude errors out with
 * illdirerr before reaching doinc2).  The asm variable `passstack`
 * (chunk 10) is no longer used.  DIFF: errjmp is not touched; nothing
 * between dopass and doinc2 changes it. */
extern jmp_buf *passjmp;

/* --- (2) handlers that drop their caller's return address.
 *
 * smode (`addq #4,a7` + jmp modetable[linemode]) drops the return into
 * handlechar, so the mode handler (typemode, chunk 09) returns to doline
 * as if dostatement had returned.  In C this needs no help: handlechar
 * calls modetable[linemode](reget()) and returns.  Mode handlers are plain
 * tokhandlers; doline then does its normal reget/illeolerr/un-then.
 *
 * domacro (chunk 08) does `addq #4,a7` as a statement handler, dropping
 * the return into doline: doline returns at once (no reget/illeolerr
 * check, no "un-then", rest of line ignored) to its caller (pass loop or
 * direct mode).  C: the handler sets
 *         dolineabort = 1;
 * and returns normally (the asm's tail `bra getchar3` is still done);
 * dostatement/handlechar return immediately after any handler, and doline
 * tests the flag right after dostatement():
 *         if (dolineabort) { dolineabort = 0; return; }
 * Any other handler that does `addq #4,a7` inside a token handler (i.e.
 * "abort the rest of this line") must use the same flag. */
extern WORD dolineabort;

/* =================================================================
 * Dispatch tables (statement handlers, see tokhandler in structs.h)
 * ================================================================= */

/* blitz2.s:1298 atokens: built-in statement handlers, index token-1
 * (after handletoken's remapping of post-assembler tokens: n -= tnum-fnum).
 * Entries the asm filled with `syntaxerr` / `eos` (13448, chunk 09; the C
 * name must differ from parse.h's eos()) point to tokhandler wrappers.
 * Defined in compile.c. */
#define NATOKENS 101                    /* (atokensend-atokens)/4, and Defer; NULL: unknown */
extern tokhandler *const atokens[NATOKENS];

/* blitz2.s:14831 modetable: special line modes, index linemode (>=0).
 * [0] = typemode (NewType field lines, chunk 09).  Defined in compile.c. */
extern tokhandler *const modetable[];

/* =================================================================
 * Code template
 * ================================================================= */

/* blitz2.s:2683 eopcode: `moveq #3,d0 / trap #0` (0x7003,0x4E40), poked
 * as one long (pokel(L_(eopcode))) at the end of a debug-enabled program. */
extern UWORD eopcode[];

/* =================================================================
 * Globals defined in chunk 02
 * ================================================================= */

extern UWORD smallpass;     /* 1915 second ("small code") pass counter */
extern UWORD riteend;       /* 2034 right end of include stripe */
extern WORD  macmask;       /* 2036 -1: current line was macro-expanded */
extern const BPTR *hostdbug;         /* the variable with the debug module,
                                        NULL: none (b2api.h b2_compile) */
extern BPTR *dbugat;                 /* where the program holds its value, NULL:
                                        nowhere (b2program.debugger) */
extern const volatile WORD *hoststop; /* the stop variable the host gives with
                               a compile (b2api.h), NULL: none (main.c) */
extern UWORD intsused;      /* 2480 interrupts used -> ints off at end */
extern ULONG varsizeat;     /* 2517 */
extern UWORD debugga;       /* 2518 debugger enabled; asm writes it with
                               `sne debugga` (high byte!) -> 0xff00 / 0;
                               tests are `!= 0` (byte or word) */
extern BOOL chklayout;      /* not in blitz2.s (#1439, #1438): runtime error
                               checking was on at the start of the compile.
                               Decides the layout of calls, Data, For,
                               SetInt routines and the mode flag in the
                               whole program and in its direct-mode lines;
                               RunErrsOn and RunErrsOff switch only debugga,
                               the checks */
extern ULONG endjmpat;      /* 2686 object address of the final jmp's long */
extern ULONG d_pc, d_bigpc; /* 2861 saved pc/bigpc for undodebug */
extern UWORD d_nomemleft;   /* 2863 */
extern ULONG cont_pc, cont_pc2, lastcontlink;  /* 2864 debug record chain */

/* =================================================================
 * Routines
 * ================================================================= */

/* --- driver / cleanup */
void compile(void);         /* 1917 compile whole program (menu0/menu1);
                               owns errjmp for the pass (asm errcont =
                               freeemup); anyerrs=-1 on error/cancel */
void qfree(void);           /* 1998 free per-pass structures */
void freeemup(void);        /* 2010 qfree + free labels/vars/types/macros/procs */
void fralltypes(void);      /* 2019 free NewTypes after lastrestype */
void frallvars(void);       /* 2024 free global vars */
void freeifs(void);         /* 2028 free firstif list (14 byte nodes) */
void dopass(void);          /* 2556 one compile pass */

/* --- per line */
/* 2038: advance to next source line (include or editor).
 * asm: Z=1 => end of program.  Returns TRUE if there is a line; srcptr
 * (a5) then points to it.  Also frees the macro buffer and updates the
 * racing stripe. */
BOOL nextline(void);
/* 2105: write val as 4 upper case hex digits at buf (no NUL) */
void hexascii(UWORD val, UBYTE *buf);

/* --- macros */
void expandmax(void);       /* 2121 expand `!name{..}` macros in the statement
                               at srcptr; srcptr may move to myline buffer */
void freembuff(void);       /* 2342 free myline (the size allocated, #1203) */
void freemlines(void);      /* free myoline and myline after an error (#1203) */
/* 2351: scan a macro parameter at *pp (in/out, past the terminator);
 * returns the terminator ',' or '}' found at nesting 0; toggles quoteflag;
 * NUL -> syntaxerr */
UWORD findit(UBYTE **pp);
BOOL isitopen(UWORD c);     /* 2384 asm Z=1: c is '{' or '(' */
BOOL isitclose(UWORD c);    /* 2389 asm Z=1: c is '}' or ')' */

/* --- STOP */
void setcvars(void);        /* 2482 per-pass variable init */
void chkstop(void);         /* 2847 the host's stop variable set and confirmed
                               (b2host.h host_stopped): gostop */
NORETURN void gostop(void); /* 2853 the end of the pass, anyerrs=-1,
                               longjmp(*errjmp) like err */

/* --- end of pass checks */
void pointchk(void);        /* 2688 undefined forward types -> notypeerr */
void errchx2(void);         /* 2700 unresolved labels, open CNIF; then errchx */
void errchx(void);          /* 2719 open Select/Repeat/Interrupt/If/
                               Statement/For -> error (preserved asm d1) */
NORETURN void chxerr4(void);/* 2747 nocenderr at ciflineat */
void calcmaxs(void);        /* 2750 emit lib max tables, uselib(memlib) */

/* --- statements */
void doline(void);          /* 2780 compile all statements of one line,
                               un-then; honours dolineabort */
UWORD createlab(void);      /* 2807 namebuff = lastbiglab+"'"+name;
                               returns the length (asm d2) */
void prepstack(void);       /* 2824 reset forth/prec stacks */
void maketrap(UWORD n);     /* 2868 emit TRAP #n ($4E40|n) */
void debugstuff(void);      /* 2871 emit TRAP #1 debug record */
void undodebug(void);       /* 2915 take back last debug record */
void skipto(void);          /* no asm counterpart (#1441): the debugger's
                               Skip of the statement here goes on at the code
                               written next, not behind the statement */
void setsvars(void);        /* 2927 per-statement variable init */
void stmtvars(void);        /* 2930 setsvars after its prepstack */
void dostatement(void);     /* 2953 compile one statement (falls into
                               handlechar); leaves current char for reget */

/* no asm counterpart (#1477): compile the one statement behind Defer, a call,
 * at srcptr; the Skip of its record goes to the code written next */
void deferred(void);

/* no asm counterpart (#1477): End and the end of the source run the open Defers */
void rundefers(void);

/* 3181 dolibtoke: emit a library statement/function call.
 * in: nparams (asm d1), blib (a2), sub (a3, from findtoke), usertype.
 * Returns current char (asm: tail `bra reget`, use eos()). */
UWORD dolibtoke(UWORD nparams, struct blitzlib *blib, UBYTE *sub);
/* dolibtoke's parts (no asm counterpart), which a library function in an expression
 * (eval.c, libfunction) calls as the parse part and the exit action of
 * its call node: libform the form of sub with nparams parameters
 * ("Syntax Error" if none), libparams its parameters (stackuse, numreps),
 * libjsrcode the call after them (the stack prepared, the jsr or an
 * intrinsic's code, the stack back). */
UBYTE *libform(UWORD nparams, UBYTE *sub);
void libparams(UWORD nparams, UBYTE *form);
void libjsrcode(struct blitzlib *blib, UBYTE *form);

/* 3260 sizespec2: parse optional size specifier (.type / $) after a lib
 * token.  Returns the primitive type code (asm d1), also stored in
 * usertype.  srcptr is backed up unless '$' was consumed. */
UWORD sizespec2(void);

#endif
