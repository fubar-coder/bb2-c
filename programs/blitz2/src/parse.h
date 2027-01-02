/*
 * parse.h - chunk 05 (blitz2.s 6740-8450): static structs / data start,
 * savefile, the reloc offset list, the character fetch primitives
 * (getchar family incl. conditional compilation and `~expr~`), err and the
 * error stubs, char classes, name lists (findlab/addhere), freeing,
 * fetchvar and calcvar.  See notes/survey-05.md.
 */
#ifndef BLITZ2_PARSE_H
#define BLITZ2_PARSE_H

#include <setjmp.h>
#include <exec/types.h>
#include "structs.h"

#ifndef NORETURN
#define NORETURN __attribute__((noreturn))
#endif

/* ================================================== persistent registers */

/* asm a5 of the parser: the source char pointer (tokenised line, NUL
   terminated).  getchar* advance it; it may temporarily point into
   cmakebuff (`~expr~`) or usedpath (`\var`), getchar returns from those
   transparently (marker bytes 1 and 2). */
extern UBYTE *srcptr;

/* asm Z=1 after getchar3 / reget / gchar2 (and routines ending in
   `bra reget`): end of statement.  TRUE if c==0, or (quoteflag==0 and
   (c==':' or c==TOK_ELSE)).  Valid right after the call (uses the
   current quoteflag, like the asm). */
BOOL eos(UWORD c);

/* ================================================== character fetch */
/* Characters/tokens are UWORD: plain char, or 0x8000|n for a 2-byte token.
   0 = end of line.  All of them set lastchar (except reget/bakup). */

/* blitz2.s:7042 getchar - next char, handles CNIF/CSIF/CELSE/CEND
   ($801c-$801f), skips everything while comflag==0 (except 0), expands
   `~expr~` (cmake) and the end markers 1 (cmakea5) / 2 (usedfrom).
   Sets prevloc/oldqflag (1-level undo for bakup) and lastchar.
   asm flags not meaningful. */
UWORD getchar_(void);
/* blitz2.s:7147 getcharb - raw fetch: byte, 2-byte token, '"' toggles
   quoteflag, ';' outside quotes skips the comment (returns 0).  After a 0,
   srcptr points past the NUL. */
UWORD getcharb(void);
/* blitz2.s:7172 getchar2 - getchar_, skipping spaces outside quotes */
UWORD getchar2(void);
/* blitz2.s:7184 getchar3 - getchar2 + classification (use eos()).  Inside
   quotes chars with low byte < 32 are mapped via gs[] (1..25 -> 0, 26..31 ->
   umlauts). */
UWORD getchar3(void);
/* blitz2.s:7202 reget - lastchar, classified like getchar3 (use eos()) */
UWORD reget(void);
/* blitz2.s:7205 bakup - srcptr=prevloc, quoteflag=oldqflag (lastchar kept) */
void bakup(void);
/* blitz2.s:7209 storeloc - locchar=c, locloc=srcptr */
void storeloc(UWORD c);
/* #1354: p, or the '~' in the line if p points into the text of a `~expr~`
   (srcptr after a bakup over its first character) */
UBYTE *cmakeline(UBYTE *p);

/* blitz2.s:7215 resloc - srcptr=locloc; returns locchar (also -> lastchar) */
UWORD resloc(void);

extern UWORD cmake;         /* 7039 !=0 while evaluating `~expr~` */
extern UWORD ciflineat;     /* 7145 line of last CNIF/CSIF */

/* ================================================== errors */

/* blitz2.s:7641 err (= comperror) - never returns.
   dirmode: errmsg=msg, longjmp (asm .quiet: d0=msg, no pointeron/report).
   else: the end of the pass for the host (B2PHASE_END: endstop, pointeron);
   unless ezerr: cfetchmode -> libat=oldlibat, constmode ->
   asmerr2(), locals -> droplocals(), anyerrs=-1, menuret=linenumat;
   then the error event (b2host.h host_message; comdata+12,
   a0=msg);
   errmsg=msg; longjmp(*errjmp, 1).
   errjmp/errmsg replace the asm errstack/errcont pair (see CONVENTIONS §6).
   errjmp==NULL: cannot happen in the asm (errcont always set by
   compile/direct mode/loaders before anything can fail).  DIFF: C reports
   the error as above and then calls exit(RETURN_FAIL). */
NORETURN void err(const char *msg);
#define comperror err
extern jmp_buf *errjmp;
extern const char *errmsg;

/* Out of memory (fixed #369: blitz2.s allocated through the editor's
   extalloc, which jumped back into TED's main loop over the compiler's
   frames).  The library shows nothing of it (D-040): nomemerr is the
   compile error nomemtext, err's exit and cleanup without the error
   requester; nomemnote: a failure outside an error frame (the object
   buffers, the libraries).  Both make the status pending; nomemstatus,
   where blitz2 returns to the editor (b2_compile, b2_loadxtra, b2_load ...),
   returns it (B2_NOMEM, b2api.h) and clears it - the host shows it (TED
   its out of memory alert, the headless editor the error nomemtext). */
extern const char nomemtext[];
extern BOOL nomempending;
NORETURN void nomemerr(void);
void nomemnote(void);
B2STATUS nomemstatus(void);

/* Warnings (change compiler-warnings, design D1/D2; spec
   compiler/warnings).  Every warning has a number, bit n of a warning
   set, and a name: W_ID of shared/cmdline/warnlist.h, the list the job
   has too (cmdline.h CMDLINE_W_*, the same numbers).  W_RESCLASH: a
   constant of the residents with two values; W_DIVFRAC .. W_DECPATTERN:
   the type warnings, W_FORENTER .. W_FORLEAVE: those of the jumps out of
   and into For loops (#1440), W_CLRERRSCOPE and W_SETERRRETURN: those of
   the handlers (#1466), all of them with a line (typewarn, below). */
#include "warnlist.h"
enum {
#define W_ENTRY(id, name) W_##id,
    WARNLIST(W_ENTRY)
#undef W_ENTRY
    W_COUNT
};
#define W_ALL      ((1UL << W_COUNT) - 1)
#define W_TYPEFIRST W_DIVFRAC           /* the warnings with a line: */
#define W_TYPELAST  W_SETERRRETURN      /* W_TYPEFIRST .. W_TYPELAST */

/* The names of the warnings by number (warnlist.h), W_COUNT entries. */
extern const char *const warnnames[W_COUNT];

/* The enabled warnings and the warnings that are errors now: the
   editor's setting (b2opts.warnings, b2api.h), changed by host_warnsets (the
   command line); a disabled warning is never an error. */
void warnsets(ULONG *enabled, ULONG *errors);

/* Warning w with the text msg (detail or NULL: more for the console).
   Silent in direct mode and when w is disabled; an error if w is one
   (as err(msg): does not return); else reported without a line
   (host_message: a command line run prints it, the editor shows
   "Warning: msg" in its requester), and returns. */
void warn(UWORD w, const char *msg, const char *detail);

/* A type warning (W_TYPEFIRST .. W_TYPELAST; spec compiler/warnings, the
   delta of the change type-system-rework) at the line being compiled
   (linenumat), with its text ("Whole division keeps its fraction", ...).
   The place to call it: where the compiler gives a value another type or
   conversion than the standard rules - the typing pass at a node an
   exception types (divfrac, divquick, floattop, shiftfrac, shiftwrap)
   and a Float constant whose conversion to a Long wraps (longwrap; both
   eval.c p5typewarn), a Data.b value with a fraction (datafrac,
   dodata), a whole constant that wraps in a Quick (quickwrap,
   p5typewarn), a fraction cut from a constant as a bit operand or shift
   count (constfrac, p5typewarn and p5end for an operand of the inline
   assembler), a decimal constant calculation beyond the Long range that
   keeps its low 32 bits (decwrap, the same places), a decimal constant
   compared as a bit pattern (decpattern, p5typewarn).  Call it once per place, also in the later passes of a compile
   (smallest code, more memory): only the first pass reports.  Silent in
   direct mode and when the warning is disabled; a warning that is an
   error is err(text) (does not return).  Otherwise reported with its line
   (host_message): on the console of a command line run every place, at
   once; the editor shows no type warning (incmsg_ed.c).
   The warnings of the For loops go the same way (tokens2.c forfound). */
void typewarn(UWORD w);

/* typewarn at the end of a pass for a line further up (#1440), line of
   host_place. */
void latewarn(UWORD w, WORD line);

/* the type warnings of a compile (compile.c): typewarnstart at the start
   of the compile, typewarnpass at the start of every pass (only the
   first pass reports) */
void typewarnstart(void);
void typewarnpass(void);
/* the operands of the inline assembler (asmlibs.c asmfixer, at the end of
   a pass; with "Make Smallest Code" not in the first one): their type
   warnings are reported the first time they are evaluated
   (typewarnasmstart, which returns the state typewarnasmend restores) */
UBYTE typewarnasmstart(void);
void typewarnasmend(UBYTE on);
/* no warnings while an expression is read a second time, until
   typewarnasmend with the state returned (selcase) */
UBYTE typewarnhold(void);
extern WORD ezerr;          /* 7636 !=0: simple error, skip compile cleanup */

/* blitz2.s:7360/7361 asmerr2/asmerr - NOT errors: linenumat = asm line of
   the current asm entry (asmerr2: asmbuff; asmerr: given node), return. */
void asmerr2(void);
void asmerr(struct asmnode *a);

/* blitz2.s:6797 execerr -> makeexecerr */
NORETURN void execerr(void);

/* error stubs (asm: bsr err / dc.b 'text'), blitz2.s 7222-7634 */
NORETURN void badstoperr(void);    /* "Debugger must be enabled for STOP" */
NORETURN void makeexecerr(void);   /* "Error creating Executable" */
NORETURN void fornexterr(void);    /* "Duplicate For...Next Error" */
NORETURN void excerr2(void);       /* "Can't Exchange different types" */
NORETURN void excerr(void);        /* "Can't Exchange NewTypes" */
NORETURN void arrerr1(void);       /* "Illegal Array type" */
NORETURN void nocenderr(void);     /* "CNIF/CSIF without CEND" */
NORETURN void referr(void);        /* "Label reference out of context" */
NORETURN void illlaberr(void);     /* "Label has been used as a Constant" */
NORETURN void selerrz(void);       /* "Select without End Select" */
NORETURN void unterr1(void);       /* "Until without Repeat" */
NORETURN void unterr2(void);       /* "Repeat Block too large" */
NORETURN void unterr3(void);       /* "Repeat without Until" */
NORETURN void errerr1(void);       /* "SetErr not allowed in Procedures" */
NORETURN void errerr2(void);       /* "Can't nest SetErr" */
NORETURN void errerr3(void);       /* "End SetErr without SetErr" */
NORETURN void errerr4(void);       /* "SetErr not allowed in SetInt" */
NORETURN void errerr5(void);       /* "End SetErr inside another block" */
NORETURN void errerr6(void);       /* "ErrFail outside SetErr" */
NORETURN void errerr7(void);       /* "Procedure not allowed in SetErr" */
NORETURN void errerr8(void);       /* "SetErr without End SetErr" */
NORETURN void defererr1(void);     /* "Not allowed in Defer" */
NORETURN void defererr2(void);     /* "Defer with a variable list is not supported" */
NORETURN void defererr3(void);     /* "Defer not allowed in SetInt" */
NORETURN void defererr4(void);     /* "Too many Defers or SetErrs" */
NORETURN void noarrayerr(void);    /* "Array not found" */
NORETURN void nolisterr(void);     /* "Array is not a List" */
NORETURN void defaerr(void);       /* "Default without Select" */
NORETURN void eselerr(void);       /* "End Select without Select" */
NORETURN void cbraerr(void);       /* "Previous Case Block too Large" */
NORETURN void caseerr(void);       /* "Case Without Select" */
NORETURN void b2tokeerr(void);       /* "Illegal TokeJsr token number" */
NORETURN void blitzerr(void);      /* "Only Available in Blitz mode" */
NORETURN void amigaerr(void);      /* "Only Available in Amiga mode" */
NORETURN void interr4(void);       /* "Illegal Interrupt Number" */
NORETURN void interr3(void);       /* "Can't use Set/ClrInt in Local Mode" */
NORETURN void interr(void);        /* "End SetInt without SetInt" */
NORETURN void interr2(void);       /* "SetInt without End SetInt" - sets linenumat=intline first */
NORETURN void internalerr(void);   /* "Internal Error": a check marked not reached has failed */
NORETURN void conmemerr(void);     /* "Expression too Complex" */
NORETURN void pserr(void);         /* "Precedence Stack Overflow" */
NORETURN void clasherr(void);      /* "Clash in Residents" */
NORETURN void reserr(void);        /* "Can't Load Resident" */
NORETURN void dupofferr(void);     /* "Duplicate Offset Error" */
NORETURN void notparerr(void);     /* "Not Enough Parameters" */
NORETURN void badconterr(void);    /* "Cont not Currently Available" */
NORETURN void dirliberr(void);     /* "Library not Available in Direct Mode" */
NORETURN void baddirerr(void);     /* "Illegal direct mode command" */
NORETURN void nodirmem(void);      /* "Not enough room in direct mode buffer" */
NORETURN void illdirerr(void);     /* "Can't Create in Direct Mode" */
NORETURN void nosuperr(void);      /* "Not Supported" */
NORETURN void freeerr(void);       /* "Illegal Token" */
NORETURN void mbovererr(void);     /* "Macro Buffer Overflow" */
NORETURN void notqerr(void);       /* "No Terminating Quote" */
NORETURN void illconerr(void);     /* "Can't Assign Constant" */
NORETURN void redimerr(void);      /* "Illegal number of Dimensions" */
NORETURN void illeolerr(void);     /* "Garbage at End of Line" */
NORETURN void illelseerr(void);    /* "Illegal Else in While Block" */
NORETURN void illtraperr(void);    /* "Illegal Trap Vector" */
NORETURN void illimmerr(void);     /* "Illegal Immediate Value" */
NORETURN void illdiserr(void);     /* "Illegal Displacement" */
NORETURN void illsizeerr(void);    /* "Illegal Assembler Instruction Size" */
NORETURN void illeaerr(void);      /* "Illegal Assembler Addressing Mode" */
NORETURN void nolocerr(void);      /* "Illegal Local Name" */
NORETURN void syntaxerr(void);     /* "Syntax Error" */
NORETURN void typeerr(void);       /* "Duplicated Type" */
NORETURN void laberr(void);        /* "Illegal Label Name" */
NORETURN void modeerr(void);       /* "End NewType without NewType" */
NORETURN void notypeerr(void);     /* "Type Not Found" */
NORETURN void illtypeerr(void);    /* "Illegal Type" */
NORETURN void overerr(void);       /* "Numeric Over Flow" */
NORETURN void toolongerr(void);    /* "Type too Big" */
NORETURN void rongtypeerr(void);   /* "Mismatched Types" */
NORETURN void noarrerr(void);      /* "Array not yet Dim'd" */
NORETURN void noofferr(void);      /* "Offset not Found" */
NORETURN void pointerr(void);      /* "Element isn't a pointer" */
NORETURN void noleterr(void);      /* "Can't Assign Expression" */
NORETURN void illoperr(void);      /* "Illegal Operator for Type" */
NORETURN void mismatcherr(void);   /* "Type Mismatch" */
NORETURN void nonewerr(void);      /* "Can't Create Variable inside Dim" */
NORETURN void ilconsterr(void);    /* "Illegal Constant" */
NORETURN void noliberr(UWORD libnum); /* "Library not Found : $XXXX." (asm: d1.w, hexascii into liberrnum) */
NORETURN void notokerr(UWORD token);  /* "Token Not Found : $XXXX." (asm: d1.w, hexascii into tokerrnum) */
NORETURN void duplaberr(void);     /* "Duplicate Label" */
NORETURN void nolaberr(void);      /* "Label not Found" */
NORETURN void noiferr(void);       /* "End Condition without Condition" */
NORETURN void bigiferr(void);      /* "If Block too Large" */
NORETURN void badenderr(void);     /* "Illegaly nested Condition" */
NORETURN void dupmacerr(void);     /* "Macro already Defined" */
NORETURN void macenderr(void);     /* "Macro without End Macro" - sets linenumat=macline first */
NORETURN void macbigerr(void);     /* "Macro too Big" */
NORETURN void nomacerr(void);      /* "Macro not Found" */
NORETURN void comerr(void);        /* "Too many comma's in Let" */
NORETURN void nocomerr(void);      /* "Can't use comma in Let" */
NORETURN void alincerr(void);      /* "Already Included" */
NORETURN void noincerr(void);      /* "Can't open Include" */
NORETURN void readerr(void);       /* "Error Reading File" */
NORETURN void noenderr(void);      /* "If Without End If" */
NORETURN void dupprocerr(void);    /* "Duplicate Procedure name" */
NORETURN void noprocerr(void);     /* "Procedure not found" */
NORETURN void toovarerr(void);     /* "Too many parameters" */
NORETURN void nopenderr(void);     /* "Unterminated Procedure" */
NORETURN void illprocerr(void);    /* "Illegal Procedure Call" */
NORETURN void illprocperr(void);   /* "Illegal Parameter Type" */
NORETURN void sreterr(void);       /* "Illegal Procedure return" */
NORETURN void sharederr(void);     /* "Shared outside of Procedure" */
NORETURN void dupsherr(void);      /* "Variable already Shared" */
NORETURN void badforerr(void);     /* "Bad Type for For...Next" */
NORETURN void noforerr(void);      /* "Next without For" */
NORETURN void bigforerr(void);     /* "For...Next Block to Long" */
NORETURN void nonexterr(void);     /* "For Without Next" */
NORETURN void forjumperr(void);    /* "Goto from one For loop into another" */
NORETURN void ongodeptherr(void);  /* "On..Goto to different For depths" */
NORETURN void casedeferr(void);    /* "Case behind Default" */
NORETURN void defdeferr(void);     /* "Second Default in Select" */
NORETURN void caseblockerr(void);  /* "Case inside another block" */
NORETURN void passdifferr(void);   /* "Blocks differ between the passes" (errscope_passend) */
NORETURN void noconerr(void);      /* "Can't Convert Types" */
NORETURN void baddaterr(void);     /* "Bad Data" */
NORETURN void nociferr(void);      /* "CEND without CNIF/CSIF..." */
NORETURN void cnferr(void);        /* "Constant Not Found" */
NORETURN void badconerr(void);     /* "Illegal Constant Expression" */
NORETURN void badpenderr(void);    /* "Illegal End Procedure" */
/* Fixed (#16): not in blitz2.s - a path or file name longer than the
   buffer it is copied to */
NORETURN void pathlongerr(void);   /* "Path too Long" */
/* Fixed (#974): not in blitz2.s - a use of the size of a NewType, or of
   the offset of one of its fields, that is not known yet (a by-value
   field of a type not yet defined comes before it) */
NORETURN void notdeferr(void);     /* "Type not yet defined" */
/* Fixed (#997): not in blitz2.s - the text of an inline assembler operand
   (from an include, a macro or with a local label) longer than its buffer */
NORETURN void oplongerr(void);     /* "Operand too Long" */
NORETURN void cnifdeeperr(void);   /* "CNIF/CSIF Nested too Deep" */
/* Fixed (#1044): not in blitz2.s - a division or Mod by a constant 0,
   which the constant folding ran in the compiler */
NORETURN void divzeroerr(void);    /* "Division by Zero" */

/* ================================================== char classes */
/* all: TRUE == asm Z=1 */
BOOL tstalpha(UWORD c);     /* 7681 A-Z a-z */
BOOL tstnum(UWORD c);       /* 7694 0-9 */
BOOL tstnum2(UWORD c);      /* 7697 same */
BOOL tstlab(UWORD c);       /* 7704 alpha, digit, '_', loclabch (') */

/* ================================================== names */
/* Result: name length (asm d2.w; 0 == asm Z=1 "no name"), name + NUL in the
   buffer.  *c (may be NULL) = following char (asm d0; spaces after the name
   skipped).  A name longer than NAMEMAX characters is a syntax error
   (Fixed (#29)): the buffers (namebuff, namebuff2) have 128 bytes. */
#define NAMEMAX 127
UWORD makename(UWORD *c);               /* 7716 into namebuff */
UWORD makename2(UWORD *c);                    /* 7715 bakup() first */
UWORD makename3(char *buf, UWORD *c);         /* 7722 into buf */
/* 7723 append at `at`, counting on from `len` (asm a1/d2 preset);
   returns the new total length */
UWORD makename4(char *at, UWORD len, UWORD *c);

/* ================================================== name lists */
/* Nodes: next at 0, size byte at nameoff-1, name\0 at nameoff (asm d7, see
   NAMEOFF_xxx in structs.h).  `link` is the address of a next field: a list
   head variable cast to struct node *, or a node (findlab continues after
   it).  Name to look for = namebuff, length `len` (asm d2).
   All of them end with reget() like the asm (lastchar unchanged): callers
   that used d0 afterwards use lastchar / reget().

   findlab: returns the node (asm Z=1, a2=node) or NULL (asm Z=0); if NULL
   and last != NULL, *last = last node of the list (or `link` itself if
   empty) - pass it to addhere to append.  len 0 finds an entry with an
   empty name without comparing (Fixed (#30)). */
struct node *findlab(struct node *link, UWORD nameoff, UWORD len,
                     struct node **last);
/* wrappers, blitz2.s 7789-7820 (same NULL/last semantics) */
struct include  *findinc(UWORD len, struct node **last);   /* &firstinc,   19 */
struct xinclude *findxinc(UWORD len, struct node **last);  /* &firstxinc,  5 */
struct macro    *findmac(UWORD len, struct node **last);   /* &firstmacro, 13 */
struct label    *findadd(UWORD len, struct node **last);   /* &firstlabel, 19 */
struct type     *findtype(struct node *link, UWORD len, struct node **last); /* 11 */
struct proc     *findproc(UWORD len, struct node **last);  /* &firstproc,  33 */
struct fornode  *findfor(UWORD len, struct node **last);   /* &firstfor,   17 */
struct var      *findvar(struct node *link, UWORD len, struct node **last);  /* 15 */

/* blitz2.s:7761 addhere - new node of nameoff+len+1 bytes (doallocmem,
   MEMF_PUBLIC|MEMF_CLEAR: Fixed (#970)) with next=0, size byte, namebuff
   copied;
   stored into link->next (rest of a list after link is dropped - asm).
   dirmode -> illdirerr.  Returns the node (asm a2; d2=size = node len). */
struct node *addhere(struct node *link, UWORD nameoff, UWORD len);
/* no asm counterpart: the same for a label, with the memory of its LABELSPOT */
struct label *labelnode(struct node *link, UWORD len);
/* blitz2.s:7754 addhere2 - same, but inserts after link (keeps old next) */
struct node *addhere2(struct node *link, UWORD nameoff, UWORD len);

/* ================================================== freeing */
void freeprocvs(void);              /* 7850 alllocals records + var lists */
void freevars(struct var *v);       /* 7866 var/field list (len @14) */
#define freevars2 freevars          /* 7867 same entry */
void freelabels(void);              /* 7878 labels after lastrescon + refs */
/* No asm counterpart (the warning quickwrap and the notation of a whole
   constant, #1321): whether the #constant l is a bit pattern, its
   definition having at least one $ or % number or pattern #constant, also
   beside decimal numbers ($7FFF+1; the user's decision of 2026-12-10,
   round first-release, Q20 of decimal-constant-intent; before: only of
   them, Q14 of 2026-11-29); setconstpattern records it at its definition
   (handleconst), constpatclear forgets all (freelabels, freeres).
   Without memory to record it a constant counts as decimal.  A constant of
   a resident and of the debugger is a pattern (fetchconst, round tree
   Q16: their notation is not stored). */
BOOL constpattern(const struct label *l);
/* No asm counterpart (the warning quickwrap; Q16 of 2026-11-29): the label
   is a constant of a resident (the labels from firstlabel to lastrescon) */
BOOL isrescon(const struct label *l);
void setconstpattern(struct label *l, BOOL pat);
void constpatclear(void);
/* No asm counterpart (Fixed (#1362)): a #constant in an inline-assembler
   operand or Dc element has the value at the operand's line, as in BASIC;
   one defined only after it has its value at the end of the pass, like a
   label (the original evaluates every operand at the end of the pass,
   asmfixer, with the last value of a redefined constant).  constdefs: the
   definitions so far in the pass (insasm keeps it in the asm node);
   constdefine: a definition of l at the line (handleconst; created: l is
   new), before its value is set; constfixat:
   asmfixer evaluates a node with these definitions before it; constvalat:
   the value of the constant l there (in asmfixer, constmode -1; else the
   value now); constredefclear: forget the definitions (freelabels,
   freeres). */
ULONG constdefs(void);
void constdefine(struct label *l, BOOL created);
void constfixat(ULONG defs);
ULONG constvalat(const struct label *l);
void constredefclear(void);
void freepends(void);               /* 7906 firstpend */
void freeprocs(void);               /* 7918 firstproc */
void freetypes(struct type *t);     /* 7933 NewType list + fields */

/* ================================================== object file / relocs */

/* blitz2.s:6740/6746 calcstatic(2) - pokedata1 (offset.w, size.w) for every
   plain NewType var of the list (calcstatic: firstvar); uses staticslib
   (65335) and memlib (65530) if any.  Returns count (asm d4.w); *tab =
   data1 at entry (asm d3.l). */
UWORD calcstatic(ULONG *tab);
UWORD calcstatic2(struct var *list, ULONG *tab);
/* blitz2.s:6770 datastart - emit move.l #tab,a2 (reloc) / move #n-1,d4
   (patches endarray+2 in place) */
void datastart(ULONG tab, UWORD n);
/* blitz2.s:6800 savefile - write the executable (hunks, relocs, symbols,
   icon).  Own error context: an error inside just returns. */
void savefile(char *execname);
/* blitz2.s:6790 mywrite - Write, on short write Close(fh) + execerr */
void mywrite(BPTR fh, APTR buf, LONG len);
/* blitz2.s:6997 addoff - reloc entry for the current pc (pc-pcat) */
void addoff(void);
/* blitz2.s:7006 addoff2 - reloc entry for offset off (added to reloffs, the
   newest first in a walk; offlist.h) */
void addoff2(ULONG off);
/* blitz2.s:7022 killoffs - free reloffs (reloffs.count = 0) */
void killoffs(void);

/* ================================================== variables */

/* blitz2.s:7953 fetchvar - find/create the variable named namebuff (len)
   using flagmask, procmode, nonew, defaulttype (optional `.type` / `$`
   suffix is parsed).  Sets added (-1 = created) and varmode (0 global /
   -1 local).  Returns the var (asm a3); *type = its type (asm a2);
   *c (may be NULL) = following char (asm d0). */
struct var *fetchvar(UWORD len, struct type **type, UWORD *c);

/* blitz2.s:8170/8172 calcvar / calcvar2 - generate code addressing a var
   (array subscripts, `\field` chains, `[n]`, pointer derefs).
   in/out: *v (asm a3: var, out: var or last field), *t (asm a2: type),
           *c (asm d0: char after the name, out: next char).
   returns asm d2: TF_ADDRINA2 (bit15: address in a2 generated), TF_POINTER
   (bit14), bit13 (pointer field without flag bit2), low byte = type code
   (T_xxx, 0 = struct).  *offset = asm d3: offset from a5/a4 for a simple
   var (only valid without TF_ADDRINA2).  Also sets lastoffset.
   calcvar is the statements' entry to its parse part, varparse: it reads the path, emitting each step's code as it
   reads it, and returns the variable node (exprtree.h, EXN_VAR: value
   the var, aux its type, vtype the asm's d2, off the asm's d3, ELF_LOCAL),
   the last node of the arena; its caller releases it. */
#define TF_PTRNOAT 0x2000
struct exprnode;
struct exprnode *varparse(struct var *v, struct type *t, UWORD *c);
UWORD calcvar(struct var **v, struct type **t, UWORD *c, WORD *offset);
#define calcvar2 calcvar

#endif
