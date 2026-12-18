/* memdrv - the driver of the memory measurement (tests/memory, spec
 * testing/memory-measurement) and of the release checks in the emulator
 * (tests/release, change first-release); Kickstart 1.3 up.
 *
 *   memdrv LOG STEP...
 *   memdrv LOG @FILE    the steps from FILE (words separated by blanks or
 *                       newlines, "..." one word): AmigaDOS 1.3 takes
 *                       command lines of at most 255 characters
 *
 * Steps (played against the first new screen that has a backdrop window):
 *   mem NAME        AvailMem sample into LOG
 *   run COMMAND     the command started from this CLI (Execute, its output
 *                   to NIL:); COMMAND is one argument, e.g. "Run Blitz2:blitz2"
 *   req             wait for a requester with a gadget of ID 1, idle; GADGETUP on it
 *   main            wait until no requester is open and the main window is idle
 *   cmain           the same through a compile: requesters with a gadget of
 *                   ID 2 are answered with it (at most 3), others end the run
 *   menu M I        MENUPICK to the main window
 *   freq NAME PATH  wait for a requester with string gadgets, idle; fill, OK
 *   delay TICKS
 *   time NAME       the emulated clock (DateStamp, in ticks of 1/50 s) into LOG
 *   key CODE N      N times RAWKEY CODE (decimal, no qualifier) to the main
 *                   window when it is idle (77 cursor down, 78 right, 95 Help)
 *   title           the title of the main window's screen (Screen.Title) into
 *                   LOG
 *   type TEXT       TEXT typed into the main window, each character as
 *                   RAWKEY + qualifier of the US keymap (as the Workbench
 *                   hardfiles have it) when the window is idle; \n Return,
 *                   \q a double quote, \\ a backslash
 *   window TITLE SECONDS  wait until a window called TITLE is open on any
 *                   screen ("window TITLE" into LOG)
 *   gadget TITLE ID GADGETUP of the gadget ID to the window called TITLE
 *                   (no idle check: a Blitz program polls its port)
 *   dbgtext TITLE TEXT  wait until the window called TITLE (or TITLE - ...)
 *                   has the debugger's text model (Window->UserData,
 *                   programs/defaultdbug/src/dbgmodel.h) with a row that
 *                   holds TEXT (at most 60 s); its rows into LOG
 *   onscreen TITLE SECONDS LIMIT  the window called TITLE (open) stays
 *                   inside its screen for SECONDS, sampled every 2 ticks:
 *                   top and left edge at least 0, right edge at most the
 *                   screen's width, bottom edge at most LIMIT (0: the
 *                   screen's height); "onscreen TITLE L T W H SW SH" (the
 *                   last box and the screen) into LOG, or the box outside
 *                   with the FAIL line
 *   wclose TITLE    CLOSEWINDOW to the window called TITLE
 *   press TITLE LABEL  GADGETUP of the gadget labelled LABEL to the window
 *                   called TITLE, once it is there (at most 60 s); TITLE ""
 *                   names a window without a title (TED's requester
 *                   EXECUTING)
 *   file PATH SECONDS  wait until the file PATH exists
 *   windows         every window of every screen with its gadgets (ID and
 *                   label) into LOG
 *   icon NAME       the icon NAME.info read by icon.library (GetDiskObject):
 *                   "icon NAME TYPE TOOL" into LOG (TOOL "-": none), then
 *                   "tooltype TEXT" for each tool type
 *   wbrun NAME ARG  the default tool of NAME.info started as Workbench
 *                   starts a project (the tool loaded, a process with the
 *                   icon's stack, at least 4000 bytes, a WBStartup message
 *                   with the tool and NAME, and ARG, a file or drawer, as a
 *                   third argument; ARG "-": none); a tool icon (WBTOOL):
 *                   NAME itself as Workbench starts a tool (the message
 *                   with NAME, ARG as a second argument); does not wait
 *                   for its end
 *   wbdone SECONDS  wait until the tool of wbrun has ended (the WBStartup
 *                   message replied): "wbdone" into LOG
 * Idle as teddrive: the task of the window's UserPort waits for the port's
 * signal and the port is empty, five times in a row.  Between the samples
 * the lowest AvailMem(MEMF_PUBLIC) seen is kept (sampled every 2 ticks) and
 * written with the next one (lowtotal, lowchip).  req also writes the time
 * at which the free memory last changed ("time settled": the end of the
 * start, to 25 ticks).  A step that cannot be done writes "FAIL STEP: WHY"
 * and ends the driver with 20; the end of the steps writes "done".
 */
#include <exec/types.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <exec/ports.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <devices/inputevent.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/alib.h>
#include <workbench/workbench.h>
#include <workbench/startup.h>
#include <proto/icon.h>
#include <string.h>
#include "dbgmodel.h"

struct IntuitionBase *IntuitionBase;
struct Library *IconBase;
static char lb[1024];
static const char *logpath;
static ULONG lowany = ~0UL, lowchip = ~0UL;
static struct Screen *oldscr[16];
static int noldscr;
static struct Screen *scr;
static struct MsgPort *port;
static struct IntuiMessage msgs[4];
static ULONG prevkeys[2];              /* IAddress of a RAWKEY: no dead keys */
static int busy[4];
static int lost;
static struct dbgm dmodel;              /* dbgtext: the debugger window's text model */

static void cat(const char *s) { strcat(lb, s); }
static void dec(ULONG v)
{
    char b[12]; int i = 11;
    b[11] = 0;
    do { b[--i] = '0' + v % 10; v /= 10; } while (v);
    cat(b + i);
}
static void flush(void)
{
    BPTR fh = Open((STRPTR)logpath, MODE_OLDFILE);
    if (!fh) fh = Open((STRPTR)logpath, MODE_NEWFILE);
    if (fh) {
        Seek(fh, 0, OFFSET_END);
        Write(fh, lb, strlen(lb));
        Close(fh);
    }
    lb[0] = 0;
}
static void sample(void)
{
    ULONG a = AvailMem(MEMF_PUBLIC), c = AvailMem(MEMF_CHIP);
    if (a < lowany) lowany = a;
    if (c < lowchip) lowchip = c;
}
static void mem(const char *name)
{
    ULONG c = AvailMem(MEMF_CHIP), f = AvailMem(MEMF_FAST);
    ULONG lc = AvailMem(MEMF_CHIP | MEMF_LARGEST), lf = AvailMem(MEMF_FAST | MEMF_LARGEST);
    sample();
    cat("mem "); cat(name);
    cat(" total "); dec(c + f);
    cat(" chip "); dec(c);
    cat(" fast "); dec(f);
    cat(" largestchip "); dec(lc);
    cat(" largestfast "); dec(lf);
    cat(" lowtotal "); dec(lowany);
    cat(" lowchip "); dec(lowchip);
    cat("\n");
    flush();
    lowany = lowchip = ~0UL;
}

/* the emulated clock in ticks (1/50 s) since 1978 */
static ULONG now(void)
{
    struct DateStamp ds;
    DateStamp(&ds);
    return (ULONG)ds.ds_Days * 4320000UL + (ULONG)ds.ds_Minute * 3000UL + (ULONG)ds.ds_Tick;
}
static void timeline(const char *name, ULONG t)
{
    cat("time "); cat(name); cat(" "); dec(t); cat("\n");
    flush();
}

static void reap(void)
{
    struct Message *m;
    while ((m = GetMsg(port))) {
        int i;
        for (i = 0; i < 4; i++)
            if (m == &msgs[i].ExecMessage) busy[i] = 0;
    }
}
static int outticks;
static int msgsout(void)
{
    reap();
    if (!(busy[0] || busy[1] || busy[2] || busy[3])) { outticks = 0; return 0; }
    if (++outticks > 150) {         /* never replied: given up (leaked) */
        cat("message lost\n"); flush();
        busy[0] = busy[1] = busy[2] = busy[3] = 0;
        outticks = 0;
        lost = 1;
        return 0;
    }
    return 1;
}

/* IBase locked: the program's screen.  Never the Workbench screen: after a
   cold boot it can open after memdrv's start, so that it is not in oldscr,
   and have a backdrop window for a moment. */
static struct Screen *findscr(void)
{
    struct Screen *s;
    struct Window *w;
    int i;
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen) {
        for (i = 0; i < noldscr && oldscr[i] != s; i++) ;
        if (i < noldscr || (s->Flags & SCREENTYPE) == WBENCHSCREEN) continue;
        for (w = s->FirstWindow; w; w = w->NextWindow)
            if (w->Flags & BACKDROP) return s;
    }
    return 0;
}
static int validscr(void)
{
    struct Screen *s;
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen)
        if (s == scr) return 1;
    return 0;
}

enum { K_MAIN, K_REQ1, K_FREQ };

static struct Task *porttask(struct Window *w)
{
    return w->UserPort ? w->UserPort->mp_SigTask : 0;
}

/* IBase locked: the window of kind k, 0 if not there (K_MAIN: also 0
   while any requester is open).  A requester is a window of the main
   window's task; the window of another task on the screen (the debugger
   module's) is none. */
static struct Window *findwin(int k)
{
    struct Window *w, *mainw = 0, *req = 0;
    struct Gadget *g;
    if (!scr || !validscr()) { scr = findscr(); if (!scr) return 0; }
    for (w = scr->FirstWindow; w; w = w->NextWindow)
        if (w->Flags & BACKDROP) mainw = w;
    for (w = scr->FirstWindow; w; w = w->NextWindow) {
        if (w->Flags & BACKDROP) continue;
        if (mainw && porttask(w) && porttask(w) != porttask(mainw)) continue;
        if (!req) req = w;
    }
    if (k == K_MAIN) return req ? 0 : mainw;
    if (!req) return 0;
    for (g = req->FirstGadget; g; g = g->NextGadget) {
        if (g->GadgetType & SYSGADGET) continue;
        if (k == K_REQ1 && g->GadgetID == 1 && (g->GadgetType & 0xf) != STRGADGET) return req;
        if (k == K_FREQ && (g->GadgetType & 0xf) == STRGADGET) return req;
    }
    return 0;
}

static int idle(struct Window *w)
{
    struct MsgPort *p = w->UserPort;
    struct Task *t;
    if (!p) return 0;
    t = p->mp_SigTask;
    return t && t->tc_State == TS_WAIT && (t->tc_SigWait & (1UL << p->mp_SigBit))
        && p->mp_MsgList.lh_Head->ln_Succ == 0;
}

/* wait until the window of kind k is there and idle five times in a row;
   returns it (0: time limit) */
static struct Window *waitwin(int k, LONG ticks)
{
    int n = 0;
    struct Window *w = 0;
    while (ticks > 0) {
        ULONG lock;
        int ok = 0;
        sample();
        if (!msgsout()) {
            Forbid();
            lock = LockIBase(0);
            w = findwin(k);
            ok = w && idle(w);
            UnlockIBase(lock);
            Permit();
        }
        n = ok ? n + 1 : 0;
        if (n >= 5) return w;
        Delay(2);
        ticks -= 2;
    }
    return 0;
}

static int send(struct Window *w, ULONG class, UWORD code, UWORD qual, APTR addr)
{
    int i;
    struct IntuiMessage *m;
    reap();                             /* the replies of earlier sends */
    for (i = 0; i < 4 && busy[i]; i++) ;
    if (i == 4) return 0;
    m = &msgs[i];
    memset(m, 0, sizeof *m);
    m->ExecMessage.mn_Node.ln_Type = NT_MESSAGE;
    m->ExecMessage.mn_ReplyPort = port;
    m->ExecMessage.mn_Length = sizeof *m;
    m->Class = class;
    m->Code = code;
    m->Qualifier = qual;
    m->IAddress = addr;
    m->IDCMPWindow = w;
    if (class == GADGETUP) {
        struct Gadget *g = addr;
        m->MouseX = g->LeftEdge + g->Width / 2;
        m->MouseY = g->TopEdge + g->Height / 2;
    }
    CurrentTime(&m->Seconds, &m->Micros);
    busy[i] = 1;
    PutMsg(w->UserPort, &m->ExecMessage);
    return 1;
}

static void setstr(struct Window *w, struct Gadget *g, const char *text)
{
    struct StringInfo *si = (struct StringInfo *)g->SpecialInfo;
    int n = strlen(text);
    if (si->MaxChars > 0 && n > si->MaxChars - 1) n = si->MaxChars - 1;
    memcpy(si->Buffer, text, n);
    si->Buffer[n] = 0;
    si->NumChars = n;
    si->BufferPos = 0;
    si->DispPos = 0;
    RefreshGList(g, w, NULL, 1);
}

/* a decimal number (atol pulls in libnix20's errno, which Kickstart 1.x
   cannot start) */
static LONG num(const char *s)
{
    LONG v = 0;
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    return v;
}

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int labelis(struct Gadget *g, const char *want)
{
    const UBYTE *l;
    if (!g->GadgetText || (g->Flags & 0x3000)) return 0;
    l = g->GadgetText->IText;
    if (!l) return 0;
    while (*l == ' ') l++;
    while (*want) if (lower(*l++) != lower(*want++)) return 0;
    while (*l == ' ') l++;
    return *l == 0;
}

/* the US keymap: the raw key of c and whether it needs Shift; 0 if none */
static const char keys[] = "`1234567890-=\\";      /* 0x00 .. 0x0d */
static const char keys_s[] = "~!@#$%^&*()_+|";
static const char row1[] = "qwertyuiop[]";          /* 0x10 .. 0x1b */
static const char row1_s[] = "QWERTYUIOP{}";
static const char row2[] = "asdfghjkl;'";            /* 0x20 .. 0x2a */
static const char row2_s[] = "ASDFGHJKL:\"";
static const char row3[] = "zxcvbnm,./";            /* 0x31 .. 0x3a */
static const char row3_s[] = "ZXCVBNM<>?";
static int rawkey(int c, UWORD *code, UWORD *qual)
{
    static const struct { const char *plain, *shift; UWORD base; } rows[] = {
        { keys, keys_s, 0x00 }, { row1, row1_s, 0x10 }, { row2, row2_s, 0x20 }, { row3, row3_s, 0x31 }
    };
    int r, k;
    if (c == ' ') { *code = 0x40; *qual = 0; return 1; }
    if (c == '\n') { *code = 0x44; *qual = 0; return 1; }
    for (r = 0; r < 4; r++)
        for (k = 0; rows[r].plain[k]; k++) {
            if (rows[r].plain[k] == c) { *code = rows[r].base + k; *qual = 0; return 1; }
            if (rows[r].shift[k] == c) { *code = rows[r].base + k; *qual = IEQUALIFIER_LSHIFT; return 1; }
        }
    return 0;
}

/* whether the window is called title (or title - ...); "" names a window
   without a title (TED's requester EXECUTING) */
static int named(struct Window *w, const char *title)
{
    if (!w->Title)
        return !*title;
    return !strcmp((const char *)w->Title, title)
           || (!strncmp((const char *)w->Title, title, strlen(title))
               && !strncmp((const char *)w->Title + strlen(title), " - ", 3));
}

/* IBase locked: the window called title on any screen, 0 if none */
static struct Window *titled(const char *title)
{
    struct Screen *s;
    struct Window *w;
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen)
        for (w = s->FirstWindow; w; w = w->NextWindow)
            if (named(w, title))
                return w;
    return 0;
}

/* IBase locked: the gadget labelled label in the first window called title
   that has one (*win), 0 if none */
static struct Gadget *labelled(const char *title, const char *label, struct Window **win)
{
    struct Screen *s;
    struct Window *w;
    struct Gadget *g;
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen)
        for (w = s->FirstWindow; w; w = w->NextWindow)
            if (named(w, title))
                for (g = w->FirstGadget; g; g = g->NextGadget)
                    if (!(g->GadgetType & SYSGADGET) && labelis(g, label)) {
                        *win = w;
                        return g;
                    }
    return 0;
}

static int fail(const char *why, const char *step)
{
    cat("FAIL "); cat(step); cat(": "); cat(why); cat("\n");
    flush();
    return 20;
}

/* wbrun: the tool started as by Workbench, its message and arguments */
static struct WBStartup wbmsg;
static struct WBArg wbargs[3];
static char wbnames[3][256];
static struct MsgPort *wbport;
static BPTR wbseg;

/* PATH split into the lock of its directory (the current one for a plain
   name) and its last part in wbnames[i] */
static int wbarg(int i, const char *path)
{
    const char *e = path + strlen(path);
    char dir[256];
    while (e > path && e[-1] != '/' && e[-1] != ':') e--;
    if (e - path >= (LONG)sizeof dir || strlen(e) >= sizeof wbnames[i]) return 0;
    memcpy(dir, path, e - path);
    dir[e - path] = 0;
    if (e - path > 1 && dir[e - path - 1] == '/') dir[e - path - 1] = 0;
    strcpy(wbnames[i], e);
    wbargs[i].wa_Name = (BYTE *)wbnames[i];
    wbargs[i].wa_Lock = Lock((STRPTR)dir, ACCESS_READ);
    return wbargs[i].wa_Lock != 0;
}
static void wbfree(void)
{
    int i;
    for (i = 0; i < 3; i++)
        if (wbargs[i].wa_Lock) { UnLock(wbargs[i].wa_Lock); wbargs[i].wa_Lock = 0; }
    if (wbseg) { UnLoadSeg(wbseg); wbseg = 0; }
}
static const char *wbrun(const char *name, const char *arg)
{
    struct DiskObject *dob;
    struct MsgPort *proc;
    char tool[256];
    LONG stack;
    int istool;
    if (wbseg) return "a tool of wbrun still runs";
    if (!(dob = GetDiskObject((STRPTR)name))) return "no icon";
    istool = dob->do_Type == WBTOOL;
    if (istool) {
        if (strlen(name) >= sizeof tool) { FreeDiskObject(dob); return "name too long"; }
        strcpy(tool, name);
    } else if (!dob->do_DefaultTool || !*dob->do_DefaultTool || strlen(dob->do_DefaultTool) >= sizeof tool) {
        FreeDiskObject(dob);
        return "no default tool";
    } else
        strcpy(tool, dob->do_DefaultTool);
    stack = dob->do_StackSize < 4000 ? 4000 : dob->do_StackSize;
    FreeDiskObject(dob);
    if (!wbarg(0, tool) || (!istool && !wbarg(1, name)) || (arg && !wbarg(istool ? 1 : 2, arg))) {
        wbfree();
        return "no lock";
    }
    if (!(wbseg = LoadSeg((STRPTR)tool))) { wbfree(); return "cannot load the default tool"; }
    if (!(proc = CreateProc((STRPTR)wbnames[0], 0, wbseg, stack))) { wbfree(); return "no process"; }
    memset(&wbmsg, 0, sizeof wbmsg);
    wbmsg.sm_Message.mn_Node.ln_Type = NT_MESSAGE;
    wbmsg.sm_Message.mn_ReplyPort = wbport;
    wbmsg.sm_Message.mn_Length = sizeof wbmsg;
    wbmsg.sm_Process = proc;
    wbmsg.sm_Segment = wbseg;
    wbmsg.sm_NumArgs = (istool ? 1 : 2) + (arg ? 1 : 0);
    wbmsg.sm_ArgList = wbargs;
    PutMsg(proc, &wbmsg.sm_Message);
    return 0;
}

/* the steps of an @FILE: words into stepv (the text stays in stepbuf) */
static char stepbuf[4096];
static char *stepv[256];
static int readsteps(const char *path, char *first)
{
    BPTR fh = Open((STRPTR)path, MODE_OLDFILE);
    LONG n;
    char *p, *e;
    int c = 2;
    if (!fh) return 0;
    n = Read(fh, stepbuf, sizeof stepbuf - 1);
    Close(fh);
    if (n <= 0) return 0;
    stepbuf[n] = 0;
    stepv[0] = first;
    stepv[1] = (char *)logpath;
    for (p = stepbuf; *p && c < 255;) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
        if (!*p) break;
        if (*p == '"') {
            stepv[c++] = ++p;
            for (e = p; *e && *e != '"'; e++) ;
        } else {
            stepv[c++] = p;
            for (e = p; *e && *e != ' ' && *e != '\t' && *e != '\n' && *e != '\r'; e++) ;
        }
        p = *e ? e + 1 : e;
        *e = 0;
    }
    return c;
}

int main(int argc, char **argv)
{
    int i;
    ULONG lock;
    struct Screen *s;
    struct Window *w;
    struct Gadget *g;

    if (argc < 3) return 20;
    logpath = argv[1];
    if (argv[2][0] == '@') {
        if (!(argc = readsteps(argv[2] + 1, argv[0]))) return 20;
        argv = stepv;
    }
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 0);
    IconBase = OpenLibrary((STRPTR)"icon.library", 0);
    port = CreatePort(0, 0);
    wbport = CreatePort(0, 0);
    if (!IntuitionBase || !IconBase || !port || !wbport) return 20;
    lock = LockIBase(0);
    for (s = IntuitionBase->FirstScreen; s && noldscr < 16; s = s->NextScreen)
        oldscr[noldscr++] = s;
    UnlockIBase(lock);

    for (i = 2; i < argc; i++) {
        const char *st = argv[i];
        if (!strcmp(st, "mem") && i + 1 < argc) {
            mem(argv[++i]);
        } else if (!strcmp(st, "run") && i + 1 < argc) {
            /* NIL: stays open: a process the command starts in the
               background (Run) may still write to it */
            BPTR nil = Open((STRPTR)"NIL:", MODE_NEWFILE);
            if (!nil || !Execute((STRPTR)argv[++i], 0, nil))
                return fail("cannot start the command", st);
        } else if (!strcmp(st, "delay") && i + 1 < argc) {
            LONG t = num(argv[++i]);
            while (t > 0) { sample(); Delay(2); t -= 2; }
        } else if (!strcmp(st, "req")) {
            int tries;
            if (!(w = waitwin(K_REQ1, 120 * 50))) return fail("no requester", st);
            {   /* and the free memory unchanged for 2 s (the start has ended) */
                ULONG a = 0, b, changed = now(); int same = 0, n;
                for (n = 0; n < 600 && same < 4; n++) {
                    Delay(25);
                    if (!waitwin(K_REQ1, 60 * 50)) return fail("no requester", st);
                    b = AvailMem(MEMF_PUBLIC);
                    if (b != a) changed = now();
                    same = b == a ? same + 1 : 0;
                    a = b;
                }
                timeline("settled", changed);
            }
            mem("requester");
            for (tries = 0; tries < 6; tries++) {
                if (!(w = waitwin(K_REQ1, 3 * 50))) break;      /* gone */
                for (g = w->FirstGadget; g && !(g->GadgetID == 1 && !(g->GadgetType & SYSGADGET)); g = g->NextGadget) ;
                send(w, GADGETUP, 0, 0, g);
                Delay(25);
                if (tries) { cat("resent\n"); flush(); }
            }
        } else if (!strcmp(st, "cmain")) {
            /* the compile: answer requesters with the gadget of ID 2 (MAKE
               SMALLEST - RECOMPILE), until the main window is idle */
            LONG t = 250 * 50;
            int answers = 0;
            for (;;) {
                if (waitwin(K_MAIN, 50)) break;
                t -= 50;
                if (t <= 0) return fail("compile does not end", st);
                if ((w = waitwin(K_REQ1, 10))) {
                    struct Gadget *g2 = 0;
                    cat("requester:");
                    for (g = w->FirstGadget; g; g = g->NextGadget) {
                        if (g->GadgetType & SYSGADGET) continue;
                        if (g->GadgetID == 2) g2 = g;
                        if (g->GadgetText && !(g->Flags & 0x3000) && g->GadgetText->IText) {
                            cat(" ["); cat((char *)g->GadgetText->IText); cat("]");
                        }
                    }
                    cat("\n"); flush();
                    mem("at-requester");
                    if (!g2 || ++answers > 3) return fail("unexpected requester", st);
                    send(w, GADGETUP, 0, 0, g2);
                    Delay(25);
                }
            }
        } else if (!strcmp(st, "time") && i + 1 < argc) {
            timeline(argv[++i], now());
        } else if (!strcmp(st, "key") && i + 2 < argc) {
            UWORD code = num(argv[i + 1]);
            LONG n = num(argv[i + 2]);
            i += 2;
            while (n-- > 0) {
                if (!(w = waitwin(K_MAIN, 300 * 50))) return fail("main window not idle", st);
                send(w, RAWKEY, code, 0, prevkeys);
                Delay(2);
            }
        } else if (!strcmp(st, "type") && i + 1 < argc) {
            const char *t = argv[++i];
            UWORD code, qual;
            for (; *t; t++) {
                int c = *t;
                if (c == '\\' && t[1]) {
                    t++;
                    c = *t == 'n' ? '\n' : *t == 'q' ? '"' : *t;
                }
                if (!rawkey(c, &code, &qual)) return fail("a character without a key", st);
                if (!(w = waitwin(K_MAIN, 300 * 50))) return fail("main window not idle", st);
                send(w, RAWKEY, code, qual, prevkeys);
                Delay(1);
            }
        } else if (!strcmp(st, "window") && i + 2 < argc) {
            const char *t = argv[i + 1];
            LONG ticks = num(argv[i + 2]) * 50;
            i += 2;
            for (;;) {
                Forbid();
                lock = LockIBase(0);
                w = titled(t);
                UnlockIBase(lock);
                Permit();
                if (w) break;
                if ((ticks -= 10) <= 0) return fail("no such window", st);
                sample();
                Delay(10);
            }
            cat("window "); cat(t); cat("\n");
            flush();
        } else if (!strcmp(st, "gadget") && i + 2 < argc) {
            const char *t = argv[i + 1];
            UWORD id = num(argv[i + 2]);
            int sent = 0;
            i += 2;
            Forbid();
            lock = LockIBase(0);
            w = titled(t);
            g = w ? w->FirstGadget : 0;
            while (g && !(g->GadgetID == id && !(g->GadgetType & SYSGADGET))) g = g->NextGadget;
            if (g) sent = send(w, GADGETUP, 0, 0, g);
            UnlockIBase(lock);
            Permit();
            if (!sent) return fail("no such window or gadget", st);
            Delay(25);
        } else if (!strcmp(st, "dbgtext") && i + 2 < argc) {
            const char *t = argv[i + 1], *want = argv[i + 2];
            LONG ticks = 60 * 50;
            int found = 0, r;
            i += 2;
            for (;;) {
                Forbid();
                lock = LockIBase(0);
                w = titled(t);
                if (w && w->UserData && ((struct dbgm *)w->UserData)->magic == DBGM_MAGIC) {
                    memcpy(&dmodel, w->UserData, sizeof dmodel);
                    if (dmodel.nrows >= DBGM_ROWS) dmodel.nrows = DBGM_ROWS - 1;
                    for (r = 0; r <= dmodel.nrows && !found; r++) {
                        dmodel.row[r].text[DBGM_COLS + 1] = 0;
                        found = dmodel.row[r].kind != DBGM_EMPTY && strstr(dmodel.row[r].text, want);
                    }
                }
                UnlockIBase(lock);
                Permit();
                if (found) break;
                if ((ticks -= 10) <= 0) return fail("no row with this text", st);
                sample();
                Delay(10);
            }
            cat("dbgtext "); cat(want); cat("\n");
            for (r = 0; r <= dmodel.nrows; r++) {
                cat("  row \""); cat(dmodel.row[r].text); cat("\"\n");
            }
            flush();
        } else if (!strcmp(st, "onscreen") && i + 3 < argc) {
            const char *t = argv[i + 1];
            LONG ticks = num(argv[i + 2]) * 50, limit = num(argv[i + 3]);
            WORD box[6] = { 0, 0, 0, 0, 0, 0 };
            int out = 0, k;
            i += 3;
            for (;;) {
                Forbid();
                lock = LockIBase(0);
                w = titled(t);
                if (w) {
                    box[0] = w->LeftEdge; box[1] = w->TopEdge;
                    box[2] = w->Width; box[3] = w->Height;
                    box[4] = w->WScreen->Width; box[5] = w->WScreen->Height;
                }
                UnlockIBase(lock);
                Permit();
                if (!w) return fail("no such window", st);
                out = box[0] < 0 || box[1] < 0 || box[0] + box[2] > box[4]
                    || box[1] + box[3] > (limit ? limit : box[5]);
                if (out || (ticks -= 2) <= 0) break;
                Delay(2);
            }
            cat("onscreen "); cat(t);
            for (k = 0; k < 6; k++) {
                cat(box[k] < 0 ? " -" : " ");
                dec(box[k] < 0 ? -(LONG)box[k] : box[k]);
            }
            cat("\n");
            flush();
            if (out) return fail("the window is outside its screen", st);
        } else if (!strcmp(st, "wclose") && i + 1 < argc) {
            const char *t = argv[++i];
            int sent = 0;
            Forbid();
            lock = LockIBase(0);
            w = titled(t);
            if (w) sent = send(w, CLOSEWINDOW, 0, 0, w);
            UnlockIBase(lock);
            Permit();
            if (!sent) return fail("no such window", st);
            cat("closed "); cat(t); cat("\n");
            flush();
            Delay(25);
        } else if (!strcmp(st, "press") && i + 2 < argc) {
            const char *t = argv[i + 1], *label = argv[i + 2];
            LONG ticks = 60 * 50;
            int sent = 0;
            i += 2;
            for (;;) {
                Forbid();
                lock = LockIBase(0);
                g = labelled(t, label, &w);
                if (g) sent = send(w, GADGETUP, 0, 0, g);
                UnlockIBase(lock);
                Permit();
                if (sent) break;
                if ((ticks -= 10) <= 0) return fail("no such window or gadget", st);
                Delay(10);
            }
            cat("pressed "); cat(label); cat("\n");
            flush();
            Delay(50);
        } else if (!strcmp(st, "file") && i + 2 < argc) {
            const char *path = argv[i + 1];
            LONG ticks = num(argv[i + 2]) * 50;
            BPTR l;
            i += 2;
            while (!(l = Lock((STRPTR)path, ACCESS_READ))) {
                if ((ticks -= 25) <= 0) return fail("no such file", st);
                Delay(25);
            }
            UnLock(l);
        } else if (!strcmp(st, "icon") && i + 1 < argc) {
            const char *name = argv[++i];
            struct DiskObject *dob = GetDiskObject((STRPTR)name);
            char **tt;
            if (!dob) return fail("icon.library does not read the icon", st);
            cat("icon "); cat(name); cat(" "); dec(dob->do_Type); cat(" ");
            cat(dob->do_DefaultTool && *dob->do_DefaultTool ? (char *)dob->do_DefaultTool : "-");
            cat("\n");
            for (tt = (char **)dob->do_ToolTypes; tt && *tt && strlen(lb) < 900; tt++) {
                cat("tooltype "); cat(*tt); cat("\n");
            }
            FreeDiskObject(dob);
            flush();
        } else if (!strcmp(st, "wbrun") && i + 2 < argc) {
            const char *name = argv[i + 1], *arg = strcmp(argv[i + 2], "-") ? argv[i + 2] : 0, *why;
            i += 2;
            if ((why = wbrun(name, arg))) return fail(why, st);
            cat("wbrun "); cat(name); cat("\n");
            flush();
        } else if (!strcmp(st, "wbdone") && i + 1 < argc) {
            LONG ticks = num(argv[++i]) * 50;
            if (!wbseg) return fail("no tool of wbrun", st);
            while (!GetMsg(wbport)) {
                if ((ticks -= 25) <= 0) return fail("the tool of wbrun does not end", st);
                Delay(25);
            }
            wbfree();
            cat("wbdone\n");
            flush();
        } else if (!strcmp(st, "windows")) {
            Forbid();
            lock = LockIBase(0);
            /* at most what lb holds: names cut to 40 characters, the
               listing ends at 900 characters */
            for (s = IntuitionBase->FirstScreen; s && strlen(lb) < 900; s = s->NextScreen)
                for (w = s->FirstWindow; w && strlen(lb) < 900; w = w->NextWindow) {
                    cat("window [");
                    if (w->Title) strncat(lb, (char *)w->Title, 40);
                    cat("]");
                    for (g = w->FirstGadget; g && strlen(lb) < 900; g = g->NextGadget) {
                        if (g->GadgetType & SYSGADGET) continue;
                        cat(" "); dec(g->GadgetID);
                        if (g->GadgetText && !(g->Flags & 0x3000) && g->GadgetText->IText) {
                            cat("["); strncat(lb, (char *)g->GadgetText->IText, 40); cat("]");
                        }
                    }
                    cat("\n");
                }
            UnlockIBase(lock);
            Permit();
            flush();
        } else if (!strcmp(st, "title")) {
            if (!(w = waitwin(K_MAIN, 300 * 50))) return fail("main window not idle", st);
            cat("title ");
            if (w->WScreen && w->WScreen->Title) cat((char *)w->WScreen->Title);
            cat("\n");
            flush();
        } else if (!strcmp(st, "main")) {
            if (!waitwin(K_MAIN, 300 * 50)) return fail("main window not idle", st);
        } else if (!strcmp(st, "menu") && i + 2 < argc) {
            UWORD m = num(argv[i + 1]), it = num(argv[i + 2]);
            i += 2;
            if (!(w = waitwin(K_MAIN, 300 * 50))) return fail("main window not idle", st);
            send(w, MENUPICK, (m & 31) | (it & 63) << 5 | 31 << 11, 0, 0);
            Delay(10);
        } else if (!strcmp(st, "freq") && i + 2 < argc) {
            struct Gadget *sg = 0, *pg = 0, *ok = 0;
            if (!(w = waitwin(K_FREQ, 60 * 50))) return fail("no file requester", st);
            mem("filerequester");
            for (g = w->FirstGadget; g; g = g->NextGadget) {
                if (g->GadgetType & SYSGADGET) continue;
                if ((g->GadgetType & 0xf) == STRGADGET) {
                    if (!sg || g->TopEdge > sg->TopEdge) sg = g;
                    if (!pg || g->TopEdge < pg->TopEdge) pg = g;
                } else if (labelis(g, "OK"))
                    ok = g;
            }
            if (!sg || !pg || sg == pg || !ok) return fail("gadgets", st);
            setstr(w, sg, argv[i + 1]);
            setstr(w, pg, argv[i + 2]);
            i += 2;
            send(w, GADGETUP, 0, 0, ok);
            Delay(10);
        } else
            return fail("unknown step", st);
    }
    for (i = 0; i < 250 && msgsout(); i++) Delay(2);
    cat("done\n");
    flush();
    if (!msgsout() && !lost) DeletePort(port);
    if (!wbseg) DeletePort(wbport);     /* else the tool still runs: its message stays */
    CloseLibrary(IconBase);
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
