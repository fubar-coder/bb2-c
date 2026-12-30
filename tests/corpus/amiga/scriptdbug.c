/*
 * scriptdbug - a scripted debugger module: staged as blitz2:defaultdbug
 * (`defaultdbug = "@SCRIPTDBUG@"` of a test with `editor-run = "on"`), it
 * types direct-mode lines into a program that runs from the editor, as a
 * user would with the debugger's EXECUTE.
 *
 * The script is CORPUS:dbgscript, the lines in the form blitz2 compiles
 * them: a tokenised source, each line ended by a 0 byte (what `tedsrc
 * tok` writes; the build tokenises a test's text script into the test
 * data, cmake/basic-test-model.cmake basic_test_debugger_script).  The
 * lines are handed over as they are: tedstub, the editor of the test
 * runs, does not tokenise a direct-mode line (TED does).  An empty line is
 * a line of its own (a single 0 byte); at most 64 lines of 8 KB in all.
 *
 * How the lines run: the module installs its handlers (debuglib
 * dosethandler) and stops the program at its next statement (dostop).
 * At every stop debuglib calls the wait handler; it queues the next line
 * of the script (doexecute), debuglib compiles and runs it in direct
 * mode and calls the wait handler again.  When the script is done, the
 * wait handler queues nothing and the program goes on; every later stop
 * goes on at once.  A line `-` alone lets the program go on too: the lines
 * behind it run when it waits again, at its next Stop.  A runtime error is
 * not waited at: its stop goes on like any other, and after 8 of them in
 * one run (the program start's "Interrupted" counts) the program is ended
 * (doquit), as at once after an exception (the supervisor handler): such a
 * run does not hang.
 *
 * The log CORPUS:scriptdbug.log has a line per event: `start N` (the
 * lines read, -1: no script), `exec TEXT` (a queued line; `exec -`: the
 * program goes on), `out TEXT` (output or error message of a direct-mode
 * line), `user TEXT` (a stop with a message), `super TEXT` (an exception),
 * `quit`, `end`.  The failed run of a test keeps it in its run directory.
 *
 * Load file of the debugger interface (dhandlerlib, libs/acidlibs/
 * dhandlerlib.c): its process calls the first byte of the first hunk
 * (BADDR(seglist)+4) with tc_UserData = dhandlerlib's ltable, the calls
 * l0..l8 into debuglib ($D500..$D508); the handler table is debuglib's
 * struct handlers.  start below is the first code of the link (checked
 * after every link: hunkcheck start); no C runtime (-nostdlib, no
 * libgcc: no 32-bit multiply or divide).
 */
#include <exec/types.h>
#include <exec/tasks.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/dos.h>

struct ExecBase *SysBase;
struct DosLibrary *DOSBase;

#define MAXLINES 64
#define MAXUSER 8

/* ltable entries (dhandlerlib l0..l8 = debuglib $D500..) */
enum { L_DOSTOP = 1, L_DOSETHANDLER = 2, L_DOEXECUTE = 5, L_DOQUIT = 6 };

ULONG sd_ret_a0;
static APTR *ltable;
static APTR table[8];
static UWORD pflag;
static struct Task *dbgtask;
static volatile UWORD done;
static char lines[8192];
static char *linep[MAXLINES];
static int nlines, cur;
static int nuser;

void sd_main(void);
ULONG sd_call(APTR fn, ULONG a0, ULONG d0);
void sd_state(void), sd_super(void), sd_user(void), sd_wait(void), sd_eval(void), sd_clean(void),
    sd_none(void);

/* start: the module's entry (hunk offset 0); the handlers: a0 = the
   argument, d2-d7/a2-a6 kept (the C code keeps them; debuglib's
   callhandler needs a3-a5); the state handler (supervisor, every new line)
   returns Z = 1 (go on), the wait handler d0 = 0. sd_call(fn, a0, d0)
   calls an ltable entry and keeps the a0 it returns in sd_ret_a0. */
__asm__(
"   .text\n"
"   .even\n"
"   .globl  _start\n"
"_start:\n"
"   jmp     _sd_main\n"
"   .globl  _sd_call\n"
"_sd_call:\n"
"   movem.l d2-d7/a2-a6,-(sp)\n"
"   move.l  48(sp),a1\n"
"   move.l  52(sp),a0\n"
"   move.l  56(sp),d0\n"
"   jsr     (a1)\n"
"   move.l  a0,_sd_ret_a0\n"
"   movem.l (sp)+,d2-d7/a2-a6\n"
"   rts\n"
"   .globl  _sd_state,_sd_none,_sd_super,_sd_user,_sd_wait,_sd_eval,_sd_clean\n"
"_sd_state:\n"
"   cmp.w   d0,d0\n"
"   rts\n"
"_sd_none:\n"
"   rts\n"
"_sd_super:\n"
"   move.l  a0,-(sp)\n"
"   jsr     _sd_super_c\n"
"   addq.l  #4,sp\n"
"   rts\n"
"_sd_user:\n"
"   move.l  a0,-(sp)\n"
"   jsr     _sd_user_c\n"
"   addq.l  #4,sp\n"
"   rts\n"
"_sd_eval:\n"
"   move.l  a0,-(sp)\n"
"   jsr     _sd_eval_c\n"
"   addq.l  #4,sp\n"
"   rts\n"
"_sd_wait:\n"
"   jsr     _sd_wait_c\n"
"   moveq   #0,d0\n"
"   rts\n"
"_sd_clean:\n"
"   jsr     _sd_clean_c\n"
"   rts\n");

/* one line of the log: KIND, a blank, TEXT (up to its 0 byte, at most
   200 characters), a line feed */
static void sdlog(const char *kind, const char *text)
{
    static char b[256];
    int n = 0;
    BPTR f;

    while (*kind)
        b[n++] = *kind++;
    if (text) {
        b[n++] = ' ';
        while (*text && n < 250)
            b[n++] = *text++;
    }
    b[n++] = '\n';
    if (!DOSBase)
        return;
    f = Open((CONST_STRPTR)"CORPUS:scriptdbug.log", MODE_READWRITE);
    if (f) {
        Seek(f, 0, OFFSET_END);
        Write(f, b, n);
        Close(f);
    }
}

static void quit(void)
{
    sdlog("quit", 0);
    sd_call(ltable[L_DOQUIT], 0, 0);
}

void sd_eval_c(const char *t)
{
    sdlog("out", t);
}

void sd_user_c(const char *t)
{
    sdlog("user", t ? t : "");
    if (++nuser >= MAXUSER)
        quit();
}

void sd_super_c(const char *t)
{
    sdlog("super", t ? t : "");
    quit();
}

void sd_wait_c(void)
{
    if (cur < nlines) {
        sdlog("exec", linep[cur]);
        if (linep[cur][0] == '-' && !linep[cur][1]) {
            cur++;
            return;
        }
        sd_call(ltable[L_DOEXECUTE], (ULONG)linep[cur++], 0);
    }
}

void sd_clean_c(void)
{
    sdlog("end", 0);
    done = 1;
    Signal(dbgtask, SIGBREAKF_CTRL_C);
}

void sd_main(void)
{
    BPTR f;
    LONG n = -1, i;

    nuser = 0;  /* per run: the module stays loaded between runs */
    SysBase = *(struct ExecBase **)4;
    dbgtask = FindTask(0);
    ltable = (APTR *)dbgtask->tc_UserData;
    DOSBase = (struct DosLibrary *)OpenLibrary((CONST_STRPTR)"dos.library", 0);
    if (DOSBase && (f = Open((CONST_STRPTR)"CORPUS:dbgscript", MODE_OLDFILE))) {
        n = Read(f, lines, sizeof lines - 1);
        Close(f);
    }
    if (n > 0) {
        lines[n] = 0;
        for (i = 0; i < n && nlines < MAXLINES; ) {
            linep[nlines++] = lines + i;
            while (i < n && lines[i])
                i++;
            i++;
        }
    }
    if (n < 0) {
        sdlog("start", "-1");
    } else {
        char num[3];
        int v = nlines, tens = 0;

        while (v >= 10) {
            v -= 10;
            tens++;
        }
        num[0] = (char)('0' + tens);
        num[1] = (char)('0' + v);
        num[2] = 0;
        sdlog("start", tens ? num : num + 1);
    }
    table[0] = sd_state;
    table[1] = sd_super;
    table[2] = sd_user;
    table[3] = sd_wait;
    table[4] = sd_eval;
    table[5] = sd_clean;
    table[6] = sd_none;
    table[7] = sd_none;
    Forbid();
    sd_call(ltable[L_DOSETHANDLER], (ULONG)table, (ULONG)&pflag);
    sd_call(ltable[L_DOSTOP], 0, 0);
    Permit();
    while (!done)
        Wait(SIGBREAKF_CTRL_C);
    if (DOSBase)
        CloseLibrary((struct Library *)DOSBase);
}
