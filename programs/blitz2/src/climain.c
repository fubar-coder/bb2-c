/*
 * climain.c - the start of the command-line compilers blitz2-compiler and
 * blitz2-ab3 (design D8 of the change compiler-static-library).
 *
 * main runs climain on the compiler's stack (b2_runonstack); climain
 * takes the command line (cli_args of the program: compargs.c,
 * ab3main.c), the stack size of the compiled programs from the CLI as
 * blitz2 does (progmain.c), and runs the session of the headless editor,
 * the master of the compiler (edstub_session: b2_create ... b2_destroy of
 * b2api.h around the run of the job, clirun.c).  The return code is the
 * job's (ab3job.h).
 */
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dosextens.h>
#include "blitz2.h"
#include "edstub.h"
#include "ab3job.h"
#include "clirun.h"

#ifdef BB2C_VERSION
/* the release for AmigaDOS's Version (blitz2-compiler; change first-release, Q8) */
static const char verstr[] __attribute__((used)) = "$VER: blitz2-compiler " BB2C_VERSION;
#endif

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
    edstub_session(stack, cli_debugger, "");    /* the run of clijob */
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
