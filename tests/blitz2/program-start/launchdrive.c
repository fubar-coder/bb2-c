/*
 * launchdrive - start blitz2 as the CLI or the Workbench does and drive the
 * editor it opens, on Kickstart 1.3 and later (spec editor/program-start;
 * tests/README.md, "The launcher tests").
 *
 *   launchdrive [-stack BYTES] SCRIPT LOG COMMAND [ARGS]
 *       the CLI way: COMMAND (a path) is loaded with LoadSeg and called in
 *       this process as the 1.3 CLI calls a command (d0/a0 = the argument
 *       line, the stack size at 4(sp), cli_Module set); BYTES (default: the
 *       CLI's stack) is that stack size
 *   launchdrive -wbtool SCRIPT LOG TOOL
 *   launchdrive -wbproject SCRIPT LOG PROJECT
 *       the Workbench way: the tool (or the default tool of the project's
 *       icon, PROJECT.info) is loaded with LoadSeg and started with
 *       CreateProc in a process of its own with the stack of the icon (the
 *       project's, else the tool's), and a WBStartup message with the
 *       tool and the project as arguments goes to its port; the driver
 *       waits for the reply, which the program gives when it ends
 *
 * While the program runs, a second process plays SCRIPT against its
 * windows (the technique of tests/ted-ab/amiga/teddrive.c, in a form that
 * needs only what Kickstart 1.3 has: no SystemTags, no CreateNewProc, no
 * keymap.library): synthetic IntuiMessages put into the UserPort of the
 * window, once the task that owns the port waits for input.  Every result
 * of the run is a line of LOG (the file is made new; no times, so that a
 * run can be compared with an expectation):
 *
 *   command returned rc=N       the CLI way: the return code (d0)
 *   reply received              the Workbench way: the program replied its
 *                               message, i.e. it has ended
 *
 * Script (one command per line; ';' starts a comment; the text behind the
 * command word, blanks around it cut off, is its argument):
 *   timeout SEC        limit of every following wait (default 20)
 *   wait screen        the program's screen with a backdrop window is open
 *                      (a screen that was not there at the start); log
 *                      "screen open"
 *   wait idle          the window the program reads (the newest window that
 *                      is not the backdrop, else the backdrop) waits for
 *                      input
 *   click LABEL        a window has a gadget with this label (case-
 *                      insensitive): GADGETUP on it, then wait for idle;
 *                      log `clicked "LABEL"`
 *   menu M I [S]       MENUPICK of the backdrop window
 *   waitfile PATH      the file exists; log `file PATH exists`
 *   file PATH          log `file PATH: ` and its first line (or `missing`)
 *   title              log `screen title: "..."`
 *   running            log `command running: yes|no`
 *   wait exit          the program has ended
 *   log TEXT           log the text
 * A failing command logs `FAIL step N: reason` and ends the script; then,
 * as long as the program runs, a rescue ends it (a requester's gadget 1,
 * the menu PROJECT/QUIT).  Return code 0, 10 when the script failed, 20 when
 * the driver cannot start.  Linked with libnix13 (-mcrt=nix13).
 */
#include <exec/types.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <workbench/startup.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <string.h>

struct IntuitionBase *IntuitionBase;

#define TICKS    50             /* DateStamp ticks per second */
#define MAXSCR   16
#define NMSG     4

/* ---------------------------------------------------------------- state */

static char logpath[200];
static char script[4096];
static struct Task *parent;
static BYTE donesig = -1;
static volatile int exited;             /* the program has ended */
static volatile int failed;             /* the script failed */
static LONG timeout = 20 * TICKS;
static LONG day0 = -1;

static struct Screen *oldscr[MAXSCR];
static int noldscr;
static struct Screen *tscr;             /* the program's screen */

/* ------------------------------------------------------------------ log */

static void lg(const char *a, const char *b, const char *c)
{
    char line[300];
    BPTR fh;

    line[0] = 0;
    strncat(line, a, 200);
    if (b)
        strncat(line, b, 200);
    if (c)
        strncat(line, c, 100);
    strcat(line, "\n");
    fh = Open((CONST_STRPTR)logpath, MODE_READWRITE);
    if (fh) {
        Seek(fh, 0, OFFSET_END);
        Write(fh, line, strlen(line));
        Close(fh);
    }
}

static char *dec(char *b, LONG v)       /* b: at least 12 bytes */
{
    char *p = b + 11;
    int neg = v < 0;
    ULONG u = neg ? -(ULONG)v : (ULONG)v;

    *p = 0;
    do { *--p = '0' + u % 10; u /= 10; } while (u);
    if (neg)
        *--p = '-';
    return p;
}

static LONG now(void)
{
    struct DateStamp ds;

    DateStamp(&ds);
    if (day0 < 0)
        day0 = ds.ds_Days;
    return ((ds.ds_Days - day0) * 1440 + ds.ds_Minute) * 3000 + ds.ds_Tick;
}

static LONG number(const char *s)
{
    LONG v = 0;

    while (*s >= '0' && *s <= '9')
        v = v * 10 + *s++ - '0';
    return v;
}

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

static int samelabel(const UBYTE *a, const char *b)
{
    while (*a == ' ')
        a++;
    while (*b == ' ')
        b++;
    for (;;) {
        if (!*a || !*b) {
            while (*a == ' ')
                a++;
            while (*b == ' ')
                b++;
            return !*a && !*b;
        }
        if (lower(*a++) != lower(*b++))
            return 0;
    }
}

static const UBYTE *label(struct Gadget *g)
{
    if (!g->GadgetText || (g->Flags & GFLG_LABELMASK) != GFLG_LABELITEXT)
        return 0;
    return g->GadgetText->IText;
}

/* ----------------------------------------------------------- the windows */

static int isold(struct Screen *s)
{
    int i;

    for (i = 0; i < noldscr; i++)
        if (oldscr[i] == s)
            return 1;
    return 0;
}

/* the program's screen, its backdrop window and its newest other window
   (IBase locked) */
static void scan(struct Window **main, struct Window **req)
{
    struct Screen *s;
    struct Window *w;

    if (tscr) {
        for (s = IntuitionBase->FirstScreen; s && s != tscr; s = s->NextScreen)
            ;
        if (!s)
            tscr = 0;
    }
    if (!tscr) {
        for (s = IntuitionBase->FirstScreen; s && !tscr; s = s->NextScreen) {
            if (isold(s))
                continue;
            for (w = s->FirstWindow; w; w = w->NextWindow)
                if (w->Flags & WFLG_BACKDROP) {
                    tscr = s;
                    break;
                }
        }
    }
    *main = *req = 0;
    if (tscr)
        for (w = tscr->FirstWindow; w; w = w->NextWindow) {
            if (w->Flags & WFLG_BACKDROP)
                *main = w;
            else if (!*req)
                *req = w;
        }
}

static int valid(struct Window *w)      /* IBase locked */
{
    struct Screen *s;
    struct Window *x;

    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen)
        for (x = s->FirstWindow; x; x = x->NextWindow)
            if (x == w)
                return 1;
    return 0;
}

/* ------------------------------------------------------------- messages */

static struct MsgPort rport;
static struct {
    struct IntuiMessage m;
    UBYTE more[32];                     /* what Kickstart 3 may add */
} msgs[NMSG];
static int busy[NMSG];

static void replies(void)
{
    struct Message *m;
    int i;

    while ((m = GetMsg(&rport)))
        for (i = 0; i < NMSG; i++)
            if (&msgs[i].m.ExecMessage == m)
                busy[i] = 0;
}

static int outstanding(void)
{
    int i;

    replies();
    for (i = 0; i < NMSG; i++)
        if (busy[i])
            return 1;
    return 0;
}

/* idle: the task that owns the window's port waits for input, the port is
   empty (the reply alone is not enough: the program replies before it
   handles the message) */
static int idle1(struct Window *w)
{
    int idle = 0;
    ULONG lock;

    Forbid();
    lock = LockIBase(0);
    if (valid(w) && w->UserPort) {
        struct MsgPort *p = w->UserPort;
        struct Task *t = p->mp_SigTask;

        idle = t && t->tc_State == TS_WAIT && (t->tc_SigWait & (1UL << p->mp_SigBit))
            && p->mp_MsgList.lh_Head->ln_Succ == 0;
    }
    UnlockIBase(lock);
    Permit();
    return idle;
}

/* put a message into the window's port; 1 if sent */
static int send(struct Window *w, ULONG class, UWORD code, APTR addr)
{
    struct IntuiMessage *m = 0;
    struct MsgPort *port = 0;
    ULONG lock;
    int i;

    for (i = 0; i < NMSG; i++)
        if (!busy[i]) {
            m = &msgs[i].m;
            break;
        }
    if (!m)
        return 0;
    Forbid();
    lock = LockIBase(0);
    if (valid(w))
        port = w->UserPort;
    UnlockIBase(lock);
    if (port) {
        memset(&msgs[i], 0, sizeof msgs[i]);
        m->ExecMessage.mn_Node.ln_Type = NT_MESSAGE;
        m->ExecMessage.mn_ReplyPort = &rport;
        m->ExecMessage.mn_Length = sizeof msgs[i];
        m->Class = class;
        m->Code = code;
        m->IAddress = addr;
        m->IDCMPWindow = w;
        if (class == IDCMP_GADGETUP) {
            struct Gadget *g = addr;

            m->MouseX = g->LeftEdge + g->Width / 2;
            m->MouseY = g->TopEdge + g->Height / 2;
        }
        CurrentTime(&m->Seconds, &m->Micros);
        busy[i] = 1;
        PutMsg(port, &m->ExecMessage);
    }
    Permit();
    return port != 0;
}

/* ---------------------------------------------------------- the commands */

static const char *why;

static int past(LONG end)
{
    if (now() > end) {
        why = "timeout";
        return 1;
    }
    return 0;
}

/* the window the program reads: the newest requester, else the backdrop */
static struct Window *target(void)
{
    struct Window *m, *r;
    ULONG lock = LockIBase(0);

    scan(&m, &r);
    UnlockIBase(lock);
    return r ? r : m;
}

/* the reply of what was sent, then idle three times in a row (20 ms
   apart), or the end of the program */
static int settle(void)
{
    LONG end = now() + timeout;
    int n = 0;

    while (outstanding()) {
        if (past(end))
            return 0;
        Delay(1);
    }
    while (n < 3) {
        struct Window *w;

        if (exited)
            return 1;
        Delay(1);
        w = target();
        n = w && idle1(w) ? n + 1 : 0;
        if (n < 3 && past(end))
            return 0;
    }
    return 1;
}

static int waitscreen(void)
{
    LONG end = now() + timeout;

    for (;;) {
        struct Window *m, *r;
        ULONG lock = LockIBase(0);

        scan(&m, &r);
        UnlockIBase(lock);
        if (m)
            break;
        if (exited) {
            why = "program exited";
            return 0;
        }
        if (past(end))
            return 0;
        Delay(5);
    }
    lg("screen open", 0, 0);
    return settle();
}

static struct Gadget *findgadget(struct Window *w, const char *text)
{
    struct Gadget *g;

    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (!(g->GadgetType & GTYP_SYSGADGET) && label(g) && samelabel(label(g), text))
            return g;
    return 0;
}

static int click(const char *text)
{
    LONG end = now() + timeout;
    struct Window *w = 0;
    struct Gadget *g = 0;

    for (;;) {
        struct Window *m, *r;
        ULONG lock = LockIBase(0);

        scan(&m, &r);
        if (r && (g = findgadget(r, text)))
            w = r;
        UnlockIBase(lock);
        if (w)
            break;
        if (exited) {
            why = "program exited";
            return 0;
        }
        if (past(end))
            return 0;
        Delay(5);
    }
    if (!settle())
        return 0;
    if (!send(w, IDCMP_GADGETUP, 0, g)) {
        why = "window gone or no message buffer";
        return 0;
    }
    lg("clicked \"", text, "\"");
    return settle();
}

static int menu(const char *args)
{
    LONG m = number(args), i, s = 31;
    struct Window *mw, *rw;
    ULONG lock;

    while (*args && *args != ' ')
        args++;
    while (*args == ' ')
        args++;
    i = number(args);
    while (*args && *args != ' ')
        args++;
    while (*args == ' ')
        args++;
    if (*args)
        s = number(args);
    if (!settle())
        return 0;
    lock = LockIBase(0);
    scan(&mw, &rw);
    UnlockIBase(lock);
    if (!mw || rw) {
        why = rw ? "a requester is open" : "no window";
        return 0;
    }
    if (!send(mw, IDCMP_MENUPICK, (m & 31) | (i & 63) << 5 | (s & 31) << 11, 0)) {
        why = "window gone or no message buffer";
        return 0;
    }
    {
        char b[12], c[12], d[40];

        strcpy(d, "menu ");
        strcat(d, dec(b, m));
        strcat(d, " ");
        strcat(d, dec(c, i));
        lg(d, " sent", 0);
    }
    return outstanding() ? settle() : 1;
}

static int exists(const char *path)
{
    BPTR l = Lock((CONST_STRPTR)path, ACCESS_READ);

    if (l)
        UnLock(l);
    return l != 0;
}

static int waitfile(const char *path)
{
    LONG end = now() + timeout;

    while (!exists(path)) {
        if (exited) {
            why = "program exited";
            return 0;
        }
        if (past(end))
            return 0;
        Delay(5);
    }
    lg("file ", path, " exists");
    return 1;
}

static int showfile(const char *path)
{
    char buf[120];
    BPTR fh = Open((CONST_STRPTR)path, MODE_OLDFILE);
    LONG n = 0;
    char *p;

    if (fh) {
        n = Read(fh, buf, sizeof buf - 1);
        Close(fh);
    }
    if (n <= 0) {
        lg("file ", path, ": missing");
        return 1;
    }
    buf[n] = 0;
    for (p = buf; *p && *p != '\n'; p++)
        ;
    *p = 0;
    {
        char l[160];

        strcpy(l, "file ");
        strncat(l, path, 60);
        strcat(l, ": ");
        lg(l, buf, 0);
    }
    return 1;
}

static int showtitle(void)
{
    char t[80];
    ULONG lock = LockIBase(0);
    struct Window *m, *r;

    scan(&m, &r);
    t[0] = 0;
    if (tscr && tscr->Title)
        strncat(t, (const char *)tscr->Title, 70);
    UnlockIBase(lock);
    lg("screen title: \"", t, "\"");
    return 1;
}

static int waitexit(void)
{
    LONG end = now() + timeout;

    while (!exited) {
        if (past(end))
            return 0;
        Delay(5);
    }
    return 1;
}

static int command(char *line)
{
    char *arg = line;

    while (*arg && *arg != ' ')
        arg++;
    if (*arg)
        *arg++ = 0;
    while (*arg == ' ')
        arg++;
    why = "bad command";
    if (!strcmp(line, "timeout")) {
        timeout = number(arg) * TICKS;
        return 1;
    }
    if (!strcmp(line, "wait")) {
        if (!strcmp(arg, "screen"))
            return waitscreen();
        if (!strcmp(arg, "idle"))
            return settle();
        if (!strcmp(arg, "exit"))
            return waitexit();
        return 0;
    }
    if (!strcmp(line, "click") && *arg)
        return click(arg);
    if (!strcmp(line, "menu") && *arg)
        return menu(arg);
    if (!strcmp(line, "waitfile") && *arg)
        return waitfile(arg);
    if (!strcmp(line, "file") && *arg)
        return showfile(arg);
    if (!strcmp(line, "title"))
        return showtitle();
    if (!strcmp(line, "running")) {
        lg("command running: ", exited ? "no" : "yes", 0);
        return 1;
    }
    if (!strcmp(line, "log")) {
        lg(arg, 0, 0);
        return 1;
    }
    return 0;
}

/* end the program after a failure: a requester's gadget 1, else the menu
   PROJECT/QUIT of the backdrop window */
static void rescue(void)
{
    int round;

    timeout = 4 * TICKS;
    for (round = 0; round < 8 && !exited; round++) {
        struct Window *m, *r;
        struct Gadget *g = 0;
        ULONG lock;

        if (!settle())
            break;
        lock = LockIBase(0);
        scan(&m, &r);
        if (r)
            for (g = r->FirstGadget; g && g->GadgetID != 1; g = g->NextGadget)
                ;
        UnlockIBase(lock);
        if (r && g)
            send(r, IDCMP_GADGETUP, 0, g);
        else if (!r && m)
            send(m, IDCMP_MENUPICK, 0 | 9 << 5 | 31 << 11, 0);
        else
            break;
        settle();
    }
    waitexit();
    lg(exited ? "rescue: program ended" : "rescue: program still running", 0, 0);
}

/* the observer process: plays the script */
void obs_start(void)
{
    char *line, *next;
    int step = 0;

    ((struct Process *)FindTask(0))->pr_WindowPtr = (APTR)-1;
    rport.mp_Node.ln_Type = NT_MSGPORT;
    rport.mp_Flags = PA_SIGNAL;
    rport.mp_SigBit = AllocSignal(-1);
    rport.mp_SigTask = FindTask(0);
    rport.mp_MsgList.lh_Head = (struct Node *)&rport.mp_MsgList.lh_Tail;
    rport.mp_MsgList.lh_Tail = 0;
    rport.mp_MsgList.lh_TailPred = (struct Node *)&rport.mp_MsgList.lh_Head;
    for (line = script; line && *line && !failed; line = next) {
        char *c;

        next = strchr(line, '\n');
        if (next)
            *next++ = 0;
        for (c = line; *c; c++)
            if (*c == ';') {
                *c = 0;
                break;
            }
        while (*line == ' ' || *line == '\t')
            line++;
        for (c = line + strlen(line); c > line && (c[-1] == ' ' || c[-1] == '\t' || c[-1] == '\r'); c--)
            c[-1] = 0;
        if (!*line)
            continue;
        step++;
        if (!command(line)) {
            char b[12];

            lg("FAIL step ", dec(b, step), 0);
            lg("  reason: ", why, 0);
            failed = 1;
        }
    }
    if (failed && !exited)
        rescue();
    {
        LONG end = now() + 2 * TICKS;

        while (outstanding() && now() < end)
            Delay(1);
    }
    /* a port that may still get a reply stays (the signal is not freed) */
    Forbid();
    Signal(parent, 1UL << donesig);
}

/* the observer's seglist, made in memory: a segment (size, next, code
   `jmp obs_start`), which DOS frees when the process ends */
static int startobserver(void)
{
    ULONG *blk;

    parent = FindTask(0);
    donesig = AllocSignal(-1);
    if (donesig < 0)
        return 0;
    blk = AllocMem(16, MEMF_PUBLIC | MEMF_CLEAR);
    if (!blk)
        return 0;
    blk[0] = 16;                                /* the size of the block */
    blk[1] = 0;                                 /* no next segment */
    blk[2] = 0x4ef90000UL | ((ULONG)obs_start >> 16);
    blk[3] = (ULONG)obs_start << 16;
    if (SysBase->LibNode.lib_Version >= 37)
        CacheClearU();
    return CreateProc((CONST_STRPTR)"launchdrive observer", 1, MKBADDR(&blk[1]), 8192) != 0;
}

/* ---------------------------------------------------------- the program */

/* LONG call_seg(APTR entry, const char *args, LONG len, ULONG stack): as
   the 1.3 CLI calls a command - d0 = len, a0 = args, the stack size at
   4(sp); every register but d0 kept, the stack pointer restored */
__asm__(
"   .even\n"
"_call_seg:\n"
"   movem.l d2-d7/a2-a6,-(sp)\n"
"   move.l  sp,_call_seg_sp\n"
"   move.l  48(sp),a1\n"
"   move.l  52(sp),a0\n"
"   move.l  56(sp),d0\n"
"   move.l  60(sp),-(sp)\n"
"   jsr     (a1)\n"
"   move.l  _call_seg_sp,sp\n"
"   movem.l (sp)+,d2-d7/a2-a6\n"
"   rts\n"
);
LONG call_seg(APTR entry, const char *args, LONG len, ULONG stack);
ULONG call_seg_sp;

/* the CLI way: cmd is "PATH ARGS" */
static LONG runcli(char *cmd, ULONG stack)
{
    struct Process *me = (struct Process *)FindTask(0);
    struct CommandLineInterface *cli = BADDR(me->pr_CLI);
    UBYTE *name = cli ? BADDR(cli->cli_CommandName) : 0, oldname[256];
    BPTR oldmod = cli ? cli->cli_Module : 0, seg;
    char *args = strchr(cmd, ' ');
    LONG rc, n, cmdlen;

    if (args)
        *args++ = 0;
    else
        args = cmd + strlen(cmd);
    if (!(seg = LoadSeg((CONST_STRPTR)cmd)))
        return 20;
    cmdlen = strlen(cmd);
    n = strlen(args);
    args[n] = '\n';
    args[n + 1] = 0;
    if (name) {
        memcpy(oldname, name, name[0] + 1);
        name[0] = cmdlen > 255 ? 255 : cmdlen;
        memcpy(name + 1, cmd, name[0]);
        cli->cli_Module = seg;
    }
    if (!stack)
        stack = cli ? (ULONG)cli->cli_DefaultStack << 2 : 4000;
    rc = call_seg((APTR)((ULONG)BADDR(seg) + 4), args, strlen(args), stack);
    if (name) {
        memcpy(name, oldname, oldname[0] + 1);
        cli->cli_Module = oldmod;
    }
    UnLoadSeg(seg);
    return rc;
}

/* the stack size of PATH.info (do_StackSize at 0x4a) and, if tool is not
   NULL, its default tool (the string behind the 78 bytes of the
   DiskObject: a length and the characters); -1: no icon */
static LONG readinfo(const char *path, char *tool, int toolsize)
{
    char p[200];
    UBYTE h[0x4e];
    BPTR fh;
    LONG stack = -1;

    strcpy(p, path);
    strcat(p, ".info");
    fh = Open((CONST_STRPTR)p, MODE_OLDFILE);
    if (!fh)
        return -1;
    if (Read(fh, h, sizeof h) == sizeof h) {
        stack = (LONG)h[0x4a] << 24 | (LONG)h[0x4b] << 16 | (LONG)h[0x4c] << 8 | h[0x4d];
        if (tool) {
            UBYTE l[4];
            LONG n;

            tool[0] = 0;
            if ((h[0x32] | h[0x33] | h[0x34] | h[0x35]) && Read(fh, l, 4) == 4) {
                n = (LONG)l[2] << 8 | l[3];
                if (n > 0 && n < toolsize && Read(fh, tool, n) == n)
                    tool[n - 1] = 0;
                else
                    tool[0] = 0;
            }
        }
    }
    Close(fh);
    return stack;
}

/* the lock of the directory of PATH and the name in it */
static BPTR splitpath(const char *path, const char **name)
{
    static char dir[200];
    const char *p = path + strlen(path);

    while (p > path && p[-1] != '/' && p[-1] != ':')
        p--;
    memcpy(dir, path, p - path);
    dir[p - path] = 0;
    *name = p;
    return Lock((CONST_STRPTR)dir, ACCESS_READ);
}

/* the Workbench way: project may be NULL (the tool itself is started) */
static int runwb(const char *toolpath, const char *project)
{
    static char tool[200];
    static struct WBStartup wbs;
    static struct WBArg args[2];
    struct MsgPort wbport;
    const char *tname, *pname;
    BPTR seg, tlock, plock = 0;
    LONG stack;
    struct MsgPort *proc;

    if (project) {
        stack = readinfo(project, tool, sizeof tool);
        if (stack < 0 || !tool[0]) {
            lg("driver: no project icon or no default tool: ", project, 0);
            return 0;
        }
        toolpath = tool;
    } else
        stack = readinfo(toolpath, 0, 0);
    if (stack <= 0)
        stack = 4000;
    if (!(seg = LoadSeg((CONST_STRPTR)toolpath))) {
        lg("driver: cannot load ", toolpath, 0);
        return 0;
    }
    tlock = splitpath(toolpath, &tname);
    if (!tlock) {
        lg("driver: no directory of ", toolpath, 0);
        return 0;
    }
    args[0].wa_Lock = tlock;
    args[0].wa_Name = (BYTE *)tname;
    if (project) {
        plock = splitpath(project, &pname);
        if (!plock) {
            lg("driver: no directory of ", project, 0);
            return 0;
        }
        args[1].wa_Lock = plock;
        args[1].wa_Name = (BYTE *)pname;
    }
    wbport.mp_Node.ln_Type = NT_MSGPORT;
    wbport.mp_Flags = PA_SIGNAL;
    wbport.mp_SigBit = AllocSignal(-1);
    wbport.mp_SigTask = FindTask(0);
    wbport.mp_MsgList.lh_Head = (struct Node *)&wbport.mp_MsgList.lh_Tail;
    wbport.mp_MsgList.lh_Tail = 0;
    wbport.mp_MsgList.lh_TailPred = (struct Node *)&wbport.mp_MsgList.lh_Head;
    wbs.sm_Message.mn_Node.ln_Type = NT_MESSAGE;
    wbs.sm_Message.mn_ReplyPort = &wbport;
    wbs.sm_Message.mn_Length = sizeof wbs;
    wbs.sm_Segment = seg;
    wbs.sm_NumArgs = project ? 2 : 1;
    wbs.sm_ArgList = args;
    proc = CreateProc((CONST_STRPTR)tname, 0, seg, stack);
    if (!proc) {
        lg("driver: CreateProc failed", 0, 0);
        UnLoadSeg(seg);
        return 0;
    }
    wbs.sm_Process = proc;
    PutMsg(proc, &wbs.sm_Message);
    WaitPort(&wbport);
    GetMsg(&wbport);
    exited = 1;
    Delay(2 * TICKS);                   /* the process ends behind its reply */
    UnLock(tlock);
    if (plock)
        UnLock(plock);
    FreeSignal(wbport.mp_SigBit);
    return 1;
}

/* ----------------------------------------------------------------- main */

static int readscript(const char *path)
{
    BPTR fh = Open((CONST_STRPTR)path, MODE_OLDFILE);
    LONG n;

    if (!fh)
        return 0;
    n = Read(fh, script, sizeof script - 1);
    Close(fh);
    if (n < 0)
        return 0;
    script[n] = 0;
    return 1;
}

static const char usage[] =
    "usage: launchdrive [-stack BYTES] SCRIPT LOG COMMAND [ARGS]\n"
    "       launchdrive -wbtool SCRIPT LOG TOOL\n"
    "       launchdrive -wbproject SCRIPT LOG PROJECT\n"
    "  start a program like the CLI or the Workbench and play SCRIPT against\n"
    "  its windows; the results are lines of LOG\n";

int main(int argc, char **argv)
{
    static char cmd[512];
    int wb = 0, i;
    ULONG stack = 0, lock;
    struct Screen *s;
    LONG rc = 0;

    if (argc == 2 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))) {
        Write(Output(), (APTR)usage, sizeof usage - 1);
        return 0;
    }
    if (argc > 2 && !strcmp(argv[1], "-stack")) {
        stack = number(argv[2]);
        argc -= 2;
        argv += 2;
    }
    if (argc > 1 && !strcmp(argv[1], "-wbtool"))
        wb = 1;
    else if (argc > 1 && !strcmp(argv[1], "-wbproject"))
        wb = 2;
    if (wb) {
        argc--;
        argv++;
    }
    if (argc < 4) {
        Write(Output(), (APTR)usage, sizeof usage - 1);
        return 20;
    }
    strncpy(logpath, argv[2], sizeof logpath - 1);
    {
        BPTR fh = Open((CONST_STRPTR)logpath, MODE_NEWFILE);

        if (fh)
            Close(fh);
    }
    now();
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 0);
    if (!IntuitionBase || !readscript(argv[1])) {
        lg("driver: intuition.library or the script missing", 0, 0);
        return 20;
    }
    lock = LockIBase(0);
    for (s = IntuitionBase->FirstScreen; s && noldscr < MAXSCR; s = s->NextScreen)
        oldscr[noldscr++] = s;
    UnlockIBase(lock);
    cmd[0] = 0;
    for (i = 3; i < argc; i++) {
        if (strlen(cmd) + strlen(argv[i]) + 2 >= sizeof cmd)
            return 20;
        if (i > 3)
            strcat(cmd, " ");
        strcat(cmd, argv[i]);
    }
    if (!startobserver()) {
        lg("driver: no observer process", 0, 0);
        return 20;
    }
    if (wb) {
        if (!runwb(wb == 1 ? cmd : 0, wb == 2 ? cmd : 0)) {
            exited = 1;
            rc = 20;
        } else
            lg("reply received", 0, 0);
    } else {
        rc = runcli(cmd, stack);
        exited = 1;
    }
    Wait(1UL << donesig);               /* the observer ends: all its waits are bounded */
    if (!wb) {
        char b[12];

        lg("command returned rc=", dec(b, rc), 0);
    }
    FreeSignal(donesig);
    CloseLibrary((struct Library *)IntuitionBase);
    return failed ? 10 : rc == 20 && wb ? 20 : 0;
}
