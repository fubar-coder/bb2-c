/*
 * main.h - chunk 01 (blitz2.s 1-1911 + wbheader, options2.src.new data
 * is chunk 10, asmmac): the compiler's start and end (b2api.h), equates,
 * the token list and menu handed to the editor, object-code templates (`objects`), menu handlers, running the
 * compiled program, libs directory scan, asmmac checker routines.
 * See notes/survey-01.md.
 *
 * Defined in this line range but declared elsewhere (CONVENTIONS §6):
 *   atokens/atokensend -> compile.h (02), cifbras -> tokens1.h (08),
 *   asmpnts -> stmts.h (03), errstack/errcont -> errjmp/errmsg (parse.h),
 *   dos -> DOSBase (libnix), maths -> MathBase (main.c; both declared in
 *   blitz2.h); int (intuition.library) is not used.
 */
#ifndef BLITZ2_MAIN_H
#define BLITZ2_MAIN_H

#include <exec/types.h>
#include <exec/tasks.h>
#include <dos/dos.h>
#include <workbench/startup.h>
#include "structs.h"
#include "glue.h"

#ifndef NORETURN
#define NORETURN __attribute__((noreturn))
#endif

/* ================================================== equates (13-251) */

#define demo     0
#define release  (-1)
#define cripple  0
#define final    (-1)          /* -1: final version */
/* DIFF: 210 as in the compiler of the CD (blitz2.s says 195; docs/v2.10) */
#define blitz2version 210     /* asm: version (renamed: `version` clashes with NDK struct fields) */

/* NEW (literal characters, docs/formats.md 3.2): the token pair $90 cc
   (cc >= $80) is the Latin-1 character cc (library 33, literallib); getcharb
   reads it as the word $90cc, and a string reader takes its low byte.
   TED_ISLIT in programs/ted/src/core/literal.h is the same rule. */
#define LITCHAR(w) (((UWORD)(w) & 0xFF80) == 0x9080)

/* internal library token numbers (passed to tokejsr / uselib) */
#define wbstart     0xbf00     /* lib 65533 wbstartuplib */
#define allocvars   65534      /* varslib */
#define localloc    0xc000     /* 65530 memlib */
#define locfree     0xc001
#define globalloc   0xc002
#define globfree    0xc003
#define newmem      0xc004
#define freelast    0xc005
#define setint      0xc100     /* 65520 intlib */
#define clrint      0xc101
#define newint      0xc102
#define oldint      0xc103
#define intvwait    0xc104
#define intcleanup  0xc105
#define intgoblitz  0xc106
#define intgoamiga  0xc107
#define goblitz     0xc200     /* 65510 switchlib */
#define goamiga     0xc201
#define goqamiga    0xc202
#define ownblit     0xc203
#define disownblit  0xc204
#define runerrlib   65500      /* runerrlib */
#define ctrlcend    0xc321     /* Ctrl-C, only in the port's (#43) */
#define finalscheck 0xc300
#define remline     0xc301
#define contjmp     0xc304
#define stchk       0xc308
#define arrerr      0xc309
#define maxerr      0xc30a
#define gosup       0xc30b
#define gouse       0xc30c
#define eschk       0xc30d
#define sachk       0xc30e
#define arrchk      0xc30f
#define datachk     0xc310
#define inblitz     0xc311
#define inamiga     0xc312
#define casechkw    0xc313
#define casechkl    0xc314
#define currentchk  0xc315
#define ltobover    0xc316
#define wtobover    0xc317
#define ltowover    0xc318
#define qtobover    0xc319
#define ftobover    0xc31a
#define ftowover    0xc31b
#define ftolover    0xc31c
#define newarr      0xc400     /* 65434 arrayslib */
#define newlocarr   0xc401
#define arrmult     0xc402
#define alstat      0xc500     /* 65335 staticslib */
#define localstat   0xc501
#define copstring   0xc600     /* 65235 stringslib1 */
#define workstart   0xc601
#define lastring    0xc700     /* 65135 stringslib2 */
#define astring     0xc701
#define endjmp      0xc800     /* 65035 exitslib */
#define getffpbase  0xc900     /* 64935 ffplib */
#define quickmult   0xca00     /* 64835 lmullib */
#define longmult    0xca01
#define quickdiv    0xcb00     /* 64735 ldivlib */
#define longdiv     0xcb01
#define clrloc      0xcc00     /* 64635 clrlib */
#define getdstart   0xcd00     /* 64535 datalib */
#define strasg      0xd61c     /* 64030 compilerlib: a string assigned (+1: global) */
#define strcat2     0xd61e     /* two joined in the target (+1: global) */
#define strcmph     0xd620     /* two strings by their header compared */
#define strcmpl     0xd621     /* the left one by address and length */
#define streqh      0xd622     /* the same two for = and <> */
#define streql      0xd623
#define strcomp     0xce00     /* 64435 strcomplib */
#define casestrcomp 0xce01
#define setmaxs     0xcf00     /* 64335 maxslib */
#define allocst     0xcf01
#define freest      0xcf02
#define maxlen      0xd000     /* 64135 maxlenlib */
#define lmaxlen     0xd001
#define qutofl      0xd300     /* 64080 floatquicklib */
#define fltoqu      0xd301
#define modbyte     0xd400     /* 64070 modlib */
#define modword     0xd401
#define modlong     0xd402
#define modquick    0xd403
#define modfloat    0xd404
#define debuglib    64060
#define setcut      0xd50a     /* only with LIBF_RECOVER */
#define dhandlerlib 1
#define rundebuglib 64050
#define errtraplib  64040
#define ern         0xd200     /* 64040 errtraplib */
#define seterr      0xd201
#define clrerr      0xd202
#define errfail     0xd205
#define sethook     0xd206     /* only with LIBF_RECOVER */
/* the coverage configuration's library covlib (libs/covlib), embedded
   with compilerlib in the coverage configuration only */
#define covlib      65531
/* the port's (#1178): compilerlib, library 64030, embedded in the
   compiler (libs/compilerlib) */
#define mixmult     0xd600     /* floor(l*q) */
#define qqmult      0xd601     /* floor(q*p) */
#define qqmultns    0xd619     /* qqmult without its register save (perf-fastpaths) */
#define lqdiv       0xd602     /* trunc(l/q) */
/* the port's (#1439): gosublib, library 64020, embedded with compilerlib
   (libs/gosublib) */
#define gosubret    0xd700     /* Return, checked */
#define gosubpop    0xd701     /* Pop Gosub, checked */
#define nextchk     0xd702     /* the check of Next and Pop For (#1440) */
/* the port's (#1466): seterrlib, library 64010, embedded with compilerlib
   (libs/seterrlib) */
#define seterrlib   64010
#define recadd      0xd800     /* Defer, its block found by the stack pointer */
#define recfind     0xd801     /* the same, the first free place */
#define recset      0xd802     /* SetErr */
#define recone      0xd803     /* the end of a block with one Defer */
#define recblk      0xd804     /* with several */
#define recclh      0xd805     /* the handler of a block goes */
#define recout      0xd806     /* the end of a block with a handler, others left open in it */
#define recend      0xd807     /* End SetErr, ErrFail */
#define recdrop     0xd808     /* Return, behind its test */
#define recret      0xd809     /* gosubret with the end of the call */
#define recpop      0xd80a     /* gosubpop with it */
#define reccall     0xd80b     /* the end of the call in front of the code for it */
#define recproc     0xd80c     /* the end of a procedure: its subroutines */
#define recall      0xd80d     /* End and the end of the source with a Defer */
#define recctrlc    0xd80e     /* in place of ctrlcend with a Defer */
#define recrun      0xd80f     /* several places at a constant address */
#define recsrch     0xd810     /* the first free one of them taken */
#define rectell     0xd811     /* an errtraplib with one handler: one was set or went */
#define recsave     0xd812     /* around a SetInt routine */
#define recback     0xd813
/* its data at the start of the variable area, from a5 */
#define REC_GTOPP   0x8000     /* P of the newest Defer block outside the frames */
#define REC_PTOP    0x8008     /* the newest one in a frame */
#define REC_VARS    16         /* the bytes in front of the main program's block */
#define REC_HEAD    12         /* of the head of a block */
#define REC_STORE   8          /* the blocks of the store */

#define loclabch    39         /* "'" local label char */
#ifndef inclen
#define inclen      INCLEN     /* 1024, structs.h */
#endif
#define maxmacros   8
#define ifmacmax    8
#ifndef vcodelen
#define vcodelen    256
#endif
#ifndef mostres
#define mostres     MOSTRES    /* 8, structs.h */
#endif
#define userand     0x7f80
/* the library of the float power (eval.c dopow) */
#define mathq       (247-55)

/* ============================================ startup (wbheader / main) */

/* The program's start (progmain.c: main and blitz2main replace wbheader;
   climain.c) calls b2_runonstack, then the host's session: b2_create,
   the editor's init, b2_load, the editor, b2_destroy (b2api.h;
   blitz2.s begin, split where it calls the editor). */
/* the instance (b2api.h): one, static (main.c), so that the start allocates
   what blitz2.s begin allocates and nothing more (design D1a) */
struct b2 {
    UBYTE stage;                        /* how far the start came */
    BOOL exists;                        /* created, not destroyed */
    /* the compiled program runs (b2_directbegin to b2_directend): the calls
       that would change it, its symbols or its buffers return B2_BUSY */
    BOOL running;
    /* what b2_directbegin keeps for b2_directend */
    ULONG dirtop;                       /* the top of the stack lent to direct
                                           mode, 0: none (dirmodestack) */
    ULONG oldlimit;                     /* stacklimit */
    jmp_buf *olderr;                    /* errjmp */
    ULONG proglen;                      /* b2program.length of the last compile for
                                           running */
};
/* Fixed (#1267): the stack check's limit for the stack in use, the
   current task's (stackcheck.h, main.c) with the reserve of direct mode
   (direct) or the compiler's; 0 when the stack pointer is outside the
   task's bounds */
ULONG stackfloor(BOOL direct);
/* Fixed (#1268): the stack a direct-mode line is compiled on while a
   program runs (stmts.c b2_direct, for stackcall): the idle part of the
   compiler's own stack, if it has more room than the program's; FALSE:
   the program's own (main.c) */
BOOL dirmodestack(const struct b2 *h, struct StackSwapStruct *s);
extern WORD b2returncode;               /* 1285 */

/* ====================================================== editor interface */

/* What the compiler calls in the host program, in place of the original's
   comdata table (ted.s:6027): b2host.h */

/* data handed to the editor (b2api.h) */
/* 283 first token; list ends at toktnum33.  The nodes are members of one
   object (struct tokimage, defined in main.c).  `tokens` is the first node
   of the token list, tokimg's, through a pointer: so the macro stays a
   declarator where a header has a field of that name (libhdr.h) */
extern struct tokimage tokimg;
static struct token *const tokfirst = (struct token *)&tokimg;
#define tokens (*tokfirst)
/* 274 edstruct: b2api.h (b2_toklist, b2_chars, b2_loadxtra, b2_savextra);
   724 menus, 741 menuadds and 1498 menu: the host's (b2api.h has a call per
   action) */

/* ============================================= object-code templates */

/* 914-1254 `objects`: writable copy of the original bytes (verified against
   the shipped binary; exg a4,a5 = $CB4C as Devpac encodes it).  Patched in
   place by the users (move x,label+2) - see survey-01 D. */
extern UWORD objects[];
#define lslimm         (&objects[0])     /* +0 */
#define use            (&objects[1])   /* +2 */
#define beginarr       (&objects[6])   /* +12 */
#define usef           (&objects[6])   /* +12 */
#define mularr         (&objects[9])   /* +18 */
#define putarr         (&objects[10])   /* +20 */
#define doarr          (&objects[12])   /* +24 */
#define doarrf         (&objects[16])   /* +32 */
#define tstword        (&objects[16])   /* +32 */
#define tstlong        (&objects[17])   /* +34 */
#define nops8          (&objects[18])   /* +36 */
#define nops4          (&objects[22])   /* +44 */
#define nops3          (&objects[23])   /* +46 */
#define dataget        (&objects[26])   /* +52 */
#define nopsf          (&objects[26])   /* +52 */
#define dataput        (&objects[28])   /* +56 */
#define stlenget       (&objects[30])   /* +60 */
#define stalign        (&objects[31])   /* +62 */
#define dataletb       (&objects[36])   /* +72 */
#define stalignf       (&objects[36])   /* +72 */
#define dataletbf      (&objects[39])   /* +78 */
#define dataletbl      (&objects[39])   /* +78 */
#define dataletb2      (&objects[42])   /* +84 */
#define dataletblf     (&objects[42])   /* +84 */
#define dataletb2f     (&objects[44])   /* +88 */
#define dataletw       (&objects[44])   /* +88 */
#define dataletl       (&objects[49])   /* +98 */
#define pushindex      (&objects[54])   /* +108 */
#define leaamp         (&objects[55])   /* +110 */
#define leaamp2        (&objects[57])   /* +114 */
#define leaampl        (&objects[58])   /* +116 */
#define stamp          (&objects[60])   /* +120 */
#define stamp2         (&objects[61])   /* +122 */
#define stol           (&objects[63])   /* +126 */
#define pushd0wd       (&objects[64])   /* +128 */
#define pushd0l        (&objects[65])   /* +130 */
#define movenumrep     (&objects[66])   /* +132 */
#define preplibst      (&objects[68])   /* +136 */
#define fixlibst       (&objects[70])   /* +140 */
#define pushdn         (&objects[72])   /* +144 */
#define movea3a7       (&objects[73])   /* +146 */
#define movestst2      (&objects[74])   /* +148 */
#define movea7dn       (&objects[80])   /* +160 */
#define movestst2f     (&objects[80])   /* +160 */
#define movea7dnf      (&objects[83])   /* +166 */
#define moved0a3       (&objects[83])   /* +166 */
#define movestdn       (&objects[84])   /* +168 */
#define movea3dn       (&objects[86])   /* +172 */
#define putstlen       (&objects[87])   /* +174 */
#define getstlen       (&objects[88])   /* +176 */
#define moverts        (&objects[89])   /* +178 */
#define fixstack       (&objects[91])   /* +182 */
#define fixq           (&objects[93])   /* +186 */
#define fix1           (&objects[94])   /* +188 */
#define movedna3       (&objects[95])   /* +190 */
#define least          (&objects[96])   /* +192 */
#define funcst         (&objects[98])   /* +196 */
#define addq4a2        (&objects[100])   /* +200 */
#define savesbase      (&objects[101])   /* +202 */
#define savesbase2     (&objects[102])   /* +204 */
#define ressbase       (&objects[104])   /* +208 */
#define savesbasef     (&objects[104])   /* +208 */
#define ressbase2      (&objects[105])   /* +210 */
#define exga4a5        (&objects[107])   /* +214 */
#define ressbasef      (&objects[107])   /* +214 */
#define linka4         (&objects[108])   /* +216 */
#define unlinka4       (&objects[110])   /* +220 */
#define a2toa7         (&objects[111])   /* +222 */
#define a7toa2         (&objects[112])   /* +224 */
#define gotocode       (&objects[113])   /* +226 */
#define gosubcode      (&objects[116])   /* +232 */
#define mwait          (&objects[119])   /* +238 */
#define libreg         (&objects[125])   /* +250 */
#define mwaitf         (&objects[125])   /* +250 */
#define libbase        (&objects[126])   /* +252 */
#define libjsr         (&objects[128])   /* +256 */
#define regtransd      (&objects[130])   /* +260 */
#define regtransa      (&objects[132])   /* +264 */
#define litget         (&objects[134])   /* +268 */
#define litget2        (&objects[137])   /* +274 */
#define movea2dn       (&objects[138])   /* +276 */
#define moved3a5dn     (&objects[139])   /* +278 */
#define stvarget2      (&objects[141])   /* +282 */
#define stvarget2f     (&objects[149])   /* +298 */
#define addcode        (&objects[152])   /* +304 */
#define varget2skip    (&objects[152])   /* +304 */
#define addcodef       (&objects[154])   /* +308 */
#define pushlen        (&objects[154])   /* +308 */
#define leaa5d3a2      (&objects[155])   /* +310 */
#define pusha2         (&objects[157])   /* +314 */
#define geta2          (&objects[158])   /* +316 */
#define pulla2         (&objects[159])   /* +318 */
#define pulla2st       (&objects[160])   /* +320 */
#define pulla2stf      (&objects[163])   /* +326 */
#define pusha3         (&objects[163])   /* +326 */
#define pusha32        (&objects[165])   /* +330 */
#define pulla3         (&objects[167])   /* +334 */
#define pusha3f        (&objects[167])   /* +334 */
#define geta3          (&objects[169])   /* +338 */
#define pulla3f        (&objects[169])   /* +338 */
#define geta3f         (&objects[171])   /* +342 */
#define numtoa0        (&objects[171])   /* +342 */
#define numtoa2        (&objects[174])   /* +348 */
#define endarray       (&objects[177])   /* +354 */
#define preparray      (&objects[179])   /* +358 */
#define dimbegin       (&objects[183])   /* +366 */
#define preparrayf     (&objects[183])   /* +366 */
#define dimb4          (&objects[186])   /* +372 */
#define dimbeginf      (&objects[186])   /* +372 */
#define dimaf          (&objects[188])   /* +376 */
#define dimb4f         (&objects[188])   /* +376 */
#define dimaff         (&objects[189])   /* +378 */
#define dimfin         (&objects[189])   /* +378 */
#define dimfinf        (&objects[191])   /* +382 */
#define movea0         (&objects[191])   /* +382 */
#define adda0a0        (&objects[192])   /* +384 */
#define getebase       (&objects[194])   /* +388 */
#define getebasef      (&objects[196])   /* +392 */
#define movea5a0       (&objects[196])   /* +392 */
#define movea0a0       (&objects[198])   /* +396 */
#define addqa0         (&objects[200])   /* +400 */
#define leaa0a0        (&objects[201])   /* +402 */
#define addrega2       (&objects[203])   /* +406 */
extern char tstname[];                /* 1256 "ram:test" (unused) */

/* 265-272 hunk file pieces, one contiguous array as in the asm:
   write(tsthead,32) = HUNK_HEADER..HUNK_CODE size; write(tstend,12) =
   HUNK_RELOC32,count,0; write(tstsize3,4) as zero long; write(tstdone,4) */
extern ULONG tsthead[12];
#define tstsize1 (&tsthead[5])        /* hunk size in longs (patched) */
#define tstsize2 (&tsthead[7])        /* code size in longs (patched) */
#define tstend   (&tsthead[8])        /* $3ec */
#define tstsize3 (&tsthead[9])        /* reloc count (patched), then hunk 0 */
#define tstdone  (&tsthead[11])       /* $3f2 */
/* Fixed (#943): offsets per group of the executable's HUNK_RELOC32 block
   (V36+ LoadSeg loads no group of more) */
#define RELOC32_GROUP 65535UL

/* ======================================================= globals */

extern UBYTE b2undobuffer[128];         /* 748 long aligned; lib path buffer
                                         (TED's string gadgets have its
                                         undo buffer) */
extern char libsdir[];                /* 750 "blitz2:userlibs/" */
extern UWORD regat;                   /* 1266 register being used */
extern UWORD typelen;                 /* 1267 NEWTYPE size being built */
extern struct type *prevtype;         /* 1268 */
extern UBYTE *prevloc;                /* 1269 saved srcptr (getchar) */
extern UWORD lastchar;                /* 1270 */
extern struct type *thistype;         /* 1271 NEWTYPE being built */
extern WORD linemode;                 /* 1274 0 normal, else NEWTYPE mode */
extern UWORD linesleft;               /* 1275 */
extern struct editem *b2thisitem;       /* 1276 current line (starts at
                                         (struct editem *)&firstitem) */
extern struct var *firstvar;          /* 1277 */
extern struct alllocal *alllocals;    /* 1278 */
extern struct var *firstlocal;        /* 1279 */
extern struct var *firstglob;         /* 1280 */
extern WORD varoff;                   /* 1281 global var offset (a5) */
extern WORD locvaroff;                /* 1282 local var offset (a4) */
extern struct editem *b2firstitem;      /* 1283 first editor line (pseudo node) */
extern UWORD b2numlines;                /* 1284 */
extern struct ifnode *firstif;        /* 1286 */

extern WORD closeed;                  /* 1584 CloseEd */
extern WORD nocli;                    /* 1585 NoCli */
extern char b2defname[];                /* 1770 "blitz2:deflibs" */
extern ULONG deflibs;                 /* 1772 its size (0 = absent) */
extern char acidname[];               /* 1774 "blitz2:acidlibs" */
extern ULONG acidlibs;                /* 1776 */

/* ======================================================= routines */

void docloseed(UWORD c);   /* 1578 CloseEd statement (atokens) */
void donocli(UWORD c);     /* 1581 NoCli statement (atokens) */
void flushc(void);         /* 1587 CacheClearU if exec has it (NegSize>=636) */
void b2flash(void);          /* 1751 debug: COLOR00 flicker */
ULONG checklib(const char *name); /* 1784 file size via Examine, 0 if no lock */
BOOL makelibs(void);       /* 1801 deflibs/acidlibs, then makeblitzlibs */
BOOL makeblitzlibs(void);  /* 1816 scan libsdir into libslist (sorted);
                              asm: d0=-1/NE ok, 0/EQ error -> TRUE ok */
void frlibslist(void);     /* 1898 free libslist */

/* =============================================== asmmac checkers (asmit) */

/* called through asment.chk with struct asmregs (structs.h); result:
   szerror -2, eaerror -1, noerror 0, swapem 1 (asm d0 + CCR) */
#define noerror  0
#define eaerror  (-1)
#define szerror  (-2)
#define swapem   1
extern asmchkfn movemchk, movepchk, movechk, exgchk, bitchk,
                roxlchk, rolchk, lslchk, aslchk, abcdchk, addchk, andichk;

/* asm alias */
#define maths MathBase

#endif
