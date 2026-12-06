/*
 * comhost.c - the editor services of b2host.h for blitz2 and blitz2-ab3:
 * the editor loaded with LoadSeg and called through the original's
 * register interface (docs/ted/comdata.md).
 *
 * blitz2.s hands the editor's init the block edstruct (the token list,
 * the menu, the entries of the menu and of the .xtra load and save, the
 * characters) and gets the editor's main entry and its table comdata
 * back; the services are register calls into that table (callregs), the
 * editor calls the compiler through the entry stubs below.  The editor is
 * blitz2:ted, or what ext_editor names (blitz2-ab3: ab3cli for a command
 * line run).  The marks of TED-C's additions behind the original table
 * ('TEDp', 'TEDm': the progress call, the out of memory alert, requesters
 * that may fail) are looked at here; with the original TED they are not
 * there.
 *
 * Compiled without link-time optimisation: the entry stubs are assembler
 * that names the C handlers.
 */
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "glue.h"
#include "ext.h"
#include "b2api.h"
#include "b2host.h"

struct IntuitionBase *IntuitionBase;    /* b2host.h; blitz2.s:14866 int */

/* ================================================== edstruct (274) */

/* blitz2.s:274 edstruct: handed to the editor's init in a1; TED copies
   the 28 bytes into its own block */
struct edstruct {
    struct token *toklist;  /* 0  token list (asm: tokens) */
    const char *menus;      /* 4  menu text (b2_menus) */
    APTR loadxtra;          /* 8  .xtra load callback (loadxtra_stub) */
    APTR savextra;          /* 12 .xtra save callback (savextra_stub) */
    APTR menu;              /* 16 menu callback (menu_stub) */
    APTR cleanup;           /* 20 cleanup callback (0) */
    char chars[4];          /* 24 colon, quote, label, remark chars */
};
_Static_assert(sizeof(struct edstruct) == 28, "edstruct");

static struct edstruct edstruct = {
    NULL,                       /* tokens: b2_toklist, at ed_init */
    b2_menus,
    (APTR)loadxtra_stub,        /* load .xtra routine */
    (APTR)savextra_stub,        /* save .xtra routine */
    (APTR)menu_stub,            /* Menu Routine */
    NULL,                       /* cleanup (?) */
    { 0 }                       /* b2_chars, at ed_init */
};

/* the entry stubs (glue.h REGSTUB): the editor's register calls of the
   menu and of the .xtra load and save */
REGSTUB(menu);
REGSTUB(loadxtra);
REGSTUB(savextra);

/* blitz2.s:1498 menu - called by the editor (menu_stub): d6 = item,
   a5 = first line, d7 = number of lines; returns d0 = menuret */
void menu_c(struct m68kregs *r)
{
    UWORD ret = b2_menu((UWORD)r->d[6], (struct editem *)r->a[5], (UWORD)r->d[7]);

    /* asm: move menuret,d0 (word, upper half of d0 untouched) */
    r->d[0] = (r->d[0] & 0xffff0000UL) | ret;
}

/* blitz2.s:15345 loadxtra - r->d[7] file handle, r->a[6] DOSBase */
void loadxtra_c(struct m68kregs *r)
{
    b2_loadxtra((BPTR)r->d[7]);
}

/* blitz2.s:15412 savextra - r->d[7] file handle */
void savextra_c(struct m68kregs *r)
{
    b2_savextra((BPTR)r->d[7]);
}

/* ================================================== comdata */

/* blitz2.s:14689 comdata: the editor's table, longword slots */
static APTR *comdata;
#define CD_L(off)  (*(ULONG *)((UBYTE *)comdata + (off)))
#define CD_FN(off) ((APTR)CD_L(off))
/* data fields */
#define CD_COMBITMAP 36   /* L: plane 0 of the editor screen (the original
                             compiler's racing stripe; not used, #980) */
#define CD_MYSCREEN  40   /* L: editor screen */
#define CD_EXTINT    44   /* L: editor's IntuitionBase */
#define CD_MYWINDOW2 80   /* L: editor window */
#define CD_BMAPMUL   92   /* W: bytes per bitplane row (not used, #980) */
#define CD_REQWINDOW 94   /* L: requester window (UserPort for stop signal) */
/* behind the original table, TED-C only (#980; docs/ted/comdata.md): the
   original TED has its words topskip (< 256) and botskip at 98, so the
   long there is never CD_PROGMAGIC */
#define CD_PROGMARK  98   /* L: CD_PROGMAGIC if the editor has 102 */
#define CD_PROGRESS  102  /* L: the progress call (ed_progress) */
#define CD_PROGMAGIC 0x54454470UL   /* 'TEDp' */
/* TED-C only, behind the progress call (#369, docs/ted/comdata.md):
   valid if CD_PROGMARK and CD_MEMMARK hold their magic; CD_MEMCOUNT
   entries follow from CD_MEMENTRY on */
#define CD_MEMMARK   106  /* L: CD_MEMMAGIC */
#define CD_MEMMAGIC  0x5445446dUL   /* 'TEDm' */
#define CD_MEMCOUNT  110  /* L: number of entries from 114 on */
#define CD_NOMEM     114  /* entry 0: TED's out of memory alert (ed_nomem) */
#define CD_REQFAIL   118  /* entry 1: requesters may fail (#1008) */

/* comdata+106.. (TED-C, not in blitz2.s, #369): the number of the
   entries of the out of memory addition; 0 for an editor without it (the
   original TED, the command line's frame), whose own variables are
   there */
static ULONG ed_memcount(void)
{
    if (CD_L(CD_PROGMARK) != CD_PROGMAGIC || CD_L(CD_MEMMARK) != CD_MEMMAGIC)
        return 0;
    return CD_L(CD_MEMCOUNT);
}

/* ================================================== the session */

static BPTR segadd;                     /* blitz2.s:1288 */
static char segname[] = "blitz2:ted";   /* 1289 */
static APTR edmain;                     /* the editor's main entry */
/* a requester window that cannot be opened is TED's alert and a return
   (ed_openreq FALSE), not outmem (#1008) */
static BOOL reqfailon;

/* blitz2.s:1392 load the editor and call its init (seg+8 = ted
   `outside`): a1=edstruct in; Z=1 ok, a0=editor main entry, a1=comdata
   out */
BOOL ed_init(void)
{
    struct m68kregs r;

    /* the editor gets the list of the program's mode (ext.h: decided
       before b2_start; blitz2's own in BB2 mode) */
    edstruct.toklist = b2_toklist();
    memcpy(edstruct.chars, b2_chars, sizeof(edstruct.chars));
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
    /* @1405 */
    IntuitionBase = (struct IntuitionBase *)CD_L(CD_EXTINT);
    /* Fixed (#1008): with TED-C the compiler takes a requester that
       cannot be opened (ed_openreq returns FALSE after TED's alert); the
       original's openreq jumped to outmem, before TED's main loop with
       a7 = 0.  comdata+118: from now on ... */
    if (ed_memcount() >= 2) {
        struct m68kregs q = {{0}};

        callregs(CD_FN(CD_REQFAIL), &q);
        reqfailon = TRUE;
    }
    return TRUE;
}

/* blitz2.s:1460 fail3 */
void ed_exit(void)
{
    UnLoadSeg(segadd);
}

/* goto editor with filename! (returns when the user quits) */
void ed_main(char *file)
{
    struct m68kregs r;

    memset(&r, 0, sizeof(r));
    r.a[0] = (ULONG)ext_editorarg(file);
    callregs(edmain, &r);
}

/* ================================================== data */

struct Screen *ed_screen(void)
{
    return (struct Screen *)CD_L(CD_MYSCREEN);
}

struct Window *ed_window(void)
{
    return (struct Window *)CD_L(CD_MYWINDOW2);
}

struct Window *ed_reqwindow(void)
{
    return (struct Window *)CD_L(CD_REQWINDOW);
}

/* ================================================== services */

/* blitz2.s:1482 t, 1488 handler: empty labels */

static void ed_call(LONG off, struct m68kregs *r)
{
    callregs(CD_FN(off), r);
}

/* comdata-8 screenclose */
void ed_screenclose(void)
{
    struct m68kregs r = {{0}};
    ed_call(-8, &r);
}

/* comdata-4 screenopen2 */
void ed_screenopen2(void)
{
    struct m68kregs r = {{0}};
    ed_call(-4, &r);
}

/* comdata+0 openreq: a0 = requester template.  FALSE: the window could
   not be opened and TED has shown its alert - only after the request of
   ed_init (TED-C, #1008); otherwise openreq does not return on failure
   (outmem) and leaves d0 undefined, so TRUE */
BOOL ed_openreq(struct Requester *req)
{
    struct m68kregs r = {{0}};
    r.a[0] = (ULONG)req;
    ed_call(0, &r);
    return !reqfailon || r.d[0] != 0;
}

/* comdata+4 closereq */
void ed_closereq(void)
{
    struct m68kregs r = {{0}};
    ed_call(4, &r);
}

/* comdata+8 getinput: wait for input; d7=-1 gadget (d6 = GadgetID) */
BOOL ed_getinput(WORD *gadget)
{
    struct m68kregs r = {{0}};
    ed_call(8, &r);
    *gadget = (WORD)r.d[6];
    return (WORD)r.d[7] == -1;
}

/* comdata+12 error: a0 = message, modal requester */
void ed_error(const char *msg)
{
    struct m68kregs r = {{0}};
    r.a[0] = (ULONG)msg;
    ed_call(12, &r);
}

/* comdata+16 detokallz */
void ed_detokallz(void)
{
    struct m68kregs r = {{0}};
    ed_call(16, &r);
}

/* comdata+20 tokall */
void ed_tokall(void)
{
    struct m68kregs r = {{0}};
    ed_call(20, &r);
}

/* comdata+24 ezfreq: a0 path, a1 name, a2 title; Z=1 cancel, else d0 */
char *ed_ezfreq(char *path, char *name, const char *title)
{
    struct m68kregs r = {{0}};
    r.a[0] = (ULONG)path;
    r.a[1] = (ULONG)name;
    r.a[2] = (ULONG)title;
    if (callregs(CD_FN(24), &r) & CCR_Z)
        return NULL;
    return (char *)r.d[0];
}

/* comdata+28 refgads: a0 gadget, d0 number */
void ed_refgads(struct Gadget *g, WORD n)
{
    struct m68kregs r = {{0}};
    r.a[0] = (ULONG)g;
    r.d[0] = (ULONG)(LONG)n;
    ed_call(28, &r);
}

/* comdata+32 getinput2: poll; returns d7 (0 = nothing), d6 = GadgetID */
LONG ed_getinput2(WORD *gadget)
{
    struct m68kregs r = {{0}};
    ed_call(32, &r);
    *gadget = (WORD)r.d[6];
    return (LONG)r.d[7];
}

/* comdata+56 tokone: tokenise one line in a0 */
void ed_tokone(UBYTE *line)
{
    struct m68kregs r = {{0}};
    r.a[0] = (ULONG)line;
    ed_call(56, &r);
}

/* comdata+60 openio: open hendrix (program IO window) */
void ed_openio(void)
{
    struct m68kregs r = {{0}};
    ed_call(60, &r);
}

/* comdata+64 closeio */
void ed_closeio(void)
{
    struct m68kregs r = {{0}};
    ed_call(64, &r);
}

/* comdata+68 actgad: activate gadget in a0; d0 = ActivateGadget result */
ULONG ed_actgad(struct Gadget *g)
{
    struct m68kregs r = {{0}};
    r.a[0] = (ULONG)g;
    ed_call(68, &r);
    return r.d[0];
}

/* blitz2.s:1490 pointeron - jmp comdata+72 */
void ed_pointeron(void)
{
    struct m68kregs r = {{0}};
    ed_call(72, &r);
}

/* blitz2.s:1494 sleepon - jmp comdata+76 */
void ed_sleepon(void)
{
    struct m68kregs r = {{0}};
    ed_call(76, &r);
}

/* comdata+102 progress (TED-C, not in blitz2.s, #980): d0 = bar, d1 =
   byte column; only if the editor announces it (CD_PROGMARK) */
void ed_progress(UWORD bar, UWORD column)
{
    struct m68kregs r = {{0}};

    if (CD_L(CD_PROGMARK) != CD_PROGMAGIC)
        return;
    r.d[0] = bar;
    r.d[1] = column;
    ed_call(CD_PROGRESS, &r);
}

BOOL ed_hasnomem(void)
{
    return ed_memcount() >= 1;
}

/* comdata+114: TED's out of memory alert, returns */
void ed_nomem(void)
{
    struct m68kregs r = {{0}};
    ed_call(CD_NOMEM, &r);
}
