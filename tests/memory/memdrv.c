/* memdrv - the driver of the memory measurement (tests/memory, spec
 * testing/memory-measurement; Kickstart 1.3 up).
 *
 *   memdrv LOG STEP...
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
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/alib.h>
#include <string.h>

struct IntuitionBase *IntuitionBase;
static char lb[1024];
static const char *logpath;
static ULONG lowany = ~0UL, lowchip = ~0UL;
static struct Screen *oldscr[16];
static int noldscr;
static struct Screen *scr;
static struct MsgPort *port;
static struct IntuiMessage msgs[4];
static int busy[4];
static int lost;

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

/* IBase locked: the program's screen */
static struct Screen *findscr(void)
{
    struct Screen *s;
    struct Window *w;
    int i;
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen) {
        for (i = 0; i < noldscr && oldscr[i] != s; i++) ;
        if (i < noldscr) continue;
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

/* IBase locked: the window of kind k, 0 if not there (K_MAIN: also 0
   while any requester is open) */
static struct Window *findwin(int k)
{
    struct Window *w, *mainw = 0, *req = 0;
    struct Gadget *g;
    if (!scr || !validscr()) { scr = findscr(); if (!scr) return 0; }
    for (w = scr->FirstWindow; w; w = w->NextWindow) {
        if (w->Flags & BACKDROP) { mainw = w; continue; }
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

static int send(struct Window *w, ULONG class, UWORD code, APTR addr)
{
    int i;
    struct IntuiMessage *m;
    for (i = 0; i < 4 && busy[i]; i++) ;
    if (i == 4) return 0;
    m = &msgs[i];
    memset(m, 0, sizeof *m);
    m->ExecMessage.mn_Node.ln_Type = NT_MESSAGE;
    m->ExecMessage.mn_ReplyPort = port;
    m->ExecMessage.mn_Length = sizeof *m;
    m->Class = class;
    m->Code = code;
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

static int fail(const char *why, const char *step)
{
    cat("FAIL "); cat(step); cat(": "); cat(why); cat("\n");
    flush();
    return 20;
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
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 0);
    port = CreatePort(0, 0);
    if (!IntuitionBase || !port) return 20;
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
                send(w, GADGETUP, 0, g);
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
                    send(w, GADGETUP, 0, g2);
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
                send(w, RAWKEY, code, 0);
                Delay(2);
            }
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
            send(w, MENUPICK, (m & 31) | (it & 63) << 5 | 31 << 11, 0);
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
            send(w, GADGETUP, 0, ok);
            Delay(10);
        } else
            return fail("unknown step", st);
    }
    for (i = 0; i < 250 && msgsout(); i++) Delay(2);
    cat("done\n");
    flush();
    if (!msgsout() && !lost) DeletePort(port);
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
