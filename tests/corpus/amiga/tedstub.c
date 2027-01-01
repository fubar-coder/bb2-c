/*
 * tedstub.c - headless TED for batch runs of a compiler (from bb2
 * compilerlauf/tedstub): the job logic, on one of the two bindings of the
 * edstub frame (shared/edstub/edstub.h):
 *
 *   tedstub      the comdata binding: an original compiler (blitz2 1.95,
 *                2.10) loads it as blitz2:ted and calls main with the
 *                name of a job list (`blitz2 JOBLIST`)
 *   tedstub-c    the direct binding: linked with the port's compiler
 *                library (b2api.h), started as `tedstub-c JOBLIST`
 *
 * The stub compiles every job in this one compiler session, like TED
 * loading files one after the other.
 *
 * Job list (the argument the compiler got), lines KEY=VALUE:
 *   log=PATH        log (tab separated lines, see below)
 *   defaults=PATH   the compiler's start options are saved there with
 *                   savextra before the first job and loaded for every job
 *                   without its own .xtra (no options of the previous job)
 *   runerr=off      in those defaults runtime error checking and the
 *                   debugger off (bytes 2-5 of the .xtra zeroed; a source
 *                   with its own .xtra keeps its options)
 *   overflow=on     in those defaults the option "overflow checking" on
 *                   (the word at byte 22 of the .xtra: $0080; blitz2
 *                   checks only with runtime error checking on)
 *   debuginfo=on    in those defaults the option "Create Debug Info for
 *                   executables" on (the word at byte 14 of the .xtra:
 *                   $0080; a source with its own .xtra keeps its options)
 *   strbuf=N        in those defaults the size of the string buffer N
 *                   bytes (bytes 50-53 of the .xtra; default 10240)
 *   macrobuf=N      in those defaults the size of the macro buffer N
 *                   bytes (bytes 46-49 of the .xtra; default 8192)
 *   objbuf=N        in those defaults the size of the object buffer N
 *                   bytes (bytes 30-33 of the .xtra; default 16384)
 *   libbuf=N        in those defaults the size of the libs buffer N
 *                   bytes (bytes 34-37 of the .xtra; default 32768)
 *   warnings=off|on|errors  in those defaults the warnings setting (the
 *                   word at byte 24 of the .xtra: $0000, $0080, $0180;
 *                   default as the compiler has it, on)
 *   max=LIB|N       in those defaults the object maximum of the library
 *                   number LIB is N (at most 8): a pair LIB.w, N.w
 *                   appended behind the maximums savextra wrote;
 *                   loadxtra reads the pairs in order, the last one wins
 *   resident=ID|SOURCE|RESFILE[|defaults]
 *                   a resident (at most 8, in this order): before the
 *                   first job SOURCE is compiled like a job, but with
 *                   the options the compiler has then (no .xtra, no
 *                   residents loaded), RESFILE as the executable, which
 *                   is deleted again; then menu item 4 (Create Resident)
 *                   saves the resident as RESFILE (logged as job ID and
 *                   MENU ID 4).  In the defaults RESFILE (at most 63
 *                   characters) is entered in the resident list (byte
 *                   54 + 68 * N of the .xtra, N = 0 for the first): every
 *                   job with the defaults compiles with the residents.
 *                   With "defaults" SOURCE is compiled with the defaults
 *                   but an empty resident list (the file defaults= with
 *                   ".res" appended): the buffer sizes and max= apply to
 *                   the resident too (needs defaults=).
 *   bitmap=BMAPMUL|GUARD  the editor's bitmap for the racing stripe
 *                   (comdata+36) has BMAPMUL bytes per row (comdata+92,
 *                   default 80) and GUARD bytes before and after it; after
 *                   every job the stripe is logged (PROGRESS, STRIPE,
 *                   GUARD lines) and the bitmap cleared (#980)
 *   job=ID|SOURCE|OUTPUT[|DIR[|keep]]
 *                   with "keep" no loadxtra: the options and residents
 *                   as the previous job left them, as TED compiles a
 *                   source again without loading a file (DIR may be
 *                   empty: the source's directory)
 *   menu=ID|ITEM[|ANSWER]  the compiler's menu item ITEM (blitz2.s
 *                   menuadds, e.g. 9 = load debug module, 8 = reload libs)
 *                   with no source; a file requester gets ANSWER (none:
 *                   cancelled).
 *   run=ID|SOURCE|CONSOLE[|PANIC[|api]]  the source like a job, but with the
 *                   menu item COMPILE/RUN: blitz2 (tedstub-c:
 *                   shared/progrun) runs the program in a process of its own
 *                   (menu10, runtheprog) and waits with
 *                   the stop requester "EXECUTING" open.  The editor's
 *                   console for the program (openio/closeio: pr_CIS and
 *                   pr_COS) is the file CONSOLE, its lines go into the
 *                   log behind the run.  PANIC: N ticks (1/50 s) after the
 *                   program started (openio), its gadget !PANIC! is hit (a
 *                   timer request comes back to the requester window's
 *                   port: the stop requester's signal, then getinput2
 *                   reports gadget 1 once).  With "api" (tedstub-c)
 *                   PANIC is not hit then: the stub makes the calls of
 *                   the compiler that a running program forbids (API
 *                   lines), and the program goes on; before and after the
 *                   run it hands over a line of direct mode without a
 *                   program.
 *   cli=ID|COMMAND  a command line run as a shell runs it (dos
 *                   SystemTagList from Kickstart 2.0, else Execute; the
 *                   input and the output NIL:, a redirection of the line
 *                   its own) between the jobs, with no source: what a
 *                   user does in a shell while the editor runs (rename or
 *                   replace blitz2:acidlibs, change acidlibs-on-demand)
 *   help=ID|NAME    the help text of the token NAME as TED's Help key
 *                   gets it: from the compiler's token list, or when that
 *                   has the empty text, from the compiler's b2_helptext
 *                   (tedstub-c; tedstub: none), between the
 *                   jobs (change acidlibs-on-demand)
 *   helptexts=keep  the compiler keeps the help texts of acidlibs and
 *                   deflibs in its token list (b2_keephelp, read before
 *                   the compiler loads its libraries: wherever the line
 *                   is); tedstub-c, a test option
 *   progress=on|off  from here on the editor announces TED-C's progress
 *                   call (comdata+98 'TEDp', +102) or not (default off);
 *                   accepted without effect by tedstub-c, whose
 *                   compiler always calls it
 *   sizeskew=N      only tedstub-c with the size check (BLITZ2_SIZECHECK):
 *                   N bytes added to the code size the measuring pass of
 *                   "make smallest code" gives (the check's test: a
 *                   deliberately wrong size)
 *   errskew=N       only tedstub-c with the size check: N added to the
 *                   Goto counted in the passes behind the first (the test
 *                   of the comparison: errscope.h)
 *   errscope=on     only tedstub-c with the size check: the lines ERRSCOPE
 *                   below
 *   errscope=places the same with the places of the Defers and handlers in
 *                   place of the other events
 * Jobs, menu items, runs, command lines, help= and progress= go in the order of
 * the list.  Every job:
 * CurrentDir(DIR, default: the source's directory - relative
 * INCLUDE/INCBIN), load the source like TED's readline/allocline,
 * loadxtra (SOURCE.xtra or defaults; not with keep), menu CREATE
 * EXECUTABLE, result.
 *
 * Log lines (each written at once, so the log survives a crash):
 *   BATCH start|end
 *   JOB ID SOURCE
 *   XTRA ID own|defaults|resdefaults|none|kept
 *   XTRAERR ID MESSAGE                error outside the compile (residents)
 *   WARNING ID MESSAGE                a warning of the compile or of the
 *                                     options load ("Warning: ...":
 *                                     the compile goes on)
 *   RESULT ID ok SIZE
 *   RESULT ID error LINE MESSAGE TEXT  the compiler's error, TEXT = the line
 *   RESULT ID failed REASON
 *   RESULT ID failed sizecheck: code W/G libs W/G data1 W/G data2 W/G
 *                                     tedstub-c with the size check
 *                                     (BLITZ2_SIZECHECK, sizecheck.h): the
 *                                     pass after the measuring one of "make
 *                                     smallest code" ended with other sizes
 *                                     G than the measured W; the executable
 *                                     is deleted (a run's: the line behind
 *                                     its lines)
 *   RESULT ID failed errscope: the passes differ
 *                                     tedstub-c with the size check: the
 *                                     passes met other blocks, SetErr,
 *                                     Defer or Goto (errscope.h, errscopecheck); the
 *                                     executable is deleted
 *   ERRSCOPE ID EVENT[ EVENT...]      errscope=on: what a pass met, each
 *                                     event as WHAT NUMBER,DEPTH,BYTES,VALUE
 *                                     without a blank behind WHAT
 *                                     (errscope.h, errscopecheck.dump); "."
 *                                     ends a pass and its line, with
 *                                     errscope=places "s" that of each pass
 *                                     behind the first
 *   MENU ID ITEM RET [MESSAGE]        a menu item: what it returned
 *                                     (menuret), the compiler's error
 *   HELP ID list|file TEXT            help=: the help text and where it
 *                                     came from; HELP ID none: no text,
 *                                     HELP ID notoken: no such token
 *   CLI ID RC                         a command line: its return code (-
 *                                     on Kickstart 1.x, which gives none;
 *                                     NIL: cannot be opened: failed)
 *   POINTER ID busy|normal            behind a menu item: the busy pointer
 *                                     (sleepon without pointeron)
 *   OPENIO ID                         run: the program starts (openio)
 *   PANIC ID                          run: !PANIC! hit
 *   API ID CALL: RESULT               run with api: a call during the run
 *                                     (edstub.h edstub_refused; b2_program
 *                                     is allowed); the line
 *                                     of direct mode without a program:
 *                                     "b2_direct: no code, ERROR"
 *   CLOSEIO ID                        run: the program ended (closeio)
 *   RESULT ID error LINE MESSAGE TEXT run: the compiler's error
 *   CONSOLE ID left open              run: no closeio behind openio (the
 *                                     stub closes the console then)
 *   OUTPUT ID LINE                    run: what the program wrote to the
 *                                     console, line by line
 *   REQUESTERS ID N                   run: the requesters still open
 *   PROGRESS ID ...                   bitmap=: behind RESULT, the progress
 *   STRIPE ID ...                     calls, the stripe in the bitmap and
 *   GUARD ID ok|before N after M      its guards (edstub.h,
 *                                     edstub_stripe_log)
 * plus the frame's requester lines.  Only a compiler that keeps waiting
 * for input or a failed extalloc end the session (RESULT ID failed abort:
 * ...); the runner goes on with the remaining jobs in a new session.
 */
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <devices/timer.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "edstub.h"
#ifdef BLITZ2_SIZECHECK
#include "sizecheck.h"
#include "errscope.h"
#endif

#define PATHLEN EDSTUB_PATHLEN
static char srcname[PATHLEN], outname[PATHLEN], xtraname[PATHLEN], defname[PATHLEN];
static char resdefname[PATHLEN];        /* defname + ".res": no residents */
static char cur_id[16];
static int in_menu, runerr_off, overflow_on, debuginfo_on;
static int warnings = -1;               /* warnings=: the word, -1 none */
static ULONG strbuf, macrobuf, objbuf, libbuf;

/* max=: object maximums appended to the defaults (lib.w, max.w) */
#define MAXMAX 8
static UWORD maxpair[MAXMAX][2];
static int nmax;

/* resident=: the lines (ID|SOURCE|RESFILE[|defaults] split in place) */
#define MAXRES 8                        /* blitz2.s resbuff: 8 entries */
#define RESNAME 64                      /* of 68 bytes: the name, seglist */
#define RESBUFF 54                      /* .xtra: vers, flags, 14 words, 6 longs */
static char *res_id[MAXRES], *res_src[MAXRES], *res_file[MAXRES];
static int res_defaults[MAXRES];        /* compiled with resdefname */
static int nres;

static char lbuf[600];
#define LOG_BEGIN struct sb L = { lbuf, 0, sizeof lbuf }; lbuf[0] = 0
#define LOG_END   edstub_log(lbuf)

/* TED line item (ted.s rsreset) */
struct item {
    struct item *next, *prev;
    UBYTE numchars;
    UBYTE chars[];
};

static struct item *firstitem;
static UWORD numlines;

/* ---------------------------------------------------------------------
 * error: compile errors end the pass (err longjmps out), so there is at
 * most one per menu call.  Inside the menu call the line number is only
 * known after it returns (d0 = menuret = linenumat), so the message is
 * kept until then; outside of it the message is logged at once.
 * ------------------------------------------------------------------- */
static char errmsg[256];
static int errpending;

/* m starts with "Warning: " (parse.c warn) */
static int iswarning(const char *m)
{
    const char *p = "Warning: ";

    while (*p && *m == *p)
        m++, p++;
    return !*p;
}

static void error_hook(const char *m)
{
    LOG_BEGIN;

    /* a warning of the compile or of the options load (blitz2 warn:
       "Clash in Residents: ..."), in the menu call or outside it: the
       compile goes on, no error */
    if (iswarning(m)) {
        sbs(&L, "WARNING\t");
        sbs(&L, cur_id);
        sbc(&L, '\t');
        sbs(&L, m);
        LOG_END;
        return;
    }
    if (in_menu) {
        if (!errpending) {
            edstub_strcpy(errmsg, m, sizeof errmsg);
            errpending = 1;
        }
        return;
    }
    sbs(&L, "XTRAERR\t");
    sbs(&L, cur_id);
    sbc(&L, '\t');
    sbs(&L, m);
    LOG_END;
}

/* menu=: the answer for every file requester of the menu item */
static const char *menu_answer;
static int in_menu_job;

/* the only file requester of the batch flow: CREATE EXECUTABLE */
static const char *ezfreq_hook(const char *title)
{
    if (in_menu_job)
        return menu_answer;
    return edstub_streq(title, "Name of Executable to create") ? outname : 0;
}

/* ---------------------------------------------------------------------
 * source: TED's readline/allocline
 * ------------------------------------------------------------------- */
#define TABSTOP 2                       /* ted.s tabstop default */
#define LINEBUF 130                     /* chcols + 2 */

static struct item *allocline(const UBYTE *buf, ULONG d5)
{
    struct item *it = AllocMem(sizeof(struct item) + d5, MEMF_PUBLIC | MEMF_CLEAR);
    ULONG i;

    if (!it)
        return 0;
    it->numchars = d5;
    for (i = 0; i < d5; i++) {          /* ted copies up to the first 0 */
        it->chars[i] = buf[i];
        if (!buf[i])
            break;
    }
    return it;
}

static void freelines(void)
{
    struct item *it = firstitem, *n;

    while (it) {
        n = it->next;
        FreeMem(it, sizeof(struct item) + it->numchars);
        it = n;
    }
    firstitem = 0;
    numlines = 0;
}

static int load_source(void)
{
    BPTR fh = Open(srcname, MODE_OLDFILE);
    LONG size, pos = 0;
    UBYTE *data, buf[LINEBUF + 8];
    struct item *last = 0, *it;

    if (!fh)
        return 0;
    Seek(fh, 0, OFFSET_END);
    size = Seek(fh, 0, OFFSET_BEGINNING);
    data = size > 0 ? AllocMem(size, MEMF_PUBLIC) : 0;
    if (size > 0 && (!data || Read(fh, data, size) != size)) {
        Close(fh);
        if (data)
            FreeMem(data, size);
        return 0;
    }
    Close(fh);

    while (pos < size) {                /* readline */
        ULONG a = 0;
        UBYTE c = data[pos++];

        for (;;) {
            if (c & 0x80) {             /* token: next byte unchecked */
                buf[a++] = c;
                if (pos >= size)
                    break;              /* .oops */
                buf[a++] = data[pos++];
            } else {
                if (c == 10)
                    c = 0;              /* ascii line */
                buf[a++] = c;
                if (!c)
                    goto eol;
                if (c == 9) {
                    ULONG col;

                    a--;
                    col = a;
                    do {                /* TABSTOP: a power of 2 */
                        buf[a++] = ' ';
                        col++;
                    } while (col & (TABSTOP - 1));
                }
            }
            if (a >= LINEBUF) {         /* .oops */
                a = LINEBUF - 3;
                break;
            }
            if (pos >= size)
                break;
            c = data[pos++];
        }
        buf[a++] = 0;                   /* .oops: no eol */
eol:
        if (!(it = allocline(buf, a))) {
            freelines();
            FreeMem(data, size);
            edstub_log("FATAL: out of memory loading source");
            return 0;
        }
        if (last) {
            last->next = it;
            it->prev = last;
        } else
            firstitem = it;
        last = it;
        numlines++;
    }
    if (data)
        FreeMem(data, size);
    if (!firstitem) {                   /* ted: donew, one empty line */
        buf[0] = 0;
        if (!(firstitem = allocline(buf, 1)))
            return 0;
        numlines = 1;
    }
    return 1;
}

/* one line with the compiler's token list (ted.s detok), for the log;
   tabs and newlines become spaces (TSV field) */
static void detok(struct sb *b, const UBYTE *s)
{
    while (*s) {
        UBYTE c = *s++;

        if (c & 0x80) {
            UWORD n = ((c << 8) | *s) & 0x7fff;
            UBYTE *t = edstub_tokens();

            if (*s)
                s++;
            while (t && *(UWORD *)(t + 4) != n)
                t = *(UBYTE **)t;
            if (t)
                sbs(b, (const char *)t + 6);
            else {
                sbs(b, "{$");
                sbx(b, n | 0x8000, 4);
                sbc(b, '}');
            }
        } else if (c < 32) {
            sbs(b, "\\x");
            sbx(b, c, 2);
        } else
            sbc(b, c);
    }
}

static void tsv(struct sb *b, const char *s)    /* field without tabs/newlines */
{
    for (; *s; s++)
        sbc(b, (*s == '\t' || *s == '\n' || *s == '\r') ? ' ' : *s);
}

/* ---------------------------------------------------------------------
 * the compiler's callbacks
 * ------------------------------------------------------------------- */
static void call_loadxtra(void)
{
    BPTR fh;

    if (edstub_streq(xtraname, "none"))
        return;
    if ((fh = Open(xtraname, MODE_OLDFILE))) {
        edstub_loadxtra(fh);
        Close(fh);
    }
}

/* the defaults into name (cleared if it cannot be written); with
   residents: the resident list of resident= */
static void write_defaults(char *name, int residents)
{
    BPTR fh;
    int i;

    if (!name[0])
        return;
    if (!(fh = Open(name, MODE_NEWFILE))) {
        name[0] = 0;
        return;
    }
    edstub_savextra(fh);
    if (runerr_off) {
        static const UBYTE off[4];

        Seek(fh, 2, OFFSET_BEGINNING);  /* options runtime errors, debugger */
        Write(fh, (APTR)off, 4);
    }
    if (overflow_on) {
        static const UWORD on = 0x0080;

        Seek(fh, 22, OFFSET_BEGINNING); /* the option overflow checking */
        Write(fh, (APTR)&on, 2);
    }
    if (debuginfo_on) {
        static const UWORD on = 0x0080;

        Seek(fh, 14, OFFSET_BEGINNING); /* the option Create Debug Info */
        Write(fh, (APTR)&on, 2);
    }
    if (warnings >= 0) {
        UWORD w = (UWORD)warnings;

        Seek(fh, 24, OFFSET_BEGINNING); /* the warnings setting */
        Write(fh, &w, 2);
    }
    if (objbuf) {
        Seek(fh, 30, OFFSET_BEGINNING); /* buffer sizes: the object buffer */
        Write(fh, &objbuf, 4);
    }
    if (libbuf) {
        Seek(fh, 34, OFFSET_BEGINNING); /* buffer sizes: the libs buffer */
        Write(fh, &libbuf, 4);
    }
    if (macrobuf) {
        Seek(fh, 46, OFFSET_BEGINNING); /* buffer sizes: the macro buffer */
        Write(fh, &macrobuf, 4);
    }
    if (strbuf) {
        Seek(fh, 50, OFFSET_BEGINNING); /* buffer sizes: the string buffer */
        Write(fh, &strbuf, 4);
    }
    for (i = 0; residents && i < nres; i++) {   /* the resident list: the names */
        char resname[RESNAME];

        memset(resname, 0, sizeof resname);
        edstub_strcpy(resname, res_file[i], sizeof resname);
        Seek(fh, RESBUFF + 68 * i, OFFSET_BEGINNING);
        Write(fh, resname, sizeof resname);
    }
    if (nmax) {                         /* behind the maximums of savextra */
        Seek(fh, 0, OFFSET_END);
        Write(fh, maxpair, 4 * nmax);
    }
    Close(fh);
}

static void save_defaults(void)
{
    int i;

    write_defaults(defname, 1);
    resdefname[0] = 0;
    for (i = 0; i < nres; i++)
        if (res_defaults[i] && defname[0]) {
            edstub_strcpy(resdefname, defname, PATHLEN);
            edstub_strcat(resdefname, ".res", PATHLEN);
            write_defaults(resdefname, 0);
            break;
        }
}

#define MENU_CREATE_EXECUTABLE 2        /* blitz2.s menuadds: menu0,menu10,menu1 */

/* the compiler's menu item; returns the line of the error (menuret) */
static WORD call_menu(UWORD item)
{
    WORD ret;

    errpending = 0;
    in_menu = 1;
    ret = edstub_menu(item, firstitem, numlines);
    in_menu = 0;
    return ret;
}

static LONG filesize(const char *name)
{
    BPTR l = Lock(name, ACCESS_READ);
    LONG size = -1;

    if (l) {
        /* AllocMem, not AllocDosObject (V36): Kickstart 1.x */
        struct FileInfoBlock *fib = AllocMem(sizeof *fib, MEMF_PUBLIC | MEMF_CLEAR);

        if (fib) {
            if (Examine(l, fib))
                size = fib->fib_Size;
            FreeMem(fib, sizeof *fib);
        }
        UnLock(l);
    }
    return size;
}

/* the frame aborts the session: this job failed */
static void abort_hook(const char *why)
{
    LOG_BEGIN;

    sbs(&L, "RESULT\t");
    sbs(&L, cur_id);
    sbs(&L, "\tfailed\tabort: ");
    sbs(&L, why);
    LOG_END;
    freelines();
    in_menu = 0;
}

/* ---------------------------------------------------------------------
 * the jobs
 * ------------------------------------------------------------------- */
/* the start of a job: log JOB, CurrentDir, load the source and its
   options. noxtra: no options of the source and no defaults (resident=);
   2: the defaults without residents (resident=...|defaults); 3: no
   loadxtra, the options and residents kept (job=...|keep).
   0 = source not loaded (RESULT failed logged); *dir and *old for end_job
   either way */
static int begin_job(char *id, char *src, char *dirname, int noxtra, BPTR *dir, BPTR *old)
{
    edstub_strcpy(cur_id, id, sizeof cur_id);
    edstub_strcpy(srcname, src, PATHLEN);
    edstub_strcpy(xtraname, src, PATHLEN);
    edstub_strcat(xtraname, ".xtra", PATHLEN);
    edstub_reset_requests();
    {
        LOG_BEGIN;
        sbs(&L, "JOB\t");
        sbs(&L, id);
        sbc(&L, '\t');
        sbs(&L, src);
        LOG_END;
    }
    *old = 0;
    if (dirname && *dirname)
        *dir = Lock(dirname, ACCESS_READ);
    else {
        BPTR l = Lock(src, ACCESS_READ);

        *dir = l ? ParentDir(l) : 0;
        if (l)
            UnLock(l);
    }
    if (*dir)
        *old = CurrentDir(*dir);
    if (!load_source()) {
        LOG_BEGIN;
        sbs(&L, "RESULT\t");
        sbs(&L, id);
        sbs(&L, "\tfailed\tsource not loaded");
        LOG_END;
        return 0;
    }
    {
        BPTR fh = noxtra ? 0 : Open(xtraname, MODE_OLDFILE);
        LOG_BEGIN;

        sbs(&L, "XTRA\t");
        sbs(&L, id);
        if (noxtra == 3) {
            sbs(&L, "\tkept");
            LOG_END;
            return 1;
        }
        if (fh) {
            Close(fh);
            sbs(&L, "\town");
        } else if (noxtra == 2 && resdefname[0]) {
            edstub_strcpy(xtraname, resdefname, PATHLEN);
            sbs(&L, "\tresdefaults");
        } else if (defname[0] && !noxtra) {
            edstub_strcpy(xtraname, defname, PATHLEN);
            sbs(&L, "\tdefaults");
        } else {
            edstub_strcpy(xtraname, "none", PATHLEN);
            sbs(&L, "\tnone");
        }
        LOG_END;
        call_loadxtra();
    }
    return 1;
}

static void end_job(BPTR dir, BPTR old)
{
    freelines();
    if (dir) {
        CurrentDir(old);
        UnLock(dir);
    }
    cur_id[0] = 0;
}

/* the compiler's error of the last menu call (ret = menuret, its line):
   RESULT ID error LINE MESSAGE TEXT */
static void log_error(WORD ret)
{
    struct item *it = firstitem;
    WORD i;
    LOG_BEGIN;

    for (i = 0; it && i < ret; i++)
        it = it->next;
    sbs(&L, "RESULT\t");
    sbs(&L, cur_id);
    sbs(&L, "\terror\t");
    sbn(&L, ret + 1);
    sbc(&L, '\t');
    tsv(&L, errmsg);
    sbc(&L, '\t');
    if (ret >= 0 && it) {
        char tb[300];
        struct sb t = { tb, 0, sizeof tb };

        tb[0] = 0;
        detok(&t, it->chars);
        tsv(&L, tb);
    }
    LOG_END;
}

#ifdef BLITZ2_SIZECHECK
/* errscope=on and errscope=places: an event of a pass (errscope.h), gathered to
   one line per pass, or more when it is full */
static BOOL errplaces;
static char errbuf[560];
static struct sb errline = { errbuf, 0, sizeof errbuf };

static void errscope_line(char what, uint32_t number, uint16_t depth, uint16_t keep, uint16_t value)
{
    const LONG n[4] = { (LONG)number, depth, keep, value };
    int i;

    static const char places[] = "dhxrnms";

    for (i = 0; places[i] && places[i] != what; i++)
        ;
    if ((places[i] != 0) != errplaces)
        return;
    for (i = 0; i < 4; i++) {
        sbc(&errline, i ? ',' : ' ');
        if (!i)
            sbc(&errline, what);
        sbn(&errline, n[i]);
    }
    if (what == '.' || what == 's' || errline.len > sizeof errbuf - 40) {
        LOG_BEGIN;

        sbs(&L, "ERRSCOPE\t");
        sbs(&L, cur_id);
        sbc(&L, '\t');
        sbs(&L, errbuf + 1);
        LOG_END;
        errline.len = 0;
        errbuf[0] = 0;
    }
}

/* tedstub-c with the size check: a mismatch of the compile that ended
   logged as the job's result; 1 if so */
static int sizecheck_failed(const char *id)
{
    static const char *const what[4] = { " code ", " libs ", " data1 ", " data2 " };
    int i;

    if (errscopecheck.bad) {
        LOG_BEGIN;

        sbs(&L, "RESULT\t");
        sbs(&L, id);
        sbs(&L, "\tfailed\terrscope: the passes differ");
        LOG_END;
        return 1;
    }
    if (sizecheck.state != SIZECHECK_BAD)
        return 0;
    {
        LOG_BEGIN;

        sbs(&L, "RESULT\t");
        sbs(&L, id);
        sbs(&L, "\tfailed\tsizecheck:");
        for (i = 0; i < 4; i++) {
            sbs(&L, what[i]);
            sbn(&L, (LONG)sizecheck.want[i]);
            sbc(&L, '/');
            sbn(&L, (LONG)sizecheck.got[i]);
        }
        LOG_END;
    }
    return 1;
}
#endif

static void batch_job(char *id, char *src, char *out, char *dirname, int noxtra)
{
    BPTR dir, old;
    WORD ret;
    LONG size;

    edstub_strcpy(outname, out, PATHLEN);
    if (!begin_job(id, src, dirname, noxtra, &dir, &old))
        goto out;
    DeleteFile(outname);                /* no stale executable */
#ifdef BLITZ2_SIZECHECK
    sizecheck.state = SIZECHECK_NONE;
    errline.len = 0;
#endif
    ret = call_menu(MENU_CREATE_EXECUTABLE);
    size = filesize(outname);
    if (errpending)
        log_error(ret);
#ifdef BLITZ2_SIZECHECK
    else if (sizecheck_failed(id))
        DeleteFile(outname);            /* not run, not compared */
#endif
    else {
        LOG_BEGIN;

        sbs(&L, "RESULT\t");
        sbs(&L, id);
        if (size >= 0) {
            sbs(&L, "\tok\t");
            sbn(&L, size);
        } else {
            sbs(&L, "\tfailed\tno error message, no executable, menu returned ");
            sbn(&L, ret);
        }
        LOG_END;
    }
    edstub_stripe_log(id);
out:
    end_job(dir, old);
}

/* ---------------------------------------------------------------------
 * run=: COMPILE/RUN - blitz2 (tedstub-c: shared/progrun) runs the program in
 * a process of its own (menu10, runtheprog) and waits for its end or the PANIC gadget of the
 * stop requester.  The editor's console for the program (openio/closeio)
 * is a file; PANIC is hit when a timer request started by openio comes
 * back to the requester window's port.
 * ------------------------------------------------------------------- */
static char conname[PATHLEN];
static BPTR con, old_cis, old_cos;
static struct timerequest *panic_req;
static ULONG panic_ticks;
static int panic_sent, panic_back;     /* the request sent; back and taken */
static int panic_api;                   /* api: the calls in place of !PANIC! */

static void log_id(const char *what, const char *tail)
{
    LOG_BEGIN;

    sbs(&L, what);
    sbc(&L, '\t');
    sbs(&L, cur_id);
    if (tail) {
        sbc(&L, '\t');
        sbs(&L, tail);
    }
    LOG_END;
}

/* in the program's process, before the program: the console (ted.s
   openio: pr_CIS and pr_COS), and the time until PANIC starts */
static void openio_hook(void)
{
    struct Process *me = (struct Process *)FindTask(0);

    log_id("OPENIO", 0);                /* while Output() is not the console */
    if ((con = Open(conname, MODE_NEWFILE))) {
        old_cis = me->pr_CIS;
        old_cos = me->pr_COS;
        me->pr_CIS = con;
        me->pr_COS = con;
    }
    if (panic_req && !panic_sent) {
        ULONG t = panic_ticks, s = 0;

        while (t >= 50) {               /* no division in this build */
            t -= 50;
            s++;
        }
        panic_req->tr_node.io_Command = TR_ADDREQUEST;
        panic_req->tr_time.tv_secs = s;
        panic_req->tr_time.tv_micro = t * 20000;
        SendIO((struct IORequest *)panic_req);
        panic_sent = 1;
    }
}

/* in the program's process, behind the program (ted.s closeio) */
static void closeio_hook(void)
{
    struct Process *me = (struct Process *)FindTask(0);

    if (con) {
        me->pr_CIS = old_cis;
        me->pr_COS = old_cos;
        Close(con);
        con = 0;
    }
    log_id("CLOSEIO", 0);
}

/* api: a call and what it returned */
static void log_api(const char *call, const char *result, const char *more)
{
    LOG_BEGIN;

    sbs(&L, "API\t");
    sbs(&L, cur_id);
    sbc(&L, '\t');
    sbs(&L, call);
    sbs(&L, ": ");
    sbs(&L, result);
    if (more)
        tsv(&L, more);
    LOG_END;
}

/* api: a line of direct mode while no program runs */
static void direct_outside(void)
{
    UBYTE line[4] = "v=5";
    const char *error;

    if (edstub_direct(line, &error))
        log_api("b2_direct", "code", 0);
    else
        log_api("b2_direct", "no code, ", error ? error : "no text");
}

/* the time is up (the timer request is back at the requester window's
   port): the PANIC gadget was hit (id 1, blitz2.s stopreqga1), once; with
   api the calls instead and no gadget */
static UWORD getinput2_hook(void)
{
    struct Message *m = GetMsg(edstub_req_port());

    if (!m || !panic_req || m != &panic_req->tr_node.io_Message)
        return 0;
    panic_back = 1;
    if (panic_api) {
        const char *call, *result;
        UWORD n;

        for (n = 0; (call = edstub_refused(n, &result)); n++)
            log_api(call, result, 0);
        return 0;
    }
    log_id("PANIC", 0);
    return 1;
}

/* the console's lines as OUTPUT ID LINE */
static void log_console(void)
{
    BPTR fh = Open(conname, MODE_OLDFILE);
    char line[200];
    ULONG n = 0;
    LONG got;
    UBYTE c;

    if (!fh)
        return;
    for (;;) {
        got = Read(fh, &c, 1);
        if (got == 1 && c != '\n') {
            if (n + 1 < sizeof line)
                line[n++] = c;
            continue;
        }
        if (got == 1 || n) {
            LOG_BEGIN;

            line[n] = 0;
            sbs(&L, "OUTPUT\t");
            sbs(&L, cur_id);
            sbc(&L, '\t');
            tsv(&L, line);
            LOG_END;
            n = 0;
        }
        if (got != 1)
            break;
    }
    Close(fh);
}

#define MENU_COMPILE_RUN 0              /* blitz2.s menuadds: menu0 */

static void run_job(char *id, char *src, char *console, char *panic, char *api)
{
    BPTR dir, old;
    WORD ret;

    edstub_strcpy(conname, console, PATHLEN);
    con = 0;
    panic_sent = panic_back = 0;
    panic_ticks = 0;
    while (panic && *panic >= '0' && *panic <= '9')
        panic_ticks = panic_ticks * 10 + (ULONG)(*panic++ - '0');
    if (!begin_job(id, src, 0, 0, &dir, &old))
        goto out;
    if (panic_ticks) {
        panic_req = (struct timerequest *)edstub_create_ioreq(edstub_req_port(), sizeof *panic_req);
        if (panic_req && OpenDevice("timer.device", UNIT_VBLANK,
                                    (struct IORequest *)panic_req, 0)) {
            edstub_delete_ioreq((struct IORequest *)panic_req);
            panic_req = 0;
        }
        if (!panic_req) {
            log_id("RESULT", "failed\tno timer for PANIC");
            goto out;
        }
    }
    edstub_openio_hook = openio_hook;
    edstub_closeio_hook = closeio_hook;
    edstub_getinput2_hook = getinput2_hook;
#ifdef BLITZ2_SIZECHECK
    sizecheck.state = SIZECHECK_NONE;
    errline.len = 0;
#endif
    panic_api = edstub_streq(api, "api");
    if (panic_api)
        direct_outside();
    ret = call_menu(MENU_COMPILE_RUN);
    if (panic_api)
        direct_outside();
    edstub_openio_hook = 0;
    edstub_closeio_hook = 0;
    edstub_getinput2_hook = 0;
    if (panic_req) {
        if (panic_sent && !panic_back) {  /* not hit: aborted (or back, not taken) */
            AbortIO((struct IORequest *)panic_req);
            WaitIO((struct IORequest *)panic_req);
        }
        CloseDevice((struct IORequest *)panic_req);
        edstub_delete_ioreq((struct IORequest *)panic_req);
        panic_req = 0;
    }
    if (errpending)
        log_error(ret);
#ifdef BLITZ2_SIZECHECK
    else
        sizecheck_failed(id);
#endif
    if (con) {                          /* closeio never came */
        log_id("CONSOLE", "left open");
        Close(con);
        con = 0;
    }
    log_console();
    {
        LOG_BEGIN;

        sbs(&L, "REQUESTERS\t");
        sbs(&L, id);
        sbc(&L, '\t');
        sbn(&L, edstub_open_requests());
        LOG_END;
    }
out:
    end_job(dir, old);
}

/* menu=ID|ITEM|ANSWER: a menu item without a source */
static void menu_job(char *id, char *item, char *answer)
{
    UWORD n = 0;
    WORD ret;

    while (*item >= '0' && *item <= '9')
        n = n * 10 + (UWORD)(*item++ - '0');
    edstub_strcpy(cur_id, id, sizeof cur_id);
    edstub_reset_requests();
    menu_answer = answer && *answer ? answer : 0;
    in_menu_job = 1;
    ret = call_menu(n);
    in_menu_job = 0;
    {
        LOG_BEGIN;

        sbs(&L, "MENU\t");
        sbs(&L, id);
        sbc(&L, '\t');
        sbn(&L, n);
        sbc(&L, '\t');
        sbn(&L, ret);
        if (errpending) {
            sbc(&L, '\t');
            tsv(&L, errmsg);
        }
        LOG_END;
    }
    {
        LOG_BEGIN;

        sbs(&L, "POINTER\t");
        sbs(&L, id);
        sbs(&L, edstub_busy ? "\tbusy" : "\tnormal");
        LOG_END;
    }
    cur_id[0] = 0;
}

/* cli=ID|COMMAND: a command line run between the jobs */
static void cli_job(char *id, char *command)
{
    BPTR in = Open((CONST_STRPTR)"NIL:", MODE_OLDFILE);
    BPTR out = Open((CONST_STRPTR)"NIL:", MODE_NEWFILE);
    LOG_BEGIN;

    sbs(&L, "CLI\t");
    sbs(&L, id);
    sbc(&L, '\t');
    if (!in || !out)
        sbs(&L, "failed");
    else if (SysBase->LibNode.lib_Version >= 36) {
        struct TagItem tags[3];

        tags[0].ti_Tag = SYS_Input;
        tags[0].ti_Data = (ULONG)in;
        tags[1].ti_Tag = SYS_Output;
        tags[1].ti_Data = (ULONG)out;
        tags[2].ti_Tag = TAG_END;
        tags[2].ti_Data = 0;
        sbn(&L, SystemTagList((CONST_STRPTR)command, tags));
    } else {
        Execute((CONST_STRPTR)command, in, out);
        sbc(&L, '-');
    }
    if (in)
        Close(in);
    if (out)
        Close(out);
    LOG_END;
}

/* VALUE of "KEY=VALUE" up to the end of the line (trailing white space
   removed), or 0 */
static char *value(char *line, const char *key)
{
    ULONG n;

    if (!edstub_prefix(line, key))
        return 0;
    line += edstub_strlen(key);
    n = edstub_strlen(line);
    while (n && (line[n - 1] == ' ' || line[n - 1] == '\t' || line[n - 1] == '\r'))
        line[--n] = 0;
    return line;
}

/* the next field up to '|' (0-terminated), p behind it */
static char *field(char **p)
{
    char *f = *p;

    while (**p && **p != '|')
        (*p)++;
    if (**p)
        *(*p)++ = 0;
    return f;
}

/* help=ID|NAME: the help text of the token NAME as the editor's Help
   key gets it (TED's help_title): from the token list (HELP ID list
   TEXT), else from the compiler (edstub_helptext: HELP ID file TEXT, or
   HELP ID none for 0); no such token: HELP ID notoken */
static void help_job(char *id, const char *name)
{
    UBYTE *t;
    const char *text;
    char buf[EDSTUB_PATHLEN];
    LOG_BEGIN;

    for (t = edstub_tokens(); t && !edstub_streq((const char *)t + 6, name); t = *(UBYTE **)t)
        ;
    sbs(&L, "HELP\t");
    sbs(&L, id);
    if (!t)
        sbs(&L, "\tnotoken");
    else {
        text = (const char *)t + 6 + edstub_strlen((const char *)t + 6) + 1;
        if (*text)
            sbs(&L, "\tlist\t");
        else if (edstub_helptext(*(UWORD *)(t + 4), buf, sizeof buf)) {
            sbs(&L, "\tfile\t");
            text = buf;
        } else
            sbs(&L, "\tnone");
        tsv(&L, text);
    }
    LOG_END;
}

/* the job list arg read: its lines 0-terminated (the size in *sizep,
   for FreeMem(buf, size + 1)); 0 if it cannot be read */
static char *readlist(const char *arg, LONG *sizep)
{
    BPTR fh = Open(arg, MODE_OLDFILE);
    LONG size;
    char *buf, *p;

    if (!fh)
        return 0;
    Seek(fh, 0, OFFSET_END);
    size = Seek(fh, 0, OFFSET_BEGINNING);
    buf = size > 0 ? AllocMem(size + 1, MEMF_PUBLIC) : 0;
    if (!buf || Read(fh, buf, size) != size) {
        Close(fh);
        if (buf)
            FreeMem(buf, size + 1);
        return 0;
    }
    Close(fh);
    buf[size] = 0;
    /* one line per entry */
    for (p = buf; p < buf + size; p++)
        if (*p == '\n')
            *p = 0;
    *sizep = size;
    return buf;
}

/* the hooks are set in edstub_main: what comes before it (the version
   requester) is logged by the frame.  helptexts=keep, the one setting
   needed before the compiler loads its libraries, is read here (the
   direct binding gives the job list's name: edstub_arg) */
void edstub_init(void)
{
    LONG size;
    char *buf, *p, *v;

    if (!edstub_arg || !(buf = readlist(edstub_arg, &size)))
        return;
    for (p = buf; p < buf + size; p += edstub_strlen(p) + 1)
        if ((v = value(p, "helptexts=")))
            edstub_keephelp = edstub_streq(v, "keep");
    FreeMem(buf, size + 1);
}

void edstub_main(const char *arg)
{
    LONG size;
    char *buf, *p, *v;
    int i;

    edstub_error_hook = error_hook;
    edstub_ezfreq_hook = ezfreq_hook;
    edstub_abort_hook = abort_hook;
    if (!(buf = readlist(arg, &size))) {
        edstub_log("FATAL: cannot read job list");
        return;
    }

    /* pass 1: settings */
    for (p = buf; p < buf + size; p += edstub_strlen(p) + 1)
        if ((v = value(p, "log=")))
            edstub_set_log(v);
        else if ((v = value(p, "defaults=")))
            edstub_strcpy(defname, v, PATHLEN);
        else if ((v = value(p, "runerr=")))
            runerr_off = edstub_streq(v, "off");
        else if ((v = value(p, "overflow=")))
            overflow_on = edstub_streq(v, "on");
        else if ((v = value(p, "debuginfo=")))
            debuginfo_on = edstub_streq(v, "on");
        else if ((v = value(p, "warnings="))) {
            warnings = edstub_streq(v, "off") ? 0x0000
                       : edstub_streq(v, "on") ? 0x0080
                       : edstub_streq(v, "errors") ? 0x0180 : -1;
            if (warnings < 0)
                edstub_log("FATAL: warnings= needs off, on or errors");
        }
        else if ((v = value(p, "strbuf=")))
            while (*v >= '0' && *v <= '9')
                strbuf = strbuf * 10 + (ULONG)(*v++ - '0');
        else if ((v = value(p, "macrobuf=")))
            while (*v >= '0' && *v <= '9')
                macrobuf = macrobuf * 10 + (ULONG)(*v++ - '0');
        else if ((v = value(p, "objbuf=")))
            while (*v >= '0' && *v <= '9')
                objbuf = objbuf * 10 + (ULONG)(*v++ - '0');
        else if ((v = value(p, "libbuf=")))
            while (*v >= '0' && *v <= '9')
                libbuf = libbuf * 10 + (ULONG)(*v++ - '0');
#ifdef BLITZ2_SIZECHECK
        else if ((v = value(p, "sizeskew=")))
            while (*v >= '0' && *v <= '9')
                sizecheck.skew = sizecheck.skew * 10 + (unsigned long)(*v++ - '0');
        else if ((v = value(p, "errskew=")))
            errscopecheck.skew = (uint32_t)(*v - '0');
        else if ((v = value(p, "errscope="))) {
            errscopecheck.dump = errscope_line;
            errplaces = *v == 'p';
        }
#endif
        else if ((v = value(p, "max="))) {
            UWORD k;

            if (nmax == MAXMAX) {
                edstub_log("FATAL: more than 8 maximums");
                continue;
            }
            for (k = 0; *v >= '0' && *v <= '9'; v++)
                k = k * 10 + (UWORD)(*v - '0');
            maxpair[nmax][0] = k;
            if (*v == '|')
                v++;
            for (k = 0; *v >= '0' && *v <= '9'; v++)
                k = k * 10 + (UWORD)(*v - '0');
            maxpair[nmax][1] = k;
            nmax++;
        } else if ((v = value(p, "bitmap="))) {
            UWORD bmapmul;
            ULONG guard;

            for (bmapmul = 0; *v >= '0' && *v <= '9'; v++)
                bmapmul = bmapmul * 10 + (UWORD)(*v - '0');
            if (*v == '|')
                v++;
            for (guard = 0; *v >= '0' && *v <= '9'; v++)
                guard = guard * 10 + (ULONG)(*v - '0');
            if (!edstub_set_bitmap(bmapmul, guard))
                edstub_log("FATAL: bitmap= needs BMAPMUL (at least 80) and memory");
        } else if ((v = value(p, "resident="))) {
            if (nres == MAXRES) {
                edstub_log("FATAL: more than 8 residents");
                continue;
            }
            res_id[nres] = field(&v);
            res_src[nres] = field(&v);
            res_file[nres] = field(&v);
            res_defaults[nres] = edstub_streq(field(&v), "defaults");
            if (edstub_strlen(res_file[nres]) >= RESNAME) {
                edstub_log("FATAL: resident name longer than 63 characters");
                continue;
            }
            nres++;
        }
    edstub_log("BATCH\tstart");
    save_defaults();
    /* the residents, compiled with the options the compiler has now; the
       executable only made the compile, Create Resident writes the file */
    for (i = 0; i < nres; i++) {
        char item[] = "4";              /* blitz2.s menuadds: menu5 */

        batch_job(res_id[i], res_src[i], res_file[i], 0, res_defaults[i] ? 2 : 1);
        DeleteFile(res_file[i]);
        menu_job(res_id[i], item, res_file[i]);
    }
    /* pass 2: jobs */
    for (p = buf; p < buf + size; p += edstub_strlen(p) + 1)
        if ((v = value(p, "job="))) {
            char *id = field(&v), *src = field(&v), *out = field(&v), *dir = field(&v);

            batch_job(id, src, out, dir, edstub_streq(field(&v), "keep") ? 3 : 0);
        } else if ((v = value(p, "menu="))) {
            char *id = field(&v), *item = field(&v), *answer = field(&v);

            menu_job(id, item, answer);
        } else if ((v = value(p, "run="))) {
            char *id = field(&v), *src = field(&v), *console = field(&v), *panic = field(&v);

            run_job(id, src, console, panic, field(&v));
        } else if ((v = value(p, "cli="))) {
            char *id = field(&v);

            cli_job(id, v);
        } else if ((v = value(p, "help="))) {
            char *id = field(&v);

            help_job(id, v);
        } else if ((v = value(p, "progress=")))
            edstub_set_progress(edstub_streq(v, "on"));
    edstub_log("BATCH\tend");
    FreeMem(buf, size + 1);
}
