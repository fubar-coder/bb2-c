/*
 * main.c - the debugger module blitz2:defaultdbug (change debugger-c-port,
 * spec editor/debugger; the protocol and the behaviour:
 * docs/defaultdbug/README.md).
 *
 * The editor loads this file with LoadSeg; dhandlerlib (libs/acidlibs/
 * dhandlerlib.c) starts it as the process "Blitz ][ Debug Proc" (4096 bytes
 * of stack) and calls the first byte of its first hunk with tc_UserData =
 * ltable, the services l0..l8 (debuglib $D500..$D508).  _start below is
 * that byte (checked after every link: hunkcheck start 0:4efa).  No C
 * runtime, no -fbaserel: the handlers run in the program's task with its
 * a4/a5, so the data are addressed absolutely.
 *
 * Two sides (design D2):
 *   - the handlers, in the program's task (debuglib calls them): the state
 *     handler (assembler, supervisor mode, every statement: the history
 *     ring, the stop word, the level), the super/user error handlers, the
 *     wait handler (sleeps while stopped until the UI wakes it; returns when
 *     a flag of debuglib's state block is set, design D3), the eval
 *     handler and the cleanup; they put events into a queue and Signal the
 *     UI process;
 *   - the UI process (this process): the window "Blitz Debugger", the
 *     gadgets, the input window of EVL/EXC; it draws the text model
 *     (dbgmodel.h) that the OS-free core (core/dbgcore.c) fills.
 */
#include <exec/types.h>
#include <exec/execbase.h>
#include <exec/tasks.h>
#include <exec/ports.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <devices/timer.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <graphics/gfx.h>
#include <graphics/gfxbase.h>
#include <graphics/text.h>
#include <graphics/rastport.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>

#include "dbgmodel.h"
#include "core/dbgcore.h"

/* the editor's layouts as the core declares them (programs/ted/src/
   structs.h, programs/blitz2/src/structs.h, compile.c debugstuff) */
_Static_assert(offsetof(struct dbg_item, prev) == 4, "item prev");
_Static_assert(offsetof(struct dbg_item, chars) == 9, "item chars");
_Static_assert(offsetof(struct dbg_tok, name) == 6, "token name");
_Static_assert(sizeof(struct dbg_rec) == 8, "record");

struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;

/* ------------------------------------------------------------ shared */

/* ltable entries (dhandlerlib l0..l8 = debuglib $D500..) */
enum { L_DOSTOP = 1, L_DOSETHANDLER = 2, L_DOEVALUATE = 4, L_DOEXECUTE = 5, L_DOQUIT = 6,
       L_DOSKIP = 8 };

enum { ST_RUN, ST_TRACE, ST_STOP };

/* written by the state handler (assembler) */
const struct dbg_rec *dbg_ring[DBG_RING];
volatile UWORD dbg_ringpos, dbg_ringn;
volatile UWORD dbg_stopword;            /* non zero: stop at the next statement */
volatile ULONG dbg_level;               /* the a7 of the level, 0: none */

/* dbg_call's results */
ULONG dbg_ra0, dbg_ra1, dbg_ra2;

static APTR *ltable;
static APTR htable[8];
static UWORD pflag;                     /* zero: no procedure handler */
static struct Task *uitask;
static ULONG evmask;
static volatile UBYTE *dbgflags;        /* debuglib's flags (state block + 2) */
static ULONG *trapregs;                 /* d0-d7, a0-a7, then the record */
static struct dbg_tok *toks;
static struct dbg_inctoks inctoks;

/* the state of the run, changed under Forbid */
static volatile UBYTE status = ST_RUN;
static volatile UWORD steps;
static volatile UBYTE atstop;
static const struct dbg_rec *volatile stoprec;
static struct Task *volatile sleeper;   /* the program's task in sleepon() */
static APTR sleepdata;                  /* its tc_UserData */

/* the queue of events from the program's task to the UI */
enum { EV_LINE, EV_USER, EV_SUPER, EV_EVAL, EV_END };
#define NEV 8
#define EVTEXT 160
struct event {
    UBYTE kind;
    const struct dbg_rec *rec;
    ULONG seq;
    char text[EVTEXT + 1];
};
static struct event evq[NEV];
static volatile UWORD evhead, evn;
static volatile ULONG evseq, evdrawn;

ULONG dbg_call(APTR fn, ULONG a0, ULONG d0);
void dbg_main(void);
void dbg_state(void), dbg_super(void), dbg_user(void), dbg_wait(void), dbg_eval(void),
    dbg_clean(void);

/* _start: the module's entry (hunk offset 0).  dbg_call(fn, a0, d0) calls
   an ltable entry; a0, a1, a2 it returns go to dbg_ra0..2.  The handlers
   get a0 = the argument and keep d2-d7/a2-a6 (C does); the state handler
   (supervisor mode, every statement) may change only a0/a1 and returns
   Z = 1 to go on: it writes the record (trapregs + 64) into the ring
   (pos = (pos + 4) & $0FFC), then stops when the stop word is set, unless
   a level is set and the program's a7 (trapregs + 60) is below it
   (dbgcore.h dbg_level_go); the wait handler returns d0 = 0. */
__asm__(
"   .text\n"
"   .even\n"
"   .globl  _start\n"
"_start:\n"
"   jmp     _dbg_main\n"
"   .globl  _dbg_call\n"
"_dbg_call:\n"
"   movem.l d2-d7/a2-a6,-(sp)\n"
"   move.l  48(sp),a1\n"
"   move.l  52(sp),a0\n"
"   move.l  56(sp),d0\n"
"   jsr     (a1)\n"
"   move.l  a0,_dbg_ra0\n"
"   move.l  a1,_dbg_ra1\n"
"   move.l  a2,_dbg_ra2\n"
"   movem.l (sp)+,d2-d7/a2-a6\n"
"   rts\n"
"   .globl  _dbg_state,_dbg_super,_dbg_user,_dbg_wait,_dbg_eval,_dbg_clean\n"
"_dbg_state:\n"
"   move.l  d0,-(sp)\n"
"   move.w  _dbg_ringpos,d0\n"
"   addq.w  #4,d0\n"
"   and.w   #0x0ffc,d0\n"
"   move.w  d0,_dbg_ringpos\n"
"   lea     _dbg_ring,a1\n"
"   move.l  64(a0),0(a1,d0.w)\n"
"   cmp.w   #1024,_dbg_ringn\n"
"   bcc.s   1f\n"
"   addq.w  #1,_dbg_ringn\n"
"1: tst.w   _dbg_stopword\n"
"   beq.s   3f\n"
"   move.l  _dbg_level,d0\n"
"   beq.s   2f\n"
"   cmp.l   60(a0),d0\n"
"   bhi.s   3f\n"
"2: movem.l (sp)+,d0\n"                 /* stop: Z = 0 */
"   andi.b  #0xfb,ccr\n"
"   rts\n"
"3: movem.l (sp)+,d0\n"                 /* go on: Z = 1 */
"   ori.b   #4,ccr\n"
"   rts\n"
"_dbg_super:\n"
"   move.l  a0,-(sp)\n"
"   jsr     _dbg_super_c\n"
"   addq.l  #4,sp\n"
"   rts\n"
"_dbg_user:\n"
"   move.l  a0,-(sp)\n"
"   jsr     _dbg_user_c\n"
"   addq.l  #4,sp\n"
"   rts\n"
"_dbg_eval:\n"
"   move.l  a0,-(sp)\n"
"   jsr     _dbg_eval_c\n"
"   addq.l  #4,sp\n"
"   rts\n"
"_dbg_wait:\n"
"   jsr     _dbg_wait_c\n"
"   moveq   #0,d0\n"
"   rts\n"
"_dbg_clean:\n"
"   jsr     _dbg_clean_c\n"
"   rts\n");

static int slen(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}

static int sequal(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

/* the C compiler may call these for a structure copy or clear */
void *memset(void *d, int c, unsigned long n);
void *memcpy(void *d, const void *s, unsigned long n);
void *memset(void *d, int c, unsigned long n)
{
    unsigned char *p = d;
    while (n--)
        *p++ = (unsigned char)c;
    return d;
}
void *memcpy(void *d, const void *s, unsigned long n)
{
    unsigned char *p = d;
    const unsigned char *q = s;
    while (n--)
        *p++ = *q++;
    return d;
}

/* ------------------------------------------------ the program's side */

static const struct dbg_rec *trappc(void)
{
    return (const struct dbg_rec *)trapregs[16];
}

/* an event into the queue (the oldest dropped when it is full); its
   sequence number */
static ULONG post(UBYTE kind, const struct dbg_rec *rec, const char *pre, const char *text)
{
    struct event *e;
    ULONG seq;
    int n = 0;

    Forbid();
    if (evn == NEV) {
        evhead = (UWORD)((evhead + 1) % NEV);
        evn--;
    }
    e = &evq[(evhead + evn) % NEV];
    evn++;
    e->kind = kind;
    e->rec = rec;
    while (pre && *pre && n < EVTEXT)
        e->text[n++] = *pre++;
    while (text && *text && n < EVTEXT)
        e->text[n++] = *text++;
    e->text[n] = 0;
    e->seq = seq = ++evseq;
    Permit();
    Signal(uitask, evmask);
    return seq;
}

/* a stop with a message: debuglib's stop (dostop, Ctrl-LAlt-C), a runtime
   error, "End of Program" */
static void stopwith(UBYTE kind, const char *pre, const char *text)
{
    Forbid();
    status = ST_STOP;
    dbg_stopword = 1;
    dbg_level = 0;
    steps = 0;
    Permit();
    post(kind, trappc(), pre, text);
}

void dbg_super_c(const char *t)
{
    stopwith(EV_SUPER, "(*) ", t);
}

void dbg_user_c(const char *t)
{
    stopwith(EV_USER, 0, t);
}

void dbg_eval_c(const char *t)
{
    post(EV_EVAL, 0, 0, t);
}

/* the program's task sleeps until the UI has been through a pass of its
   loop (wakeup).  Called in Forbid, right after the test of what it waits
   for: Wait lets the other tasks run, so no change is lost.  The signal is
   exec's SIGF_SINGLE (the module owns no signal bit of this task), sent
   only while the task is in this Wait, so no semaphore sees it.  Not
   WaitTOF (#1422): with the Workbench on a graphics card the UI got only
   about one drawing step per frame done while the program called it */
static void sleepon(void)
{
    sleeper = FindTask(0);
    sleepdata = sleeper->tc_UserData;
    SetSignal(0, SIGF_SINGLE);
    Wait(SIGF_SINGLE);
}

/* the UI's side, once in every pass of its loops: after the window's
   messages, so a traced program cannot keep the UI from them.  !PANIC!
   removes the program with RemTask and the module is not told: the task is
   signalled only if exec still has it among the waiting ones (found by its
   address, a removed task is not read).  Another task could have got that
   address: it must also wait for SIGF_SINGLE alone and have the program's
   tc_UserData, the editor's token list.  Only a program of the same editor
   has that too: one started after !PANIC! would have to get the address
   and wait for a semaphore before the next pass (the timer: 250 ms), which
   forgets the old task; accepted */
static void wakeup(void)
{
    struct Node *n;

    Disable();
    if (sleeper) {
        for (n = SysBase->TaskWait.lh_Head; n->ln_Succ; n = n->ln_Succ)
            if (n == &sleeper->tc_Node) {
                if (sleeper->tc_SigWait == SIGF_SINGLE && sleeper->tc_UserData == sleepdata)
                    Signal(sleeper, SIGF_SINGLE);
                break;
            }
        sleeper = 0;
    }
    Enable();
}

/* the wait handler: called by debuglib's handleflags after the flags were
   served, at every statement the state handler stopped and after a stop
   with a message.  Tracing: the line is shown, then on.  Stopped: the line
   is shown once per stop, then it waits until STP, RUN, TRC or a flag of
   debuglib (EVL, EXC, SKP, the end), which handleflags serves before it
   calls this handler again */
void dbg_wait_c(void)
{
    const struct dbg_rec *rec = trappc();

    if (status == ST_TRACE) {
        ULONG seq = post(EV_LINE, rec, 0, 0);

        Forbid();
        while (evdrawn != seq && status == ST_TRACE && !dbgflags[0])
            sleepon();
        Permit();
        return;
    }
    if (status != ST_STOP)
        return;
    if (!atstop || stoprec != rec) {
        atstop = 1;
        stoprec = rec;
        post(EV_LINE, rec, 0, 0);
    }
    Forbid();
    while (!dbgflags[0]) {              /* a flag: served, then here again */
        if (steps) {
            steps--;
            atstop = 0;
            break;
        }
        if (status != ST_STOP) {
            atstop = 0;
            break;
        }
        sleepon();
    }
    Permit();
}

/* the end of the program (dhandlerlib's finit, the program's task) */
void dbg_clean_c(void)
{
    post(EV_END, 0, 0, 0);
}

/* ------------------------------------------------------------ the UI */

static struct TextAttr topaz8 = { (STRPTR)"topaz.font", 8, FS_NORMAL, FPF_ROMFONT };
static struct TextFont *font;

/* the gadget row (IDs 1..NGAD) */
enum { G_BRK = 1, G_STP, G_OVR, G_SKP, G_TRC, G_RUN, G_BACK, G_FWD, G_EXC, G_EVL };
#define NGAD DBG_NGAD
#define glabel dbg_glabel
static struct Gadget gad[NGAD];
static struct IntuiText gtext[NGAD];
static struct Border gbord[NGAD][2];
static WORD gxy[NGAD][2][6];
static UBYTE gdis[NGAD];                /* drawn disabled */
static struct dbg_box gbox[NGAD];
static int helpgad = -1;                /* the gadget whose help the title shows */

static struct Window *win;
static struct dbgm model;
static WORD rowy0;                      /* top of the text area in the window */
static WORD rowwidth;                   /* width of the gadget row */
static WORD gadtop;

/* the shown state */
static const struct dbg_rec *currec;    /* the current statement */
static struct dbg_hist hist;
static char msg[EVTEXT + 1];
static UBYTE ended;                     /* "End of Program" */
static UBYTE quitting;
static UBYTE shown;                     /* something was shown: the text area */

static void setmsg(const char *t)
{
    int n = 0;
    while (t && t[n] && n < EVTEXT) {
        msg[n] = t[n];
        n++;
    }
    msg[n] = 0;
}

/* the screen in front */
static struct Screen *frontscreen(void)
{
    ULONG lock = LockIBase(0);
    struct Screen *s = IntuitionBase->FirstScreen;
    UnlockIBase(lock);
    return s;
}

static WORD barheight(struct Screen *s)
{
    return (WORD)(s->WBorTop + s->Font->ta_YSize + 1);
}

/* the gadget row for a window on screen s */
static void makegads(struct Screen *s)
{
    WORD x = (WORD)(s->WBorLeft + 4);
    int i;

    gadtop = (WORD)(barheight(s) + 2);
    for (i = 0; i < NGAD; i++) {
        struct Gadget *g = &gad[i];
        WORD w = (WORD)(slen(glabel[i]) * 8 + 6), h = 11;
        WORD *a = gxy[i][0], *b = gxy[i][1];

        memset(g, 0, sizeof *g);
        g->NextGadget = i + 1 < NGAD ? &gad[i + 1] : 0;
        g->LeftEdge = x;
        g->TopEdge = gadtop;
        g->Width = w;
        g->Height = h;
        g->Flags = GFLG_GADGHCOMP | (gdis[i] ? GFLG_DISABLED : 0);
        g->Activation = GACT_RELVERIFY;
        g->GadgetType = GTYP_BOOLGADGET;
        g->GadgetRender = &gbord[i][0];
        g->GadgetText = &gtext[i];
        g->GadgetID = (UWORD)(i + 1);
        gbox[i] = (struct dbg_box){ x, gadtop, w, h };
        /* a box: light top-left, dark bottom-right */
        a[0] = 0; a[1] = (WORD)(h - 1); a[2] = 0; a[3] = 0; a[4] = (WORD)(w - 1); a[5] = 0;
        b[0] = (WORD)(w - 1); b[1] = 0; b[2] = (WORD)(w - 1); b[3] = (WORD)(h - 1);
        b[4] = 0; b[5] = (WORD)(h - 1);
        gbord[i][0] = (struct Border){ 0, 0, 2, 0, JAM1, 3, a, &gbord[i][1] };
        gbord[i][1] = (struct Border){ 0, 0, 1, 0, JAM1, 3, b, 0 };
        gtext[i] = (struct IntuiText){ 1, 0, JAM1, 3, 2, &topaz8, (UBYTE *)glabel[i], 0 };
        x = (WORD)(x + w + 2);
    }
    rowwidth = x;
    rowy0 = (WORD)(gadtop + 11 + 3);
}

/* the window's text: rows and columns that fit */
static int ncols(void)
{
    int c = (win->Width - win->BorderLeft - win->BorderRight - 4) / 8;
    return c > DBGM_COLS ? DBGM_COLS : c < 1 ? 1 : c;
}

static int nsrcrows(void)
{
    int r = (win->Height - win->BorderBottom - rowy0 - 1) / 8 - 1;
    return r > DBGM_ROWS - 1 ? DBGM_ROWS - 1 : r;
}

/* the model from the shown state (under Forbid: a driver reads it) */
static void fillmodel(void)
{
    int nr = nsrcrows(), nc = ncols();
    const struct dbg_rec *r = hist.view ? dbg_hist_rec(&hist) : currec;

    Forbid();
    if (nr < 1 || !shown) {
        model.magic = DBGM_MAGIC;
        model.nrows = 0;
        model.cols = (UWORD)nc;
        model.row[0].kind = DBGM_EMPTY;
        model.row[0].mcol = -1;
        model.row[0].text[0] = 0;
    } else {
        dbg_rows(&model, nr, nc, r, hist.view ? DBGM_HIST : DBGM_CUR, toks, &inctoks);
        dbg_msgrow(&model, nr, nc, msg);
    }
    Permit();
}

static void drawtext(struct RastPort *rp, WORD x, WORD y, const char *t, int n)
{
    if (n > 0) {
        Move(rp, x, (WORD)(y + font->tf_Baseline));
        Text(rp, (CONST_STRPTR)t, (UWORD)n);
    }
}

/* the cells the rows cover on the screen */
static struct dbg_drawn drawn;

/* the text area as the model says; all: it is cleared first (a new window
   or size).  Otherwise the text replaces the old one in place, the area is
   never empty in between (#1424) */
static void drawmodel(int all)
{
    struct RastPort *rp = win->RPort;
    WORD x0 = (WORD)(win->BorderLeft + 2), xr = (WORD)(win->Width - win->BorderRight - 1);
    WORD yb = (WORD)(win->Height - win->BorderBottom - 1);
    int r, nrows = model.nrows;

    if (all) {
        SetAPen(rp, 0);
        if (rowy0 <= yb)
            RectFill(rp, (WORD)win->BorderLeft, rowy0, xr, yb);
        dbg_drawn_reset(&drawn);
    }
    if (!nrows)
        return;
    SetDrMd(rp, JAM2);
    SetBPen(rp, 0);
    for (r = 0; r <= nrows; r++) {
        const struct dbgm_row *row = &model.row[r];
        WORD y = (WORD)(rowy0 + r * 8), xm;
        int n, m = row->mcol, tail = dbg_rowtail(&drawn, r, row, &n);

        SetAPen(rp, row->kind == DBGM_MSG || row->kind == DBGM_INC ? 3 : 1);
        if (m < 0 || !n)
            drawtext(rp, x0, y, row->text, n);
        else {
            xm = (WORD)(x0 + m * 8);
            drawtext(rp, x0, y, row->text, m);
            drawtext(rp, (WORD)(xm + 8), y, row->text + m, n - 1 - m);
            SetAPen(rp, 3);
            if (row->kind == DBGM_HIST)
                drawtext(rp, xm, y, ">", 1);
            else {
                /* a block of 7 pixels, the cell's last column empty */
                RectFill(rp, xm, y, (WORD)(xm + 6), (WORD)(y + 7));
                SetAPen(rp, 0);
                RectFill(rp, (WORD)(xm + 7), y, (WORD)(xm + 7), (WORD)(y + 7));
            }
        }
        if (tail) {
            SetAPen(rp, 0);
            RectFill(rp, (WORD)(x0 + n * 8), y, (WORD)(x0 + (n + tail) * 8 - 1), (WORD)(y + 7));
        }
    }
}

/* the window's size when the text was last drawn: SizeWindow works
   later, and Kickstart 1.3 sends no NEWSIZE for it, so the main loop
   draws again when the size has changed (the timer wakes it) */
static WORD drawnw, drawnh;

/* the size asked for in needtext while Intuition has not carried it out */
static struct dbg_grow grow;

static void redraw(void)
{
    int all;

    if (!win)
        return;
    all = win->Width != drawnw || win->Height != drawnh;
    drawnw = win->Width;
    drawnh = win->Height;
    fillmodel();
    drawmodel(all);
}

/* a gadget enabled or disabled, drawn anew (Kickstart 1.3's OnGadget
   leaves the ghost pattern: the gadget's area is cleared first) */
static void setdisabled(int id, int dis)
{
    struct Gadget *g = &gad[id - 1];
    UWORD pos;

    if (gdis[id - 1] == dis)
        return;
    gdis[id - 1] = (UBYTE)dis;
    if (!win)
        return;
    pos = RemoveGadget(win, g);
    if (dis)
        g->Flags |= GFLG_DISABLED;
    else
        g->Flags &= ~GFLG_DISABLED;
    SetAPen(win->RPort, 0);
    RectFill(win->RPort, g->LeftEdge, g->TopEdge, (WORD)(g->LeftEdge + g->Width - 1),
             (WORD)(g->TopEdge + g->Height - 1));
    AddGadget(win, g, pos);
    RefreshGList(g, win, 0, 1);
}

/* the gadgets without a function in this state are disabled */
static void gadstate(void)
{
    int st = status, stopped = st == ST_STOP && shown;
    int live = !ended && !quitting;

    setdisabled(G_BRK, !(live && st != ST_STOP));
    setdisabled(G_STP, !(live && stopped));
    setdisabled(G_OVR, !(live && stopped));
    setdisabled(G_SKP, !(live && stopped));
    setdisabled(G_TRC, !(live && st != ST_TRACE));
    setdisabled(G_RUN, !(live && st != ST_RUN));
    setdisabled(G_BACK, !(stopped && hist.count > 1));
    setdisabled(G_FWD, !(stopped && hist.count > 1));
    setdisabled(G_EXC, quitting);
    setdisabled(G_EVL, quitting);
}

static void closewin(void)
{
    if (win) {
        win->UserData = 0;
        CloseWindow(win);
        win = 0;
    }
}

/* the window on screen s, w x h at x, y (fitted to the screen) */
static int openwin(struct Screen *s, WORD x, WORD y, WORD w, WORD h)
{
    struct NewWindow nw;
    WORD minw, minh;

    makegads(s);
    minw = (WORD)(rowwidth + 18 + 4);
    minh = (WORD)(rowy0 + 3);
    if (w < minw)
        w = minw;
    if (h < minh)
        h = minh;
    if (w > s->Width)
        w = s->Width;
    if (h > s->Height)
        h = s->Height;
    if (x + w > s->Width)
        x = (WORD)(s->Width - w);
    if (y + h > s->Height)
        y = (WORD)(s->Height - h);
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    memset(&nw, 0, sizeof nw);
    nw.LeftEdge = x;
    nw.TopEdge = y;
    nw.Width = w;
    nw.Height = h;
    nw.DetailPen = 0;
    nw.BlockPen = 1;
    nw.IDCMPFlags = IDCMP_GADGETUP | IDCMP_CLOSEWINDOW | IDCMP_RAWKEY | IDCMP_NEWSIZE
        | IDCMP_REFRESHWINDOW | IDCMP_MOUSEMOVE | IDCMP_INACTIVEWINDOW;
    nw.Flags = WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET | WFLG_SIZEGADGET
        | WFLG_SIZEBRIGHT | WFLG_SMART_REFRESH | WFLG_NOCAREREFRESH | WFLG_RMBTRAP
        | WFLG_REPORTMOUSE;
    nw.FirstGadget = &gad[0];
    nw.Title = (UBYTE *)dbg_title[0];
    helpgad = -1;
    nw.MinWidth = minw;
    nw.MinHeight = minh;
    nw.MaxWidth = (UWORD)s->Width;
    nw.MaxHeight = (UWORD)s->Height;
    if ((s->Flags & SCREENTYPE) == WBENCHSCREEN)
        nw.Type = WBENCHSCREEN;
    else {
        nw.Type = CUSTOMSCREEN;
        nw.Screen = s;
    }
    win = OpenWindow(&nw);
    if (!win)
        return 0;
    dbg_grow_reset(&grow);
    SetFont(win->RPort, font);
    win->UserData = (APTR)&model;
    drawnw = 0;                         /* a new window: all of it */
    redraw();
    return 1;
}

/* the window as at the start: the gadget row only, centred at the top */
static int openfirst(void)
{
    struct Screen *s = frontscreen();
    WORD w;

    makegads(s);
    w = (WORD)(rowwidth + 18 + 4);
    return openwin(s, (WORD)((s->Width - w) / 2), (WORD)(barheight(s) + 1), w, (WORD)(rowy0 + 3));
}

/* something to show: three source lines (the shown one in the middle) and
   the message line, at most the screen's height.  The size is asked for
   once: from the size asked for before while Intuition has not carried it
   out (#1387) */
static void needtext(void)
{
    int dmove, dsize;

    shown = 1;
    if (!win)
        return;
    if (dbg_grow_ask(&grow, win->TopEdge, win->Height, rowy0 + 4 * 8 + 1 + win->BorderBottom,
                     win->WScreen->Height, &dmove, &dsize)) {
        if (dmove)
            MoveWindow(win, 0, (WORD)dmove);
        if (dsize)
            SizeWindow(win, 0, (WORD)dsize);
    }
}

/* the window follows the front screen (only at a stop: the program does
   not run and cannot close its screen under the window) */
static void follow(void)
{
    struct Screen *s = frontscreen();
    WORD x, y, w, h;

    if (!win || s == win->WScreen || status != ST_STOP)
        return;
    x = win->LeftEdge;
    y = win->TopEdge;
    w = win->Width;
    h = win->Height;
    if (grow.pend) {
        /* the size asked for, not yet carried out */
        y = (WORD)grow.top;
        h = (WORD)grow.h;
    }
    closewin();
    if (!openwin(s, x, y, w, h))
        openfirst();
}

/* the history from the ring (a snapshot: the program is stopped) */
static void takehist(void)
{
    hist.ring = dbg_ring;
    hist.pos = dbg_ringpos;
    hist.count = dbg_ringn;
    hist.view = 0;
}

static int iserror(const char *t)
{
    return !sequal(t, "***** Interupted *****") && !sequal(t, "Interrupted - program start")
        && !sequal(t, "End of Program");
}

/* the events of the program's task; 1: the end */
static int events(void)
{
    for (;;) {
        struct event e;

        Forbid();
        if (!evn) {
            Permit();
            return 0;
        }
        e = evq[evhead];
        evhead = (UWORD)((evhead + 1) % NEV);
        evn--;
        Permit();
        switch (e.kind) {
        case EV_END:
            return 1;
        case EV_USER:
        case EV_SUPER:
            setmsg(e.text);
            if (sequal(e.text, "End of Program"))
                ended = 1;
            currec = e.rec;
            takehist();
            needtext();
            redraw();
            if (win && iserror(e.text)) {
                DisplayBeep(win->WScreen);
                ScreenToFront(win->WScreen);
                ActivateWindow(win);
            }
            break;
        case EV_EVAL:
            setmsg(e.text);
            needtext();
            redraw();
            break;
        case EV_LINE:
            currec = e.rec;
            if (status == ST_STOP)
                takehist();
            else
                hist.view = 0;
            needtext();
            redraw();
            evdrawn = e.seq;
            break;
        }
        gadstate();
    }
}

/* the timer of the front screen check (timer.device, UNIT_VBLANK; the
   port made by hand: no amiga.lib) */
static struct MsgPort tport;
static struct timerequest treq;
static int topen;

static void tsend(void)
{
    treq.tr_node.io_Command = TR_ADDREQUEST;
    treq.tr_time.tv_secs = 0;
    treq.tr_time.tv_micro = 250000;
    SendIO(&treq.tr_node);
}

/* the input window of EVL/EXC: the text into buf (0: cancelled, or the end
   of the program: *end set) */
static char evalbuf[257], execbuf[257], undobuf[257];

static int ask(const char *title, char *buf, int *end)
{
    struct NewWindow nw;
    struct Window *iw;
    struct Gadget sg;
    struct StringInfo si;
    struct Screen *s = win->WScreen;
    WORD bh = barheight(s);
    int done = 0, ok = 0;

    memset(&sg, 0, sizeof sg);
    memset(&si, 0, sizeof si);
    buf[0] = 0;
    si.Buffer = (UBYTE *)buf;
    si.UndoBuffer = (UBYTE *)undobuf;
    si.MaxChars = 256;
    sg.LeftEdge = (WORD)(s->WBorLeft + 6);
    sg.TopEdge = (WORD)(bh + 3);
    sg.Width = (WORD)(win->Width - s->WBorLeft - s->WBorRight - 12);
    sg.Height = 9;
    sg.Flags = GFLG_GADGHCOMP;
    sg.Activation = GACT_RELVERIFY;
    sg.GadgetType = GTYP_STRGADGET;
    sg.SpecialInfo = &si;
    sg.GadgetID = 1;
    memset(&nw, 0, sizeof nw);
    nw.LeftEdge = win->LeftEdge;
    nw.TopEdge = (WORD)(win->TopEdge + 8);
    nw.Width = win->Width;
    nw.Height = (WORD)(bh + 3 + 9 + 3 + s->WBorBottom);
    if (nw.TopEdge + nw.Height > s->Height)
        nw.TopEdge = (WORD)(s->Height - nw.Height);
    nw.DetailPen = 0;
    nw.BlockPen = 1;
    nw.IDCMPFlags = IDCMP_GADGETUP | IDCMP_CLOSEWINDOW;
    nw.Flags = WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET | WFLG_ACTIVATE
        | WFLG_SMART_REFRESH | WFLG_NOCAREREFRESH | WFLG_RMBTRAP;
    nw.FirstGadget = &sg;
    nw.Title = (UBYTE *)title;
    if ((s->Flags & SCREENTYPE) == WBENCHSCREEN)
        nw.Type = WBENCHSCREEN;
    else {
        nw.Type = CUSTOMSCREEN;
        nw.Screen = s;
    }
    iw = OpenWindow(&nw);
    if (!iw) {
        DisplayBeep(s);
        return 0;
    }
    ActivateGadget(&sg, iw, 0);
    while (!done) {
        struct IntuiMessage *im;
        ULONG got;

        wakeup();                       /* a traced program goes on */
        /* the timer too: a flag set by Ctrl-LAlt-C wakes nobody */
        got = Wait((1UL << iw->UserPort->mp_SigBit) | evmask
                   | (topen ? 1UL << tport.mp_SigBit : 0));
        if (topen && (got & (1UL << tport.mp_SigBit)) && GetMsg(&tport))
            tsend();

        if ((got & evmask) && events()) {
            *end = 1;
            break;
        }
        while ((im = (struct IntuiMessage *)GetMsg(iw->UserPort))) {
            ULONG class = im->Class;
            ReplyMsg(&im->ExecMessage);
            if (class == IDCMP_GADGETUP)
                done = ok = 1;
            else if (class == IDCMP_CLOSEWINDOW)
                done = 1;
        }
    }
    CloseWindow(iw);
    return ok && buf[0];
}

/* a gadget of the row, the close gadget, Esc; 1: the end of the program */
static int pressed(int id)
{
    int end = 0;

    switch (id) {
    case G_BRK:
        if (status != ST_STOP)
            dbg_call(ltable[L_DOSTOP], 0, 0);
        break;
    case G_STP:                         /* step into */
    case G_OVR:                         /* step over: the level of this stop */
        if (status == ST_STOP && !ended) {
            Forbid();
            dbg_level = id == G_OVR ? trapregs[15] : 0;
            steps++;
            Permit();
        }
        break;
    case G_SKP:
        if (status == ST_STOP && !ended)
            dbg_call(ltable[L_DOSKIP], 0, 0);
        break;
    case G_TRC:
        if (!ended) {
            Forbid();
            dbg_level = 0;
            status = ST_TRACE;
            dbg_stopword = 1;
            Permit();
            hist.view = 0;
        }
        break;
    case G_RUN:
        if (!ended) {
            Forbid();
            status = ST_RUN;
            dbg_stopword = 0;
            dbg_level = 0;
            Permit();
            hist.view = 0;
            redraw();
        }
        break;
    case G_BACK:
        if (status == ST_STOP) {
            if (dbg_hist_back(&hist)) {
                setmsg("AT END OF BUFFER");
                DisplayBeep(win->WScreen);
            }
            redraw();
        }
        break;
    case G_FWD:
        if (status == ST_STOP) {
            if (dbg_hist_fwd(&hist))
                setmsg("AT END OF BUFFER");
            redraw();
        }
        break;
    case G_EXC:
        if (ask("Execute...", execbuf, &end))
            dbg_call(ltable[L_DOEXECUTE], (ULONG)execbuf, 0);
        break;
    case G_EVL:
        if (ask("Evaluate...", evalbuf, &end))
            dbg_call(ltable[L_DOEVALUATE], (ULONG)evalbuf, 0);
        break;
    case 0:                             /* Esc, the close gadget */
        if (!quitting) {
            quitting = 1;
            dbg_call(ltable[L_DOQUIT], 0, 0);
        }
        break;
    }
    gadstate();
    return end;
}

/* the window's messages; 1: the end of the program */
static int intuition(void)
{
    struct IntuiMessage *im;

    while (win && (im = (struct IntuiMessage *)GetMsg(win->UserPort))) {
        ULONG class = im->Class;
        UWORD code = im->Code;
        WORD im_x = im->MouseX, im_y = im->MouseY;
        struct Gadget *g = (struct Gadget *)im->IAddress;
        int id = -1;

        ReplyMsg(&im->ExecMessage);
        if (class == IDCMP_GADGETUP && g)
            id = g->GadgetID;
        else if (class == IDCMP_CLOSEWINDOW || (class == IDCMP_RAWKEY && code == 0x45))
            id = 0;
        else if (class == IDCMP_NEWSIZE) {
            dbg_grow_reset(&grow);
            drawnw = 0;                 /* all of it */
            redraw();
        }
        else if (class == IDCMP_MOUSEMOVE || class == IDCMP_INACTIVEWINDOW) {
            /* the help of the gadget under the pointer in the title */
            int h = class == IDCMP_MOUSEMOVE ? dbg_hit(gbox, NGAD, im_x, im_y) : -1;
            if (h != helpgad) {
                helpgad = h;
                SetWindowTitles(win, (UBYTE *)dbg_title[h + 1], (UBYTE *)-1);
            }
        }
        else if (class == IDCMP_REFRESHWINDOW) {
            BeginRefresh(win);
            EndRefresh(win, TRUE);
        }
        if (id >= 0 && pressed(id))
            return 1;
    }
    return 0;
}

static int topenit(void)
{
    BYTE sig = AllocSignal(-1);

    if (sig < 0)
        return 0;
    tport.mp_Node.ln_Type = NT_MSGPORT;
    tport.mp_Flags = PA_SIGNAL;
    tport.mp_SigBit = (UBYTE)sig;
    tport.mp_SigTask = uitask;
    tport.mp_MsgList.lh_Head = (struct Node *)&tport.mp_MsgList.lh_Tail;
    tport.mp_MsgList.lh_Tail = 0;
    tport.mp_MsgList.lh_TailPred = (struct Node *)&tport.mp_MsgList.lh_Head;
    treq.tr_node.io_Message.mn_Node.ln_Type = NT_REPLYMSG;
    treq.tr_node.io_Message.mn_ReplyPort = &tport;
    treq.tr_node.io_Message.mn_Length = sizeof treq;
    if (OpenDevice((CONST_STRPTR)"timer.device", UNIT_VBLANK, &treq.tr_node, 0)) {
        FreeSignal(sig);
        return 0;
    }
    topen = 1;
    tsend();
    return 1;
}

static void tclose(void)
{
    if (!topen)
        return;
    AbortIO(&treq.tr_node);
    WaitIO(&treq.tr_node);
    CloseDevice(&treq.tr_node);
    FreeSignal(tport.mp_SigBit);
    topen = 0;
}

/* the state of a run.  The editor loads the module once and dhandlerlib
   starts it again for every program it runs: the data keep the values of
   the run before */
static void resetstate(void)
{
    dbg_ringpos = dbg_ringn = 0;
    dbg_stopword = 0;
    dbg_level = 0;
    status = ST_RUN;
    steps = 0;
    atstop = 0;
    stoprec = 0;
    sleeper = 0;
    evhead = evn = 0;
    evseq = evdrawn = 0;
    win = 0;
    font = 0;
    topen = 0;
    currec = 0;
    memset(&hist, 0, sizeof hist);
    msg[0] = 0;
    ended = quitting = shown = 0;
    memset(gdis, 0, sizeof gdis);
    helpgad = -1;
    drawnw = drawnh = 0;
    dbg_grow_reset(&grow);
    model.magic = 0;
}

void dbg_main(void)
{
    BYTE evsig;

    SysBase = *(struct ExecBase **)4;
    uitask = FindTask(0);
    /* above the program (both start with 0): a running program that waits
       with VWait (WaitTOF) in its loop otherwise lets the UI draw only
       about one step per frame on a graphics card (#1422) */
    SetTaskPri(uitask, 1);
    ltable = (APTR *)uitask->tc_UserData;
    resetstate();
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 33);
    GfxBase = (struct GfxBase *)OpenLibrary((CONST_STRPTR)"graphics.library", 33);
    evsig = AllocSignal(-1);
    evmask = evsig >= 0 ? 1UL << evsig : SIGBREAKF_CTRL_F;
    font = GfxBase ? OpenFont(&topaz8) : 0;
    htable[0] = dbg_state;
    htable[1] = dbg_super;
    htable[2] = dbg_user;
    htable[3] = dbg_wait;
    htable[4] = dbg_eval;
    htable[5] = dbg_clean;
    /* always: dhandlerlib waits for it, else the program hangs */
    dbg_call(ltable[L_DOSETHANDLER], (ULONG)htable, (ULONG)&pflag);
    trapregs = (ULONG *)dbg_ra0;
    dbgflags = (volatile UBYTE *)dbg_ra1 + 2;
    toks = (struct dbg_tok *)dbg_ra2;
    dbg_findinc(toks, &inctoks);
    hist.ring = dbg_ring;
    gadstate();                         /* the window opens with this state */
    if (!IntuitionBase || !GfxBase || !font || !openfirst()) {
        /* no window: end the program at its next statement */
        dbg_call(ltable[L_DOQUIT], 0, 0);
        quitting = 1;
    } else {
        topenit();
        gadstate();
    }
    for (;;) {
        ULONG got = Wait(evmask | (win ? 1UL << win->UserPort->mp_SigBit : 0)
                         | (topen ? 1UL << tport.mp_SigBit : 0));

        if (topen && (got & (1UL << tport.mp_SigBit)) && GetMsg(&tport)) {
            follow();
            tsend();
        }
        if (events())
            break;
        if (intuition())
            break;
        if (win && (win->Width != drawnw || win->Height != drawnh))
            redraw();
        if (!win && !quitting) {
            /* the window is gone (a reopen failed): end the program */
            quitting = 1;
            dbg_call(ltable[L_DOQUIT], 0, 0);
        }
        wakeup();
    }
    tclose();
    closewin();
    if (font)
        CloseFont(font);
    if (evsig >= 0)
        FreeSignal(evsig);
    if (GfxBase)
        CloseLibrary((struct Library *)GfxBase);
    if (IntuitionBase)
        CloseLibrary((struct Library *)IntuitionBase);
}
