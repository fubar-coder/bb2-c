/*
 * comdata.c - the comdata binding of the headless editor (edstub.h): the
 * load file that blitz2 loads as blitz2:ted.  Its init entry (start.c
 * `outside`), the table comdata of the services (services.c) with the
 * register handlers of its entries, the main entry, the compiler's calls
 * through its edstruct, and the libc replacements of a program without a
 * C runtime.
 */
#include <exec/memory.h>
#include <exec/tasks.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "edstub.h"

struct ExecBase *SysBase;
struct DosLibrary *DOSBase;
struct IntuitionBase *IntuitionBase;    /* for the compiler: comdata+44 */

struct edstruct *edstub_ed;

void edstub_tomain(void);
void edstub_unwind(void) __attribute__((noreturn));
ULONG edstub_abort_sp;

#define STUB(n) extern void n##_stub(void)
STUB(screenclose); STUB(screenopen2); STUB(openreq); STUB(closereq);
STUB(getinput); STUB(error); STUB(detokallz); STUB(tokall); STUB(ezfreq);
STUB(refgads); STUB(getinput2); STUB(tokone); STUB(openio); STUB(closeio);
STUB(actgad); STUB(pointeron); STUB(sleepon); STUB(extalloc);
STUB(progress);

/* ---------------------------------------------------------------------
 * The table.  comdata (what blitz2 gets in a1) is &cd.openreq; the two
 * longwords before it are screenclose (-8) and screenopen2 (-4).
 * Alignment of longs on m68k is 2, so 92 (word) / 94 (long) need no
 * packing; the asserts check every offset against ted.s.
 * ------------------------------------------------------------------- */
struct comdata_s {
    APTR screenclose;   /* -8 */
    APTR screenopen2;   /* -4 */
    APTR openreq;       /*  0 a0 = requester template */
    APTR closereq;      /*  4 */
    APTR getinput;      /*  8 out d7 = -1, d6 = gadget id */
    APTR error;         /* 12 a0 = message */
    APTR detokallz;     /* 16 */
    APTR tokall;        /* 20 */
    APTR ezfreq;        /* 24 a0 path, a1 name, a2 title -> d0, Z */
    APTR refgads;       /* 28 */
    APTR getinput2;     /* 32 poll: d7 = 0 nothing */
    APTR combitmap;     /* 36 plane memory for the racing stripe */
    APTR myscreen;      /* 40 */
    APTR extint;        /* 44 IntuitionBase */
    APTR colors;        /* 48 */
    APTR halfcolors;    /* 52 */
    APTR tokone;        /* 56 a0 = line */
    APTR openio;        /* 60 */
    APTR closeio;       /* 64 */
    APTR actgad;        /* 68 */
    APTR pointeron;     /* 72 */
    APTR sleepon;       /* 76 */
    APTR mywindow2;     /* 80 editor window (Width at +8) */
    APTR flag84;        /* 84 ted: &defaultreqga9+13 */
    APTR extalloc;      /* 88 d0 size, d1 flags, a6 exec -> d0 */
    UWORD bmapmul;      /* 92 bytes per plane row */
    APTR req_window;    /* 94 window, +86 = UserPort */
    ULONG progmark;     /* 98 TED-C: 'TEDp' = the progress call is there */
    APTR progress;      /* 102 TED-C: d0 bar, d1 column (#980) */
    ULONG memmark;      /* 106 TED-C: 'TEDm' = the out of memory addition;
                           0: blitz2-c reports out of memory as an error (#369) */
};
#define PROGMARK 0x54454470UL           /* 'TEDp' */
#define CDOFF(m) (offsetof(struct comdata_s, m) - 8)
static_assert(CDOFF(openreq) == 0, "openreq");
static_assert(CDOFF(getinput2) == 32, "getinput2");
static_assert(CDOFF(combitmap) == 36, "combitmap");
static_assert(CDOFF(extint) == 44, "extint");
static_assert(CDOFF(tokone) == 56, "tokone");
static_assert(CDOFF(pointeron) == 72, "pointeron");
static_assert(CDOFF(mywindow2) == 80, "mywindow2");
static_assert(CDOFF(extalloc) == 88, "extalloc");
static_assert(CDOFF(bmapmul) == 92, "bmapmul");
static_assert(CDOFF(req_window) == 94, "req_window");
static_assert(CDOFF(progmark) == 98, "progmark");
static_assert(CDOFF(progress) == 102, "progress");
static_assert(CDOFF(memmark) == 106, "memmark");
static_assert(offsetof(struct Window, UserPort) == 86, "UserPort");
static_assert(offsetof(struct Window, Width) == 8, "Width");
static_assert(offsetof(struct edstruct, colon) == 24, "edstruct");
static_assert(sizeof(struct edstruct) == 28, "edstruct: 14 words");

static struct comdata_s cd = {
    screenclose_stub, screenopen2_stub,
    openreq_stub, closereq_stub, getinput_stub, error_stub,
    detokallz_stub, tokall_stub, ezfreq_stub, refgads_stub, getinput2_stub,
    0, 0, 0, 0, 0,
    tokone_stub, openio_stub, closeio_stub, actgad_stub,
    pointeron_stub, sleepon_stub,
    0, 0, extalloc_stub, 0, 0,
    0, progress_stub,                   /* not announced: edstub_set_progress */
    0                                   /* no out of memory addition */
};

static UWORD colors[32], halfcolors[32];
static UBYTE flag84;
/* the editor's window and the requester's: the compiler reads the width and
   the UserPort */
static struct Window window;

/* ---------------------------------------------------------------------
 * small libc replacements
 * ------------------------------------------------------------------- */
void *memset(void *d, int c, size_t n)
{
    UBYTE *p = d;

    while (n--)
        *p++ = c;
    return d;
}

void *memcpy(void *d, const void *s, size_t n)
{
    UBYTE *p = d;
    const UBYTE *q = s;

    while (n--)
        *p++ = *q++;
    return d;
}

/* ---------------------------------------------------------------------
 * the entries of the table: the registers to the services
 * ------------------------------------------------------------------- */
/* nothing to do without a screen and a source of the editor */
void screenclose_c(struct regs *r) { (void)r; }
void screenopen2_c(struct regs *r) { (void)r; }
void detokallz_c(struct regs *r) { (void)r; }
void tokall_c(struct regs *r) { (void)r; }
void refgads_c(struct regs *r) { (void)r; }
void openio_c(struct regs *r) { (void)r; edstub_openio(); }
void closeio_c(struct regs *r) { (void)r; edstub_closeio(); }
void pointeron_c(struct regs *r) { (void)r; edstub_busy = 0; }
void sleepon_c(struct regs *r) { (void)r; edstub_busy = 1; }
void actgad_c(struct regs *r) { r->d[0] = 1; }    /* ActivateGadget() TRUE */
void tokone_c(struct regs *r) { host_tokenise((UBYTE *)r->a[0]); }
void closereq_c(struct regs *r) { (void)r; edstub_closereq(); }

/* the requesters open now, the last one at edstub_open_requests() - 1 */
static struct Requester *reqstack[EDSTUB_MAXREQ];

static const char *reqtext(struct Requester *r)
{
    if (r && r->ReqText && r->ReqText->IText)
        return (const char *)r->ReqText->IText;
    return "";
}

static const char *gadtext(struct Gadget *g)
{
    if (g->GadgetText && g->GadgetText->IText)
        return (const char *)g->GadgetText->IText;
    return "";
}

/* the window is always "opened" (ted: d0 = the window opened) */
void openreq_c(struct regs *r)
{
    struct Requester *q = (struct Requester *)r->a[0];
    int n = edstub_open_requests();

    if (n < EDSTUB_MAXREQ)
        reqstack[n] = q;
    edstub_openreq(reqtext(q));
    r->d[0] = (ULONG)cd.req_window;
}

/* getinput: answer the topmost requester, d7 = -1 (a gadget), d6 = its id.
   An ENDGADGET closes it, like ted's handled0 does. */
void getinput_c(struct regs *r)
{
    int n = edstub_open_requests();
    struct Requester *q = n ? reqstack[n - 1] : 0;
    struct Gadget *g, *pick = 0, *lastend = 0;
    const char *t = reqtext(q);
    const char *why;
    UWORD want = 0;

    if (!q) {
        why = "no requester open";
        edstub_unexpected++;
    } else {
        if (edstub_prefix(t, "Blitz Basic 2 Version")) {
            want = 1;
            why = "version requester";
        } else if (edstub_prefix(t, "Not Enough Object Memory")) {
            want = edstub_buffers(&why);
        } else {
            why = "unexpected requester, last end gadget";
            edstub_unexpected++;
        }
        for (g = q->ReqGadget; g; g = g->NextGadget) {
            if (want && g->GadgetID == want)
                pick = g;
            if (g->Activation & GACT_ENDGADGET)
                lastend = g;
        }
        if (!pick)
            pick = lastend ? lastend : q->ReqGadget;
    }
    r->d[6] = pick ? pick->GadgetID : 1;
    r->d[7] = (ULONG)-1;
    edstub_answered(t, (UWORD)r->d[6], pick ? gadtext(pick) : 0, why);
    if (pick && (pick->Activation & GACT_ENDGADGET))
        edstub_closereq();
    if (edstub_unexpected > 20)
        edstub_fail("compiler keeps waiting for input");
}

/* d7 = -1 and d6 = the id of the gadget hit, d7 = 0 nothing */
void getinput2_c(struct regs *r)
{
    UWORD id = edstub_getinput2_hook ? edstub_getinput2_hook() : 0;

    r->d[7] = id ? (ULONG)-1 : 0;
    if (id)
        r->d[6] = id;
}

/* out: d0 = name, Z=0 (the stub does tst.l d0; 0 = cancelled) */
void ezfreq_c(struct regs *r)
{
    r->d[0] = (ULONG)edstub_ezfreq((const char *)r->a[2]);
}

void error_c(struct regs *r)
{
    edstub_error((const char *)r->a[0]);
}

/* comdata+102: d0.w bar, d1.w column */
void progress_c(struct regs *r)
{
    host_progress((UWORD)r->d[0], (UWORD)r->d[1]);
}

/* extalloc: AllocMem; on failure log and abort (ted: outmem).  Only the
   original compiler calls it: blitz2-c allocates itself (#369) */
void extalloc_c(struct regs *r)
{
    ULONG size = r->d[0], flags = r->d[1];
    APTR m = AllocMem(size, flags);

    r->d[0] = (ULONG)m;
    if (!m) {
        char lbuf[80];
        struct sb L = { lbuf, 0, sizeof lbuf };

        lbuf[0] = 0;
        sbs(&L, "extalloc AllocMem(");
        sbn(&L, size);
        sbs(&L, ", $");
        sbx(&L, flags, 8);
        sbs(&L, ") failed");
        edstub_log(lbuf);
        edstub_fail("extalloc failed");
    }
}

/* ---------------------------------------------------------------------
 * the binding's part of the frame
 * ------------------------------------------------------------------- */
void edstub_set_progress(int on)
{
    cd.progmark = on ? PROGMARK : 0;
}

void edstub_bind_bitmap(UBYTE *bitmap, UWORD bmapmul)
{
    cd.combitmap = bitmap;
    cd.bmapmul = bmapmul;
}

static void closelibs(void)
{
    if (IntuitionBase)
        CloseLibrary((struct Library *)IntuitionBase);
    if (DOSBase)
        CloseLibrary((struct Library *)DOSBase);
    IntuitionBase = 0;
    DOSBase = 0;
}

/* back behind the main entry (start.c), the libraries closed as at the end
   of main */
void edstub_abort(void)
{
    closelibs();
    edstub_unwind();
}

/* ---------------------------------------------------------------------
 * the compiler's calls: through its edstruct, with its registers
 * ------------------------------------------------------------------- */
/* the compiler's menu callback: d6 = item, a5 = first line, d7 = lines;
   returns d0 = the line of the error (menuret) */
WORD edstub_menu(UWORD item, APTR first, UWORD numlines)
{
    struct regs cr;

    memset(&cr, 0, sizeof cr);
    cr.d[6] = item;
    cr.d[7] = numlines;
    cr.a[5] = (ULONG)first;
    edstub_callregs(edstub_ed->menu, &cr);
    return (WORD)cr.d[0];
}

/* ted: d7 = file handle, a6 = dos */
static void call_xtra(APTR fn, BPTR fh)
{
    struct regs cr;

    memset(&cr, 0, sizeof cr);
    cr.d[7] = fh;
    cr.a[6] = (ULONG)DOSBase;
    edstub_callregs(fn, &cr);
}

void edstub_loadxtra(BPTR fh)
{
    call_xtra(edstub_ed->loadxtra, fh);
}

void edstub_savextra(BPTR fh)
{
    call_xtra(edstub_ed->savextra, fh);
}

APTR edstub_tokens(void)
{
    return edstub_ed->tokens;
}

/* the original compilers keep the help texts in the token list */
ULONG edstub_helptext(UWORD token, char *buf, ULONG size)
{
    (void)token;
    (void)buf;
    (void)size;
    return 0;
}

/* no such calls */
const char *edstub_refused(UWORD n, const char **result)
{
    (void)n;
    (void)result;
    return 0;
}

APTR edstub_direct(UBYTE *line, const char **error)
{
    (void)line;
    *error = 0;
    return 0;
}

void edstub_chars(UBYTE chars[4])
{
    chars[0] = edstub_ed->colon;
    chars[1] = edstub_ed->quote;
    chars[2] = edstub_ed->label;
    chars[3] = edstub_ed->remark;
}

/* ---------------------------------------------------------------------
 * entries
 * ------------------------------------------------------------------- */
void edstub_init_c(struct regs *r)
{
    SysBase = *(struct ExecBase **)4;
    edstub_ed = (struct edstruct *)r->a[1];
    r->d[0] = 1;                        /* fail unless everything is there */
    if (!edstub_ed || SysBase->LibNode.lib_Version < 33)
        return;
    DOSBase = (struct DosLibrary *)OpenLibrary("dos.library", 33);
    if (!DOSBase)
        return;
    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 33);
    if (!IntuitionBase || !edstub_open()) {
        closelibs();
        return;
    }
    window.Width = EDSTUB_WIDTH;
    window.Height = 256;
    window.UserPort = edstub_req_port();
    cd.extint = IntuitionBase;          /* myscreen stays 0 */
    cd.colors = colors;
    cd.halfcolors = halfcolors;
    cd.mywindow2 = &window;
    cd.flag84 = &flag84;
    cd.req_window = &window;
    edstub_init();
    r->a[0] = (ULONG)edstub_tomain;
    r->a[1] = (ULONG)&cd.openreq;
    r->d[0] = 0;
}

void edstub_main_c(struct regs *r)
{
    edstub_run((const char *)r->a[0]);
    closelibs();
}
