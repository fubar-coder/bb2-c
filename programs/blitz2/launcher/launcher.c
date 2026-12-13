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
 * Blitz2: missing (an extension of the port, #1376): before the load the
 * launcher assigns Blitz2: to the directory it was started from, so that
 * it starts from the work disk without an assign: from the Workbench the
 * lock of the WBStartup message's first argument; from a CLI
 * GetProgramDir() on 2.0 and later, otherwise (and on 1.3) the directory
 * of the command name (cli_CommandName locked, its ParentDir; a name
 * found through the path has none in the current directory).  On 2.0 and
 * later with AssignLock(), on 1.3 by C:Assign through Execute() with the
 * directory's full path.  An existing Blitz2: (an assign, a volume or a
 * device of that name) is never changed.  When no directory is found or
 * the assign fails, the launcher does not load: the message names the
 * program, followed by a hint to assign Blitz2: (CLI), return code 20.
 *
 * No libnix (-nostartfiles -nostdlib): start.c is the entry; only calls
 * that Kickstart 1.3 has, and those of 2.0 behind a test of the version
 * of dos.library.
 */
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <workbench/startup.h>

struct ExecBase *SysBase;
/* the 1.3 way of the assign: the directory's name (Examine) and the
   command line of C:Assign, built from its end; before, the command name
   as a C string (in bss, not on the stack the program run gets) */
static struct FileInfoBlock fib __attribute__((aligned(4)));
static char cmdline[320];
/* call_prog's saved stack pointer (start.c) */
ULONG call_prog_sp;

LONG launch(UBYTE *args, LONG len, ULONG stack);
LONG call_prog(APTR entry, UBYTE *args, LONG len, ULONG stack);

static const char dosname[] = "dos.library";
static const char tedname[] = "Blitz2:ted";
static const char compname[] = "Blitz2:blitz2-compiler";
static const char cantload[] = "blitz2: cannot load ";
static const char hint[] = "blitz2: Assign Blitz2: to the drawer of blitz2\n";
static const char assigncmd[] = "C:Assign Blitz2: \"";
static const char nilname[] = "NIL:";
/* the release for AmigaDOS's Version (change first-release, Q8) */
static const char verstr[] __attribute__((used)) = "$VER: blitz2 " BB2C_VERSION;

static LONG textlen(const char *s)
{
    LONG n = 0;

    while (s[n])
        n++;
    return n;
}

/** @brief Whether a DOS list entry (assign, volume, device) is called Blitz2. */
static int haveblitz2(struct DosLibrary *DOSBase, int v36)
{
    struct DosInfo *di = BADDR(((struct RootNode *)DOSBase->dl_Root)->rn_Info);
    struct DosList *d;
    UBYTE *n;
    int found = 0, i;

    if (v36)
        LockDosList(LDF_ALL | LDF_READ);
    else
        Forbid();
    for (d = BADDR(di->di_DevInfo); d && !found; d = BADDR(d->dol_Next)) {
        n = BADDR(d->dol_Name);
        if (n && n[0] == 6) {
            for (i = 0; i < 6 && (n[i + 1] | 0x20) == "blitz2"[i]; i++)
                ;
            found = i == 6;
        }
    }
    if (v36)
        UnLockDosList(LDF_ALL | LDF_READ);
    else
        Permit();
    return found;
}

/**
 * @brief Kickstart 1.3: Blitz2: assigned to DIR by C:Assign with DIR's full
 *        path (the names up to the root, the volume's name first).
 * @return nonzero when C:Assign was run
 */
static LONG assign13(struct DosLibrary *DOSBase, BPTR dir)
{
    char *p = cmdline + sizeof cmdline - 1, *q;
    const char *s;
    BPTR l = DupLock(dir), up, nil;
    LONG n, ok;

    *p = 0;
    *--p = '"';
    while (l) {
        if (!Examine(l, &fib)) {
            UnLock(l);
            return 0;
        }
        up = ParentDir(l);
        UnLock(l);
        l = up;
        if (!up)
            *--p = ':';
        else if (*p != '"')
            *--p = '/';
        n = textlen(fib.fib_FileName);
        if (p - cmdline < n + (LONG)sizeof assigncmd) {
            if (l)
                UnLock(l);
            return 0;
        }
        p -= n;
        for (q = p, s = fib.fib_FileName; *s;)
            *q++ = *s++;
    }
    p -= sizeof assigncmd - 1;
    for (q = p, s = assigncmd; *s;)
        *q++ = *s++;
    nil = Open((CONST_STRPTR)nilname, MODE_NEWFILE);
    if (!nil)
        return 0;
    ok = Execute((CONST_STRPTR)p, 0, nil);
    Close(nil);
    return ok;
}

/**
 * @brief Blitz2: assigned to the directory the launcher was started from,
 *        when it is missing (#1376).
 * @param cli    the CLI structure (0: the Workbench)
 * @param wbmsg  the Workbench message (CLI: NULL)
 * @return nonzero when Blitz2: is there (before or now)
 */
static int autoassign(struct DosLibrary *DOSBase, struct CommandLineInterface *cli,
    struct WBStartup *wbmsg)
{
    int v36 = DOSBase->dl_lib.lib_Version >= 36;
    BPTR dir = 0, l;
    UBYTE *b;
    LONG i;

    if (haveblitz2(DOSBase, v36))
        return 1;
    if (wbmsg) {
        if (wbmsg->sm_NumArgs && wbmsg->sm_ArgList[0].wa_Lock)
            dir = DupLock(wbmsg->sm_ArgList[0].wa_Lock);
    } else if (v36 && (l = GetProgramDir())) {
        dir = DupLock(l);
    } else if ((b = BADDR(cli->cli_CommandName)) && b[0]) {
        for (i = 0; i < b[0]; i++)
            cmdline[i] = b[i + 1];
        cmdline[i] = 0;
        if ((l = Lock((CONST_STRPTR)cmdline, ACCESS_READ))) {
            dir = ParentDir(l);
            UnLock(l);
        }
    }
    if (!dir)
        return 0;
    if (v36) {
        if (AssignLock((CONST_STRPTR)"Blitz2", dir))
            return 1;
    } else if (assign13(DOSBase, dir)) {
        UnLock(dir);
        return haveblitz2(DOSBase, 0);
    }
    UnLock(dir);
    return 0;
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
    struct DosLibrary *DOSBase;
    struct Process *me;
    struct CommandLineInterface *cli;
    const char *name = tedname;
    BPTR seg = 0, oldmod = 0;
    struct Message *wbmsg = NULL;
    LONG rc, n, there;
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
        there = autoassign(DOSBase, cli, (struct WBStartup *)wbmsg);
        if (there)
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
                if (!there)
                    Write(out, (APTR)hint, sizeof hint - 1);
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
