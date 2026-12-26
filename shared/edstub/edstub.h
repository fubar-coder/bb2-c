/*
 * edstub.h - a headless editor for the compiler (from bb2
 * compilerlauf/tedstub): an editor's services without a screen, and two
 * bindings of them to a compiler.
 *
 *   services.c   the services: requesters are counted and
 *                logged but never shown, the answer to "Not Enough Object
 *                Memory", DOS requesters are off; the log, the racing
 *                stripe, small helpers
 *   comdata.c,   the comdata binding: a load file that blitz2 loads as
 *   start.c      blitz2:ted (ted.s 1.1, blitz2.s 1.95): blitz2 LoadSeg()s
 *                it and calls hunk+4 (`outside`, start.c) with a1 =
 *                edstruct; it gets a0 = main entry, a1 = comdata (the
 *                table of the services; its getinput answers the requesters
 *                of the original compilers), then calls main (a0 = its
 *                argument, the file name).  For the original compilers
 *                (tedstub) and TED's oracle.  Built without any C runtime
 *                (-nostdlib, -ffreestanding): no startup code, no libc, no
 *                libgcc - no 32 bit multiplication or division
 *   direct.c     the direct binding: linked with the compiler library
 *                (b2api.h) into one program, the master of the compiler
 *                (edstub_session; tedstub-c, blitz2-compiler)
 *   run.c        running the compiled program (shared/progrun) on the direct
 *                binding: tedstub-c only, with its session
 *
 * A program on a binding gets the compiler's token list and calls (the
 * compiler's calls below) and runs its own main (edstub_main) instead of
 * an editor; when that returns, the compiler quits.
 *
 * Runs on Kickstart 1.2 (V33) and later: only functions of V33 (no
 * CreateMsgPort, CreateIORequest, AllocDosObject ...; the helpers below
 * do what those do).
 */
#ifndef EDSTUB_H
#define EDSTUB_H

#include <stddef.h>
#include <exec/types.h>
#include <dos/dos.h>
#include "b2host.h"

/* ================================================ the program's part */

/**
 * @brief The program part, provided by the program on the frame.
 *
 * Called by the editor's main entry (edstub_run); when it returns, the frame
 * closes everything and the compiler quits.
 *
 * @param arg  the editor's argument (the file name the compiler got)
 */
void edstub_main(const char *arg);

/**
 * @brief The program's set-up, provided by the program on the frame.
 *
 * Called once the frame is ready, before the compiler goes on (loads its
 * libraries; the original compilers open the version requester too): the
 * place to set the hooks and edstub_quiet for what comes before
 * edstub_main.
 */
void edstub_init(void);

/* ======================================== the compiler's calls (binding) */

/**
 * @brief An item of the COMPILER menu (blitz2.s menu).  The comdata binding
 *        calls the compiler's menu, the direct one the calls of b2api.h and
 *        the session's runner (tedstub-c; blitz2-compiler: edstub_writeexe).
 * @param item      the item (blitz2.s menuadds: 0 COMPILE/RUN, 2 CREATE
 *                  EXECUTABLE ...)
 * @param first     the first line of the source (TED's line item)
 * @param numlines  the number of lines
 * @return the line of an error (menuret, 0-based), else -1
 */
WORD edstub_menu(UWORD item, APTR first, UWORD numlines);

/**
 * @brief Compiles the source and writes the executable (b2_writeexe); the
 *        direct binding only.
 * @param name      its name, with room for ".info" behind it
 * @param first     the first line of the source
 * @param numlines  the number of lines
 * @return as edstub_menu
 */
WORD edstub_writeexe(char *name, APTR first, UWORD numlines);

/**
 * @brief The compiler's loadxtra: its options from the .xtra file fh.
 * @param fh  the open file
 */
void edstub_loadxtra(BPTR fh);

/**
 * @brief The compiler's savextra: its options into the .xtra file fh.
 * @param fh  the open file
 */
void edstub_savextra(BPTR fh);

/**
 * @brief The compiler's token list: the first node (next.l, word.w,
 *        name), the libraries' tokens behind the compiler's own.
 * @return the first node
 */
APTR edstub_tokens(void);

/**
 * @brief The compiler's help text of a token whose help text in the
 *        token list is empty (b2_helptext; change acidlibs-on-demand).
 *
 * The direct binding asks the compiler; the comdata binding has no such
 * call (its compilers keep the help texts in the list): 0.
 *
 * @param token  the token
 * @param buf    the text, with its NUL
 * @param size   the bytes of buf
 * @return the length of the text, 0: none
 */
ULONG edstub_helptext(UWORD token, char *buf, ULONG size);

/**
 * @brief The n-th call of those the compiler refuses while the compiled
 *        program runs (b2api.h B2_BUSY), made as they come (the job run=
 *        of tedstub-c with api), and b2_program, which it does not refuse.
 *
 * In the task that waits for the program, so with little stack.  The last
 * one looks whether the options, an object maximum and the value of the
 * expression are as before and the files named in the calls do not exist.
 *
 * @param n       the call, from 0
 * @param result  what it returned: "ok", "nomem", "error", "busy", of the
 *                last one "same" or "changed"
 * @return its name; NULL: no more (the comdata binding has none)
 */
const char *edstub_refused(UWORD n, const char **result);

/**
 * @brief A line of direct mode compiled without the debugger's trap
 *        (b2_direct).
 * @param line   the line, changed
 * @param error  the compiler's error text, NULL without one
 * @return the code; NULL after an error (the comdata binding: always,
 *         without a text)
 */
APTR edstub_direct(UBYTE *line, const char **error);

/**
 * @brief The compiler's four characters of the source: colon, quote,
 *        label and remark.
 * @param chars  the four characters
 */
void edstub_chars(UBYTE chars[4]);

/**
 * @brief Back to the compiler as if the editor had quit (the binding's).
 *
 * Drops everything below the main entry's frame.  Only inside main.
 */
void edstub_abort(void) __attribute__((noreturn));

/**
 * @brief Announce TED-C's progress call to the compiler or not (the
 *        binding's).
 *
 * The comdata binding announces it (comdata+98 = 'TEDp') or not (0); the
 * direct binding has no announcement, its compiler always calls
 * host_progress (no effect).
 */
void edstub_set_progress(int on);

/**
 * @brief The bitmap of the racing stripe changed (the binding's): the
 *        comdata binding hands it to the compiler (comdata+36, +92).
 * @param bitmap   plane 0 of the bitmap
 * @param bmapmul  bytes per row
 */
void edstub_bind_bitmap(UBYTE *bitmap, UWORD bmapmul);

struct b2;

/** @brief Running the compiled program: shared/progrun, linked by run.c, the
 *         part of the direct binding only tedstub-c has. */
struct edstub_runner {
    void (*open)(ULONG stack);          /* progrun_open, behind b2_load */
    void (*close)(void);                /* progrun_close, before b2_destroy */
    void (*run)(struct b2 *h);          /* progrun_run, behind the compile */
    BOOL (*wantdbug)(struct b2 *h);     /* progrun_wantdbug, before it */
    BOOL (*loaddbug)(const char *name); /* progrun_loaddbug */
    const BPTR *dbug;                   /* progrun_dbug, for the compile */
};

/**
 * @brief The session of the direct binding (direct.c), the master of the
 *        compiler: b2_create, edstub_open and edstub_init (with
 *        edstub_arg; edstub_keephelp: b2_keephelp), b2_load,
 *        the runner's open, edstub_run, edstub_close, b2_destroy (b2api.h, design
 *        D4).  Out of memory returned by the compiler is the error
 *        "Out of Memory" (edstub_error).
 * @param stack     the stack size of the compiled programs
 * @param run       the part that runs programs, NULL: none (blitz2-compiler)
 * @param file      edstub_main's argument
 * @return the compiler's return code (b2_destroy), -1 if the start failed
 */
int edstub_session(ULONG stack, const struct edstub_runner *run, const char *file);

/* ============================================ the frame (services.c) */

/** @brief The width of the editor's window in pixels, and the progress bar's
 *         in cells, as TED computes it (screen.h progresscols). */
#define EDSTUB_WIDTH 640
#define EDSTUB_COLUMNS ((EDSTUB_WIDTH >> 3) - 7)

/**
 * @brief Opens the frame: the bitmap, the port of the requester window; DOS
 *        requesters off.
 * @return 1, or 0 if something is missing (nothing left open then)
 */
int edstub_open(void);

/**
 * @brief Runs edstub_main inside the editor's main entry and closes the
 *        frame behind it; an abort inside it ends up behind this call.
 * @param arg  the editor's argument
 */
void edstub_run(const char *arg);

/** @brief Closes what edstub_open opened (again: nothing). */
void edstub_close(void);

/**
 * @brief The job cannot go on: log "ABORT: why", the program's abort
 *        hook, then back to the compiler (edstub_abort) inside main,
 *        before main the process exits.
 * @param why  the reason
 */
void edstub_fail(const char *why) __attribute__((noreturn));

/**
 * @name Hooks of the program
 * NULL: the frame's default.
 * @{
 */
/** @brief ezfreq: the file name for the requester with this title, or NULL
 *         (default: cancelled). */
extern const char *(*edstub_ezfreq_hook)(const char *title);
/** @brief The compiler's error message (default: logged). */
extern void (*edstub_error_hook)(const char *msg);
/** @brief The phases of the compiler (b2host.h host_phase), the direct
 *         binding only. */
extern void (*edstub_phase_hook)(UWORD phase);
/** @brief tokone: tokenise the line (default: logged, line left as is). */
extern void (*edstub_tokone_hook)(UBYTE *line);
/** @brief Before the frame aborts inside main (compiler waits for input
 *         forever, extalloc of the original compiler failed): the program
 *         can log its result and free its data. */
extern void (*edstub_abort_hook)(const char *why);
/** @brief openio/closeio (ted.s: the console window of a program run from
 *         the editor): called in the program's process, before and after
 *         the program. */
extern void (*edstub_openio_hook)(void);
/** @copydoc edstub_openio_hook */
extern void (*edstub_closeio_hook)(void);
/** @brief getinput2 (the poll of the stop requester, blitz2.s:2828 chkrealstop):
 *         the id of the gadget hit, 0 = nothing (default: nothing). */
extern UWORD (*edstub_getinput2_hook)(void);
/** @} */

/** @brief The file requester: the name of edstub_ezfreq_hook, logged; NULL:
 *         cancelled. */
char *edstub_ezfreq(const char *title);

/** @brief The program's console opens and closes: edstub_openio_hook and
 *         edstub_closeio_hook. */
void edstub_openio(void);
/** @copydoc edstub_openio */
void edstub_closeio(void);

/**
 * @brief An error message for the editor (comdata+12): to edstub_error_hook,
 *        without one logged.
 * @param msg  the text
 */
void edstub_error(const char *msg);

/**
 * @brief The number of requesters open now (openreq not yet closed).
 * @return the depth of the requester stack
 */
int edstub_open_requests(void);

struct MsgPort;
/**
 * @brief The UserPort of the requester window.
 *
 * Its signal is the stop requester's exception (blitz2.s:2526 openstopreq;
 * the direct binding: during a run, run.c), a message there is "a gadget was
 * hit".
 *
 * @return the port
 */
struct MsgPort *edstub_req_port(void);

/** @brief Length of edstub_logname. */
#define EDSTUB_PATHLEN 256
/** @brief The log file's name; empty while there is none. */
extern char edstub_logname[EDSTUB_PATHLEN];

/**
 * @brief Log a line: to Output() and appended to the log file.
 *
 * Before there is a log file, the lines are kept and edstub_set_log()
 * writes them first.  The file is opened and closed for every line, so the
 * log survives a crash of the compiler.
 *
 * @param s  the line, without its line feed
 */
void edstub_log(const char *s);

/** @brief Non-zero: edstub_log does not write to Output() (a program with a
 *         console output of its own; the log file still gets the lines). */
extern int edstub_quiet;

/** @brief edstub_main's argument while edstub_init runs: set by the
 *         direct binding (its session has it from the start), NULL on
 *         the comdata binding (whose compiler hands it over only with the
 *         main entry). */
extern const char *edstub_arg;

/** @brief A test option, set by the program in edstub_init: non-zero, the
 *         compiler keeps the help texts in the headers of acidlibs and
 *         deflibs (b2_keephelp before b2_load; change acidlibs-on-demand),
 *         so that a compile with the headers as in the file stays
 *         testable.  The direct binding only; the original compilers of
 *         the comdata binding keep them anyway. */
extern int edstub_keephelp;

/**
 * @brief Set the log file: create it (a new file) and write the lines kept
 *        so far.
 * @param path  the file name (cut to EDSTUB_PATHLEN - 1 characters)
 * @return 1, or 0 if the file cannot be created (no log file then)
 */
int edstub_set_log(const char *path);

/**
 * @brief The busy pointer: sleepon sets it (1), pointeron clears it (ted.s:
 *        the window pointer; with the direct binding host_phase does); the frame shows nothing, it only keeps the
 *        state.
 */
extern int edstub_busy;

/**
 * @name Requesters
 * Nothing is shown: an open one counts (edstub_open_requests) and is logged
 * with its text.
 * @{
 */
/** @brief The requesters counted at the same time. */
#define EDSTUB_MAXREQ 8
/** @brief A requester opens: `openreq "TEXT"` in the log. */
void edstub_openreq(const char *text);
/** @brief The requester opened last closes. */
void edstub_closereq(void);
/**
 * @brief The answer to "Not Enough Object Memory Available!": 150 % four
 *        times per job, then cancel.
 * @param why  the reason for the log
 * @return B2BUFFERS_ENLARGE or B2BUFFERS_GIVEUP (b2host.h), the gadgets' ids
 */
UWORD edstub_buffers(const char **why);
/**
 * @brief Log an answer: `getinput "TEXT" -> gadget ID "LABEL" (WHY)`.
 * @param text   the requester's text
 * @param id     the gadget's id
 * @param label  its label; NULL: the requester has none
 * @param why    the reason
 */
void edstub_answered(const char *text, UWORD id, const char *label, const char *why);
/** @brief The questions of this job nobody knew (the comdata binding). */
extern int edstub_unexpected;
/** @} */

/** @brief A new job: the counters of the requester answers start again. */
void edstub_reset_requests(void);

/**
 * @name The racing stripe (#980)
 * The compiler's progress bar.  The original compiler XORs it into the
 * editor's bitmap (comdata+36, rows 0 to 9, comdata+92 bytes per row);
 * blitz2-c reports its cells through TED-C's progress call (host_progress;
 * through the comdata binding comdata+98 marker 'TEDp', +102 entry: d0
 * bar, d1 byte column).  By default the frame has a bitmap of 80 bytes
 * per row.
 * @{
 */
/**
 * @brief Give the compiler a bitmap of bmapmul bytes per row (comdata+92)
 *        with guard bytes before and after it, and record the stripe from
 *        now on (edstub_stripe_log).
 * @param bmapmul  bytes per row (at least 80)
 * @param guard    guard bytes before and after the bitmap
 * @return 1, or 0 if out of memory (the bitmap stays as it was)
 */
int edstub_set_bitmap(UWORD bmapmul, ULONG guard);

/**
 * @brief After a compile: log the stripe, then clear the bitmap, refill
 *        the guards and the counters.
 *
 * Lines (tab separated, with the job's id): `PROGRESS ID none` (no call)
 * or per bar with calls `PROGRESS ID bar N COUNTS` (the calls per column
 * from column 0, a digit each, '+' above 9, up to the last column called),
 * plus `PROGRESS ID bad N` for calls with a bar above 3 or a column
 * outside the row; `STRIPE ID none` (bitmap empty) or per row with set
 * bytes `STRIPE ID row R PICTURE` ('#' $FF, '.' 0, 'x' else, up to the
 * last byte not 0, columns 0 to 255); `GUARD ID ok` or `GUARD ID before N
 * after M` (bytes of the guards changed).  The picture and the guards are
 * those of the checkpoints openreq, closereq and the end of the job: the
 * fullest picture, the most changed guard bytes (with two passes the XORs
 * of the second undo those of the first; the requester of the second pass
 * opens between them).  Nothing without edstub_set_bitmap.
 *
 * @param id  the job's id
 */
void edstub_stripe_log(const char *id);
/** @} */

struct IORequest;
/**
 * @brief A message port with a signal of its own, with Kickstart 1.x calls
 *        (CreateMsgPort of V36).
 * @return the port, or NULL if out of memory or signals
 */
struct MsgPort *edstub_create_port(void);

/**
 * @brief Free a port of edstub_create_port() and its signal.
 * @param port  the port (NULL: nothing)
 */
void edstub_delete_port(struct MsgPort *port);

/**
 * @brief An IO request for a port, with Kickstart 1.x calls
 *        (CreateIORequest of V36).
 * @param port  the reply port (NULL: fails)
 * @param size  the size of the request in bytes (cleared)
 * @return the request, or NULL if port is NULL or out of memory
 */
struct IORequest *edstub_create_ioreq(struct MsgPort *port, ULONG size);

/**
 * @brief Free a request of edstub_create_ioreq() (as DeleteIORequest: the
 *        node's successor and io_Device set to -1 first).
 * @param io  the request (NULL: nothing)
 */
void edstub_delete_ioreq(struct IORequest *io);

/**
 * @name Small string helpers
 * No C library in the comdata binding; the same helpers in both.
 * @{
 */
/** @brief The length of the string s. */
ULONG edstub_strlen(const char *s);
/** @brief 1 if the strings are equal, else 0. */
int edstub_streq(const char *a, const char *b);
/** @brief 1 if s starts with pre, else 0. */
int edstub_prefix(const char *s, const char *pre);
/** @brief Copy s to d, at most max - 1 characters and the 0 (nothing if
 *         max is 0). */
void edstub_strcpy(char *d, const char *s, ULONG max);
/** @brief Append s to d; max is the size of all of d (as edstub_strcpy). */
void edstub_strcat(char *d, const char *s, ULONG max);
/** @brief u / 10 without libgcc (no @__udivmodsi4 in a -nostdlib build); the
 *         remainder to *rem. */
ULONG edstub_udiv10(ULONG u, ULONG *rem);
/** @} */

/**
 * @brief A bounded string builder: buf of max bytes, len used, always
 *        0-terminated (what does not fit is dropped).
 */
struct sb {
    char *buf;
    ULONG len, max;
};

/** @brief Append the character c. */
void sbc(struct sb *b, char c);
/** @brief Append the string s ("(null)" for NULL). */
void sbs(struct sb *b, const char *s);
/** @brief Append v in decimal. */
void sbn(struct sb *b, LONG v);
/** @brief Append the low digits hex digits of v, upper case. */
void sbx(struct sb *b, ULONG v, int digits);
/** @brief Append s quoted, controls (< 32 and 127) as \\xNN. */
void sbq(struct sb *b, const char *s);

/* ================================= the comdata binding only (comdata.c) */

/**
 * @brief The register frame of the stubs in start.c (movem d0-d7/a0-a6).
 */
struct regs {
    ULONG d[8];
    ULONG a[7];
};

/**
 * @brief The compiler's edstruct (blitz2.s 274; ted.s `outside` copies its
 *        14 words).
 */
struct edstruct {
    APTR tokens;                /* first node: next.l, word.w, name */
    APTR menus;
    APTR loadxtra;              /* d7 = file handle, a6 = DOSBase */
    APTR savextra;
    APTR menu;                  /* menu callback: d6 = item */
    APTR cleanup;
    UBYTE colon, quote, label, remark;
};

/** @brief The edstruct blitz2 passed to `outside` (a1). */
extern struct edstruct *edstub_ed;

/**
 * @brief Call code that may change every register (compiler callbacks, TED
 *        routines).
 *
 * Loads d0-d7/a0-a6 from *r, calls fn and stores all registers back into
 * *r.
 *
 * @param fn  the routine to call
 * @param r   the registers: in before the call, out after it
 * @return d0 after the call
 */
ULONG edstub_callregs(APTR fn, struct regs *r);

/**
 * @name Small libc replacements of the comdata binding
 * memset/memcpy for the compiler as well.
 * @{
 */
void *memset(void *d, int c, size_t n);
void *memcpy(void *d, const void *s, size_t n);
/** @} */

#endif
