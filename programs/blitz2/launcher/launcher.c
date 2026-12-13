/*
 * launcher.c - blitz2, the program the user starts: it runs Blitz2:ted
 * (the editor with the compiler) or, for a command line whose first
 * argument begins with '-', Blitz2:blitz2-compiler (design D6, D7 of the
 * change compiler-static-library; spec editor/program-start).
 *
 * The program is loaded with LoadSeg and called in this process as the
 * CLI calls a command: the argument line and the stack size unchanged,
 * cli_Module set while it runs.  From the Workbench the launcher takes the
 * Workbench message from pr_MsgPort before LoadSeg (DOS waits for its
 * packets at that port and would take the message for a packet reply)
 * and puts it back after the load: the program's startup code finds it
 * there as if it had been started itself, and replies it at its end (in
 * Forbid, which lasts until this process has ended); the launcher then
 * only unloads it.  The return code is the program's.  When the
 * program cannot be loaded: a message naming it on the console (CLI) and
 * return code 20; from the Workbench the launcher replies the message.
 *
 * No libnix (-nostartfiles -nostdlib): start.c is the entry; only calls
 * that Kickstart 1.3 has.
 */
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/dos.h>

struct ExecBase *SysBase;
struct DosLibrary *DOSBase;
/* call_prog's saved stack pointer (start.c) */
ULONG call_prog_sp;

LONG launch(UBYTE *args, LONG len, ULONG stack);
LONG call_prog(APTR entry, UBYTE *args, LONG len, ULONG stack);

static const char dosname[] = "dos.library";
static const char tedname[] = "Blitz2:ted";
static const char compname[] = "Blitz2:blitz2-compiler";
static const char cantload[] = "blitz2: cannot load ";
/* the release for AmigaDOS's Version (change first-release, Q8) */
static const char verstr[] __attribute__((used)) = "$VER: blitz2 " BB2C_VERSION;

static LONG textlen(const char *s)
{
    LONG n = 0;

    while (s[n])
        n++;
    return n;
}

/**
 * @brief The launcher: runs Blitz2:ted or Blitz2:blitz2-compiler in this
 *        process (called by start.c with the registers of the start).
 * @param args   the argument line (CLI: a0; from the Workbench undefined)
 * @param len    its length (CLI: d0)
 * @param stack  the stack size the CLI handed over (4(sp) at the start)
 * @return the program's return code; 20 when it cannot be loaded
 */
LONG launch(UBYTE *args, LONG len, ULONG stack)
{
    struct Process *me;
    struct CommandLineInterface *cli;
    const char *name = tedname;
    BPTR seg, oldmod = 0;
    struct Message *wbmsg = NULL;
    LONG rc, n;
    UBYTE *p;

    SysBase = *(struct ExecBase **)4;
    me = (struct Process *)FindTask(NULL);
    cli = BADDR(me->pr_CLI);
    if (!cli) {
        WaitPort(&me->pr_MsgPort);
        wbmsg = GetMsg(&me->pr_MsgPort);
    }
    DOSBase = (struct DosLibrary *)OldOpenLibrary((CONST_STRPTR)dosname);
    if (DOSBase) {
        /* the CLI: a first argument that begins with '-' is a command
           line of the compiler */
        if (cli) {
            for (p = args, n = len; n > 0 && (*p == ' ' || *p == '\t'); p++, n--)
                ;
            if (n > 0 && *p == '-')
                name = compname;
        }
        seg = LoadSeg((CONST_STRPTR)name);
        if (seg) {
            if (wbmsg)
                PutMsg(&me->pr_MsgPort, wbmsg);
            if (cli) {
                oldmod = cli->cli_Module;
                cli->cli_Module = seg;
            }
            rc = call_prog((APTR)((ULONG)BADDR(seg) + 4), args, len, stack);
            if (cli)
                cli->cli_Module = oldmod;
            UnLoadSeg(seg);
            CloseLibrary((struct Library *)DOSBase);
            return rc;
        }
        if (cli) {
            BPTR out = Output();

            if (out) {
                Write(out, (APTR)cantload, textlen(cantload));
                Write(out, (APTR)name, textlen(name));
                Write(out, (APTR)"\n", 1);
            }
        }
        CloseLibrary((struct Library *)DOSBase);
    }
    if (!cli) {
        /* the Workbench message, which no program replies now */
        Forbid();
        ReplyMsg(wbmsg);
    }
    return RETURN_FAIL;
}
