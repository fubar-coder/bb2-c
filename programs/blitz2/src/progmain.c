/*
 * progmain.c - the start of the programs blitz2 and blitz2-ab3 (blitz2.s
 * wbheader and mainbit, the editor's load of begin).
 *
 * The compiler itself is the library blitz2_core; this file is the
 * program around it: main runs blitz2main on the compiler's stack
 * (b2_runonstack), blitz2main takes the arguments and the stack size
 * from the CLI or the Workbench, and calls b2_start, the editor's main
 * loop and b2_end.  The editor (blitz2:ted, or what ext_editor names) is
 * loaded and initialised by ed_init, which b2_start calls where blitz2.s
 * loads it, and released by ed_exit (b2_end).
 */
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dosextens.h>
#include <workbench/startup.h>
#include "blitz2.h"

/* ================================================== wbheader data */

static struct WBStartup *wbmess;        /* wb:109 */
static char progfile[192];              /* wb:110 */
static const char wb_infoname[] = ".info";      /* wb:103 */
/* wb:105 wb_dosname "dos.library": DIFF: libnix opens dos.library */

/* libnix: WBStartup message when started from Workbench */
extern struct WBStartup *_WBenchMsg;

/* ================================================== the editor */

static BPTR segadd;                     /* blitz2.s:1288 */
static char segname[] = "blitz2:ted";   /* 1289 */
static APTR edmain;                     /* the editor's main entry */

/* blitz2.s:1392 load the editor and call its init (seg+8 = ted
   `outside`): a1=edstruct in; Z=1 ok, a0=editor main entry, a1=comdata
   out */
BOOL ed_init(void)
{
    struct m68kregs r;

    segadd = LoadSeg((CONST_STRPTR)ext_editor(segname));
    if (!segadd)
        return FALSE;                   /* fail2a */
    memset(&r, 0, sizeof(r));
    r.a[1] = (ULONG)&edstruct;
    if (!(callregs((UBYTE *)BADDR(segadd) + 8, &r) & CCR_Z)) {
        UnLoadSeg(segadd);              /* fail3 1460 */
        return FALSE;
    }
    edmain = (APTR)r.a[0];              /* asm: move.l a0,-(a7) */
    comdata = (APTR *)r.a[1];
    return TRUE;
}

/* blitz2.s:1460 fail3 */
void ed_exit(void)
{
    UnLoadSeg(segadd);
}

/* goto editor with filename! (returns when the user quits) */
static void ed_main(void)
{
    struct m68kregs r;

    memset(&r, 0, sizeof(r));
    r.a[0] = (ULONG)ext_editorarg(progfile);
    callregs(edmain, &r);
}

/* ================================================== main (wbheader) */

/* wbheader:4 wb_header / fromcli / wb_exit + blitz2.s 253-261 mainbit:
   to be included to allow things to be run from WBENCH.  Gets the stack
   size (into asm d2 -> stackfuck) and the file to edit (progfile). */
static int blitz2main(int argc, char **argv)
{
    ULONG stack;
    BPTR fh;
    int rc;
    WORD result;

    if (ext_cmdline(argc, argv, &rc))
        return rc;
    if (argc == 0) {
        /* program was run from workbench - somehow, we have to eventually
           get stacksize into D2!  DIFF: libnix already got the message
           (asm: WaitPort/GetMsg on pr_MsgPort) and replies it at exit. */
        struct WBArg *wa;

        wbmess = _WBenchMsg;
        wa = wbmess->sm_ArgList;
        /* Read in the .info file to find stack size! */
        CurrentDir(wa[0].wa_Lock);      /* dir of BLITZ2! */
        strcpy(progfile, (char *)wa[0].wa_Name);    /* make name+.info */
        strcat(progfile, wb_infoname);
        fh = Open((CONST_STRPTR)progfile, MODE_OLDFILE);
        stack = 0;
        if (fh) {
            if (Read(fh, progfile, 0x4e) == 0x4e)
                stack = L_(progfile + 0x4a);        /* do_StackSize */
            /* Fixed (#19): closed after a short read too (wbheader closes
               it only after a complete one) */
            Close(fh);
        }
        /* Fixed (#20): progfile is cleared when the .info could not be
           read too (wbheader leaves "<name>.info" or the partial .info
           bytes in it, and the editor is asked to load them) */
        progfile[0] = 0;
        if (!stack)
            stack = 4000;               /* .openfailed */
        /* .openok: a project icon given? (asm: word at sm_NumArgs+2) */
        if ((UWORD)wbmess->sm_NumArgs >= 2) {
            CurrentDir(wa[1].wa_Lock);
            /* Fixed (#21): blitz2 itself drops the old current dir lock
               as the original did; libnix's startup code restores the
               directory it saved before main at exit, so the port ends
               in the start directory, the original in the project's (or
               blitz2's) directory */
            strcpy(progfile, (char *)wa[1].wa_Name);
        }
    } else {
        /* fromcli: stacksize from CLI (asm: 4(a7) at entry) */
        struct Process *pr = (struct Process *)FindTask(NULL);
        struct CommandLineInterface *cli = BADDR(pr->pr_CLI);

        stack = cli ? (ULONG)cli->cli_DefaultStack * 4 : 4000;
        wbmess = NULL;
        /* DIFF: asm copied the raw argument line up to the first space or
           LF; libnix splits (and unquotes) it into argv */
        if (argc > 1) {
            strncpy(progfile, argv[1], sizeof(progfile) - 1);
            progfile[sizeof(progfile) - 1] = 0;
        }
    }
    /* DIFF: dosopen (wb:97) - libnix opens dos.library */
    /* wb_allgo / mainbit */
#if !final
    stack = 4000;
#endif
    if (b2_start(stack))
        ed_main();
    result = b2_end();
    if (ext_result(&rc))
        return rc;
    /* Fixed (#22): DOS gets returncode, sign-extended as in blitz2.s:1479
       (wb_exit overwrites d0: 0 from the CLI, from the Workbench whatever
       ReplyMsg/Permit leave) */
    return result;
}

struct mainargs {
    int argc;
    char **argv;
};

static int mainon(APTR a)
{
    struct mainargs *m = a;

    return blitz2main(m->argc, m->argv);
}

int main(int argc, char **argv)
{
    struct mainargs m;

    m.argc = argc;
    m.argv = argv;
    return b2_runonstack(mainon, &m, argc != 0);
}
