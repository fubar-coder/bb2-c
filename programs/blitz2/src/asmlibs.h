/*
 * asmlibs.h - chunk 04 (blitz2.s 5000-6739): inline assembler back end
 * (asmconst, asmit, asmfixer, doea, insasm), library parameter fetching
 * (countpees, fetchlibps, fetchpees*, handlep ...), library usage and
 * token jsrs (uselib*, fixjsrs, tokecode, maketjsr, findlib, findtoke),
 * library loading / freeing, pokedata1*.  See notes/survey-04.md.
 *
 * Registers: srcptr (asm a5) and the current char/token (asm d0) as in
 * CONVENTIONS.md.  Output addresses (pc, lib, data1, patch addresses) are
 * ULONG host addresses.  All err stubs called here never return.
 */
#ifndef BLITZ2_ASMLIBS_H
#define BLITZ2_ASMLIBS_H

#include <exec/types.h>
#include "structs.h"

/* ============================================================ globals */

extern struct tokejsrnode *tokeslist;/* 6227 token jsr fixup list */
extern struct node *blitzlibsat;     /* 6320 "node" whose next field starts the
                                        per-dir blitz libs (last group lib or
                                        (struct node *)&firstlib) */
extern struct blitzlib *ffplib;      /* 6616 lib 64935 */

/* ======================================================= code templates */
/* writable, exact bytes of the original; only the opcode words are read */

extern UWORD ptype[];                /* 5617 move.w #0,-(a7)   $3F3C,$0000 */
extern UWORD fbase[];                /* 5818 move.l 0(a5),d0   $202D,$0000 */
#define pushadd  (&fbase[2])         /* 5819 add.l (a7),d0     $D097 */
#define pushlast (&fbase[3])         /* 5820 add.l d0,d0       $D080 */

/* ===================================================== inline assembler */
/* EA modes (asm d3 src / d5 dest): 0 Dn 1 An 2 (An) 3 (An)+ 4 -(An)
   5 d(An) 6 d(An,Xi) 7 abs.w 8 abs.l 9 d(PC) 10 d(PC,Xi) 11 #imm 12 CCR
   13 SR 14 USP 15 movem reglist; asmnode-only: 16 imm word/dc.w, 17 dc.b */

/* 5000 store the text of the eval into asmbuff (+0 flag.w, +2 text\0 or
   +2 source pointer.l), sets asmlen2.  in: srcptr, asmbuff.
   returns the terminating char ('(' ',' or end of statement, test eos()).
   Fixed (#997): a destination operand behind a source operand text of
   more than 125 characters (which namebuff2 holds the end of) is
   "Operand too Long" */
UWORD asmconst(void);
/* 5028 copy const text to dst till '(' / ',' / eos; sets asmlen2 and *lc
   (local label char seen, 0 if none; the asm's global lc, 5026, was only
   read by asmconst right after the call).  returns the terminating char.
   Fixed (#997): a kept text whose 0 does not fit into namebuff,
   namebuff2 and the 8 bytes behind (264 bytes) is "Operand too Long" */
UWORD copyconst(UBYTE *dst, UWORD *lc);
/* 5072 assemble one instruction; c = asm token ($8000+fnum..), entered
   from handletoken (asm `bra asmit`).  asm d0 on return is garbage. */
void asmit(UWORD c);
/* 5278 add a relocation for host address addr (pc temporarily = addr) */
void asmoff(ULONG addr);
/* 5286 end of pass asm filler-inner: resolve all firstasm nodes */
void asmfixer(void);
/* 5386 or the ea bits for (reg, mode) into *opcode, write extension
   words at *at (advanced).  extra = extraword, size = asmsize (0/4/8 =
   .b/.w/.l), mask = allowed mode mask,
   shifts = shift byte (lo nibble mode shift, hi nibble reg shift, 15 = none).
   illeaerr if mode not allowed. */
void doea(UWORD *opcode, UWORD reg, UWORD mode, UWORD extra, WORD size,
          UWORD mask, UBYTE shifts, const struct asment *e, ULONG *at);
/* 5474 extension words / asmnodes for mode at *at.
   returns TRUE for mode 15 (movem list): DIFF: asm `addq #4,a7` returned
   past doea to doea's caller; doea returns at once when TRUE. */
BOOL makemode(UWORD reg, UWORD mode, UWORD extra, WORD size,
              const struct asment *e, ULONG *at);
/* 5423/5429 range checks on a value (illdiserr) */
void chkbyte(LONG val);
void chkword(LONG val);
/* 5435 add (asmbuff, asmlen, linenumat, mode, patch address addr, flag
   of entry e: only e->flag is read, e.g. (struct asment *)dummyasm) to
   firstasm.  Preserves everything in the asm. */
void insasm(const struct asment *e, ULONG addr, UWORD mode);

/* ================================================ parameter fetching */

/* 5519 count the parameters following (nesting ( { ) }).  c = current
   char (asm d0, saved by storeloc); srcptr/lastchar restored on return
   (resloc), current char is c again.  returns count (asm d1). */
UWORD countpees(UWORD c);
/* 5563 fetch library parameters.  spec: lo byte = # parameters, hi byte
   bits 0-2 = # repeatable, (spec >> 12) = position of first repeat.
   types = type byte table.  Sets numreps.  returns char after params. */
UWORD fetchlibps(UWORD spec, const UBYTE *types);
/* the arguments of a call of the procedure p (handleproc, afunction;
   blitz2.s: fetchpees2 with its parameter count and types), through the
   extension points of a procedure call (ext.h). */
UWORD fetchprocps(const struct proc *p);
/* pmode (handlep .. highadd): the asm's global push mode (5618), now a
   parameter.  Byte/word aliasing: the asm writes the whole word in
   fetchpees (pushmode 0/1) and the HIGH byte with move.b (handlep: $40
   push bit, highadd: 1); tested as a word.  In C:
   pmode = (pmode & 0x00ff) | (b << 8). */
/* 5653 get one parameter: type bit7 address of var (low 3 bits type),
   bit6 push, bit5 array info (bit4 high end, bit3 type); pmode = the push
   mode of fetchpees.  returns char */
UWORD handlep(UWORD type, UWORD pmode);
/* 5675 result in D(regat) of type: push (pmode != 0) or regat++ */
void putap(UWORD type, UWORD pmode);
/* 5679 emit move.l/.w Dregat,-(a7), stackuse += 4/2 */
void pushap(UWORD type);
/* 5689 regat++ */
void putapincreg(void);
/* 5695 putap(T_LONG) */
void putalp(UWORD pmode);
/* 5698 address of a var, expected type (0 = any: type word pushed too) */
UWORD handlevara(UWORD type, UWORD pmode);
/* 5730 array info parameters; returns next char (getchar3) */
UWORD handlearr(UWORD type, UWORD pmode);
/* 5742 moveq #type,Dregat + push; v/t from baseadd (asm a3/a2) */
void sendtype(struct var *v, struct type *t);
/* 5759 array base address: parses "name()", out *v (a3), *t (a2) */
void baseadd(struct var **v, struct type **t, UWORD pmode);
/* 5781 array high end */
void highadd(struct var *v, UWORD pmode);
/* 5822 evaluate a parameter of type (*type & 7, 0 = any -> evalu2, else
   eval); *type = result type (asm d2).  returns char */
UWORD getap(UWORD *type);

/* ============================================================ libraries */

/* 5826 mark all libs unused (varoff -1, LIBF_USED off) */
void resetlibs(void);
/* 5835 uselib(allocvars) */
struct blitzlib *usevars(void);
/* 5837 lib number -> use it in this program (copy code, relocate, var
   slot, dependencies).  noliberr if unknown; badconerr / dirliberr.
   returns the lib (asm a1); recursive. */
struct blitzlib *uselib(UWORD libnum);
/* 5841 uselib for a known lib (libnum = lib->libnum, asm d1) */
struct blitzlib *uselib3(struct blitzlib *l, UWORD libnum);
/* the relocations of a library used while an expression is built (no asm
   counterpart, asmlibs.c): addoff2 keeps them (reloccapture: TRUE, off
   kept), the first uselib3 of the library while its code is written puts
   them into the list; relocunit at the start of a unit (its old value to
   relocdrop at its end), relocreset at the reset of a statement */
BOOL reloccapture(ULONG off);
UWORD relocunit(void);
void relocdrop(UWORD base);
void relocreset(void);
UWORD relocpending(void);
void relocforget(UWORD from);
/* the unit's entries that no code took into the list (a library the
   build used and the typing pass's code does not call, #1216):
   put into it, the library is in the program */
void relockeep(void);
/* 6237 use every lib of the dependency list at lib+off+6 except self.
   off == 0: nothing (asm: Z flag from the caller's move.l) */
void uselib2(struct blitzlib *l, ULONG off, UWORD self);
/* 6003 create code and fill in offsets for all token jsrs (end of compile) */
void fixjsrs(void);
/* 6047 token tok, form number form (bit14 = Blitz form): returns the host
   address to jsr (asm d7): the lib routine itself or a stub generated at
   pc (cutejsr / makelibsub + rts).  tokeerr on bad tokens. */
ULONG tokecode(UWORD tok, UWORD form);
/* 6138 free tokeslist */
void freetlist(void);
/* 6158 token-jsr relocs of lib: relocs = first token-jsr reloc entry,
   count = entries left from there */
void handlejsrs(struct blitzlib *l, const ULONG *relocs, ULONG count);
/* 6189 remember a token jsr: addr = host address of the long to patch,
   tok = token, form = form number (bit14 = Blitz).  Ends with findtoke
   (lib gets used).  returns sub (asm a3), *libp = lib (a2) if non-NULL.
   asm d1 on return (= lib's first token, used by 3606 as the placeholder
   long) is not returned: the long is overwritten by fixjsrs anyway. */
UBYTE *maketjsr(ULONG addr, UWORD tok, UWORD form, struct blitzlib **libp);
/* 6253 lib by number or NULL (asm: Z=1 if not found, a1) */
struct blitzlib *findlibnoerr(UWORD libnum);
/* 6264 lib by number, noliberr if missing */
struct blitzlib *findlib(UWORD libnum);
/* 6277 token -> sub node (asm a3) of lib (*libp, asm a2); marks the lib
   used (uselib3).  notokerr if none.  asm d1 is changed (first token of
   the lib) - no caller uses it.  It is looktoke and uselib3. */
UBYTE *b2findtoke(UWORD tok, struct blitzlib **libp);
/* findtoke without its uselib3 (no asm counterpart): token -> sub node of lib (*libp, not
   NULL), notokerr if none; no side effect besides that error.  A library
   function in an expression is looked up with it; its call uses the
   library (eval.c, function). */
UBYTE *looktoke(UWORD tok, struct blitzlib **libp);

/* 6322 load a group file (len bytes, name; group LIBG_* for the records
   of its libs) into one buffer, link its libs after *tail (asm a3,
   updated to the last lib); AB3 mode's four files (acidlibs and
   deflibs: loadlibs, one library at a time).  returns the buffer, 0 if
   len == 0 or Open failed */
APTR loadlibgroup(ULONG len, STRPTR name, struct node **tail, UWORD group);
/* 6374 load acidlibs, deflibs (one library at a time, each in an
   allocation of its own; the code of an acidlibs library that is not
   LIBF_CONSTOK stays in the file, its tokejsr table and its entry table
   behind its header; the
   headers without their help texts unless libkeephelp) and the blitz
   libs, then fixlibs */
void loadlibs(void);
/* no asm counterpart (change acidlibs-on-demand, design D5): the headers
   of acidlibs and deflibs are loaded as in the file, with their help
   texts (b2_keephelp, a test option of the headless editor); FALSE: the
   help texts left out (libhdr_compact) */
extern BOOL libkeephelp;
/* no asm counterpart (change acidlibs-on-demand, design D6; b2_helptext):
   the help text of the token tok of a library of acidlibs or deflibs from
   the library file into buf (at most size bytes with the NUL; a longer
   one cut).  Opens and closes the file itself.  Returns the length of
   the text in buf; 0: no such token, no help text, or the file cannot be
   opened, has changed since the load, cannot be read, or memory ran out
   (no message) */
ULONG libhelptext(UWORD tok, char *buf, ULONG size);
/* 6392 load the libs of every enabled libslist dir, then fixlibs */
void loadblitzlibs(void);
/* 6470 load one lib file and link it after *tail (silently ignored if
   Open fails) */
void loadalib(STRPTR name, struct node **tail);
/* 6525 fill in token numbers, sub links, code offsets; append lib tokens
   after lasttoken; nummaxs; memlib, ffplib (missing ones ignored) */
void fixlibs(void);
/* 6618 skip a lib reg list ({w,w}*, 0.w) */
UBYTE *skiplibreg(const UBYTE *p);
/* 6629 align up to even */
UBYTE *aligna1(const void *p);
/* 6635 free the per-dir blitz libs and libslist (tail frlibslist) */
void freeblitzlibs(void);
/* no asm counterpart: free one library of its own allocation (its record
   and structure, its relocations); one of a group buffer or of the
   program is left (part of blitz2.s:6635 freeblitzlibs) */
void freelib(struct blitzlib *l);
/* no asm counterpart (change acidlibs-on-demand, design D3 (a)): the
   relocations uselib3a kept of the copy of library l freed (libforget;
   freelib, resetlibs); libsdone: the end
   of a compile (compile, on every path) or of a direct mode line: the
   temporary buffers of the code that an error left held freed, the
   library file closed (design D7) */
void libforget(struct blitzlib *l);
void libsdone(void);

/* The one access path for the code of a library (no asm counterpart;
   change acidlibs-on-demand, design D2).  Offsets are library offsets as
   in the file (from the start of its hunk, as the sub records and the
   relocations give them); the code starts at LIBREC(l)->codeoff.
   libread: the bytes [off, off + len) of the library l as in the file
   into buf (below the code start from its header in memory - an offset
   of the header as in memory: a compacted header's offsets are mapped,
   only the relocations' positions stay those of the file -, the code
   from memory, from its copy in the library area, from its entry table
   (the words at the start of a routine, design D14) or from the file,
   opened at the first read of a compile or direct mode line and checked
   against its size and date at the load: compile errors "Library file
   not found: NAME", "Library file changed: NAME", "Library file not
   readable: NAME"; out of memory: nomemerr); libcodew,
   libcodel: a word, a long of it (any alignment); libcodeaddr: the
   address of the byte of offset off of a library whose code is in
   memory (the constant evaluation runs it there: LIBF_CONSTOK). */
void libread(struct blitzlib *l, ULONG off, void *buf, ULONG len);
UWORD libcodew(struct blitzlib *l, ULONG off);
ULONG libcodel(struct blitzlib *l, ULONG off);
ULONG libcodeaddr(struct blitzlib *l, ULONG off);

/* No asm counterpart (change compilerlib-routine-linking, design D5, D6):
   libunitaddr: the program address of the library offset off (a routine
   the code calls).  A library without a unit table: off in its copy
   (uselib3a), as the original computed it.  One with a table
   (compilerlib): the unit that holds off is placed with its closure into
   the library area at its first call in a pass (shared/libunits); in
   direct mode a placed unit's address, else the resident copy for a unit
   without relocations, else dirliberr.  libunitsof: the unit table of
   library l, NULL without one; libunitsreset: no unit placed (a new
   pass, resetlibs). */
ULONG libunitaddr(struct blitzlib *l, ULONG off);
struct libunitsat *libunitsof(struct blitzlib *l);
void libunitsreset(void);
/* 6653 free all memory used by libs */
void freelibs(void);
/* 6680 free the non-resident macros (after lastresmac) */
void freemacs(void);
/* 6701 free firstasm */
void freeasms(void);

/* ============================================================ data1 */
/* poke into data1 (limit data2at: nomemleft, data1 still advanced) */
void pokedata1b(UBYTE b);
void pokedata1(UWORD w);
void pokedata1l(ULONG l);            /* high word first */

#endif
