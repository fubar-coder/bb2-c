/*
 * b2api.h - the calls a host program makes to the compiler library
 * (blitz2_core; design D1 and D1a of the change compiler-static-library).
 *
 * The host is the master (decision "Compiler instances: handle API and
 * TED as master now, context later", rounds/first-release/decisions.md):
 * its main creates the compiler, runs its editor and ends the compiler,
 * in the original order of blitz2.s begin (design D4):
 *
 *   b2_runonstack(fn, arg, fromcli)     fn on the compiler's stack:
 *     the arrow images                  a host with the options requester:
 *                                       its first allocation, as in
 *                                       blitz2.s
 *     h = b2_create()                   the compiler's first allocations
 *     the editor's init                 the host's (where blitz2.s loads
 *                                       blitz2:ted)
 *     the version requester             a host that has one (b2_version)
 *     b2_load(h)                        the libraries, the object buffers
 *     the wait for its OK               the host's
 *     the program's runner              a host that runs programs
 *                                       (shared/progrun progrun_open): the
 *                                       panic signal, the debug module
 *     the editor's main loop            the host's, with b2_compile,
 *                                       b2_writeexe, b2_writeresident,
 *                                       b2_reloadlibs, b2_eval,
 *                                       b2_loadxtra, b2_savextra,
 *                                       b2_options, b2_setoptions,
 *                                       b2_firsttype ...;
 *                                       for a run of the program
 *                                       b2_program, around it
 *                                       b2_directbegin and b2_directend
 *     the editor's teardown             the host's
 *     b2_destroy(h)                     the compiler's cleanup
 *
 * The library shows nothing of its own and holds no UI (D-040): out of
 * memory is a status (B2_NOMEM) the calls return, the host decides what
 * to show.  The editor services the library still calls are in b2host.h
 * (until #1278).  One instance at a time: the instance is a static object
 * of the library (#1277 moves the compiler's globals into it).
 */
#ifndef BLITZ2_B2API_H
#define BLITZ2_B2API_H

#include <exec/types.h>
#include <dos/dos.h>

struct token;
struct editem;

/** @brief The bit of an options word (struct b2options) that says
 *         "selected" (of the icon byte too). */
#define B2OPT_ON 0x0080

/** @brief The values of b2options.warnings.  Read by bits: B2OPT_ON
 *         clear - off; both bits of WARNOPT_ERRORS - errors; else on.
 *         $0080, the word in every .xtra of the original, is on. */
#define WARNOPT_OFF    0x0000
#define WARNOPT_ON     B2OPT_ON
#define WARNOPT_ERRORS 0x0180

/** @brief The indexes of b2options.bufsize. */
enum {
    B2BUF_OBJECT,                       /* Object Buffer */
    B2BUF_LIBS,                         /* Libs Buffer */
    B2BUF_SYSTEM,                       /* System Buffer */
    B2BUF_DATA,                         /* Data Buffer */
    B2BUF_MACRO,                        /* Macro Buffer */
    B2BUF_STRING,                       /* String Buffer */
    B2BUF_COUNT
};

/** @brief The number of residents. */
#define MOSTRES 8

/** @brief A resident of the options. */
struct b2resident {
    char name[64];                      /* file name; empty: none */
    BPTR seg;                           /* the loaded resident, 0: none; the
                                           compiler's own */
};

/**
 * @brief The compiler's options, in the order and with the sizes of the
 *        fixed part of an .xtra file (docs/formats.md 1.1), which is
 *        this structure byte by byte.
 *
 * A switch is the whole 16-bit word of the file - the original stores the
 * Flags of the option's gadget -, B2OPT_ON its only bit the compiler
 * reads (and the second one of warnings).  The other bits are kept as
 * loaded, so that an .xtra is saved with the bytes it had.
 */
struct b2options {
    UBYTE version;                      /* of the .xtra; 1 when saved */
    UBYTE icon;                         /* create icons for executables */
    UWORD runerrors;                    /* runtime error debugger */
    UWORD debugger;                     /* old, without effect */
    UWORD longarrays;                   /* old, without effect */
    UWORD expandmacros;                 /* old, without effect */
    UWORD quotedmacros;                 /* old, without effect */
    UWORD smallest;                     /* make smallest code */
    UWORD debuginfo;                    /* create debug info for executables */
    UWORD autorun;                      /* auto run */
    UWORD intcheck;                     /* interrupt checking, read by nothing */
    UWORD asmcheck;                     /* assembler checking */
    UWORD ovfcheck;                     /* overflow checking */
    UWORD warnings;                     /* WARNOPT_* */
    UWORD oldintcheck;                  /* intcheck of a version 0 file */
    UWORD oldovfcheck;                  /* ovfcheck of a version 0 file */
    LONG bufsize[B2BUF_COUNT];          /* the buffer sizes in bytes */
    struct b2resident residents[MOSTRES];
    char exepath[192];                  /* the executable's directory ... */
    char exename[192];                  /* ... and name */
    UBYTE cliarg[128];                  /* CLI argument; not in version 0 */
};

/**
 * @brief Runs fn(arg) on a stack of the compiler's own if the stack of
 *        the start is too small for the compiler.
 *
 * The C expression evaluator recurses far deeper than blitz2.s (main.c,
 * COMPILERSTACK, Fixed #1080): when the stack of the start (the CLI
 * command's stack, or the process's from the Workbench) is smaller than
 * COMPILERSTACK, a stack of that size is allocated and fn runs on it
 * (glue.h stackcall); else fn runs on the stack of the start.  Sets the
 * limit of the stack check (stackcheck.h).  The editor runs on the same
 * stack; the stack size handed to the compiled programs is the host's.
 * Runs before b2_create, outside an instance.
 *
 * @param fn        the host's session (b2_create ... b2_destroy, the editor)
 * @param arg       fn's argument
 * @param fromcli   TRUE when started from the CLI (its stack is the
 *                  command's, cli_DefaultStack), FALSE from the Workbench
 * @return fn's result; RETURN_FAIL if the stack cannot be allocated (a
 *         notice on the console when started from the CLI)
 */
int b2_runonstack(int (*fn)(APTR), APTR arg, BOOL fromcli);

/** @brief A compiler instance (opaque; b2_create). */
struct b2;

/** @brief The status of a call: B2_OK done; B2_NOMEM out of memory on the way
 *         (the call did what it could, as blitz2-c does after the notice:
 *         the start goes on without what could not be allocated, a
 *         compile has ended at its error); B2_ERROR an error, which was shown
 *         (reported: b2host.h host_message; only the calls that name
 *         B2_ERROR return it); B2_BUSY the compiled program runs
 *         (b2_directbegin) and the call did nothing.  Every call that would
 *         change the program, its symbols, its buffers or the options
 *         returns B2_BUSY then: b2_compile, b2_writeexe,
 *         b2_writeresident, b2_reloadlibs, b2_setoptions, b2_setlibmax,
 *         b2_loadxtra and b2_eval.  The calls that only read stay
 *         allowed. */
typedef enum { B2_OK, B2_NOMEM, B2_ERROR, B2_BUSY } B2STATUS;

/**
 * @brief Creates the compiler instance: blitz2.s begin up to the macro
 *        buffer.
 *
 * The token count, the inline assembler's table, mathffp.library, the
 * constant buffer, the macro buffer (stages fail0 to fail2a).  Allocates nothing for
 * the instance itself (a static object), so the allocations of the start
 * are the original's in number and order (the images of the options
 * requester, the first, are the host's).
 *
 * @return the instance; NULL if an allocation failed (what was allocated
 *         is released again; the program ends with -1 as blitz2.s's
 *         returncode) or an instance exists already
 */
struct b2 *b2_create(void);

/**
 * @brief Loads the compiler's files after the host's editor init: the
 *        library files, the object buffers (blitz2.s begin from `clr
 *        returncode` to makeiallox).
 *
 * A host with a version requester opens it directly before, as blitz2.s
 * does, and waits for its OK behind this call.  The mouse pointer is the
 * busy one afterwards (b2host.h B2PHASE_LOADING).
 *
 * @param h  the instance
 * @return B2_NOMEM if memory ran out (the start goes on without the
 *         library that could not be loaded, or without object buffers,
 *         which the first compile allocates again; #369, #1008): the host
 *         reports it now, where blitz2-c showed the notice
 */
B2STATUS b2_load(struct b2 *h);

/**
 * @brief Destroys the instance: blitz2.s begin's cleanup after the
 *        editor (from .skip to fail0), from the stage the start reached.
 *
 * The host's editor is torn down before (blitz2.s fail3 unloads the
 * editor in the middle of this cleanup; the editor's teardown is the
 * host's own).
 *
 * @param h  the instance (from b2_create)
 * @return the compiler's return code (asm returncode, blitz2.s:1285): 0
 *         after b2_load, -1 before
 */
WORD b2_destroy(struct b2 *h);

/**
 * @brief Compiles the source for running (COMPILE AND RUN without the run,
 *        blitz2.s menu0); b2_program describes the program then.
 *
 * @param h         the instance
 * @param first     the editor's first line (a pseudo node whose next is
 *                  the first line of the source)
 * @param numlines  the number of lines of the source
 * @param columns   the width of the host's progress bar in cells
 *                  (b2host.h host_progress)
 * @param stop      the stop variable of a compile, or NULL: it cannot be
 *                  stopped.  The host owns it: a static, 0 when the compile
 *                  starts, set to another value to stop it, at any time, also
 *                  from an exception or another task.  The compiler only
 *                  reads it, before every statement; when it is set, it asks
 *                  host_stopped (b2host.h), and the compile ends as at
 *                  an error, without a message
 * @param debugger  the variable with the debug module (blitz2.s dseg: a BPTR
 *                  of LoadSeg), or NULL: none.  Only for a compile for running
 *                  with the runtime error debugger: the program hands the
 *                  module to dhandlerlib, which starts it (0: the program runs
 *                  without it).  The host loads it before the compile; when it
 *                  loads another one later, it writes that into the program
 *                  before the next start (b2program.debugger)
 * @param menuret   -1, or the line of an error for the editor to show (asm
 *                  menuret)
 * @return B2_BUSY while the program runs (menuret -1); B2_NOMEM if memory
 *         ran out: the compile ended at the error "Out of Memory" (the line
 *         in menuret), or object buffers could not be allocated; the host
 *         got no message for it
 */
B2STATUS b2_compile(struct b2 *h, struct editem *first, UWORD numlines, UWORD columns,
                    const volatile WORD *stop, const BPTR *debugger, UWORD *menuret);

/**
 * @brief Loads all libraries again: deflibs, acidlibs and those of
 *        blitz2:userlibs (RELOAD ALL LIBS, blitz2.s menu8).
 *
 * The token list (b2_toklist) has their nodes in place of those of the
 * libraries before: a host drops the nodes it has kept.
 *
 * @param h  the instance
 * @return B2_NOMEM if a library could not be allocated; B2_BUSY while the
 *         program runs
 */
B2STATUS b2_reloadlibs(struct b2 *h);

/**
 * @brief Compiles the source and writes the executable (CREATE EXECUTABLE,
 *        blitz2.s menu1), with "make smallest code" whatever the options
 *        say, and its icon if they ask for one.
 *
 * The name the user was asked for is an option (b2options.exepath and
 * exename, stored in an .xtra), which the host sets with b2_setoptions.
 *
 * @param h         the instance
 * @param name      the executable's full name; its buffer has room for
 *                  ".info" behind it (the icon's name is made there, the
 *                  name is as before afterwards)
 * @param first     the editor's first line, as for b2_compile
 * @param numlines  the number of lines of the source
 * @param columns   the width of the host's progress bar, as for b2_compile
 * @param stop      the stop variable or NULL, as for b2_compile
 * @param menuret   -1, or the line of an error for the editor to show
 * @return B2_NOMEM, B2_BUSY as for b2_compile
 */
B2STATUS b2_writeexe(struct b2 *h, char *name, struct editem *first, UWORD numlines,
                     UWORD columns, const volatile WORD *stop, UWORD *menuret);

/**
 * @brief Whether there is something to make a resident of: a macro, a type
 *        or a constant of the last compile or of the residents loaded.
 * @param h  the instance
 * @return FALSE: CREATE RESIDENT does nothing, the host asks for no name
 */
BOOL b2_hasresident(struct b2 *h);

/**
 * @brief Writes the macros, types and constants as a resident (CREATE
 *        RESIDENT, blitz2.s menu5).
 * @param h     the instance
 * @param name  the file; nothing happens if it cannot be created
 * @return B2_NOMEM, B2_BUSY as for b2_compile
 */
B2STATUS b2_writeresident(struct b2 *h, const char *name);

/**
 * @brief The value of a constant expression (the calculator, blitz2.s
 *        menu7).
 *
 * Starts like a compile with the compiler's state reset (setcvars), as in
 * blitz2.s.  An error leaves the compiler usable for the next call.
 * Whether there is a program to run (b2_program) and where the lines of
 * direct mode go (b2_directbegin) does not change.
 *
 * @param h      the instance
 * @param line   the expression, tokenised as a source line
 * @param value  its value, unchanged after an error
 * @return B2_ERROR for an error in the expression (shown), B2_NOMEM,
 *         B2_BUSY while the program runs
 */
B2STATUS b2_eval(struct b2 *h, const UBYTE *line, LONG *value);

/** @brief A type of the program, as data (VIEW NEWTYPES, blitz2.s menu6).
 *         Valid, with its name, until the next call that compiles, loads
 *         an .xtra or changes the residents. */
struct b2type {
    const char *name;
    BOOL newtype;                       /* has fields (b2_firstfield) */
    const void *node;                   /* the compiler's own */
};

/** @brief The bits of b2field.flags. */
enum {
    B2FIELD_POINTER = 1,                /* a pointer: *name ... */
    B2FIELD_ARRAY = 2,                  /* name[size] */
    B2FIELD_AT = 4                      /* ... written @name */
};

/** @brief A field of a type, as data; valid as long as the type. */
struct b2field {
    const char *name;
    struct b2type type;
    UWORD flags;                        /* B2FIELD_* */
    UWORD size;                         /* with B2FIELD_ARRAY */
    const void *node;                   /* the compiler's own */
};

/**
 * @brief The first NEWTYPE: of the residents, then of the last compile.
 * @param h  the instance
 * @param t  the type
 * @return FALSE if there is none (t is unchanged)
 */
BOOL b2_firsttype(struct b2 *h, struct b2type *t);

/**
 * @brief The NEWTYPE behind t.
 * @param h  the instance
 * @param t  a type of b2_firsttype, b2_nexttype or b2_findtype; the next
 *           one afterwards
 * @return FALSE if there is none (t is unchanged)
 */
BOOL b2_nexttype(struct b2 *h, struct b2type *t);

/**
 * @brief The NEWTYPE with a name.
 * @param h     the instance
 * @param name  the name, without the dot
 * @param t     the type
 * @return FALSE if there is none (t is unchanged)
 */
BOOL b2_findtype(struct b2 *h, const char *name, struct b2type *t);

/**
 * @brief The first field of a type.
 * @param h  the instance
 * @param t  the type
 * @param f  the field
 * @return FALSE if it has none (f is unchanged)
 */
BOOL b2_firstfield(struct b2 *h, const struct b2type *t, struct b2field *f);

/**
 * @brief The field behind f.
 * @param h  the instance
 * @param f  a field of b2_firstfield or b2_nextfield; the next one afterwards
 * @return FALSE if there is none (f is unchanged)
 */
BOOL b2_nextfield(struct b2 *h, struct b2field *f);

/**
 * @brief The compiler's options as they are now (those of the start:
 *        b2_create).
 * @param h  the instance
 * @return the options, the compiler's own: a host copies them, changes
 *         its copy and hands it over with b2_setoptions
 */
const struct b2options *b2_options(struct b2 *h);

/** @brief What b2_setoptions is to apply besides the options themselves. */
enum {
    B2SET_BUFFERS = 1,                  /* bufsize: new buffers */
    B2SET_RESIDENTS = 2                 /* residents: load them again */
};

/**
 * @brief Sets the compiler's options (blitz2.s optsdone).
 *
 * With B2SET_BUFFERS the object buffers and the macro buffer are
 * allocated in the new sizes, then with B2SET_RESIDENTS the residents are
 * unloaded and those of the options loaded (their errors are shown).
 * Not during a compile.
 *
 * @param h     the instance
 * @param opts  the options; the seg of a resident is ignored, the
 *              compiler keeps its own
 * @param what  B2SET_* for what has changed, 0 for neither
 * @return B2_NOMEM if a buffer or a resident could not be allocated (#336,
 *         #1176); the options are set nevertheless; B2_BUSY while the program
 *         runs: they are not set
 */
B2STATUS b2_setoptions(struct b2 *h, const struct b2options *opts, UWORD what);

/**
 * @brief The number of library objects with a maximum (Object Maximums).
 * @param h  the instance
 * @return the number; their indexes are 0 to it - 1, in the order of the
 *         libraries
 */
WORD b2_libmaxs(struct b2 *h);

/**
 * @brief The maximum of a library object.
 * @param h    the instance
 * @param n    the object's index
 * @param max  its maximum
 * @return the object's name ("Screen"); NULL if there is no object n
 */
const char *b2_libmax(struct b2 *h, WORD n, UWORD *max);

/**
 * @brief Sets the maximum of a library object, for the next compile; no
 *        part of struct b2options and not reset by b2_setoptions.
 * @param h    the instance
 * @param n    the object's index (nothing happens if there is none)
 * @param max  the new maximum
 * @return B2_BUSY while the program runs, else B2_OK
 */
B2STATUS b2_setlibmax(struct b2 *h, WORD n, UWORD max);

/**
 * @brief Loads the compiler's settings from an .xtra file (blitz2.s
 *        loadxtra): the options, the CLI argument, the library maxima,
 *        then the residents.
 * @param h   the instance
 * @param fh  the open .xtra file, at the compiler's part
 * @return B2_NOMEM if the object buffers, the macro buffer or a resident
 *         could not be allocated (#336, #1176); B2_BUSY while the program runs,
 *         nothing is read
 */
B2STATUS b2_loadxtra(struct b2 *h, BPTR fh);

/**
 * @brief Saves the compiler's settings into an .xtra file (blitz2.s
 *        savextra).
 * @param h   the instance
 * @param fh  the open .xtra file, at the compiler's part
 */
void b2_savextra(struct b2 *h, BPTR fh);

/** @brief The compiled program, for the host that runs it (b2_program). */
struct b2program {
    APTR start;                         /* where it was compiled: it runs there,
                                           without relocation */
    ULONG length;                       /* its bytes, without the place behind
                                           it for the lines of direct mode */
    ULONG space;                        /* the bytes of the whole block from
                                           start on: the program, the lines of
                                           direct mode, the libraries in it */
    APTR entry;                         /* where it begins (JSR) */
    BPTR *debugger;                     /* where it holds the debug module of
                                           b2_compile, NULL: nowhere.  A host
                                           that has loaded another module since
                                           writes it there before the start */
    BOOL closeed;                       /* CloseEd: the editor's screen is
                                           closed while it runs */
    BOOL nocli;                         /* NoCli: it gets no console */
};

/**
 * @brief The program of the last compile for running (b2_compile).
 *
 * The memory is the compiler's: it stays as it is until the next call that
 * returns B2_BUSY while a program runs.  The host starts the program between
 * b2_directbegin and b2_directend, in a process of its own (shared/progrun,
 * with the registers it expects).
 *
 * @param h  the instance
 * @param p  the program
 * @return FALSE if there is none (p is unchanged): the last compile ended
 *         with an error, or the object buffers were replaced since
 */
BOOL b2_program(struct b2 *h, struct b2program *p);

/** @brief The bytes of its stack the task that called b2_directbegin may use
 *         below that call until b2_directend (main.c DIRWAITRESERVE). */
#define B2DIRECT_WAITSTACK 2048

/**
 * @brief The compiled program is about to run: direct mode is available, and
 *        the calls that would change the program return B2_BUSY.
 *
 * The compiler takes the place for the code of the lines, behind the
 * program, and lends the idle part of its own stack to their compile (#1268).
 * So, until b2_directend, the calling task (that of b2_create) waits for the
 * program in the function that made this call, or below it, with at most
 * B2DIRECT_WAITSTACK bytes of stack.
 *
 * @param h  the instance
 * @return FALSE if there is no valid program (the last compile ended with an
 *         error, or the object buffers were replaced since) or one runs
 *         already: nothing has changed, no b2_directend
 */
BOOL b2_directbegin(struct b2 *h);

/** @brief A line of direct mode (b2_direct). */
struct b2direct {
    UBYTE *line;                        /* the text with its NUL; tokenised in
                                           place (b2host.h host_tokenise) */
    APTR locals, globals;               /* the variables of the procedure the
                                           program is in, as debuglib gives
                                           them; both NULL: the main program */
    WORD blitzmode;                     /* 0: Amiga mode */
    APTR ret;                           /* where the code goes on at its end
                                           (JMP) */
    APTR code;                          /* result: the code, NULL after an
                                           error */
    const char *error;                  /* result: the error's text, NULL
                                           without one */
};

/**
 * @brief Compiles a line in the context of the program that runs: its
 *        variables and types, the locals of its procedure.
 *
 * Called in the program's task (from the handler of the debugger's trap);
 * the code is executable on return (the caches are flushed), and the caller
 * runs it, with the program's registers and on the program's stack.  An
 * error is not shown (no host_message): the debugger shows its text.  Out of
 * memory is such an error too.
 *
 * @param h  the instance
 * @param d  the line and the result
 * @return B2_OK, or B2_ERROR with the text in d->error, also when no program
 *         runs: nothing is compiled then
 */
B2STATUS b2_direct(struct b2 *h, struct b2direct *d);

/**
 * @brief The program has ended, could not be started or was removed, also in
 *        the middle of b2_direct (!PANIC!): the compiler has its own state
 *        back and takes every call again.
 *
 * By the task that called b2_directbegin.  Nothing happens if no program
 * runs.
 *
 * @param h  the instance
 */
void b2_directend(struct b2 *h);

/**
 * @brief The first node of the token list of the program's mode
 *        (blitz2.s tokens), the libraries' name blocks behind it once
 *        b2_load has loaded them.
 * @param h  the instance
 * @return the first node
 */
struct token *b2_toklist(struct b2 *h);

/**
 * @brief The help text of a library token, read from its library file
 *        (change acidlibs-on-demand, design D6).
 *
 * The compiler keeps the headers of acidlibs and deflibs without their
 * help texts: the token list has the empty text for their tokens, and the
 * editor asks for it here when it shows a help text.  Opens and closes
 * the file itself; works after RELOAD ALL LIBS.  Shows nothing.
 *
 * @param h      the instance
 * @param token  the token (as in the token list's node)
 * @param buf    the text, with its NUL
 * @param size   the bytes of buf; a longer text is cut to size - 1
 * @return the length of the text in buf; 0: none - not a token of
 *         acidlibs or deflibs, no help text, or the file cannot be
 *         opened, has changed since the libraries were loaded, cannot be
 *         read, or memory ran out
 */
ULONG b2_helptext(struct b2 *h, UWORD token, char *buf, ULONG size);

/**
 * @brief Keep the help texts in the headers of acidlibs and deflibs (a
 *        test option of the headless editor, shared/edstub: the headers
 *        as in the file stay testable; change acidlibs-on-demand, design
 *        D5).
 *
 * Applies to every load of the libraries from then on (b2_load, RELOAD
 * ALL LIBS); the default is FALSE, the help texts left out.
 *
 * @param h     the instance
 * @param keep  TRUE: the headers as in the file
 */
void b2_keephelp(struct b2 *h, BOOL keep);

/**
 * @brief The version of the compiler, "2.10" (blitz2.s version), for a
 *        host's version requester.
 */
extern const char b2_version[5];

/**
 * @brief The four characters of the source the editor must know: colon,
 *        quote, label and remark (':', '"', '.', ';').
 */
extern const char b2_chars[4];

#endif
