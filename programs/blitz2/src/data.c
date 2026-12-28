/*
 * data.c - chunk 10 (blitz2.s 14656-16015): the `mydata` globals, the
 * built-in type nodes, the types as data (b2_firsttype), the options as
 * data with .xtra load/save (b2_loadxtra/b2_savextra) and the evaluation of
 * a constant expression (b2_eval).  The requesters of this range - types
 * (menu6), options (menu4), calculator (menu7), CLI argument (menu9) - are
 * TED's (programs/ted/src/compui/).  See notes/survey-10.md.
 */
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "blitz2.h"

/* ===================================================================
 * mydata (blitz2.s 14658-15016)
 * =================================================================== */

WORD  cfetchmode = 0;                   /* 14664 1=fetching a constant; intercept uselib! */
UWORD constlibs[numclibs] = {64935, 64735, 64835};  /* 14667 */
/* below is a PC for the constant evaluation routine */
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
/* 14689 comdata: the host's calls (b2host.h) */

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
/* 14866 int: not used */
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
struct ongo *firstongo;                 /* the On..Gotos of the pass (#1440) */
struct latemsg *firstlate;              /* messages for the end of the pass (#1440) */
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
 * The types as data (blitz2.s 15018-15286, menu6: the requester and its
 * list are TED's, programs/ted/src/compui/newtypes.c)
 * =================================================================== */

static BOOL typedata(const struct type *type, struct b2type *t)
{
    if (!type)
        return FALSE;
    t->node = type;
    t->name = type->name;
    t->newtype = TYPE_IS_NEWTYPE(type);
    return TRUE;
}

static BOOL fielddata(const struct var *v, struct b2field *f)
{
    if (!v)
        return FALSE;
    f->node = v;
    f->name = v->name;
    f->flags = v->flags & (B2FIELD_POINTER | B2FIELD_ARRAY | B2FIELD_AT);
    f->size = (UWORD)v->ndims;
    return typedata(v->type, &f->type);
}

BOOL b2_firsttype(struct b2 *h, struct b2type *t)
{
    (void)h;
    return typedata(firsttype, t);
}

BOOL b2_nexttype(struct b2 *h, struct b2type *t)
{
    (void)h;
    return typedata(((const struct type *)t->node)->next, t);
}

BOOL b2_findtype(struct b2 *h, const char *name, struct b2type *t)
{
    const struct type *type;

    (void)h;
    /* without namebuff (parse.c findtype): while a program runs its task may
       be compiling a line of direct mode */
    for (type = firsttype; type; type = type->next)
        if (!strcmp(type->name, name))
            break;
    return typedata(type, t);
}

BOOL b2_firstfield(struct b2 *h, const struct b2type *t, struct b2field *f)
{
    const struct type *type = t->node;

    (void)h;
    return TYPE_IS_NEWTYPE(type) && fielddata(type->u.fields, f);
}

BOOL b2_nextfield(struct b2 *h, struct b2field *f)
{
    (void)h;
    return fielddata(((const struct var *)f->node)->next, f);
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

    if (h->running)
        return B2_BUSY;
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
        /* Fixed (#1417): no CLI argument; blitz2.s keeps the one of the
           source loaded before */
        memset(b2opts.cliarg, 0, sizeof b2opts.cliarg);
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

    if (h->running)
        return B2_BUSY;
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

B2STATUS b2_setlibmax(struct b2 *h, WORD n, UWORD max)
{
    struct blitzlib *l = libmaxat(n);

    if (h->running)
        return B2_BUSY;
    if (l)
        LIBMAX_COUNT(l) = (WORD)max;
    return B2_OK;
}

/* ===================================================================
 * A constant expression (blitz2.s 15735-15893, menu7: the calculator
 * itself is TED's, programs/ted/src/compui/calc.c)
 * =================================================================== */

B2STATUS b2_eval(struct b2 *h, const UBYTE *line, LONG *value)
{
    jmp_buf jb, *olderr = errjmp;
    ULONG calclibat = libat;            /* 15737: libat before the expression */
    /* Fixed (#1420): whether there is a program to run (b2_program) stays as
       it is; blitz2.s leaves it cleared by setcvars or set by an error */
    WORD calcerrs = anyerrs;
    /* Fixed (#1435): and the place for the lines of direct mode behind the
       program (b2_directbegin); blitz2.s leaves pc at the program's start */
    ULONG calcpc = pc;

    if (h->running)
        return B2_BUSY;
    linenumat = -1;
    if (setjmp(jb)) {
        /* .calcerr (errcont, a7 = errstack) */
        errjmp = olderr;
        anyerrs = calcerrs;
        pc = calcpc;
        libat = calclibat;
        return nomemstatus() == B2_NOMEM ? B2_NOMEM : B2_ERROR;
    }
    errjmp = &jb;
    setcvars();
    setsvars();
    connest = 0;                        /* no idea... */
    srcptr = (UBYTE *)line;
    *value = (LONG)evalconst2(NULL);    /* evaluate constant */
    anyerrs = calcerrs;
    pc = calcpc;
    errjmp = olderr;    /* DIFF: asm left errstack/errcont set */
    return B2_OK;
}
