/*
 * climain.c - the start of the command-line compilers blitz2-compiler and
 * blitz2-ab3 (design D8 of the change compiler-static-library).
 *
 * main runs climain on the compiler's stack (b2_runonstack); climain
 * takes the command line (cli_args of the program: compargs.c,
 * ab3main.c), the stack size of the compiled programs from the CLI as
 * blitz2 does (progmain.c), and calls b2_start, the run of the job on the
 * headless editor (ed_main: clirun.c) and b2_end (b2api.h).  The return
 * code is the job's (ab3job.h).
 */
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dosextens.h>
#include "blitz2.h"
#include "ab3job.h"
#include "clirun.h"

struct mainargs {
    int argc;
    char **argv;
};

static int climain(APTR a)
{
    struct mainargs *m = a;
    struct Process *pr = (struct Process *)FindTask(NULL);
    struct CommandLineInterface *cli = BADDR(pr->pr_CLI);
    ULONG stack;
    int rc;

    if ((rc = cli_args(m->argc, m->argv)) >= 0)
        return rc;
    /* the stack size from the CLI (asm: 4(a7) at entry), as blitz2main */
    stack = cli ? (ULONG)cli->cli_DefaultStack * 4 : 4000;
#if !final
    stack = 4000;
#endif
    if (b2_start(stack, cli_debugger))
        ed_main("");                    /* the run of clijob */
    b2_end();
    if (ext_result(&rc))
        return rc;
    return clijob && clijob->started ? clijob->result : RETURN_FAIL;
}

int main(int argc, char **argv)
{
    struct mainargs m;

    m.argc = argc;
    m.argv = argv;
    return b2_runonstack(climain, &m, argc != 0);
}
