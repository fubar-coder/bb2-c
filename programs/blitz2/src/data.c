/*
 * data.c - chunk 10 (blitz2.s 14656-16015 + typereq, calcreq): the
 * `mydata` globals, the built-in type nodes, the Intuition requesters (as
 * real NDK structs), the Type-Info browser (menu6), the options as data
 * with .xtra load/save (b2_loadxtra/b2_savextra) and the Calculator (menu7).
 * The requesters of the options (menu4) and the CLI argument (menu9) are
 * TED's (programs/ted/src/compui/).  See notes/survey-10.md.
 */
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include "blitz2.h"

/* ===================================================================
 * mydata (blitz2.s 14658-15016)
 * =================================================================== */

ULONG vbr = 0;                          /* 14660 */
WORD  cfetchmode = 0;                   /* 14664 1=fetching a constant; intercept uselib! */
UWORD constlibs[numclibs] = {64935, 64735, 64835};  /* 14667 */
/* below is a PC for the constant evaluation routine */
ULONG stackfuck = 0;                    /* 14675 */
struct label *lastrescon  = (struct label *)&firstlabel;   /* 14676 dc.l firstlabel */
struct macro *lastresmac  = (struct macro *)&firstmacro;   /* 14677 dc.l firstmacro */
struct type  *lastrestype = (struct type *)&stringtype;    /* 14678 dc.l firsttype
                                                (the label sits on stringtype) */
WORD  rescnt = 0;                       /* 14679 # resident */
/* 14680 reschg: local to TED's compopts */
WORD  linedone = 0;                     /* 14682 */
ULONG dirpcat = 0;                      /* 14683 */
WORD  diropt = 0;                       /* 14684 */
ULONG dira4 = 0, dira5 = 0, dira6 = 0;  /* 14685 */
ULONG dirstack = 0;                     /* 14688 */
/* 14689 comdata: the editor's services (b2host.h) */

/* 14693 convtable / 14704 operators: chunk 06 (eval.c).
   14831 modetable: chunk 02 (compile.c). */

/* --- built-in types (14833-14860) ---------------------------------
   node: next.l, code.l, size.w, len.b (=11+namelen+1), name\0 */
struct type *alltypes = &bytetype;      /* 14833 */
struct type bytetype    = {&wordtype,    {1}, 1, 13, "b"};  /* 14835 */
struct type wordtype    = {&longtype,    {2}, 2, 13, "w"};  /* 14838 */
struct type longtype    = {&quicktype,   {3}, 4, 13, "l"};  /* 14841 */
struct type quicktype   = {&floattype,   {4}, 4, 13, "q"};  /* 14844 */
struct type floattype   = {&addresstype, {5}, 4, 13, "f"};  /* 14847 */
struct type addresstype = {&stringtype,  {6}, 4, 13, "a"};  /* 14850 */
/* 14853 firsttype: label on stringtype -> #define firsttype (stringtype.next) */
struct type stringtype  = {NULL,         {7}, 4, 13, "s"};  /* 14854 */
struct type dummytype   = {NULL,         {0}, 0, 1};        /* 14858 */

/* Fixed (#342): set by doincdir, cleared at the start of every pass
   (setcvars) - in the original never cleared, the IncDir of one compile
   stayed for the following ones of the same session. */
char  incdir[96];                       /* 14862 */
WORD  dirmode = 0;                      /* 14865 direct mode flag */
/* 14866 int: IntuitionBase, defined in main.c */
/* 14867 maxat: local to TED's compopts */
ULONG maxsat = 0;                       /* 14868 data1 info pos */
WORD  nummaxs = 0;                      /* 14869 number of maximums in libs */
WORD  maxsused = 0;                     /* 14871 maximums used in prog */
/* below are defaults to be saved with source */
WORD  dark = 0;                         /* 14875 dark compile? */
WORD  qlab = 0;                         /* 14876 quick lab allocate */
struct type *defaulttype = &quicktype;  /* 14877 */
/* end of defaults */

WORD  anyerrs = -1;                     /* 14882 Any Errors in compile ? */
WORD  makeexec = 0;                     /* 14883 make an executable file! */
ULONG noinits = 0;                      /* 14884 flag for if we have any init routines! 6.l=no! */
ULONG letstart = 0;                     /* 14886 */
WORD  nomemleft = 0;                    /* 14887 */
char  lastbiglab[128];                  /* 14888 */
ULONG locdatast = 0;                    /* 14890 */
struct addrnode *firstpend = NULL;      /* 14891 */
/* one pass compiler stuff! */
ULONG data2at = 0;                      /* 14895 */
ULONG data2 = 0;                        /* 14896 */
ULONG data1at = 0;                      /* 14897 */
ULONG data1 = 0;                        /* 14898 pc for initialized data! */
ULONG pcat = 0;                         /* 14899 */
ULONG pc = 0;                           /* 14900 */
ULONG libat = 0;                        /* 14901 */
ULONG lib = 0;                          /* 14902 */
ULONG allat = 0;                        /* 14903 highest allocmemd location for code */
struct asment dummyasm;                 /* 14905 dc 0,0,0,0,0 / dc.l 0 / dc 0 */
/* data for assembler */
/* 14911 buff1, 14912 buff2: locals of asmit */
WORD  constmode = 0;                    /* 14913 0 for norm, <>0 for assembler */
WORD  asmtype = 0;                      /* 14914 0=contains no prog reference */
UWORD extrawords[2] = {0, 0};           /* 14915 extraword, extraword2 */
/* 14917 asmsize: local of asmit, a parameter of doea/makemode */
UBYTE *asmbuff = NULL;                  /* 14918 */
WORD  asmlen = 0;                       /* 14919 first (src) text len */
WORD  asmlen2 = 0;                      /* 14920 second (dest) */
struct asmnode *firstasm = NULL;        /* 14921 linked list of expressions to resolve */

WORD  macnum = 0;                       /* 14924 */
UBYTE *nextinc0 = NULL;                 /* 14925 address of next 0 in include file */
ULONG titleat = 0;                      /* 14926 */
WORD  titleadd[5];                      /* 14927 5 adds for compile streaks */
WORD  connest = 0;                      /* 14928 conditional nest level */
struct constant *firstconst = NULL;     /* 14929 first constant (#a) */
WORD  numarg = 0;                       /* 14930 number of macro arguements */
UBYTE *myoline = NULL;                  /* 14931 macro done yet? */
UBYTE *myline = NULL;                   /* 14932 memory to create line in */
UBYTE *mylinef = NULL;                  /* 14934 */
ULONG myolinesize = 0;                  /* bytes allocated at myoline (#1203) */
ULONG mylinesize = 0;                   /* bytes allocated at myline (#1203) */
WORD  concomstack[32];                  /* 14935 32 deep conditional compilation */
WORD  *concomsp = concomstack;          /* 14936 stack pointer */
WORD  oldqflag = 0;                     /* 14937 */
ULONG lastconloc = 0;                   /* 14939 */
WORD  lastconop = 0;                    /* 14940 */
struct fornode *firstfor = NULL;        /* 14941 */
WORD  pushflag = 0;                     /* 14942 */
WORD  sbgot = 0;                        /* 14943 flag for string got 2 */
WORD  usertype = 0;                     /* 14944 */
WORD  userp = 0;                        /* 14945 */
struct libsnode *libslist = NULL;       /* 14948 */
WORD  stackuse = 0;                     /* 14949 stack used when gathering lib parameters */
WORD  numreps = 0;                      /* 14950 repeats in a repeatable parameter list */
UBYTE *locloc = NULL;                   /* 14952 */
WORD  locchar = 0;                      /* 14953 */
ULONG stbuff[8];                        /* 14954 string varoffs */
WORD  commode = 0;                      /* 14955 in comma mode... */
ULONG lastoffset = 0;                   /* 14956 last offset in calcvar! */
WORD  linenumat = -1;                   /* 14957 line being processed */
WORD  menuret = -1;                     /* 14958 menu return code */
WORD  optresoff = 0;                    /* 14959 opt reset offset */
FAR_BSS UBYTE varcode[vcodelen];        /* 14960 code used to generate last var access */
FAR_BSS UBYTE varcode2[vcodelen];       /* 14962 above for let..... */
WORD  varcodelen = 0;                   /* 14963 and length */
WORD  varcodelen2 = 0;                  /* 14964 */
WORD  oldvcodelen = 0;                  /* 14965 old varcodelen */
ULONG procjmppc = 0;                    /* 14967 pc of jmp of proc */
struct blitzlib *memlib = NULL;         /* 14968 address of memory library */
WORD  memlibstat = 0;                   /* 14969 status of memory library during procs */
WORD  tempvmode = 0;                    /* 14971 */
WORD  tempvmode2 = 0;                   /* 14972 */
WORD  varmode = 0;                      /* 14973 0=a5 is pointer to globals else locals */
struct proc *thisproc = NULL;           /* 14975 this procedure being 'done' */
struct proc *firstproc = NULL;          /* 14976 */
WORD  procmode = 0;                     /* 14977 1 if statement, 2 if function, 0 if norm! */
WORD  comflag = 0;                      /* 14979 0 if no compile */
ULONG passstack = 0;                    /* 14980 */
ULONG zero = 0;                         /* 14981 ZERO! */
WORD  numincs = 0;                      /* 14982 number of included files, 0=main RAM code */
struct xinclude *firstxinc = NULL;      /* 14984 first exclusive include. */
struct include *firstinc = NULL;        /* 14985 first include */
WORD  lasta6qf[2] = {-1, 0};            /* 14986 lasta6 dc -1 / quoteflag dc 0 */
UBYTE *macrobuff = NULL;                /* 14988 pointer to macro collection buffer */
UBYTE *macrobufff = NULL;               /* 14989 end of above */
ULONG macrobuffsize = 0;                /* bytes allocated at macrobuff (#336) */
struct macro *firstmacro = NULL;        /* 14990 linked list of macro's */
ULONG endop = 0;                        /* 14991 end of program pc - before finishups! */
struct label *firstlabel = NULL;        /* 14992 label list */
ULONG lasttoken = 0;                    /* 14993 */
WORD  numstatic = 0;                    /* 14994 number of static structs */
ULONG staticdata = 0;                   /* 14995 data1 val for statics */
struct blitzlib *firstlib = NULL;       /* 14996 first lib struct */
WORD  sbasegot = 0;                     /* 14997 string base got? */
ULONG litdata1 = 0;                     /* 14998 */
/* Optimization stuff */
ULONG objlen = 0;                       /* 15002 */
/* 15003 numoffs, 15004 firstoff: amigados type reloc offsets (data.h) */
struct offlist reloffs = { NULL, 0 };
UWORD flagmask = 0;                     /* 15006 mask for flag of variable when searching */
WORD  added = 0;                        /* 15008 flag for seeing if variable was added! */
WORD  nonew = 0;                        /* 15009 1 to inhibit new variable creation */
/* 15010 temp1, 15011 temp2: scratch, locals of their users in C */
/* 15012 cnop 0,4 / namebuff 128 / namebuff2 128 / 8 for fileinfoblock */
FAR_BSS UBYTE namebuff[264] __attribute__((aligned(4)));
UBYTE optstuff[64];                     /* 15016 temp opt make buffer */

/* ===================================================================
 * Requester data (typereq, calcreq).  Generated 1:1 from the asm data:
 * xxxboN/xxxlaN Border pairs + XY lists, xxxinN IntuiTexts, xxxgaN
 * Gadgets (Flags $80 SELECTED, $100 DISABLED; Activation 4 = ENDGADGET:
 * the editor's getinput closes the requester), xxxsgN StringInfos.
 * =================================================================== */

/* forward declarations */
struct Requester typereq;
static struct Border typereqbo1;
static WORD typereqla1[6];
static struct Border typereqla2;
static WORD typereqla3[6];
static struct Border typereqbo2;
static WORD typereqla4[6];
static struct Border typereqla5;
static WORD typereqla6[6];
static struct Border typereqbo3;
static WORD typereqla7[6];
static struct Border typereqla8;
static WORD typereqla9[6];
static struct Border typereqbo4;
static WORD typereqla10[6];
static struct Border typereqla11;
static WORD typereqla12[6];
static struct Border typereqbo5;
static WORD typereqla13[6];
static struct Border typereqla14;
static WORD typereqla15[6];
static struct Border typereqbo6;
static WORD typereqla18[6];
static struct Border typereqla19;
static WORD typereqla20[6];
static struct Border typereqbo7;
static WORD typereqla22[6];
static struct Border typereqla23;
static WORD typereqla24[6];
static struct Border typereqbo8;
static WORD typereqla26[6];
static struct Border typereqla27;
static WORD typereqla28[6];
static struct IntuiText typereqin1;
static UBYTE typereqla16[22];
static struct IntuiText typereqin2;
static UBYTE typereqla25[6];
static struct IntuiText typereqin3;
static UBYTE typereqla29[11];
static struct IntuiText typereqin4;
static UBYTE typereqla30[28];
static struct IntuiText typereqin5;
static UBYTE typereqla31[28];
static struct IntuiText typereqin6;
static UBYTE typereqla32[28];
static struct IntuiText typereqin7;
static UBYTE typereqla33[28];
static struct IntuiText typereqin8;
static UBYTE typereqla34[28];
static struct IntuiText typereqin9;
static UBYTE typereqla35[28];
static struct IntuiText typereqin10;
static UBYTE typereqla36[28];
static struct IntuiText typereqin11;
static UBYTE typereqla37[28];
static struct IntuiText typereqin12;
static UBYTE typereqla38[28];
static struct IntuiText typereqin13;
static UBYTE typereqla39[28];
static struct IntuiText typereqin14;
static UBYTE typereqla40[28];
static struct IntuiText typereqin15;
static UBYTE typereqla41[28];
static struct Gadget typereqga1;
static struct Image typereqla17;
static struct PropInfo typereqvp1;
static struct Gadget typereqga2;
static struct StringInfo typereqsg1;
static UBYTE typereqla21[32];
static struct Gadget typereqga3;
static struct Gadget typereqga4;
static struct Gadget typereqga5;
static struct Gadget typereqga6;
static struct Gadget typereqga7;
static struct Gadget typereqga8;
static struct Gadget typereqga9;
static struct Gadget typereqga10;
static struct Gadget typereqga11;
static struct Gadget typereqga12;
static struct Gadget typereqga13;
static struct Gadget typereqga14;
static struct Gadget typereqga15;
static struct Gadget typereqga16;
struct Requester calcreq;
static struct Border calcreqbo1;
static WORD calcreqla1[6];
static struct Border calcreqla2;
static WORD calcreqla3[6];
static struct Border calcreqbo2;
static WORD calcreqla4[6];
static struct Border calcreqla5;
static WORD calcreqla6[6];
static struct Border calcreqbo3;
static WORD calcreqla7[6];
static struct Border calcreqla8;
static WORD calcreqla9[6];
static struct Border calcreqbo4;
static WORD calcreqla10[6];
static struct Border calcreqla11;
static WORD calcreqla12[6];
static struct Border calcreqbo5;
static WORD calcreqla16[6];
static struct Border calcreqla17;
static WORD calcreqla18[6];
static struct Border calcreqbo6;
static WORD calcreqla20[6];
static struct Border calcreqla21;
static WORD calcreqla22[6];
static struct Border calcreqbo7;
static WORD calcreqla24[6];
static struct Border calcreqla25;
static WORD calcreqla26[6];
static struct Border calcreqbo8;
static WORD calcreqla28[6];
static struct Border calcreqla29;
static WORD calcreqla30[6];
static struct IntuiText calcreqin1;
static UBYTE calcreqla13[12];
static struct IntuiText calcreqin2;
static UBYTE calcreqla14[11];
static struct IntuiText calcreqin3;
static UBYTE calcreqla19[6];
static struct IntuiText calcreqin4;
static UBYTE calcreqla23[6];
static struct IntuiText calcreqin5;
static UBYTE calcreqla27[6];
static struct IntuiText calcreqin6;
static UBYTE calcreqla31[10];
static struct Gadget calcreqga1;
static struct StringInfo calcreqsg1;
static UBYTE calcreqla15[128];
static struct Gadget calcreqga2;
static struct Gadget calcreqga3;
static struct Gadget calcreqga4;
static struct Gadget calcreqga5;

struct Requester typereq = {NULL, 148, 2, 272, 172, 0, 0, (struct Gadget *)&typereqga1, (struct Border *)&typereqbo1, (struct IntuiText *)&typereqin1};
static struct Border typereqbo1 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla1, (struct Border *)&typereqla2};
static WORD typereqla1[6] = {239, 24, 16, 24, 16, 123};
static struct Border typereqla2 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla3, (struct Border *)&typereqbo2};
static WORD typereqla3[6] = {239, 25, 239, 123, 17, 123};
static struct Border typereqbo2 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla4, (struct Border *)&typereqla5};
static WORD typereqla4[6] = {263, 20, 8, 20, 8, 127};
static struct Border typereqla5 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla6, (struct Border *)&typereqbo3};
static WORD typereqla6[6] = {263, 21, 263, 127, 9, 127};
static struct Border typereqbo3 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla7, (struct Border *)&typereqla8};
static WORD typereqla7[6] = {263, 132, 8, 132, 8, 151};
static struct Border typereqla8 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla9, (struct Border *)&typereqbo4};
static WORD typereqla9[6] = {263, 133, 263, 151, 9, 151};
static struct Border typereqbo4 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla10, (struct Border *)&typereqla11};
static WORD typereqla10[6] = {255, 136, 72, 136, 72, 147};
static struct Border typereqla11 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla12, (struct Border *)&typereqbo5};
static WORD typereqla12[6] = {255, 137, 255, 147, 73, 147};
static struct Border typereqbo5 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla13, (struct Border *)&typereqla14};
static WORD typereqla13[6] = {271, 0, 0, 0, 0, 171};
static struct Border typereqla14 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla15, (struct Border *)&typereqbo6};
static WORD typereqla15[6] = {271, 1, 271, 171, 1, 171};
static struct Border typereqbo6 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla18, (struct Border *)&typereqla19};
static WORD typereqla18[6] = {259, 26, 244, 26, 244, 121};
static struct Border typereqla19 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla20, NULL};
static WORD typereqla20[6] = {259, 27, 259, 121, 245, 121};
static struct Border typereqbo7 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla22, (struct Border *)&typereqla23};
static WORD typereqla22[6] = {47, 0, 0, 0, 0, 11};
static struct Border typereqla23 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla24, NULL};
static WORD typereqla24[6] = {47, 1, 47, 11, 1, 11};
static struct Border typereqbo8 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla26, (struct Border *)&typereqla27};
static WORD typereqla26[6] = {87, 0, 0, 0, 0, 11};
static struct Border typereqla27 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla28, NULL};
static WORD typereqla28[6] = {87, 1, 87, 11, 1, 11};
static struct IntuiText typereqin1 = {1, 0, 1, 12, 6, NULL, (UBYTE *)typereqla16, NULL};
static UBYTE typereqla16[22] = "View Type Information";
static struct IntuiText typereqin2 = {1, 0, 1, 4, 2, NULL, (UBYTE *)typereqla25, NULL};
static UBYTE typereqla25[6] = "TYPE:";
static struct IntuiText typereqin3 = {1, 0, 1, 4, 2, NULL, (UBYTE *)typereqla29, NULL};
static UBYTE typereqla29[11] = " FAREWELL ";
static struct IntuiText typereqin4 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla30, NULL};
static UBYTE typereqla30[28] = "                           ";
static struct IntuiText typereqin5 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla31, NULL};
static UBYTE typereqla31[28] = "                           ";
static struct IntuiText typereqin6 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla32, NULL};
static UBYTE typereqla32[28] = "                           ";
static struct IntuiText typereqin7 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla33, NULL};
static UBYTE typereqla33[28] = "                           ";
static struct IntuiText typereqin8 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla34, NULL};
static UBYTE typereqla34[28] = "                           ";
static struct IntuiText typereqin9 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla35, NULL};
static UBYTE typereqla35[28] = "                           ";
static struct IntuiText typereqin10 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla36, NULL};
static UBYTE typereqla36[28] = "                           ";
static struct IntuiText typereqin11 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla37, NULL};
static UBYTE typereqla37[28] = "                           ";
static struct IntuiText typereqin12 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla38, NULL};
static UBYTE typereqla38[28] = "                           ";
static struct IntuiText typereqin13 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla39, NULL};
static UBYTE typereqla39[28] = "                           ";
static struct IntuiText typereqin14 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla40, NULL};
static UBYTE typereqla40[28] = "                           ";
static struct IntuiText typereqin15 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla41, NULL};
static UBYTE typereqla41[28] = "                           ";
static struct Gadget typereqga1 = {(struct Gadget *)&typereqga2, 247, 28, 10, 92, 0, 3, 3, (APTR)&typereqla17, NULL, NULL, 0, (APTR)&typereqvp1, 1, NULL};
static struct Image typereqla17 = {0};
static struct PropInfo typereqvp1 = {13, (UWORD)-1, 0, (UWORD)-1, 32768, 0, 0, 0, 0, 0, 0};
static struct Gadget typereqga2 = {(struct Gadget *)&typereqga3, 76, 138, 176, 8, 0, 1, 4, NULL, NULL, NULL, 0, (APTR)&typereqsg1, 2, NULL};
static struct StringInfo typereqsg1 = {(UBYTE *)typereqla21, (UBYTE *)b2undobuffer, 0, 32, 0, 0, 0, 0, 0, 0, NULL, 0, NULL};
static UBYTE typereqla21[32] = "";
static struct Gadget typereqga3 = {(struct Gadget *)&typereqga4, 16, 136, 48, 12, 0, 1, 1, (APTR)&typereqbo7, NULL, (struct IntuiText *)&typereqin2, 0, NULL, 3, NULL};
static struct Gadget typereqga4 = {(struct Gadget *)&typereqga5, 96, 156, 88, 12, 0, 5, 1, (APTR)&typereqbo8, NULL, (struct IntuiText *)&typereqin3, 0, NULL, 4, NULL};
static struct Gadget typereqga5 = {(struct Gadget *)&typereqga6, 20, 26, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin4, 0, NULL, 5, NULL};
static struct Gadget typereqga6 = {(struct Gadget *)&typereqga7, 20, 34, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin5, 0, NULL, 6, NULL};
static struct Gadget typereqga7 = {(struct Gadget *)&typereqga8, 20, 42, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin6, 0, NULL, 7, NULL};
static struct Gadget typereqga8 = {(struct Gadget *)&typereqga9, 20, 50, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin7, 0, NULL, 8, NULL};
static struct Gadget typereqga9 = {(struct Gadget *)&typereqga10, 20, 58, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin8, 0, NULL, 9, NULL};
static struct Gadget typereqga10 = {(struct Gadget *)&typereqga11, 20, 66, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin9, 0, NULL, 10, NULL};
static struct Gadget typereqga11 = {(struct Gadget *)&typereqga12, 20, 74, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin10, 0, NULL, 11, NULL};
static struct Gadget typereqga12 = {(struct Gadget *)&typereqga13, 20, 82, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin11, 0, NULL, 12, NULL};
static struct Gadget typereqga13 = {(struct Gadget *)&typereqga14, 20, 90, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin12, 0, NULL, 13, NULL};
static struct Gadget typereqga14 = {(struct Gadget *)&typereqga15, 20, 98, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin13, 0, NULL, 14, NULL};
static struct Gadget typereqga15 = {(struct Gadget *)&typereqga16, 20, 106, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin14, 0, NULL, 15, NULL};
static struct Gadget typereqga16 = {NULL, 20, 114, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin15, 0, NULL, 16, NULL};
struct Requester calcreq = {NULL, 100, 34, 376, 84, 0, 0, (struct Gadget *)&calcreqga1, (struct Border *)&calcreqbo1, (struct IntuiText *)&calcreqin1};
static struct Border calcreqbo1 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla1, (struct Border *)&calcreqla2};
static WORD calcreqla1[6] = {351, 28, 120, 28, 120, 39};
static struct Border calcreqla2 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla3, (struct Border *)&calcreqbo2};
static WORD calcreqla3[6] = {351, 29, 351, 39, 121, 39};
static struct Border calcreqbo2 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla4, (struct Border *)&calcreqla5};
static WORD calcreqla4[6] = {359, 24, 16, 24, 16, 43};
static struct Border calcreqla5 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla6, (struct Border *)&calcreqbo3};
static WORD calcreqla6[6] = {359, 25, 359, 43, 17, 43};
static struct Border calcreqbo3 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla7, (struct Border *)&calcreqla8};
static WORD calcreqla7[6] = {367, 20, 8, 20, 8, 63};
static struct Border calcreqla8 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla9, (struct Border *)&calcreqbo4};
static WORD calcreqla9[6] = {367, 21, 367, 63, 9, 63};
static struct Border calcreqbo4 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla10, (struct Border *)&calcreqla11};
static WORD calcreqla10[6] = {375, 0, 0, 0, 0, 83};
static struct Border calcreqla11 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla12, NULL};
static WORD calcreqla12[6] = {375, 1, 375, 83, 1, 83};
static struct Border calcreqbo5 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla16, (struct Border *)&calcreqla17};
static WORD calcreqla16[6] = {47, 0, 0, 0, 0, 11};
static struct Border calcreqla17 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla18, NULL};
static WORD calcreqla18[6] = {47, 1, 47, 11, 1, 11};
static struct Border calcreqbo6 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla20, (struct Border *)&calcreqla21};
static WORD calcreqla20[6] = {47, 0, 0, 0, 0, 11};
static struct Border calcreqla21 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla22, NULL};
static WORD calcreqla22[6] = {47, 1, 47, 11, 1, 11};
static struct Border calcreqbo7 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla24, (struct Border *)&calcreqla25};
static WORD calcreqla24[6] = {47, 0, 0, 0, 0, 11};
static struct Border calcreqla25 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla26, NULL};
static WORD calcreqla26[6] = {47, 1, 47, 11, 1, 11};
static struct Border calcreqbo8 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla28, (struct Border *)&calcreqla29};
static WORD calcreqla28[6] = {79, 0, 0, 0, 0, 11};
static struct Border calcreqla29 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla30, NULL};
static WORD calcreqla30[6] = {79, 1, 79, 11, 1, 11};
static struct IntuiText calcreqin1 = {1, 0, 1, 28, 30, NULL, (UBYTE *)calcreqla13, (struct IntuiText *)&calcreqin2};
static UBYTE calcreqla13[12] = "EXPRESSION:";
static struct IntuiText calcreqin2 = {1, 0, 1, 12, 6, NULL, (UBYTE *)calcreqla14, NULL};
static UBYTE calcreqla14[11] = "Calculator";
static struct IntuiText calcreqin3 = {1, 0, 1, 4, 2, NULL, (UBYTE *)calcreqla19, NULL};
static UBYTE calcreqla19[6] = " DEC ";
static struct IntuiText calcreqin4 = {1, 0, 1, 4, 2, NULL, (UBYTE *)calcreqla23, NULL};
static UBYTE calcreqla23[6] = " BIN ";
static struct IntuiText calcreqin5 = {1, 0, 1, 4, 2, NULL, (UBYTE *)calcreqla27, NULL};
static UBYTE calcreqla27[6] = " HEX ";
static struct IntuiText calcreqin6 = {1, 0, 1, 4, 2, NULL, (UBYTE *)calcreqla31, NULL};
static UBYTE calcreqla31[10] = " BYE BYE ";
static struct Gadget calcreqga1 = {(struct Gadget *)&calcreqga2, 124, 30, 224, 8, 0, 1, 0x1004, NULL, NULL, NULL, 0, (APTR)&calcreqsg1, 1, NULL};
static struct StringInfo calcreqsg1 = {(UBYTE *)calcreqla15, (UBYTE *)b2undobuffer, 0, 128, 0, 0, 0, 0, 0, 0, NULL, 0, NULL};
static UBYTE calcreqla15[128] = "";
static struct Gadget calcreqga2 = {(struct Gadget *)&calcreqga3, 16, 48, 48, 12, 128, 257, 1, (APTR)&calcreqbo5, NULL, (struct IntuiText *)&calcreqin3, 0, NULL, 2, NULL};
static struct Gadget calcreqga3 = {(struct Gadget *)&calcreqga4, 312, 48, 48, 12, 0, 257, 1, (APTR)&calcreqbo6, NULL, (struct IntuiText *)&calcreqin4, 0, NULL, 3, NULL};
static struct Gadget calcreqga4 = {(struct Gadget *)&calcreqga5, 168, 48, 48, 12, 0, 257, 1, (APTR)&calcreqbo7, NULL, (struct IntuiText *)&calcreqin5, 0, NULL, 4, NULL};
static struct Gadget calcreqga5 = {NULL, 152, 68, 80, 12, 0, 5, 1, (APTR)&calcreqbo8, NULL, (struct IntuiText *)&calcreqin6, 0, NULL, 5, NULL};

/* ===================================================================
 * Type information requester (blitz2.s 15018-15286)
 * =================================================================== */

/* the 12 list lines (asm: typereqla30 + n*(typereqla31-typereqla30)) */
static UBYTE *const typelines[12] = {
    typereqla30, typereqla31, typereqla32, typereqla33, typereqla34, typereqla35,
    typereqla36, typereqla37, typereqla38, typereqla39, typereqla40, typereqla41,
};

/* blitz2.s:15018 zerotypes */
void zerotypes(void)
{
    int i;
    for (i = 0; i < 12; i++)
        memset(typelines[i], ' ', 27);
}

/* State of one type requester session, on menu6's stack and handed down.
   DIFF: the asm keeps it in globals (typeat 15028, maxtypes 15029, f1
   15054, f2 15055, f3 15056); nothing of it outlives menu6. */
struct typelist {
    WORD at;                            /* typeat: first item shown */
    WORD max;                           /* maxtypes: number of items */
    struct node *list;                  /* f1: first item (showlist) */
    WORD fields;                        /* f2: != 0 field list */
    WORD nameoff;                       /* f3: offset of the name */
};

static void showlist2(struct typelist *tl, struct node *item, WORD fields,
                      WORD nameoff);
static void reflist(void);

/* blitz2.s:15031 makebody - prop body: full if <=12 items, else 12/maxtypes */
static void makebody(const struct typelist *tl)
{
    UWORD body = 0xffff;                /* full bodied */
    if ((UWORD)tl->max > 12)
        body = (UWORD)((12UL << 16) / (UWORD)tl->max); /* divu */
    typereqvp1.VertBody = body;
    typereqvp1.VertPot = 0;
}

/* blitz2.s:15043 countlist */
static void countlist(struct typelist *tl, struct node *list)
{
    WORD count = 0;
    tl->at = 0;
    while (list) {
        count++;
        list = list->next;
    }
    tl->max = count;
}

/* blitz2.s:15059 showlist3 */
static void showlist3(struct typelist *tl)
{
    showlist2(tl, tl->list, tl->fields, tl->nameoff);
}

/* blitz2.s:15064 showlist */
static void showlist(struct typelist *tl, struct node *list, WORD fields,
                     WORD nameoff)
{
    tl->list = list;
    tl->fields = fields;
    tl->nameoff = nameoff;
    showlist2(tl, list, fields, nameoff);   /* falls through into showlist2 */
}

/* blitz2.s:15067 showlist2 - item (a2) = first item, fields (d2) = offset
   for .offset (0 for none) - i.e. field list mode, nameoff (d3) = offset
   for chars; tl->at = pos, tl->max = max */
static void showlist2(struct typelist *tl, struct node *item, WORD fields,
                      WORD nameoff)
{
    WORD skip, pos, rows;
    UBYTE *src, *dst, *end;
    UBYTE dims[8];                      /* asm: fuckoff 15057 */
    int line = 0;

    zerotypes();
    if ((UWORD)tl->at >= (UWORD)tl->max)
        return;
    for (skip = tl->at - 1; skip >= 0; skip--)  /* skip typeat items */
        item = item->next;

    pos = tl->at;
    for (rows = 11; rows >= 0; rows--) {
        struct var *fld = (struct var *)item;   /* field mode only */
        UBYTE c;

        src = (UBYTE *)item + nameoff;
        dst = typelines[line];              /* start */
        end = dst + 27;                     /* end */
        if (fields && (fld->flags & 1)) {
            c = '*';
            if (fld->flags & 4)
                c = '@';
            *dst++ = c;
        }
        for (;;) {                          /* .ok2 */
            c = *src++;
            *dst++ = c;
            if (c)  {                       /* .hello */
                if (dst < end)
                    continue;
                goto next;
            }
            break;
        }
        *--dst = ' ';
        if (!fields)
            goto next;                      /* no offset */
        *dst++ = '.';
        src = (UBYTE *)fld->type->name;     /* type stuff */
        for (;;) {                          /* .ok3 */
            if (dst >= end)
                goto next;
            c = *src++;
            *dst++ = c;
            if (!c)
                break;
        }
        *--dst = ' ';
        if (!(fld->flags & 2))
            goto next;
        *dst++ = '[';
        makelong(dims, (UWORD)fld->ndims);
        src = dims;
        for (;;) {                          /* .penis */
            if (dst >= end)
                goto next;
            c = *src++;
            *dst++ = c;
            if (!c)
                break;
        }
        *--dst = ']';
next:
        pos++;
        if ((UWORD)pos >= (UWORD)tl->max)
            return;
        line++;
        item = item->next;
    }
}

/* blitz2.s:15140 typeshow - list position from the prop gadget */
static void typeshow(struct typelist *tl)
{
    WORD oldat = tl->at;
    WORD range = tl->max - 11;

    if (range >= 0)
        tl->at = (WORD)(((ULONG)(UWORD)range * typereqvp1.VertPot) >> 16); /* mulu/swap */
    if (tl->at == oldat)
        return;
    showlist3(tl);
    reflist();                          /* falls through into reflist */
}

/* blitz2.s:15152 reflist */
static void reflist(void)
{
    ed_refgads(&typereqga5, 12);
}

/* blitz2.s:15158 allofem */
static void allofem(struct typelist *tl)
{
    struct node *types = (struct node *)firsttype;
    countlist(tl, types);
    makebody(tl);
    showlist(tl, types, 0, 11);
}

/* beep: DisplayBeep on the editor screen (comdata+40) */
static void typebeep(void)
{
    DisplayBeep(ed_screen());
}

/* blitz2.s:15165 menu6 - Flashy Type Information.... */
void menu6(void)
{
    struct typelist tl;
    WORD gadget, idx;
    struct type *type;

    allofem(&tl);
    if (!ed_openreq(&typereq))  /* fixed (#1008): could not, TED's alert */
        return;
    for (;;) {                                          /* .loop */
        ed_actgad(&typereqga2);
        if (!ed_getinput(&gadget))
            continue;
        if (gadget == 1) {
            /* prop gadget: poll and follow the knob until GADGETUP */
            for (;;) {                                  /* .vloop */
                LONG input = ed_getinput2(&gadget);
                if (input != 0 && (WORD)input == -1 && gadget == 1)
                    break;
                typeshow(&tl);                          /* .vdo */
            }
            typeshow(&tl);                              /* .vdone */
            continue;
        }
        if (gadget == 2) {
            /* name typed into TYPE: string gadget */
            UBYTE *src = typereqla21, *dst = namebuff;
            UWORD len;
            if (!*src) {
                allofem(&tl);
                goto reflist_;
            }
            len = (UWORD)-1;
            do {
                len++;
            } while ((*dst++ = *src++));
            type = findtype((struct node *)&firsttype, len, NULL);
            if (type)
                goto all;
            typebeep();
            continue;
        }
        if (gadget == 3) {
            typereqla21[0] = 0;
            allofem(&tl);
            goto reflist_;
        }
        if (gadget == 4)
            return;                                     /* FAREWELL */
        idx = gadget - 5;
        if (idx < 0 || (UWORD)idx >= 12)
            continue;
        /* idx = 0 to 11 */
        idx += tl.at;
        if ((UWORD)idx >= (UWORD)tl.max)
            continue;
        /* idx selected */
        if (tl.fields == 0) {
            /* goto type */
            type = firsttype;
            for (idx--; idx >= 0; idx--)
                type = type->next;
        } else {
            /* .intype: field -> its type */
            struct node *n = tl.list;
            for (idx--; idx >= 0; idx--)
                n = n->next;
            type = ((struct var *)n)->type;
            if (type->u.code < 256) {
                typebeep();
                continue;
            }
        }
        typename(type->name);                           /* .gotit */
all:
        {
            struct node *fl = (struct node *)type->u.fields;
            countlist(&tl, fl);
            makebody(&tl);
            showlist(&tl, fl, -1, 15);
        }
reflist_:
        reflist();
        ed_refgads(&typereqga1, 2);
    }
}

/* blitz2.s:15281 typename - copy into the TYPE: string buffer.
   A 31 char name ends at buffer byte 31, which stays 0 (MaxChars 32). */
void typename(const char *name)
{
    UBYTE *dst = typereqla21;
    do {
        if (!(*dst++ = *name++))
            break;
    } while (dst < typereqla21 + 31);
}

/* ===================================================================
 * .xtra / options (blitz2.s 15290-15731)
 * =================================================================== */

FAR_BSS struct b2options b2opts;        /* the options (b2api.h) */
/* the fixed part of an .xtra (optsitems and the CLI argument) */
OFFS(b2options, bufsize, 30);
OFFS(b2options, residents, 54);
OFFS(b2options, exepath, 598);
OFFS(b2options, cliarg, 982);
SIZE(b2options, 1110);

/* the options of the start: the gadgets' Flags and LongInts in
   options.src and options2.src.new; the warnings on, as the Flags (128)
   of the original's optreq2ga5 they are stored in place of */
void optsdefault(void)
{
    struct b2options *o = &b2opts;

    memset(o, 0, sizeof *o);
    o->icon = B2OPT_ON;
    o->runerrors = B2OPT_ON;
    o->debugger = B2OPT_ON;
    o->longarrays = B2OPT_ON;
    o->expandmacros = B2OPT_ON;
    o->autorun = B2OPT_ON;
    o->intcheck = B2OPT_ON;
    o->warnings = WARNOPT_ON;
    o->oldintcheck = B2OPT_ON;
    o->oldovfcheck = B2OPT_ON;
    o->bufsize[B2BUF_OBJECT] = 16384;
    o->bufsize[B2BUF_LIBS] = 32768;
    o->bufsize[B2BUF_SYSTEM] = 4096;
    o->bufsize[B2BUF_DATA] = 4096;
    o->bufsize[B2BUF_MACRO] = 8192;
    o->bufsize[B2BUF_STRING] = 10240;
}

/* 15290 optspnts, the options involved in source dependant stuff: the
   items of struct b2options up to the CLI argument, each read and written
   by a call of its own ({byte size, number}) */
static const struct { UWORD size, count; } optsitems[] = {
    {1, 2},                             /* version, icon */
    {2, 14},                            /* the switch words */
    {4, B2BUF_COUNT},                   /* the buffer sizes */
    {sizeof b2opts.residents, 1},       /* Resident Buffer... */
    {sizeof b2opts.exepath + sizeof b2opts.exename, 1}, /* Executable name! */
    {0, 0},                             /* all done... */
};

/* blitz2.s:15345 loadxtra - editor callback: fh the file (asm d7) */
B2STATUS b2_loadxtra(struct b2 *h, BPTR fh)
{
    UBYTE *item = (UBYTE *)&b2opts;
    int g, i;
    jmp_buf jb, *olderr;

    (void)h;
    freeres2();
    for (g = 0; optsitems[g].size; g++)
        for (i = 0; i < optsitems[g].count; i++, item += optsitems[g].size)
            if (Read(fh, item, optsitems[g].size) == 0)
                goto done2;             /* only 0 (EOF) stops, -1 goes on */

    if (!b2opts.version) {
        /* old .xtra layout */
        b2opts.autorun = B2OPT_ON;              /* auto run on */
        b2opts.intcheck = b2opts.oldintcheck;   /* interupt checking on */
        b2opts.asmcheck = 0;                    /* assembler checking off */
        b2opts.ovfcheck = b2opts.oldovfcheck;   /* overflow chex */
    } else {
        Read(fh, b2opts.cliarg, sizeof b2opts.cliarg);  /* load cli arg! */
    }

    /* .ver0: here, we load in current max settings. done last coz of
       unknown number of max's */
    olderr = errjmp;
    errjmp = &jb;
    ezerr = -1;                 /* not reset here: compile clears it */
    if (!setjmp(jb)) {
        for (;;) {                                      /* .dloop */
            struct blitzlib *l;
            ULONG entry;                                /* asm: temp1 */
            if (Read(fh, &entry, 4) == 0)
                break;
            l = findlibnoerr((UWORD)(entry >> 16));
            if (!l)
                break;
            LIBMAX_COUNT(l) = (WORD)entry;              /* temp1+2 */
        }
    }
    /* DIFF: asm left errstack/errcont pointing at .done2 */
    errjmp = olderr;
done2:
    /* load in residents */
    for (i = 0; i < MOSTRES; i++)
        resbuff[i].seg = 0;
    makeiallox();
    makemacbuff();                      /* fixed (#336; #1176: the notice) */
    loadres();
    return nomemstatus();               /* fixed (#369), D-040 */
}

/* blitz2.s:15412 savextra - editor callback: fh the file (asm d7) */
void b2_savextra(struct b2 *h, BPTR fh)
{
    struct blitzlib *l;
    UBYTE *item = (UBYTE *)&b2opts;
    int g, i;

    (void)h;
    b2opts.version = 1;                 /* .xtra version number... */
    for (g = 0; optsitems[g].size; g++)
        for (i = 0; i < optsitems[g].count; i++, item += optsitems[g].size)
            Write(fh, item, optsitems[g].size);
    /* write out cli arguement... */
    Write(fh, b2opts.cliarg, sizeof b2opts.cliarg);
    /* OK, now to write out max's: lib#.w, max.w */
    for (l = firstlib; l; l = l->next) {
        if (!LIBMAX_SHIFT(l))
            continue;
        Write(fh, &l->libnum, 2);
        Write(fh, &LIBMAX_COUNT(l), 2);
    }
}

const struct b2options *b2_options(struct b2 *h)
{
    (void)h;
    return &b2opts;
}

/* blitz2.s:15592 optsdone, without the gadgets that go on to menu0 and
   menu1 (TED's compopts) */
B2STATUS b2_setoptions(struct b2 *h, const struct b2options *opts, UWORD what)
{
    BPTR seg[MOSTRES];
    int i;

    (void)h;
    for (i = 0; i < MOSTRES; i++)
        seg[i] = b2opts.residents[i].seg;
    b2opts = *opts;
    for (i = 0; i < MOSTRES; i++)
        b2opts.residents[i].seg = seg[i];
    if (what & B2SET_BUFFERS) {
        makeiallox();
        makemacbuff();                  /* fixed (#336; #1176: the notice) */
    }
    if (what & B2SET_RESIDENTS)
        loadres();
    return nomemstatus();
}

WORD b2_libmaxs(struct b2 *h)
{
    (void)h;
    return nummaxs;
}

/* the n-th library with a maximum, NULL: none (blitz2.s:15713 maxit,
   .ugw of 15483 menu4c) */
static struct blitzlib *libmaxat(WORD n)
{
    struct blitzlib *l;

    for (l = firstlib; l; l = l->next)
        if (LIBMAX_SHIFT(l) && --n < 0)
            break;
    return l;
}

const char *b2_libmax(struct b2 *h, WORD n, UWORD *max)
{
    struct blitzlib *l = libmaxat(n);

    (void)h;
    if (!l)
        return NULL;
    *max = (UWORD)LIBMAX_COUNT(l);
    return (const char *)l + L_(LIBMAX_E(l) - 26);      /* token offset */
}

void b2_setlibmax(struct b2 *h, WORD n, UWORD max)
{
    struct blitzlib *l = libmaxat(n);

    (void)h;
    if (l)
        LIBMAX_COUNT(l) = (WORD)max;
}

/* ===================================================================
 * Calculator (blitz2.s 15737-15893)
 * =================================================================== */

/* 15737 calclibat: local to menu7 */

/* blitz2.s:15739 menu7 - calculator */
void menu7(void)
{
    static struct Gadget *const basegads[3] = {&calcreqga2, &calcreqga3, &calcreqga4};
    jmp_buf jb, *volatile olderr;
    WORD gadget;
    ULONG calclibat = libat;            /* 15737: libat before the expression */

    olderr = errjmp;
    errjmp = &jb;
    calcreqla15[0] = 0;
    if (!ed_openreq(&calcreq)) { /* fixed (#1008): could not, TED's alert */
        errjmp = olderr;
        return;
    }
    if (setjmp(jb)) {
        /* .calcerr (errcont, a7 = errstack) */
        libat = calclibat;
        calcreqla15[0] = 0;
        goto pc_;
    }
loopq:
    ed_refgads(&calcreqga2, 3);
    for (;;) {                                          /* .loop */
        while (!ed_actgad(&calcreqga1))
            ;
        if (!ed_getinput(&gadget))
            continue;
        if (gadget == 1) {
            /* calculate the expression */
            LONG value;
            ULONG v;
            UBYTE *dst;
            WORD bitcount, started;

            ed_tokone(calcreqla15);             /* tokenise line..... */
            setcvars();
            setsvars();
            connest = 0;                        /* no idea... */
            srcptr = calcreqla15;
            value = (LONG)evalconst2(NULL);     /* evaluate constant */
            dst = calcreqla15;
            v = (ULONG)value;
            if (value < 0) {
                *dst++ = '-';
                v = -v;     /* review: neg.l; unsigned so $80000000 stays defined */
            }
            if (calcreqga2.Flags == 128) {
                makelong(dst, v);               /* .dec: to long... */
            } else {
                started = 0;
                if (calcreqga3.Flags == 128) {
                    /* bin Print */
                    *dst++ = '%';
                    for (bitcount = 31; bitcount >= 0; bitcount--) {
                        ULONG bit = v & 0x80000000UL;
                        v <<= 1;
                        if (bit) {
                            *dst++ = '1';
                            started = -1;
                        } else if (started)
                            *dst++ = '0';
                    }
                } else {
                    /* .hex */
                    *dst++ = '$';
                    for (bitcount = 7; bitcount >= 0; bitcount--) {
                        UWORD digit = (UWORD)(v >> 28) + '0';
                        if (digit >= 58)
                            digit += 7;
                        if (digit != '0') {
                            *dst++ = (UBYTE)digit;
                            started = -1;
                        } else if (started)
                            *dst++ = (UBYTE)digit;
                        v <<= 4;
                    }
                }
                if (!started)                   /* .bdone */
                    *dst++ = '0';
                *dst = 0;                       /* .pc1 */
            }
            goto pc_;
        }
        if ((UWORD)gadget < 5) {
            /* new number base selected */
            WORD idx = gadget - 2, i;
            basegads[idx]->Flags = 0;
            for (i = 0; i < 3; i++)
                if (basegads[i]->Flags == 128) {
                    basegads[i]->Flags = 0;
                    break;
                }
            basegads[idx]->Flags = 128;
            goto loopq;
        }
        if (gadget == 5)
            break;                              /* BYE BYE */
        continue;
pc_:
        calcreqsg1.BufferPos = 0;
        calcreqsg1.DispPos = 0;
        ed_refgads(&calcreqga1, 1);
    }
    errjmp = olderr;    /* DIFF: asm left errstack/errcont set */
}
