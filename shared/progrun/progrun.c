/*
 * progrun.c - see progrun.h: blitz2.s:1528 loaddmod, 1605 menu10, 1688
 * runtheprog, 1734 calcvbr.
 */
#include <exec/execbase.h>
#include <exec/interrupts.h>
#include <exec/tasks.h>
#include <devices/timer.h>
#include <hardware/intbits.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "progrun.h"
#include "stopexc.h"
#include "runglue.h"

static struct Task *hosttask;           /* wb:108 us: gets the signal */
static ULONG runstack;                  /* 14675 stackfuck */
static ULONG panicbit;                  /* 1677 */
static ULONG panicmask;                 /* 1678 1<<panicbit */

/* for the program's process, which shares them with the waiting task */
static struct b2program prog;
static const UBYTE *cliarg;
static struct token *toklist;
static volatile BPTR tasklock;          /* 1675 the current directory (borrowed) */
static struct Task * volatile panictask; /* 1676 the process; NULL: it has not
                                           begun yet */
static volatile WORD runended;          /* it has ended by itself (blitz2.s:
                                           stopit = 1) */
static volatile WORD panicvar;          /* a message at the window (blitz2.s:
                                           stopit = -1) */
static ULONG vbr;                       /* 14660 */
/* the TRAP #15 vector (direct mode), and what it was before the program
   (fixed, #1069) */
#define DIRECTVEC (*(volatile ULONG *)(vbr + 128 + 15 * 4))
static ULONG olddirect;
static volatile BOOL directset;         /* olddirect is valid: the process has
                                           come that far (fixed, #1434) */

static char procname[] = "Blitz ][ Program Proc";   /* 1680 */

/* DIFF: the new process enters runtheprog from CreateProc; with -fbaserel
   the C code needs a4 = the base of the globals, which the process does
   not have: __saveds loads it (#338).  Without -fbaserel (the coverage
   configuration) there is nothing to load */
#ifdef __baserel__
#define RUNPROG_SAVEDS __saveds
#else
#define RUNPROG_SAVEDS
#endif
static RUNPROG_SAVEDS void runtheprog(void);

/* 1683-1687 procstart: a fake segment list for CreateProc: length, next
   BPTR, then the code (asm: runtheprog itself; here a jmp.l to it). */
static struct {
    ULONG len;                          /* dc.l 0 ;length */
    ULONG next;                         /* procstart: dc.l 0 ;next */
    UWORD jmp;                          /* jmp abs.l */
    void (*addr)(void);
} __attribute__((aligned(4))) procstart = { 0, 0, 0x4ef9, runtheprog };

void progrun_open(ULONG stack)
{
    runstack = stack;
    hosttask = FindTask(NULL);
    /* grab a panic bit (failure of AllocSignal not checked, as in the
       original: not observable, #18 closed) */
    panicbit = (ULONG)(LONG)AllocSignal(-1);
    panicmask = 1UL << (panicbit & 31);
}

void progrun_close(void)
{
    FreeSignal((LONG)panicbit);
    if (progrun_dbug)
        UnLoadSeg(progrun_dbug);
}

BPTR progrun_dbug;                      /* 1485 dseg */
/* blitz2.s:1546 dloaderr: a module that cannot be loaded is an error like one
   of a compile (anyerrs), so there is no RUN until the next compile */
static BOOL dbugerr;

BOOL progrun_wantdbug(struct b2 *h)
{
    dbugerr = FALSE;
    return !progrun_dbug && (b2_options(h)->runerrors & B2OPT_ON);
}

/* blitz2.s:1528 loaddmod; 1438-1442, the module of the start */
BOOL progrun_loaddbug(const char *name)
{
    BPTR seg = LoadSeg((CONST_STRPTR)(name ? name : "blitz2:defaultdbug"));

    if (!seg) {
        dbugerr = name != NULL;
        return FALSE;
    }
    if (progrun_dbug)
        UnLoadSeg(progrun_dbug);
    progrun_dbug = seg;
    return TRUE;
}

/* NewList by hand (amiga.lib's is not linked) */
static void newlist(struct List *list)
{
    list->lh_Head = (struct Node *)&list->lh_Tail;
    list->lh_Tail = NULL;
    list->lh_TailPred = (struct Node *)&list->lh_Head;
}

/* Fixed (#1436): RemTask frees what is in tc_MemEntry, the process and its
   stack, while the system can still wake the task: the node of WaitTOF
   (VWait) lies on the stack, a reply may be on its way.  With the list empty
   that memory stays allocated, once per !PANIC! */
static void keepmem(struct Task *task)
{
    newlist(&task->tc_MemEntry);
}

/* whether p points into the block of the program (b2program.space) */
static BOOL inprog(const void *p)
{
    return (ULONG)p - (ULONG)prog.start < prog.space;
}

/* Fixed (#1431): removes the interrupt servers whose code lies in the
   removed program, which the next compile overwrites: check_c of
   dhandlerlib (Ctrl-LAlt-C) and the program's own (SetInt) */
static void removeints(void)
{
    static const UBYTE chains[] = { INTB_PORTS, INTB_COPER, INTB_VERTB, INTB_EXTER };
    UWORD i;

    for (i = 0; i < sizeof chains; i++) {
        struct Interrupt *is, *next;

        Disable();
        /* iv_Data of a server chain: its list */
        is = (struct Interrupt *)((struct List *)SysBase->IntVects[chains[i]].iv_Data)->lh_Head;
        for (; (next = (struct Interrupt *)is->is_Node.ln_Succ) != NULL; is = next)
            if (inprog((const void *)is->is_Code))
                RemIntServer(chains[i], is);
        Enable();
    }
}

/* The debugger's process of the removed program: its tc_UserData is
   dhandlerlib's ltable, in the program.  Entry 2 (l2, dosethandler) begins
   with "move.l a0,handler": the handler table, NULL until the module has
   set it.  Returns ltable, dhandlerlib's services l0-l8; NULL: there is no
   such process (any more) */
static APTR *debugproc(APTR **table)
{
    struct List *lists[2] = { &SysBase->TaskReady, &SysBase->TaskWait };
    struct Node *n;
    APTR *found = NULL;
    UWORD i;

    Disable();
    for (i = 0; i < 2 && !found; i++)
        for (n = lists[i]->lh_Head; n->ln_Succ; n = n->ln_Succ) {
            APTR *ltable = ((struct Task *)n)->tc_UserData;
            const UWORD *l2;

            if (n->ln_Type != NT_PROCESS || ((ULONG)ltable & 1) || !inprog(ltable)
                || !inprog(ltable + 2))
                continue;
            l2 = ltable[2];
            if (((ULONG)l2 & 1) || !inprog(l2) || *l2 != 0x23c8)  /* move.l a0,abs.l */
                continue;
            *table = **(APTR ***)(l2 + 1);
            found = ltable;
            break;
        }
    Enable();
    return found;
}

/* Fixed (#1431): ends the debugger of the removed program as dhandlerlib's
   finit (codefinit) does: the cleanup handler of the module (handler table
   +20), then wait until the process is gone.  It works through the
   program's code, so this comes before any call of the compiler */
static void enddebug(void)
{
    APTR *table;
    BOOL told = FALSE;

    while (debugproc(&table)) {
        if (table && !told) {
            told = TRUE;
            run_call(table[5]);
        }
        Delay(1);
    }
}

/* !PANIC! with the debugger (an extension of the port, #1437): the wait for
   the program's polite end, seconds */
#define ASKWAIT 2

/* !PANIC!: asks a program with the debugger to end itself and waits for its
   end.  dhandlerlib's service l6 calls debuglib's doquit, which only sets a
   flag; the program takes it at its next statement and ends as after Esc in
   the debugger's window, with all its finits.  The end of the program, a
   message at the window (panicvar) and the timer all signal panicmask.  The
   limit: a program whose debugger's process is still there after ASKWAIT
   has not taken the request (it sits in one statement); once that process
   is gone (dhandlerlib's finit ends it) the program is ending and is waited
   for without a limit, since removing it in its finits breaks the system.
   A second !PANIC! (run_panic) ends the wait at once.
   TRUE: the program has ended by itself.  FALSE: it is to be removed (no
   debugger, the limit, the second !PANIC!); then under Forbid, so that
   what the limit saw holds until RemTask */
static BOOL askend(void)
{
    APTR *table, *services;
    struct MsgPort reply;
    struct timerequest tr;
    BOOL limit = TRUE;
    BOOL held = FALSE;                  /* under Forbid already */

    if (!(services = debugproc(&table)) || !table)
        goto remove;                    /* no debugger (yet) */
    /* the reply port by hand (no CreateMsgPort on Kickstart 1.3), on the
       signal of panicmask */
    reply.mp_Flags = PA_SIGNAL;
    reply.mp_SigBit = (UBYTE)panicbit;
    reply.mp_SigTask = hosttask;
    newlist(&reply.mp_MsgList);
    tr.tr_node.io_Message.mn_ReplyPort = &reply;
    if (OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_VBLANK, &tr.tr_node, 0))
        goto remove;
    run_call(services[6]);              /* l6: doquit */
    run_waiting();
    tr.tr_node.io_Command = TR_ADDREQUEST;
    tr.tr_time.tv_secs = ASKWAIT;
    tr.tr_time.tv_micro = 0;
    SendIO(&tr.tr_node);
    for (;;) {
        if (runended)
            break;
        if (panicvar) {
            panicvar = 0;               /* as in progrun_run */
            if (run_panic())
                break;                  /* the second !PANIC! */
        }
        if (limit && CheckIO(&tr.tr_node)) {
            Forbid();
            if (debugproc(&table)) {
                held = TRUE;            /* not taken: removed */
                break;
            }
            Permit();
            limit = FALSE;              /* it is ending: no limit */
        }
        Wait(panicmask);
    }
    if (!CheckIO(&tr.tr_node))
        AbortIO(&tr.tr_node);
    WaitIO(&tr.tr_node);
    CloseDevice(&tr.tr_node);
remove:
    if (!held)
        Forbid();
    return runended != 0;
}

/* blitz2.s:1605 menu10 - run */
void progrun_run(struct b2 *h)
{
    struct MsgPort *port;

    if (dbugerr || !b2_program(h, &prog))
        return;                         /* dontrun */
    /* here, not in a function below: this one waits (b2api.h) */
    if (!b2_directbegin(h))
        return;
    directb2 = h;
    /* Fixed (#1433): the module loaded now; the one of the compile may have
       been unloaded since (progrun_loaddbug) */
    if (prog.debugger)
        *prog.debugger = progrun_dbug;
    cliarg = b2_options(h)->cliarg;
    toklist = b2_toklist(h);
    port = run_show(prog.closeed);      /* close editor / openstopreq */
    panicvar = 0;
    if (port)
        stopexc_on(port, &panicvar, panicmask);
    /* .nopanic: find current dir... */
    tasklock = CurrentDir(0);
    CurrentDir(tasklock);
    panictask = NULL;
    directset = FALSE;
    runended = 0;
    if (CreateProc((CONST_STRPTR)procname, 0, MKBADDR(&procstart.next),
                   (LONG)runstack)) {
        /* OK, task should be running here! see if we get a panic! */
        for (;;) {                      /* .nostop */
            Wait(panicmask);
            if (runended)
                break;                  /* ended OK */
            if (!panicvar)
                continue;
            /* chkrealstop: cleared before the host looks, so that a click
               meanwhile is not lost */
            panicvar = 0;
            if (!run_panic())
                continue;
            if (panictask) {
                if (askend()) {         /* it has ended by itself */
                    Permit();
                    break;
                }
                keepmem(panictask);     /* fixed (#1436) */
                RemTask(panictask);     /* BUG(orig) (#24): the finits of a
                                           program without the debugger (or
                                           past the limit of askend) do not
                                           run (open files, memory, windows);
                                           not fixed on purpose: a clean abort
                                           of any running program is not worth
                                           the complexity */
                Permit();
                if (directset)          /* fixed (#1434) */
                    DIRECTVEC = olddirect;      /* fixed (#1069) */
                removeints();           /* fixed (#1431) */
                enddebug();
            }
            break;
        }
    }
    b2_directend(h);
    /* .notpanic.  Fixed (#25): also when CreateProc fails (blitz2.s jumps
       to .fatal, past endstop: the stop requester stayed open, its
       exception code installed) */
    if (port)
        stopexc_off();
    run_hide(prog.closeed);             /* endstop / .fatal: the screen */
}

/* blitz2.s:1734 calcvbr */
static ULONG calcvbr(void)
{
    UWORD cpubits = SysBase->AttnFlags & 15;
    UWORD cpu = 0;

    while (cpubits) {                   /* position of highest CPU bit */
        cpu++;
        cpubits >>= 1;
    }
    /* fixed (intended deviation, #42): from the 68010 on (cpu >= 1); the
       original reads the VBR only for cpu >= 2, a 68010 got 0.
       DIFF: Supervisor() instead of SuperState/movec/UserState */
    return cpu >= 1 ? run_getvbr() : 0;
}

/* blitz2.s:1688 runtheprog - runs as the new process (procstart) */
static RUNPROG_SAVEDS void runtheprog(void)
{
    panictask = FindTask(NULL);         /* 276(execbase) */
    CurrentDir(tasklock);
    if (!prog.nocli)
        run_openio();                   /* open hendrix */
    vbr = calcvbr();
    /* Fixed (#1069): the token list for debuglib in the process's
       tc_UserData.  blitz2.s puts it into the TRAP #1 vector and firsttype
       into the TRAP #2 vector (read by nothing), for the whole machine;
       debuglib then replaced them by its handlers.  It takes the traps
       through the task's trap handler now, so the vectors must stay the
       system's.  The TRAP #15 vector (direct mode) is put back when the
       program ends */
    panictask->tc_UserData = toklist;
    olddirect = DIRECTVEC;
    directset = TRUE;
    DIRECTVEC = (ULONG)directtrap;
    /* blitz2.s:1587 flushc */
    if (SysBase->LibNode.lib_NegSize >= 636)
        CacheClearU();
    run_enter(prog.entry, runstack, cliarg);
    DIRECTVEC = olddirect;              /* fixed (#1069) */
    if (!prog.nocli)
        run_closeio();                  /* close the Hendrix IO Window */
    runended = 1;                       /* ended OK! */
    Signal(hosttask, panicmask);
}
