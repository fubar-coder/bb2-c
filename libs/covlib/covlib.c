/*
 * covlib - system library 65531, the coverage configuration's only (preset
 * amiga-cov; openspec change coverage-ted-libs, D2): no tokens, a finit
 * that writes the gcov data of the libraries in the program.  The
 * coverage configuration's compiler embeds it with compilerlib
 * (libs/compilerlib) and uses it in every program it compiles
 * (compile.c), so its finit runs at the end of every program.  The finits
 * run in the order of the library numbers (libcall.c makefinits): after
 * this one only those of wbstartuplib (65533) and varslib (65534).
 *
 * The finit looks for the program's code hunk in the process's segment
 * list (the CLI's module, else the Workbench start's segment list) and
 * writes every gcov table found in it (shared/cov/gcovw.h,
 * gcovw_scan) to TEST:cov/libs-N.gcs: each library of the program has
 * one, relocated with its code when the compiler copied the library into
 * the program.  A program that runs in the compiler's memory (TED's
 * Compile & Run, direct mode) is in no segment list: it writes nothing;
 * nor does a program whose process has a message waiting (a Workbench
 * start without WBStartup, whose message a DOS call would take).
 */
#include "blitzlib.h"
#include "blitzexec.h"
#include <exec/tasks.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include "gcovw.h"

#define LIB_covlib 65531

void covlib_finit(void);
static void BLITZ_ROUTINE codefinit_c(void);

BLITZ_ENTRY_DECL(finit);

/* !syslibheader{65531,0,0,0,0,finit,0} */
BLITZ_SYSLIBHEADER7(LIB_covlib, 0, 0, 0, BL_NORET, finit, 0);
BLITZ_NULLSUB_AT(finit, covlib_finit, 0, 0);
BLITZ_LIBFIN();

/* finit: every register kept */
BLITZ_THUNK(covlib_finit, codefinit_c, "d0-d7/a0-a2/a6");

/**
 * @brief finit - the gcov data of the program's libraries to TEST:cov.
 */
static void BLITZ_ROUTINE codefinit_c(void)
{
    struct Process *pr = (struct Process *)FindTask(NULL);
    const UBYTE *self = (const UBYTE *)&gcovw_table;
    BPTR seg = 0;

    if (pr->pr_Task.tc_Node.ln_Type != NT_PROCESS)
        return;
    /* a message waiting in the process's port (the WBStartup message of a
       program started from the Workbench without the command WBStartup):
       a DOS call would take it for the reply to its packet, so no data */
    if (pr->pr_MsgPort.mp_MsgList.lh_TailPred != (struct Node *)&pr->pr_MsgPort.mp_MsgList)
        return;
    if (pr->pr_CLI && ((struct CommandLineInterface *)BADDR(pr->pr_CLI))->cli_Module)
        seg = ((struct CommandLineInterface *)BADDR(pr->pr_CLI))->cli_Module;
    else if (pr->pr_SegList)
        seg = ((BPTR *)BADDR(pr->pr_SegList))[3];
    /* a segment: its allocation's size at -4 (with these 8 bytes), the
       next segment's BPTR at 0, the hunk from 4 on */
    for (; seg; seg = *(BPTR *)BADDR(seg)) {
        const ULONG *s = BADDR(seg);
        const UBYTE *from = (const UBYTE *)(s + 1);
        const UBYTE *to = (const UBYTE *)s + s[-1] - 4;

        if (self >= from && self < to) {
            gcovw_scan("libs", from, to);
            return;
        }
    }
}
