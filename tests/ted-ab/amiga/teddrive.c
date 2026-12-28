/*
 * teddrive - drive TED (blitz2:ted) with a script, for the TED A/B tests
 * in the emulator (bb2 ted-c/notes/PHASE3-PLAN.md section 4, "Weg D").
 *
 *   teddrive SCRIPT PREFIX COMMAND [ARGS]
 *
 * Runs COMMAND (normally `blitz2:blitz2 FILE`) through SystemTags; a
 * second process plays SCRIPT against the windows of the program:
 * keys, menu picks, gadgets and requester answers are synthetic
 * IntuiMessages put into the UserPort of TED's current window (the
 * technique of tests/corpus/amiga/reqclose.h, whose helpers are
 * included here unchanged: log buffer, rc_valid, rc_label, the static
 * message buffers with their own reply port).  No input.device.
 *
 * While the command runs, intuition's CloseWindow is patched (a window
 * opened at the address of a closed one counts as new) and dos's Open
 * (did TED open the file argument split wrongly, #340).  The stubs of the
 * patches and their data are in a block that is never freed
 * (patchblock.h); the patches are removed at the end, and a call still
 * inside one is waited for.
 *
 * Run it under reqtrap (tests/corpus/amiga), which answers AutoRequest and
 * EasyRequestArgs at once (DOS requesters, alerts):
 *   reqtrap teddrive SCRIPT PREFIX blitz2:blitz2 FILE >STDOUT
 *
 * Files (PREFIX is a path prefix, e.g. TEST:out/t00.):
 *   PREFIX "log"       every step before it runs, its result and time, new
 *                      and closed windows with their gadgets (appended,
 *                      opened and closed per line: survives a hang)
 *   PREFIX "result"    one line: OK | FAIL step N reason
 *   PREFIX "ok"        only after OK (for `If EXISTS` in session scripts)
 *   PREFIX NAME ".scr" screen dumps (`dump NAME`, format below)
 *
 * The program's screen is the first screen opened after the start that has
 * a backdrop window (TED's mywindow); that window is the main window, every
 * later window on the screen a requester.  The target of all input is the
 * newest requester still open, else the main window - what TED's
 * pickwindow() reads (req_window, else mywindow).
 *
 * "idle" (TED waits for input): under Forbid + LockIBase the task of the
 * target's UserPort is in TS_WAIT, its tc_SigWait contains the port's
 * signal (TED sits in WaitPort of getinput, not in Delay or a DOS packet),
 * the port is empty and all our messages are replied - three times in a
 * row, 20 ms apart (Delay(1)).  The reply alone is not enough: handled0
 * replies before the routine runs.  Commands that send wait for the reply
 * and then for idle again (or the end of the program).
 *
 * Script (one command per line, ';' starts a comment, strings in "..."
 * with \n \t \\ \" \xHH):
 *   timeout SEC              limit of every following wait (default 15)
 *   wait screen              program screen open, target = main window, idle
 *   wait req "L1" ["L2"...]  newest requester has gadgets with these labels
 *                            (case-insensitive, blanks around ignored), idle
 *   wait freq "TITLE"        newest requester has this window title, idle;
 *                            then its file lines (gadgets with id 0) into
 *                            the log: freq list "TITLE" N, N lines
 *                            "  line \"LABEL\""
 *   wait gone                the requester of the last `wait req`/`wait freq`
 *                            is closed, idle
 *   wait idle
 *   wait exit                the command has returned
 *   key CODE [QUAL]          RAWKEY (hex), then idle (or exit)
 *   keys CODE N [QUAL]       N RAWKEYs (hex code, N 1 to 12) put into the
 *                            port at once (a fast spin of the mouse wheel:
 *                            the program finds them queued), then idle
 *   type "TEXT"              each character via MapANSI (default keymap) as
 *                            RAWKEY + qualifier, \n = Return ($44), \t = Tab
 *                            ($42); idle after every key
 *   menu M I [S]             MENUPICK FULLMENUNUM(M, I, S; S default none)
 *   gad ID                   GADGETUP on the gadget with this GadgetID in the
 *                            target window
 *   toggle ID                a click on a toggle gadget: its GFLG_SELECTED
 *                            flipped (RefreshGList), then GADGETUP as gad
 *   str ID "TEXT"            fill a string gadget of the target (Buffer,
 *                            NumChars, BufferPos/DispPos 0, LongInt if
 *                            GACT_LONGINT), RefreshGList; no message
 *   freq ok|cancel ["NAME" ["PATH"]]
 *                            file requester: NAME into its file gadget (the
 *                            lowest string gadget), PATH into its path gadget
 *                            (the highest), then GADGETUP on "OK" / "Cancel"
 *                            (no Cancel gadget: CLOSEWINDOW)
 *   click X Y                the left button on the main window with the
 *                            pointer at X, Y of the screen (pixels; the
 *                            screen's MouseX/MouseY, which TED reads):
 *                            SELECTDOWN and SELECTUP queued at once, then
 *                            idle; the pointer the screen has then into the
 *                            log ("  pointer X Y")
 *   drag X1 Y1 X2 Y2         SELECTDOWN at X1, Y1; 10 ticks for TED to poll
 *                            the pointer (it waits for nothing between the
 *                            buttons), the pointer to X2, Y2, 10 ticks,
 *                            SELECTUP; then as click
 *   vprop LINE LINES         the knob of the main window's vertical prop
 *                            gadget (the prop gadget with FREEVERT) to the
 *                            VertPot that TED reads as line LINE of LINES
 *                            (VertPot * LINES >> 16 = LINE; NewModifyProp,
 *                            Intuition draws the knob), then GADGETDOWN and
 *                            GADGETUP on it queued at once (TED polls
 *                            VertPot between them without waiting), then
 *                            idle; the VertPot into the log ("  vertpot N")
 *   smudge X Y               wait idle, then invert the byte of plane 0 at
 *                            pixel X (8 pixels from X & ~7), row Y of the
 *                            screen: a mark that only a redraw of the cell
 *                            removes (a dump shows the cell unknown)
 *   gadgets                  wait idle, then the gadgets of the target window
 *                            (a requester) into the log as "window new" has
 *                            them: id, flags, label, string buffer ("gadgets
 *                            of the target" first): what a dialog shows now
 *   dump NAME                wait idle, then the screen into PREFIX NAME.scr
 *   mem NAME                 AvailMem into the log
 *   cli "COMMAND"            wait idle, then run COMMAND as a shell runs it
 *                            (SystemTags, input and output NIL:) while the
 *                            program waits: what a user does in a shell
 *                            meanwhile (Rename, SetDate, Assign); its return
 *                            code into the log, other than 0 fails
 *   log "TEXT"
 *   win "TITLE"              a window of any task on any screen with exactly
 *                            this title is open (the debugger module's, on
 *                            the front screen); it becomes the named window,
 *                            its gadgets into the log (no idle test: a
 *                            Blitz program polls its port)
 *   wgad ID, wtoggle ID      GADGETUP (wtoggle: GFLG_SELECTED flipped first)
 *                            to the named window, looked up by its title
 *                            again; then the reply and 1 s
 *   wstr ID "TEXT"           fill a string gadget of the named window
 *   wkey CODE [QUAL]         RAWKEY to the named window
 *   wclose                   CLOSEWINDOW to the named window
 *   wsize DX DY              SizeWindow on the named window (NEWSIZE)
 *   wdump NAME               the named window's screen into PREFIX NAME.scr
 *   wmouse X Y               MOUSEMOVE to the named window, the pointer at
 *                            X, Y of the window (IAddress as for a key)
 *   wtitle "TEXT"            wait until the named window's title is TEXT
 *   dbgtext ["TEXT"]         the debugger's text model of the named window
 *                            (Window->UserData, programs/defaultdbug/src/
 *                            dbgmodel.h) into the log, a line "  dbg row N
 *                            KIND MCOL \"TEXT\"" per row; with TEXT first
 *                            wait until a row holds it.  Fails without the
 *                            model's magic or when no row holds TEXT.
 *                            win also finds a window whose title is TITLE
 *                            followed by " - " (the debugger's help)
 *   post menu M I [S]       as menu, but returns when the message is replied:
 *                            not until TED is idle again (COMPILE AND RUN
 *                            and CREATE EXECUTABLE are busy for as long as
 *                            the compile or the program runs); for the
 *                            STOP and PANIC gadgets (wreq)
 *   wreq "L1" ["L2"...]      wait until the newest requester of the program's
 *                            screen has gadgets with these labels - TED does
 *                            not have to be idle - and make it the named
 *                            window (as win does: its gadgets into the log;
 *                            wgad, wclose, wdump ... go to it): the STOP window
 *                            of a compile (" STOP! ", no title) or the PANIC
 *                            window of a run ("!PANIC!").  Fails when the
 *                            program ends first
 *   wpress ID [N]            as wgad, but a click that is not replied within 3
 *                            seconds is sent again (up to 5 times; "press
 *                            again" in the log): for the STOP and PANIC
 *                            gadgets, whose handler may not take the first
 *                            click ("wgad" waits the whole timeout).  With N:
 *                            N clicks, each sent as soon as the one before
 *                            is replied, and no pause behind the last (a
 *                            second !PANIC! while the editor waits for the
 *                            program's end; how soon the editor is back)
 *   wshows "TEXT"            wait until the named window shows TEXT: drawn in
 *                            the font of the window's RastPort, one pen on
 *                            others, anywhere in the window (read from the
 *                            screen's bitmap)
 *   wnew "TITLE"             as win, but not a window that was open at the last
 *                            post (a program that PANIC removed leaves its
 *                            windows open, and the next run of the session
 *                            would find them)
 *   expectfail COMMAND...    COMMAND must fail (e.g. a wait that must time
 *                            out); its failure does not end the script
 *
 * A failing command writes "FAIL step N reason" into the result file at
 * once (with " (#340: ...)" behind it if TED opened the file argument split
 * wrongly), then the rescue: the close gadget of the named window (win)
 * if it is still open, then as long as the program runs and its target window
 * becomes idle (at most 8 rounds, 15 s): main window -> menu QUIT, file
 * requester -> Cancel, TED requester -> gadget 1 if it is an ENDGADGET (yes
 * on the erase requester, OK on error/version requesters) else Esc.  If the
 * program does not end, the session time limit of the runner does.
 *
 * Dump format: text header "key value" lines (magic TEDSCR1, width,
 * height, depth, bytesperrow, rows, rowbytes, interleaved, modeid, mousex,
 * mousey, memtype, title, windows N + N lines "window ..."), a line "data",
 * then depth x rows x rowbytes bytes (plane 0 first, rows of rowbytes bytes
 * from stride bytesperrow).  Decoder: tests/ted-ab/runner (tedab text).
 */
#include <exec/types.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <graphics/gfx.h>
#include <graphics/gfxbase.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <devices/inputevent.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/keymap.h>
#include <string.h>

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;
struct Library *KeymapBase;
static BPTR out;                /* reqclose.h rc_line() (not used here) */

/* the closer's helpers, unchanged (most of it is unused: rc_main and the
   answer logic; -Wno-unused-function for this target); message buffers
   for a burst of `keys` and one more */
#define TD_BURST 12
#define RC_NMSG (TD_BURST + 1)
#include "reqclose.h"
#include "tdscript.h"
#include "dbgmodel.h"

#define TD_MAXSCR  16
#define TD_MAXWIN  16
#define TD_MAXGAD  48
#define TD_TICKS   50           /* DateStamp ticks per second */

/* ------------------------------------------------------------ shared */

static char td_prefix[200];
static char td_logpath[220];
static char td_cmd[512];
static char td_script[16384];
static struct Task *td_parent;
static BYTE td_donesig = -1;
static volatile int td_exited;  /* the command has returned */
static volatile LONG td_rc;

static struct Screen *td_oldscr[TD_MAXSCR];
static int td_noldscr;

/* ------------------------------------------------------------ log */

/* append the collected text (rc_lb) to the log; IBase must not be
   locked.  Opened and closed per call: the file survives a hang. */
static void td_flush(void)
{
    BPTR fh;
    if (!rc_lb[0]) return;
    fh = Open((CONST_STRPTR)td_logpath, MODE_READWRITE);
    if (fh) {
        Seek(fh, 0, OFFSET_END);
        Write(fh, rc_lb, strlen(rc_lb));
        Close(fh);
    }
    rc_lb[0] = 0;
}

static void td_log(const char *a, const char *b)
{
    rc_cat(a);
    if (b) rc_cat(b);
    rc_cat("\n");
    td_flush();
}

static void td_writefile(const char *suffix, const char *text)
{
    char p[240];
    BPTR fh;
    strcpy(p, td_prefix);
    strcat(p, suffix);
    fh = Open((CONST_STRPTR)p, MODE_NEWFILE);
    if (fh) {
        Write(fh, (APTR)text, strlen(text));
        Close(fh);
    }
}

/* time in ticks (1/50 s) since the first call */
static LONG td_day0 = -1;
static LONG td_now(void)
{
    struct DateStamp ds;
    DateStamp(&ds);
    if (td_day0 < 0) td_day0 = ds.ds_Days;
    return ((ds.ds_Days - td_day0) * 1440 + ds.ds_Minute) * 3000 + ds.ds_Tick;
}

static LONG td_t0;
static void td_time(void)       /* "t=SS.SS" since the start of the driver */
{
    LONG t = td_now() - td_t0;
    char b[8];
    rc_cat("t=");
    rc_dec(t / TD_TICKS);
    rc_cat(".");
    b[0] = '0' + (t % TD_TICKS) * 2 / 10;
    b[1] = '0' + (t % TD_TICKS) * 2 % 10;
    b[2] = 0;
    rc_cat(b);
}

/* ------------------------------------------------- windows of the program */

struct tdgad {
    UWORD id, type, flags, act;
    WORD l, t, w, h;
    char label[28];
    char buf[40];               /* string gadgets: the buffer contents */
};
struct tdwin {
    struct Window *w;
    UBYTE *title;               /* title pointer when first seen */
    int main;                   /* backdrop: TED's mywindow */
    int seq;                    /* order of appearance */
    ULONG since;                /* td_ncl when first seen */
    char text[64];              /* title text */
};
static struct Screen *td_scr;  /* the program's screen */
static struct tdwin td_w[TD_MAXWIN];
static int td_nw, td_seq;

/* CloseWindow is patched while the command runs: the closed windows go to
   a ring, so that a new window at the address of a closed one (with the
   same title pointer - blitz2's requesters all have "") is seen as new.
   The ring is in the block of the stub (patchblock.h): td_close->ncl counts
   the closes; entry k is td_close->ring[k % TD_NCL]. */
#define PB_CLOSE
#define PB_OPEN
#include "patchblock.h"
#define TD_NCL PB_NRING
static struct pbclose *td_close;
static struct pbhead *td_open;
#define td_ncl (td_close->ncl)
static ULONG td_sawcl;          /* closes handled by td_scan */

/* Open is patched too: did TED open the file argument split wrongly by
   a0toname (#340: it compares the caller's d0, the LoadSeg result of
   blitz2's default debugger, instead of the characters; low byte '/' turns
   "dir/name.bb" into "dir/name.b/b")?  The low byte ':' cannot occur: d0
   is a seglist BPTR, odd, or 0 when that LoadSeg failed. */
static const char *td_farg;     /* the last argument, NULL: none */
static char td_fsplit[256];     /* its wrong split */
volatile int td_fseen;          /* 2: split wrongly (bit 1 is unused) */
void td_openc(const char *name)
{
    if (!td_farg || !name) return;
    if (!strcmp(name, td_fsplit)) td_fseen |= 2;
}

/* new windows of this tick, logged after UnlockIBase */
static struct tdwin td_new[4];
static WORD td_newpos[4][4];
static ULONG td_newidcmp[4], td_newflags[4];
static struct tdgad td_newgad[4][TD_MAXGAD];
static int td_newngad[4], td_newmore[4], td_nnew;

static int td_oldscreen(struct Screen *s)
{
    int i;
    for (i = 0; i < td_noldscr; i++)
        if (td_oldscr[i] == s) return 1;
    return 0;
}

/* copy the gadgets of w (IBase locked); returns the count */
static int td_snapgads(struct Window *w, struct tdgad *g, int max, int *more)
{
    struct Gadget *x;
    int n = 0;
    *more = 0;
    for (x = w->FirstGadget; x; x = x->NextGadget) {
        if (x->GadgetType & GTYP_SYSGADGET) continue;
        if (n >= max) { (*more)++; continue; }
        g[n].id = x->GadgetID;
        g[n].type = x->GadgetType;
        g[n].flags = x->Flags;
        g[n].act = x->Activation;
        g[n].l = x->LeftEdge;
        g[n].t = x->TopEdge;
        g[n].w = x->Width;
        g[n].h = x->Height;
        rc_copytitle(g[n].label, rc_label(x), sizeof g[n].label);
        g[n].buf[0] = 0;
        if ((x->GadgetType & GTYP_GTYPEMASK) == GTYP_STRGADGET && x->SpecialInfo)
            rc_copytitle(g[n].buf, ((struct StringInfo *)x->SpecialInfo)->Buffer, sizeof g[n].buf);
        n++;
    }
    return n;
}

/* follow the windows of the program (IBase locked); window events go to
   the log buffer, new windows with their gadgets to td_new */
static void td_scan(void)
{
    struct Screen *s;
    struct Window *w;
    int i;

    td_nnew = 0;
    if (td_scr) {
        for (s = IntuitionBase->FirstScreen; s && s != td_scr; s = s->NextScreen) ;
        if (!s) {
            rc_cat("screen closed\n");
            td_scr = 0;
            td_nw = 0;
        }
    }
    if (!td_scr) {
        for (s = IntuitionBase->FirstScreen; s && !td_scr; s = s->NextScreen) {
            if (td_oldscreen(s)) continue;
            for (w = s->FirstWindow; w; w = w->NextWindow)
                if (w->Flags & WFLG_BACKDROP) break;
            if (w) {
                char t[64];
                td_scr = s;
                rc_copytitle(t, s->Title, sizeof t);
                rc_cat("screen ");
                rc_hex((ULONG)s);
                rc_cat(" \"");
                rc_cat(t);
                rc_cat("\" ");
                rc_dec(s->Width); rc_cat("x"); rc_dec(s->Height);
                rc_cat(" depth ");
                rc_dec(s->RastPort.BitMap->Depth);
                rc_cat("\n");
            }
        }
        if (!td_scr) return;
    }
    /* windows that are gone (or reused with another title, or closed and
       opened again at the same address) */
    {
        ULONG n = td_ncl, k;
        if (n - td_sawcl > TD_NCL) td_sawcl = n - TD_NCL;
        for (k = td_sawcl; k != n; k++)
            for (i = 0; i < td_nw; i++)
                if (td_w[i].w == td_close->ring[k % TD_NCL] && td_w[i].since <= k)
                    td_w[i].title = (UBYTE *)-1;    /* closed: below */
        td_sawcl = n;
    }
    for (i = 0; i < td_nw; i++) {
        for (w = td_scr->FirstWindow; w && w != td_w[i].w; w = w->NextWindow) ;
        if (!w || w->Title != td_w[i].title) {
            rc_cat("window closed #");
            rc_dec(td_w[i].seq);
            rc_cat(" \"");
            rc_cat(td_w[i].text);
            rc_cat("\"\n");
            td_w[i--] = td_w[--td_nw];
        }
    }
    /* new windows */
    for (w = td_scr->FirstWindow; w; w = w->NextWindow) {
        for (i = 0; i < td_nw && td_w[i].w != w; i++) ;
        if (i < td_nw || td_nw >= TD_MAXWIN) continue;
        td_w[td_nw].w = w;
        td_w[td_nw].title = w->Title;
        td_w[td_nw].main = (w->Flags & WFLG_BACKDROP) != 0;
        td_w[td_nw].seq = ++td_seq;
        td_w[td_nw].since = td_ncl;
        rc_copytitle(td_w[td_nw].text, w->Title, sizeof td_w[0].text);
        if (td_nnew < 4) {
            td_new[td_nnew] = td_w[td_nw];
            td_newpos[td_nnew][0] = w->LeftEdge;
            td_newpos[td_nnew][1] = w->TopEdge;
            td_newpos[td_nnew][2] = w->Width;
            td_newpos[td_nnew][3] = w->Height;
            td_newidcmp[td_nnew] = w->IDCMPFlags;
            td_newflags[td_nnew] = w->Flags;
            td_newngad[td_nnew] = td_snapgads(w, td_newgad[td_nnew], TD_MAXGAD,
                                              &td_newmore[td_nnew]);
            td_nnew++;
        }
        td_nw++;
    }
}

/* the gadgets of a window into the log, one line each (window new, gadgets) */
static void td_loggads(struct tdgad *gs, int n, int more)
{
    int j;
    for (j = 0; j < n; j++) {
        struct tdgad *g = &gs[j];
        rc_cat("  gadget id ");
        rc_dec(g->id);
        rc_cat(" type ");
        rc_hex(g->type);
        rc_cat(" flags ");
        rc_hex(g->flags);
        rc_cat(" act ");
        rc_hex(g->act);
        rc_cat(" pos ");
        rc_dec(g->l); rc_cat(","); rc_dec(g->t);
        rc_cat(" size ");
        rc_dec(g->w); rc_cat(","); rc_dec(g->h);
        rc_cat(" \"");
        rc_cat(g->label);
        rc_cat("\"");
        if ((g->type & GTYP_GTYPEMASK) == GTYP_STRGADGET) {
            rc_cat(" buffer \"");
            rc_cat(g->buf);
            rc_cat("\"");
        }
        rc_cat("\n");
        if (j % 8 == 7) td_flush();
    }
    if (more) {
        rc_cat("  ... ");
        rc_dec(more);
        rc_cat(" more\n");
    }
    td_flush();
}

/* log the new windows of the last scan (IBase unlocked) */
static void td_lognew(void)
{
    int i;
    for (i = 0; i < td_nnew; i++) {
        rc_cat("window new #");
        rc_dec(td_new[i].seq);
        rc_cat(td_new[i].main ? " main" : " requester");
        rc_cat(" \"");
        rc_cat(td_new[i].text);
        rc_cat("\" pos ");
        rc_dec(td_newpos[i][0]); rc_cat(","); rc_dec(td_newpos[i][1]);
        rc_cat(" size ");
        rc_dec(td_newpos[i][2]); rc_cat(","); rc_dec(td_newpos[i][3]);
        rc_cat(" flags ");
        rc_hex(td_newflags[i]);
        rc_cat(" idcmp ");
        rc_hex(td_newidcmp[i]);
        rc_cat(" gadgets ");
        rc_dec(td_newngad[i] + td_newmore[i]);
        rc_cat("\n");
        td_flush();
        td_loggads(td_newgad[i], td_newngad[i], td_newmore[i]);
        td_flush();
    }
}

/* the window TED reads (IBase locked) */
static struct tdwin *td_target(void)
{
    struct tdwin *t = 0;
    int i;
    for (i = 0; i < td_nw; i++)
        if (!td_w[i].main && (!t || td_w[i].seq > t->seq)) t = &td_w[i];
    if (!t)
        for (i = 0; i < td_nw; i++)
            if (td_w[i].main) t = &td_w[i];
    return t;
}

static struct tdwin *td_find(struct Window *w, UBYTE *title)
{
    int i;
    for (i = 0; i < td_nw; i++)
        if (td_w[i].w == w && td_w[i].title == title) return &td_w[i];
    return 0;
}

/* ------------------------------------------------------------- idle */

static int td_msgsout(void)
{
    int i;
    for (i = 0; i < RC_NMSG; i++)
        if (rc_busy[i]) return 1;
    return 0;
}

static int td_isidle(struct Window *w, UBYTE *title)
{
    int idle = 0;
    ULONG lock;

    if (td_msgsout()) return 0;
    Forbid();
    lock = LockIBase(0);
    if (rc_valid(w) && w->Title == title && w->UserPort) {
        struct MsgPort *p = w->UserPort;
        struct Task *t = p->mp_SigTask;
        idle = t && t->tc_State == TS_WAIT
            && (t->tc_SigWait & (1UL << p->mp_SigBit))
            && IsListEmpty(&p->mp_MsgList);
    }
    UnlockIBase(lock);
    Permit();
    return idle;
}

/* ------------------------------------------------------------- sending */

/* a synthetic IntuiMessage into w's port (rc_send of reqclose.h with a
   qualifier); 1 if sent */
static WORD td_mx, td_my;               /* the pointer of a MOUSEMOVE (wmouse) or of a
                                           MOUSEBUTTONS (click, drag), window-relative */
static int td_send(struct Window *w, UBYTE *title, ULONG class, UWORD code, UWORD qual, APTR addr)
{
    struct ExtIntuiMessage *em = 0;
    struct MsgPort *port = 0;
    ULONG lock;
    int i;

    for (i = 0; i < RC_NMSG; i++)
        if (!rc_busy[i]) { em = &rc_msg[i]; break; }
    if (!em) return 0;
    Forbid();
    lock = LockIBase(0);
    if (rc_valid(w) && w->Title == title)
        port = w->UserPort;
    UnlockIBase(lock);
    if (port) {
        struct IntuiMessage *m = &em->eim_IntuiMessage;
        memset(em, 0, sizeof *em);
        m->ExecMessage.mn_Node.ln_Type = NT_MESSAGE;
        m->ExecMessage.mn_ReplyPort = rc_port;
        m->ExecMessage.mn_Length = sizeof *em;
        m->Class = class;
        m->Code = code;
        m->Qualifier = qual;
        m->IAddress = addr;
        m->IDCMPWindow = w;
        if (class == IDCMP_MOUSEMOVE || class == IDCMP_MOUSEBUTTONS) {
            m->MouseX = td_mx;
            m->MouseY = td_my;
        }
        if (class == IDCMP_GADGETUP) {
            struct Gadget *g = addr;
            m->MouseX = g->LeftEdge + g->Width / 2;
            m->MouseY = g->TopEdge + g->Height / 2;
        }
        CurrentTime(&m->Seconds, &m->Micros);
        rc_busy[i] = 1;
        PutMsg(port, &m->ExecMessage);
    }
    Permit();
    return port != 0;
}

/* ------------------------------------------------------------- waiting */

enum { W_SCREEN, W_REQ, W_FREQ, W_GONE, W_IDLE, W_EXIT, W_SETTLE };

static LONG td_timeout = 15 * TD_TICKS;
static struct Window *td_reqw;          /* of the last wait req/freq */
static UBYTE *td_reqtitle;
static const char *td_why;              /* reason of the last failure */
static int td_settled;                  /* target idle, nothing sent since */
static int td_failfast = 1;             /* a wait fails once #340 is seen (not in the rescue) */

/* has w gadgets with all labels? (IBase locked) */
static int td_haslabels(struct Window *w, char **labels, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        struct Gadget *g;
        for (g = w->FirstGadget; g; g = g->NextGadget)
            if (!(g->GadgetType & GTYP_SYSGADGET) && td_labelmatch(rc_label(g), labels[i]))
                break;
        if (!g) return 0;
    }
    return 1;
}

/* the file requester's lines once it is idle (wait freq): its gadgets with
   id 0, in the order of the window's list.  It links one per directory
   entry while it reads the directory, so the gadgets "window new" shows
   depend on when the scan saw the window; idle, the directory is read and
   the list sorted (#1021) */
static void td_logfreq(struct Window *w, UBYTE *title, const char *text)
{
    struct tdgad all[TD_MAXGAD];
    int k = 0, more = 0, i, n = 0;
    ULONG lock = LockIBase(0);

    if (rc_valid(w) && w->Title == title)
        k = td_snapgads(w, all, TD_MAXGAD, &more);
    UnlockIBase(lock);
    for (i = 0; i < k; i++)
        if (all[i].id == 0) n++;
    rc_cat("freq list \"");
    rc_cat(text);
    rc_cat("\" ");
    rc_dec(n);
    rc_cat("\n");
    td_flush();
    for (i = 0; i < k; i++)
        if (all[i].id == 0) {
            rc_cat("  line \"");
            rc_cat(all[i].label);
            rc_cat("\"\n");
            if (--n % 8 == 0) td_flush();
        }
    if (more) {
        rc_cat("  ... ");
        rc_dec(more);
        rc_cat(" more\n");
    }
    td_flush();
}

/* wait for a condition; 1 = reached, 0 = failed (td_why) */
static int td_wait(int what, char **args, int nargs)
{
    LONG end = td_now() + td_timeout;
    int idles = 0;

    /* idle was just confirmed and nothing was sent since: TED still waits */
    if (what == W_IDLE && td_settled && !td_exited)
        return 1;
    td_settled = 0;
    for (;;) {
        struct Window *w = 0;
        UBYTE *title = 0;
        int cond = 0, needidle = 1, ismain = 0;
        ULONG lock;

        Delay(1);
        rc_replies();
        lock = LockIBase(0);
        td_scan();
        {
            struct tdwin *t = td_target();
            if (t) {
                w = t->w;
                title = t->title;
                ismain = t->main;
            }
            switch (what) {
            case W_SCREEN: cond = t && ismain; break;
            case W_REQ:
                cond = t && !ismain && td_haslabels(w, args, nargs);
                break;
            case W_FREQ:
                cond = t && !ismain && nargs > 0 && !strcmp(t->text, args[0]);
                break;
            case W_GONE: cond = t && (!td_reqw || !td_find(td_reqw, td_reqtitle)); break;
            case W_IDLE: cond = t != 0; break;
            case W_EXIT: cond = td_exited; needidle = 0; break;
            case W_SETTLE:
                /* after an input: idle again, or the program ended */
                if (td_exited) { cond = 1; needidle = 0; w = 0; }
                else cond = t != 0;
                break;
            }
        }
        UnlockIBase(lock);
        td_flush();
        td_lognew();
        if (cond && (!needidle || td_isidle(w, title))) {
            if (!needidle || ++idles >= 3) {
                if (what == W_REQ || what == W_FREQ) {
                    td_reqw = w;
                    td_reqtitle = title;
                }
                if (what == W_FREQ)
                    td_logfreq(w, title, args[0]);
                td_settled = needidle;
                return 1;
            }
        } else
            idles = 0;
        if (td_exited && what != W_EXIT && what != W_SETTLE) {
            td_why = "program exited";
            return 0;
        }
        /* TED opened the file name split wrongly (#340): the run is lost,
           fail now instead of sitting out the script's timeout */
        if (td_failfast && td_farg && (td_fseen & 2)) {
            td_why = "wrong file name split seen";
            return 0;
        }
        if (td_now() > end) {
            td_why = "timeout";
            return 0;
        }
    }
}

/* the target of the input (after an idle wait): window and title */
static int td_gettarget(struct Window **w, UBYTE **title, int *ismain)
{
    ULONG lock = LockIBase(0);
    struct tdwin *t;
    td_scan();
    t = td_target();
    if (t) {
        *w = t->w;
        *title = t->title;
        if (ismain) *ismain = t->main;
    }
    UnlockIBase(lock);
    td_flush();
    td_lognew();
    return t != 0;
}

/* wait for the replies of our messages (bounded) */
static int td_replied(LONG ticks)
{
    LONG end = td_now() + ticks;
    while (td_msgsout()) {
        if (td_now() > end) return 0;
        Delay(1);
        rc_replies();
    }
    return 1;
}

/* send to the current target and wait for the reply (post) */
static int td_post(ULONG class, UWORD code, UWORD qual, APTR addr, struct Window *w, UBYTE *title)
{
    struct Window *tw = w;
    UBYTE *tt = title;
    if (!tw && !td_gettarget(&tw, &tt, 0)) {
        td_why = "no window";
        return 0;
    }
    td_settled = 0;
    if (!td_send(tw, tt, class, code, qual, addr)) {
        td_why = "window gone or no message buffer";
        return 0;
    }
    if (!td_replied(td_timeout)) {
        td_why = "message not replied";
        return 0;
    }
    td_flush();
    return 1;
}

/* send to the current target, then wait: reply, idle or exit */
static int td_input(ULONG class, UWORD code, UWORD qual, APTR addr, struct Window *w, UBYTE *title)
{
    if (!td_post(class, code, qual, addr, w, title)) return 0;
    return td_wait(W_SETTLE, 0, 0);
}

/* ------------------------------------------------------------- mouse */

/* the pointer at x, y of w's screen: TED reads the screen's MouseX/MouseY
   (getmousexy), not the message's; the message gets them relative to w.
   Under Forbid.  0: w is gone */
static int td_pointer(struct Window *w, WORD x, WORD y)
{
    ULONG lock = LockIBase(0);
    int ok = rc_valid(w) && w->WScreen;

    if (ok) {
        w->WScreen->MouseX = x;
        w->WScreen->MouseY = y;
        td_mx = (WORD)(x - w->LeftEdge);
        td_my = (WORD)(y - w->TopEdge);
    }
    UnlockIBase(lock);
    return ok;
}

/* the pointer of the program's screen now, into the log */
static void td_logpointer(void)
{
    ULONG lock = LockIBase(0);
    LONG x = -1, y = -1;

    td_scan();
    if (td_scr) {
        x = td_scr->MouseX;
        y = td_scr->MouseY;
    }
    UnlockIBase(lock);
    rc_cat("  pointer ");
    rc_dec(x);
    rc_cat(" ");
    rc_dec(y);
    rc_cat("\n");
    td_flush();
    td_lognew();
}

/* click X Y / drag X1 Y1 X2 Y2: the left button on the main window, the
   pointer at screen position X1, Y1.  A click queues SELECTDOWN and SELECTUP
   at once (TED polls between them without waiting: a wait for idle in
   between would never end); a drag sends SELECTDOWN, lets TED poll the
   pointer there, moves it to X2, Y2, lets TED poll again, then sends
   SELECTUP.  Then the reply and idle (or exit) as for a key */
#define TD_DRAGPOLL 10                  /* ticks TED polls at each position */
static int td_mouse(WORD x1, WORD y1, WORD x2, WORD y2, int drag)
{
    struct Window *tw;
    UBYTE *tt;
    int ismain = 0, ok;

    if (!td_wait(W_IDLE, 0, 0)) return 0;
    if (!td_gettarget(&tw, &tt, &ismain) || !ismain) {
        td_why = "the target is not the main window";
        return 0;
    }
    td_settled = 0;
    Forbid();                           /* both queued before the program runs */
    ok = td_pointer(tw, x1, y1)
        && td_send(tw, tt, IDCMP_MOUSEBUTTONS, SELECTDOWN, 0, 0)
        && (drag || td_send(tw, tt, IDCMP_MOUSEBUTTONS, SELECTUP, 0, 0));
    Permit();
    if (ok && drag) {
        if (!td_replied(td_timeout)) {
            td_why = "message not replied";
            return 0;
        }
        Delay(TD_DRAGPOLL);
        Forbid();
        ok = td_pointer(tw, x2, y2);
        Permit();
        Delay(TD_DRAGPOLL);
        Forbid();
        ok = ok && td_send(tw, tt, IDCMP_MOUSEBUTTONS, SELECTUP, 0, 0);
        Permit();
    }
    if (!ok) {
        td_why = "window gone or no message buffer";
        return 0;
    }
    if (!td_replied(td_timeout)) {
        td_why = "message not replied";
        return 0;
    }
    td_flush();
    ok = td_wait(W_SETTLE, 0, 0);
    td_logpointer();
    return ok;
}

/* vprop LINE LINES: the main window's vertical prop gadget (help above).
   The VertPot is the smallest with VertPot * LINES >> 16 = LINE (LINES at
   most 65535).  GADGETDOWN and GADGETUP are queued at once as the buttons
   of a click: TED's gadget loop polls VertPot, moves to its line, and ends
   at the GADGETUP */
static int td_vprop(LONG line, LONG lines)
{
    struct Window *tw;
    UBYTE *tt;
    struct Gadget *g = 0, *x;
    struct PropInfo *pi = 0;
    ULONG lock, pot;
    int ismain = 0, ok;

    if (lines < 1 || lines > 65535 || line < 0 || line >= lines) {
        td_why = "vprop: LINE is 0 to LINES - 1, LINES 1 to 65535";
        return 0;
    }
    if (!td_wait(W_IDLE, 0, 0)) return 0;
    if (!td_gettarget(&tw, &tt, &ismain) || !ismain) {
        td_why = "the target is not the main window";
        return 0;
    }
    lock = LockIBase(0);
    if (rc_valid(tw))
        for (x = tw->FirstGadget; x; x = x->NextGadget)
            if ((x->GadgetType & GTYP_GTYPEMASK) == GTYP_PROPGADGET && x->SpecialInfo
                && (((struct PropInfo *)x->SpecialInfo)->Flags & FREEVERT)) {
                g = x;
                pi = (struct PropInfo *)x->SpecialInfo;
                break;
            }
    UnlockIBase(lock);
    if (!g) {
        td_why = "no vertical prop gadget in the main window";
        return 0;
    }
    pot = ((ULONG)line * 65536UL + (ULONG)lines - 1) / (ULONG)lines;
    if (pot > 0xFFFF)
        pot = 0xFFFF;
    NewModifyProp(g, tw, 0, pi->Flags, pi->HorizPot, pot, pi->HorizBody, pi->VertBody, 1);
    rc_cat("  vertpot ");
    rc_dec((LONG)pot);
    rc_cat("\n");
    td_flush();
    td_settled = 0;
    Forbid();                           /* both queued before the program runs */
    ok = td_send(tw, tt, IDCMP_GADGETDOWN, 0, 0, g)
        && td_send(tw, tt, IDCMP_GADGETUP, 0, 0, g);
    Permit();
    if (!ok) {
        td_why = "window gone or no message buffer";
        return 0;
    }
    if (!td_replied(td_timeout)) {
        td_why = "message not replied";
        return 0;
    }
    td_flush();
    return td_wait(W_SETTLE, 0, 0);
}

/* smudge X Y: the byte of plane 0 of the program's screen at pixel X (eight
   pixels from X & ~7), row Y inverted: a mark that only a redraw of that
   cell removes (a dump decodes the cell as unknown, a middle dot) */
static int td_smudge(LONG x, LONG y)
{
    struct BitMap *bm;
    ULONG lock;
    int ok = 0;

    if (!td_wait(W_IDLE, 0, 0)) return 0;
    Forbid();
    lock = LockIBase(0);
    td_scan();
    if (td_scr) {
        bm = td_scr->RastPort.BitMap;
        if (x >= 0 && y >= 0 && x / 8 < bm->BytesPerRow && y < bm->Rows) {
            UBYTE *p = bm->Planes[0] + (ULONG)y * bm->BytesPerRow + (ULONG)x / 8;
            *p = (UBYTE)~*p;
            ok = 1;
        }
    }
    UnlockIBase(lock);
    Permit();
    td_flush();
    td_lognew();
    if (!ok) td_why = "no screen or outside its bitmap";
    return ok;
}

/* ------------------------------------------------------------- commands */

/* gadget with this ID in the target window (IBase locked) */
static struct Gadget *td_gadget(struct Window *w, UWORD id)
{
    struct Gadget *g;
    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (!(g->GadgetType & GTYP_SYSGADGET) && g->GadgetID == id)
            return g;
    return 0;
}

static struct Gadget *td_labelgad(struct Window *w, const char *label)
{
    struct Gadget *g;
    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (!(g->GadgetType & GTYP_SYSGADGET) && td_labelmatch(rc_label(g), label))
            return g;
    return 0;
}

/* diagnostics: the buffers of all string gadgets of w (and which one is
   active, GFLG_SELECTED) into the log */
static void td_logstrings(struct Window *w, UBYTE *title)
{
    struct tdgad g[8];
    int n = 0, more, i;
    ULONG lock = LockIBase(0);
    if (rc_valid(w) && w->Title == title) {
        struct tdgad all[TD_MAXGAD];
        int k = td_snapgads(w, all, TD_MAXGAD, &more);
        for (i = 0; i < k && n < 8; i++)
            if ((all[i].type & GTYP_GTYPEMASK) == GTYP_STRGADGET) g[n++] = all[i];
    }
    UnlockIBase(lock);
    for (i = 0; i < n; i++) {
        rc_cat("  string gadget pos ");
        rc_dec(g[i].l); rc_cat(","); rc_dec(g[i].t);
        rc_cat(g[i].flags & GFLG_SELECTED ? " (active)" : "");
        rc_cat(" buffer \"");
        rc_cat(g[i].buf);
        rc_cat("\"\n");
    }
    td_flush();
}

/* fill a string gadget (Forbid + LockIBase), then RefreshGList */
static int td_str(struct Window *w, UBYTE *title, struct Gadget *g, const char *text)
{
    ULONG lock;
    int ok = 0;
    Forbid();
    lock = LockIBase(0);
    if (rc_valid(w) && w->Title == title
        && (g->GadgetType & GTYP_GTYPEMASK) == GTYP_STRGADGET && g->SpecialInfo) {
        struct StringInfo *si = g->SpecialInfo;
        int n = strlen(text);
        if (si->MaxChars > 0 && n > si->MaxChars - 1) n = si->MaxChars - 1;
        memcpy(si->Buffer, text, n);
        si->Buffer[n] = 0;
        si->NumChars = n;
        si->BufferPos = 0;
        si->DispPos = 0;
        if (g->Activation & GACT_LONGINT)
            si->LongInt = td_number(text, 10);
        ok = 1;
    }
    UnlockIBase(lock);
    Permit();
    if (ok)
        RefreshGList(g, w, NULL, 1);
    else
        td_why = "no string gadget";
    return ok;
}

/* ------------------------------------------- a window by its title

   The windows of another task, on any screen: the debugger module's
   window opens on the front screen, which is the Workbench's while TED
   runs a program (TED's openio brings it to front).  `win "TITLE"` waits
   until a window with exactly this title is open and makes it the named
   window; the w... commands send to the window with that title (looked up
   again each time: the module reopens it), wait for the reply and then
   1 s (a Blitz program polls its port, so the idle test of TED's windows
   does not apply). */

static char td_wtitle[64];
static int td_wnamed;
#define TD_MAXBASE 64
static struct Window *td_base[TD_MAXBASE];      /* the windows open at the last post */
static int td_nbase, td_wnew;           /* wnew: the named window is none of them */
static struct Window *td_wptr;          /* the named window by address (wreq), */
static UBYTE *td_wptitle;               /* its title pointer; 0: by title (win) */

/* the named window (IBase locked), 0 if none: the one wreq found while it
   is open, else the window titled td_wtitle */
static struct Window *td_wfind(void)
{
    struct Screen *s;
    struct Window *w;
    if (!td_wnamed) return 0;
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen)
        for (w = s->FirstWindow; w; w = w->NextWindow) {
            if (td_wptr) {
                if (w == td_wptr && w->Title == td_wptitle) return w;
                continue;
            }
            if (td_wnew) {
                int k;
                for (k = 0; k < td_nbase && td_base[k] != w; k++) ;
                if (k < td_nbase) continue;
            }
            char t[64];
            rc_copytitle(t, w->Title, sizeof t);
            /* the title, or the title and " - " and more (the debugger's
               help of the gadget under the pointer) */
            if (w->Title && (!strcmp(t, td_wtitle)
                             || (!strncmp(t, td_wtitle, strlen(td_wtitle))
                                 && !strncmp(t + strlen(td_wtitle), " - ", 3))))
                return w;
        }
    return 0;
}

/* the screen of the named window (IBase locked) */
static struct Screen *td_wscreen(void)
{
    struct Window *w = td_wfind();
    return w ? w->WScreen : 0;
}

/* wait until the named window is open; log it with its gadgets */
static int td_wwait(void)
{
    LONG end = td_now() + td_timeout;
    for (;;) {
        struct Window *w;
        ULONG lock = LockIBase(0);
        w = td_wfind();
        if (w) {
            struct tdgad g[TD_MAXGAD];
            int more, n = td_snapgads(w, g, TD_MAXGAD, &more), i;
            WORD pos[4];
            pos[0] = w->LeftEdge; pos[1] = w->TopEdge; pos[2] = w->Width; pos[3] = w->Height;
            UnlockIBase(lock);
            rc_cat("  named window \"");
            rc_cat(td_wtitle);
            rc_cat("\" pos ");
            rc_dec(pos[0]); rc_cat(","); rc_dec(pos[1]);
            rc_cat(" size ");
            rc_dec(pos[2]); rc_cat(","); rc_dec(pos[3]);
            rc_cat("\n");
            td_flush();
            for (i = 0; i < n; i++) {
                rc_cat("    gadget id ");
                rc_dec(g[i].id);
                rc_cat(" flags ");
                rc_hex(g[i].flags);
                rc_cat(" pos ");
                rc_dec(g[i].l); rc_cat(","); rc_dec(g[i].t);
                rc_cat(" \"");
                rc_cat(g[i].label);
                rc_cat("\"\n");
                if (i % 8 == 7) td_flush();
            }
            td_flush();
            return 1;
        }
        UnlockIBase(lock);
        if (td_now() > end) {
            td_why = "no window with this title";
            return 0;
        }
        Delay(2);
    }
}

/* wreq: wait until the newest requester of the program's screen has
   gadgets with these labels, TED idle or not, and make it the named window
   (by address: the STOP window has no title) */
static int td_wreq(char **labels, int n)
{
    LONG end = td_now() + td_timeout;
    for (;;) {
        struct Window *w = 0;
        UBYTE *title = 0;
        ULONG lock;

        Delay(1);
        rc_replies();
        lock = LockIBase(0);
        td_scan();
        {
            struct tdwin *t = td_target();
            if (t && !t->main && td_haslabels(t->w, labels, n)) {
                w = t->w;
                title = t->title;
            }
        }
        UnlockIBase(lock);
        td_flush();
        td_lognew();
        if (w) {
            td_wptr = w;
            td_wptitle = title;
            td_wnamed = 1;
            td_wnew = 0;
            td_wtitle[0] = 0;
            strncat(td_wtitle, labels[0], sizeof td_wtitle - 1);
            td_settled = 0;
            return td_wwait();
        }
        if (td_exited) {
            td_why = "program exited";
            return 0;
        }
        if (td_now() > end) {
            td_why = "timeout";
            return 0;
        }
    }
}

#define TD_PRESSWAIT  3         /* wpress: seconds until the click is sent again */
#define TD_PRESSTRIES 5
static int td_wpress;           /* the command is wpress */
static int td_nopause;          /* wpress ID N: no pause behind the reply */

/* send to the named window: gadget ID (GADGETUP; toggle flips its
   GFLG_SELECTED first), a key, the close gadget; or fill a string gadget */
static int td_wsend(ULONG class, UWORD code, UWORD qual, int gid, int toggle, const char *str)
{
    struct Window *w;
    struct Gadget *g = 0;
    UBYTE *title = 0;
    APTR addr = &rc_prevkeys;
    ULONG lock = LockIBase(0);
    int tries;

    w = td_wfind();
    if (w) {
        title = w->Title;
        if (gid >= 0) {
            g = td_gadget(w, (UWORD)gid);
            addr = g;
        } else if (class == IDCMP_CLOSEWINDOW)
            addr = w;
    }
    UnlockIBase(lock);
    if (!w) {
        td_why = "no window with this title";
        return 0;
    }
    if (gid >= 0 && !g) {
        td_why = "no such gadget in the named window";
        return 0;
    }
    if (str)
        return td_str(w, title, g, str);
    if (toggle) {
        lock = LockIBase(0);
        g->Flags ^= GFLG_SELECTED;
        UnlockIBase(lock);
        RefreshGList(g, w, 0, 1);
    }
    for (tries = 0;; tries++) {
        if (!td_send(w, title, class, code, qual, addr)) {
            td_why = "window gone or no message buffer";
            return 0;
        }
        /* wpress: a click that nobody took (the program's exception for the
           window's port was not there yet, or the program was busy) is sent
           again; the program takes all the messages of the port at once */
        if (td_replied(td_wpress ? TD_PRESSWAIT * TD_TICKS : td_timeout)) break;
        if (!td_wpress || tries + 1 >= TD_PRESSTRIES) {
            td_why = "message not replied";
            return 0;
        }
        rc_cat("  press again\n");
        td_flush();
    }
    if (!td_nopause)
        Delay(TD_TICKS);
    return 1;
}

/* wshows: TEXT drawn in the font of the named window's RastPort into a
   bitmap of one plane, then looked for in the window's pixels (copied from
   the screen's bitmap under Forbid and the IBase lock): every pixel of the
   letters in one pen, every other pixel of the text's box in another */
#define TD_SHOWMAX 40000        /* bytes of window pixels at most */
static int td_wshows(const char *text)
{
    LONG end = td_now() + td_timeout;
    WORD len = (WORD)strlen(text);
    UBYTE *pix = AllocMem(TD_SHOWMAX, MEMF_ANY | MEMF_CLEAR);
    int found = 0;

    if (!pix) {
        td_why = "no memory";
        return 0;
    }
    for (;;) {
        struct TextFont *font = 0;
        WORD ww = 0, wh = 0;
        ULONG lock;
        struct Window *w;

        Forbid();
        lock = LockIBase(0);
        w = td_wfind();
        if (w && (ULONG)w->Width * w->Height <= TD_SHOWMAX) {
            struct BitMap *bm = w->WScreen->RastPort.BitMap;
            WORD x, y, p;

            font = w->RPort->Font;
            ww = w->Width;
            wh = w->Height;
            for (y = 0; y < wh; y++)
                for (x = 0; x < ww; x++) {
                    LONG sx = w->LeftEdge + x, sy = w->TopEdge + y;
                    UBYTE v = 0;

                    if (sx >= 0 && sy >= 0 && sx < bm->BytesPerRow * 8 && sy < bm->Rows)
                        for (p = 0; p < bm->Depth; p++)
                            if (bm->Planes[p][sy * bm->BytesPerRow + sx / 8] & (0x80 >> (sx & 7)))
                                v |= (UBYTE)(1 << p);
                    pix[(ULONG)y * ww + x] = v;
                }
        }
        UnlockIBase(lock);
        Permit();
        if (!w) {
            td_why = "no window with this title";
            break;
        }
        if (font) {
            struct RastPort rp;
            struct BitMap tb;
            WORD tw, th = font->tf_YSize, bpr, x0, y0, x, y, fx = -1, fy = 0;
            PLANEPTR plane;

            /* the width in the window's font */
            InitRastPort(&rp);
            SetFont(&rp, font);
            tw = TextLength(&rp, (STRPTR)text, len);
            bpr = (WORD)((tw + 15) / 16 * 2);
            plane = AllocRaster((ULONG)bpr * 8, th);
            if (!plane) {
                td_why = "no memory";
                break;
            }
            InitBitMap(&tb, 1, (UWORD)(bpr * 8), (UWORD)th);
            tb.Planes[0] = plane;
            rp.BitMap = &tb;
            SetRast(&rp, 0);
            SetAPen(&rp, 1);
            SetDrMd(&rp, JAM1);
            Move(&rp, 0, font->tf_Baseline);
            Text(&rp, (STRPTR)text, len);
            WaitBlit();
            /* the first pixel of the letters: its pen is the text's */
            for (y = 0; fx < 0 && y < th; y++)
                for (x = 0; fx < 0 && x < tw; x++)
                    if (plane[y * bpr + x / 8] & (0x80 >> (x & 7))) {
                        fx = x;
                        fy = y;
                    }
            for (y0 = 0; fx >= 0 && !found && y0 + th <= wh; y0++)
                for (x0 = 0; !found && x0 + tw <= ww; x0++) {
                    const UBYTE *at = pix + (ULONG)y0 * ww + x0;
                    UBYTE fg = at[(ULONG)fy * ww + fx];
                    int ok = 1;

                    for (y = 0; ok && y < th; y++)
                        for (x = 0; ok && x < tw; x++)
                            ok = !(plane[y * bpr + x / 8] & (0x80 >> (x & 7)))
                                 == (at[(ULONG)y * ww + x] != fg);
                    found = ok;
                }
            FreeRaster(plane, (ULONG)bpr * 8, th);
            if (found)
                break;
        }
        if (td_now() > end) {
            td_why = "the window does not show this text";
            break;
        }
        Delay(5);
    }
    FreeMem(pix, TD_SHOWMAX);
    return found;
}

/* the debugger's text model (dbgmodel.h) of the named window into the log;
   with want: first wait until a row holds it */
static struct dbgm td_model;
static int td_dbgtext(const char *want)
{
    LONG end = td_now() + td_timeout;
    static const char *const kinds[] = { "empty", "line", "cur", "hist", "inc", "msg" };
    int found = 0, i;

    for (;;) {
        struct Window *w;
        int ok = 0;
        ULONG lock;

        Forbid();
        lock = LockIBase(0);
        w = td_wfind();
        if (w && w->UserData && ((struct dbgm *)w->UserData)->magic == DBGM_MAGIC) {
            memcpy(&td_model, w->UserData, sizeof td_model);
            ok = 1;
        }
        UnlockIBase(lock);
        Permit();
        if (ok) {
            if (td_model.nrows >= DBGM_ROWS) td_model.nrows = DBGM_ROWS - 1;
            if (!want) found = 1;
            for (i = 0; !found && i <= td_model.nrows; i++) {
                td_model.row[i].text[DBGM_COLS + 1] = 0;
                if (td_model.row[i].kind != DBGM_EMPTY && strstr(td_model.row[i].text, want))
                    found = 1;
            }
            if (found) break;
        }
        if (td_now() > end) {
            td_why = ok ? "no row with this text" : "no debugger text model in the named window";
            if (!ok) return 0;
            break;
        }
        Delay(2);
    }
    for (i = 0; i <= td_model.nrows; i++) {
        struct dbgm_row *r = &td_model.row[i];
        r->text[DBGM_COLS + 1] = 0;
        rc_cat("  dbg row ");
        rc_dec(i);
        rc_cat(" ");
        rc_cat(r->kind < 6 ? kinds[r->kind] : "?");
        rc_cat(" ");
        if (r->mcol < 0) rc_cat("-"); else rc_dec(r->mcol);
        rc_cat(" \"");
        rc_cat(r->text);
        rc_cat("\"\n");
        td_flush();
    }
    return found;
}

/* wait until the named window's title is exactly want */
static int td_wtitlewait(const char *want)
{
    LONG end = td_now() + td_timeout;
    for (;;) {
        char t[80];
        struct Window *w;
        ULONG lock = LockIBase(0);
        t[0] = 0;
        w = td_wfind();
        if (w) rc_copytitle(t, w->Title, sizeof t);
        UnlockIBase(lock);
        if (w && !strcmp(t, want)) {
            rc_cat("  title \"");
            rc_cat(t);
            rc_cat("\"\n");
            td_flush();
            return 1;
        }
        if (td_now() > end) {
            rc_cat("  title \"");
            rc_cat(t);
            rc_cat("\"\n");
            td_flush();
            td_why = "the named window has another title";
            return 0;
        }
        Delay(2);
    }
}

/* the screen into PREFIX NAME.scr */
static struct Screen *td_wscreen(void);
static int td_dump(const char *name, int named)
{
    ULONG lock, size = 0;
    UBYTE *buf = 0;
    struct Screen *s;
    struct BitMap *bm;
    UWORD width = 0, height = 0, bpr = 0, rows = 0, rb = 0, depth = 0;
    ULONG modeid = 0, memtype = 0;
    WORD mx = 0, my = 0;
    int il = 0, nwin = 0, i, p, r;
    char title[80];
    static WORD wpos[TD_MAXWIN][4];
    static ULONG wflags[TD_MAXWIN];
    static char wtitle[TD_MAXWIN][40];
    char path[240];
    BPTR fh;

    if (!named && !td_wait(W_IDLE, 0, 0))
        return 0;
    /* sizes */
    lock = LockIBase(0);
    td_scan();
    s = named ? td_wscreen() : td_scr;
    if (s) {
        bm = s->RastPort.BitMap;
        depth = bm->Depth;
        bpr = bm->BytesPerRow;
        rows = bm->Rows;
        width = s->Width;
        rb = (width + 15) / 16 * 2;
        if (rb > bpr) rb = bpr;
        size = (ULONG)depth * rows * rb;
    }
    UnlockIBase(lock);
    if (!s || !size) {
        td_why = "no screen";
        return 0;
    }
    buf = AllocMem(size, MEMF_ANY);
    if (!buf) {
        td_why = "no memory for the dump";
        return 0;
    }
    /* copy: TED is idle, its task waits; nothing else draws there */
    Forbid();
    lock = LockIBase(0);
    td_scan();
    if ((named ? td_wscreen() : td_scr) == s && s->RastPort.BitMap->Depth == depth && s->RastPort.BitMap->BytesPerRow == bpr
        && s->RastPort.BitMap->Rows == rows && s->Width == width) {
        struct Window *w;
        bm = s->RastPort.BitMap;
        height = s->Height;
        mx = s->MouseX;
        my = s->MouseY;
        modeid = GetVPModeID(&s->ViewPort);
        memtype = TypeOfMem(bm->Planes[0]);
        il = depth > 1 && (ULONG)bm->Planes[1] - (ULONG)bm->Planes[0] == rb;
        rc_copytitle(title, s->Title, sizeof title);
        for (w = s->FirstWindow; w && nwin < TD_MAXWIN; w = w->NextWindow, nwin++) {
            wpos[nwin][0] = w->LeftEdge;
            wpos[nwin][1] = w->TopEdge;
            wpos[nwin][2] = w->Width;
            wpos[nwin][3] = w->Height;
            wflags[nwin] = w->Flags;
            rc_copytitle(wtitle[nwin], w->Title, sizeof wtitle[0]);
        }
        for (p = 0; p < depth; p++)
            for (r = 0; r < rows; r++)
                memcpy(buf + ((ULONG)p * rows + r) * rb, bm->Planes[p] + (ULONG)r * bpr, rb);
    } else
        s = 0;
    UnlockIBase(lock);
    Permit();
    td_flush();
    if (!s) {
        FreeMem(buf, size);
        td_why = "screen changed while dumping";
        return 0;
    }
    /* header */
    rc_lb[0] = 0;
    strcpy(path, td_prefix);
    strcat(path, name);
    strcat(path, ".scr");
    fh = Open((CONST_STRPTR)path, MODE_NEWFILE);
    if (!fh) {
        FreeMem(buf, size);
        td_why = "cannot write the dump";
        return 0;
    }
#define HDR(k, v) do { rc_cat(k " "); rc_dec(v); rc_cat("\n"); } while (0)
#define HDRX(k, v) do { rc_cat(k " "); rc_hex(v); rc_cat("\n"); } while (0)
    rc_cat("magic TEDSCR1\n");
    HDR("width", width);
    HDR("height", height);
    HDR("depth", depth);
    HDR("bytesperrow", bpr);
    HDR("rows", rows);
    HDR("rowbytes", rb);
    HDR("interleaved", il);
    HDRX("modeid", modeid);
    HDR("mousex", mx);
    HDR("mousey", my);
    HDRX("memtype", memtype);
    rc_cat("title ");
    rc_cat(title);
    rc_cat("\n");
    HDR("windows", nwin);
    Write(fh, rc_lb, strlen(rc_lb));
    rc_lb[0] = 0;
    for (i = 0; i < nwin; i++) {
        rc_cat("window ");
        rc_dec(wpos[i][0]); rc_cat(" ");
        rc_dec(wpos[i][1]); rc_cat(" ");
        rc_dec(wpos[i][2]); rc_cat(" ");
        rc_dec(wpos[i][3]); rc_cat(" ");
        rc_hex(wflags[i]);
        rc_cat(" ");
        rc_cat(wtitle[i]);
        rc_cat("\n");
        Write(fh, rc_lb, strlen(rc_lb));
        rc_lb[0] = 0;
    }
#undef HDR
#undef HDRX
    Write(fh, "data\n", 5);
    r = Write(fh, buf, size) == (LONG)size;
    Close(fh);
    FreeMem(buf, size);
    rc_cat("  dump ");
    rc_cat(path);
    rc_cat(" ");
    rc_dec(width); rc_cat("x"); rc_dec(height); rc_cat("x"); rc_dec(depth);
    rc_cat("\n");
    td_flush();
    if (!r) td_why = "dump write error";
    return r;
}

/* ------------------------------------------------------------- script */

static int td_step;

/* one command; 1 ok, 0 failed (td_why) */
static int td_command(int ac, char **av)
{
    struct Window *w = 0;
    UBYTE *title = 0;
    int ismain = 0;

    td_why = "bad command";
    if (!strcmp(av[0], "timeout") && ac == 2) {
        td_timeout = td_number(av[1], 10) * TD_TICKS;
        return 1;
    }
    if (!strcmp(av[0], "log")) {
        return 1;               /* the step line is the log */
    }
    if (!strcmp(av[0], "wait") && ac >= 2) {
        if (!strcmp(av[1], "screen")) return td_wait(W_SCREEN, 0, 0);
        if (!strcmp(av[1], "req") && ac >= 3) return td_wait(W_REQ, av + 2, ac - 2);
        if (!strcmp(av[1], "freq") && ac == 3) return td_wait(W_FREQ, av + 2, 1);
        if (!strcmp(av[1], "gone")) return td_wait(W_GONE, 0, 0);
        if (!strcmp(av[1], "idle")) return td_wait(W_IDLE, 0, 0);
        if (!strcmp(av[1], "exit")) return td_wait(W_EXIT, 0, 0);
        return 0;
    }
    if (!strcmp(av[0], "key") && (ac == 2 || ac == 3)) {
        if (!td_wait(W_IDLE, 0, 0)) return 0;
        return td_input(IDCMP_RAWKEY, (UWORD)td_number(av[1], 16),
                        ac == 3 ? (UWORD)td_number(av[2], 16) : 0, &rc_prevkeys, 0, 0);
    }
    if (!strcmp(av[0], "keys") && (ac == 3 || ac == 4)) {
        LONG n = td_number(av[2], 10), i;
        UWORD code = (UWORD)td_number(av[1], 16), qual = ac == 4 ? (UWORD)td_number(av[3], 16) : 0;
        struct Window *tw;
        UBYTE *tt;

        if (n < 1 || n > TD_BURST) {
            td_why = "keys: N is 1 to 12";
            return 0;
        }
        if (!td_wait(W_IDLE, 0, 0)) return 0;
        if (!td_gettarget(&tw, &tt, 0)) {
            td_why = "no window";
            return 0;
        }
        td_settled = 0;
        Forbid();                       /* all queued before the program runs */
        for (i = 0; i < n; i++)
            if (!td_send(tw, tt, IDCMP_RAWKEY, code, qual, &rc_prevkeys))
                break;
        Permit();
        if (i < n) {
            td_why = "window gone or no message buffer";
            return 0;
        }
        if (!td_replied(td_timeout)) {
            td_why = "message not replied";
            return 0;
        }
        td_flush();
        return td_wait(W_SETTLE, 0, 0);
    }
    if (!strcmp(av[0], "type") && ac == 2) {
        const UBYTE *p;
        for (p = (const UBYTE *)av[1]; *p; p++) {
            UBYTE ev[8];
            UWORD code, qual;
            if (*p == '\n') code = 0x44, qual = 0;
            else if (*p == '\t') code = 0x42, qual = 0;
            else {
                LONG n = MapANSI((CONST_STRPTR)p, 1, (STRPTR)ev, 4, NULL);
                if (n != 1) {
                    td_why = "character needs more than one key (MapANSI)";
                    return 0;
                }
                code = ev[0];
                qual = ev[1];
            }
            if (!td_wait(W_IDLE, 0, 0)) return 0;
            if (!td_input(IDCMP_RAWKEY, code, qual, &rc_prevkeys, 0, 0)) return 0;
        }
        return 1;
    }
    if (!strcmp(av[0], "menu") && (ac == 3 || ac == 4)) {
        UWORD m = td_number(av[1], 10), i = td_number(av[2], 10);
        UWORD s = ac == 4 ? td_number(av[3], 10) : 31;
        if (!td_wait(W_IDLE, 0, 0)) return 0;
        return td_input(IDCMP_MENUPICK, (m & 31) | (i & 63) << 5 | (s & 31) << 11, 0, 0, 0, 0);
    }
    if (((!strcmp(av[0], "gad") || !strcmp(av[0], "toggle")) && ac == 2)
        || (!strcmp(av[0], "str") && ac == 3)) {
        struct Gadget *g = 0;
        ULONG lock;
        if (!td_wait(W_IDLE, 0, 0)) return 0;
        lock = LockIBase(0);
        td_scan();
        {
            struct tdwin *t = td_target();
            if (t) {
                w = t->w;
                title = t->title;
                g = td_gadget(w, (UWORD)td_number(av[1], 10));
            }
        }
        UnlockIBase(lock);
        td_flush();
        td_lognew();
        if (!g) {
            td_why = "no such gadget in the target window";
            return 0;
        }
        if (av[0][0] == 's') {
            int r = td_str(w, title, g, av[2]);
            td_logstrings(w, title);
            return r;
        }
        if (av[0][0] == 't') {
            /* what Intuition does on a click of a GACT_TOGGLESELECT gadget */
            lock = LockIBase(0);
            g->Flags ^= GFLG_SELECTED;
            UnlockIBase(lock);
            RefreshGList(g, w, 0, 1);
        }
        return td_input(IDCMP_GADGETUP, 0, 0, g, w, title);
    }
    if (!strcmp(av[0], "freq") && ac >= 2 && ac <= 4) {
        struct Gadget *g = 0, *sg = 0, *pg = 0, *x;
        int ok = !strcmp(av[1], "ok");
        ULONG lock;
        if (!ok && strcmp(av[1], "cancel")) return 0;
        if (!td_wait(W_IDLE, 0, 0)) return 0;
        lock = LockIBase(0);
        td_scan();
        {
            struct tdwin *t = td_target();
            if (t && !t->main) {
                w = t->w;
                title = t->title;
                g = td_labelgad(w, ok ? "OK" : "Cancel");
                /* the file name gadget: the lowest string gadget; the
                   path gadget: the highest one */
                for (x = w->FirstGadget; x; x = x->NextGadget)
                    if ((x->GadgetType & GTYP_GTYPEMASK) == GTYP_STRGADGET) {
                        if (!sg || x->TopEdge > sg->TopEdge) sg = x;
                        if (!pg || x->TopEdge < pg->TopEdge) pg = x;
                    }
            }
        }
        UnlockIBase(lock);
        td_flush();
        td_lognew();
        if (!w) {
            td_why = "no requester";
            return 0;
        }
        if (ac >= 3) {
            if (!sg || (ac == 4 && pg == sg)) {
                td_why = "no file/path string gadgets in the file requester";
                return 0;
            }
            if (!td_str(w, title, sg, av[2])) return 0;
            if (ac == 4 && !td_str(w, title, pg, av[3])) return 0;
        }
        td_logstrings(w, title);
        if (g)
            return td_input(IDCMP_GADGETUP, 0, 0, g, w, title);
        if (ok) {
            td_why = "no OK gadget";
            return 0;
        }
        return td_input(IDCMP_CLOSEWINDOW, 0, 0, w, w, title);
    }
    if (!strcmp(av[0], "gadgets") && ac == 1) {
        struct tdgad gs[TD_MAXGAD];
        int more = 0, n = 0;
        ULONG lock;
        if (!td_wait(W_IDLE, 0, 0)) return 0;
        lock = LockIBase(0);
        td_scan();
        {
            struct tdwin *t = td_target();
            if (t) n = td_snapgads(t->w, gs, TD_MAXGAD, &more);
            else n = -1;
        }
        UnlockIBase(lock);
        td_flush();
        td_lognew();
        if (n < 0) {
            td_why = "no window";
            return 0;
        }
        rc_cat("gadgets of the target\n");
        td_loggads(gs, n, more);
        return 1;
    }
    if (!strcmp(av[0], "dump") && ac == 2)
        return td_dump(av[1], 0);
    if (!strcmp(av[0], "click") && ac == 3)
        return td_mouse((WORD)td_number(av[1], 10), (WORD)td_number(av[2], 10), 0, 0, 0);
    if (!strcmp(av[0], "drag") && ac == 5)
        return td_mouse((WORD)td_number(av[1], 10), (WORD)td_number(av[2], 10),
                        (WORD)td_number(av[3], 10), (WORD)td_number(av[4], 10), 1);
    if (!strcmp(av[0], "vprop") && ac == 3)
        return td_vprop(td_number(av[1], 10), td_number(av[2], 10));
    if (!strcmp(av[0], "smudge") && ac == 3)
        return td_smudge(td_number(av[1], 10), td_number(av[2], 10));
    if (!strcmp(av[0], "post") && (ac == 4 || ac == 5) && !strcmp(av[1], "menu")) {
        UWORD m = td_number(av[2], 10), i = td_number(av[3], 10);
        UWORD sub = ac == 5 ? td_number(av[4], 10) : 31;
        struct Screen *sc;
        struct Window *wi;
        ULONG lock;
        if (!td_wait(W_IDLE, 0, 0)) return 0;
        /* the windows there are now (a program of an earlier run of the
           session may have left some): wnew leaves them out */
        lock = LockIBase(0);
        td_nbase = 0;
        for (sc = IntuitionBase->FirstScreen; sc; sc = sc->NextScreen)
            for (wi = sc->FirstWindow; wi; wi = wi->NextWindow)
                if (td_nbase < TD_MAXBASE) td_base[td_nbase++] = wi;
        UnlockIBase(lock);
        return td_post(IDCMP_MENUPICK, (m & 31) | (i & 63) << 5 | (sub & 31) << 11, 0, 0, 0, 0);
    }
    if (!strcmp(av[0], "wreq") && ac >= 2)
        return td_wreq(av + 1, ac - 1);
    if ((!strcmp(av[0], "win") || !strcmp(av[0], "wnew")) && ac == 2) {
        td_wptr = 0;
        td_wnew = av[0][1] == 'n';
        strncpy(td_wtitle, av[1], sizeof td_wtitle - 1);
        td_wnamed = 1;
        return td_wwait();
    }
    if (!strcmp(av[0], "wgad") && ac == 2)
        return td_wsend(IDCMP_GADGETUP, 0, 0, td_number(av[1], 10), 0, 0);
    if (!strcmp(av[0], "wpress") && (ac == 2 || ac == 3)) {
        LONG n = ac == 3 ? td_number(av[2], 10) : 1;
        int r = 1;
        td_wpress = 1;
        td_nopause = ac == 3;
        while (r && n-- > 0)
            r = td_wsend(IDCMP_GADGETUP, 0, 0, td_number(av[1], 10), 0, 0);
        td_wpress = 0;
        td_nopause = 0;
        return r;
    }
    if (!strcmp(av[0], "wshows") && ac == 2)
        return td_wshows(av[1]);
    if (!strcmp(av[0], "wtoggle") && ac == 2)
        return td_wsend(IDCMP_GADGETUP, 0, 0, td_number(av[1], 10), 1, 0);
    if (!strcmp(av[0], "wstr") && ac == 3)
        return td_wsend(0, 0, 0, td_number(av[1], 10), 0, av[2]);
    if (!strcmp(av[0], "wkey") && (ac == 2 || ac == 3))
        return td_wsend(IDCMP_RAWKEY, (UWORD)td_number(av[1], 16),
                        ac == 3 ? (UWORD)td_number(av[2], 16) : 0, -1, 0, 0);
    if (!strcmp(av[0], "wmouse") && ac == 3) {
        td_mx = (WORD)td_number(av[1], 10);
        td_my = (WORD)td_number(av[2], 10);
        return td_wsend(IDCMP_MOUSEMOVE, 0, 0, -1, 0, 0);
    }
    if (!strcmp(av[0], "wtitle") && ac == 2)
        return td_wtitlewait(av[1]);
    if (!strcmp(av[0], "dbgtext") && (ac == 1 || ac == 2))
        return td_dbgtext(ac == 2 ? av[1] : 0);
    if (!strcmp(av[0], "wclose") && ac == 1)
        return td_wsend(IDCMP_CLOSEWINDOW, 0, 0, -1, 0, 0);
    if (!strcmp(av[0], "wsize") && ac == 3) {
        struct Window *nw;
        ULONG lock = LockIBase(0);
        nw = td_wfind();
        UnlockIBase(lock);
        if (!nw) {
            td_why = "no window with this title";
            return 0;
        }
        SizeWindow(nw, (LONG)td_number(av[1], 10), (LONG)td_number(av[2], 10));
        Delay(TD_TICKS);
        return 1;
    }
    if (!strcmp(av[0], "wdump") && ac == 2)
        return td_dump(av[1], 1);
    if (!strcmp(av[0], "cli") && ac == 2) {
        BPTR in, nil;
        LONG rc;

        if (!td_wait(W_IDLE, 0, 0)) return 0;
        in = Open((CONST_STRPTR)"NIL:", MODE_OLDFILE);
        nil = Open((CONST_STRPTR)"NIL:", MODE_NEWFILE);
        rc = in && nil ? SystemTags((CONST_STRPTR)av[1], SYS_Input, in, SYS_Output, nil, TAG_END) : -1;
        if (in) Close(in);
        if (nil) Close(nil);
        rc_cat("  cli rc ");
        if (rc < 0) {
            rc_cat("-");
            rc = -rc;
        }
        rc_dec(rc);
        rc_cat("\n");
        td_flush();
        td_why = "command failed";
        return rc == 0;
    }
    if (!strcmp(av[0], "mem") && ac == 2) {
        rc_cat("  mem ");
        rc_cat(av[1]);
        rc_cat(" any ");
        rc_dec(AvailMem(MEMF_ANY));
        rc_cat(" chip ");
        rc_dec(AvailMem(MEMF_CHIP));
        rc_cat(" largest ");
        rc_dec(AvailMem(MEMF_ANY | MEMF_LARGEST));
        rc_cat("\n");
        td_flush();
        return 1;
    }
    (void)ismain;
    return 0;
}

/* end the program after a failure (see the head comment) */
static void td_rescue(void)
{
    LONG end = td_now() + 15 * TD_TICKS;
    LONG save = td_timeout;
    int round;

    td_timeout = 3 * TD_TICKS;
    td_failfast = 0;
    /* a named window still open (the debugger's, which holds the program
       stopped): its close gadget first */
    if (td_wnamed && !td_exited) {
        struct Window *nw;
        ULONG lock = LockIBase(0);
        nw = td_wfind();
        UnlockIBase(lock);
        if (nw) {
            td_log("rescue: close gadget of the named window", 0);
            td_wsend(IDCMP_CLOSEWINDOW, 0, 0, -1, 0, 0);
        }
    }
    for (round = 0; round < 8 && !td_exited && td_now() < end; round++) {
        struct Window *w = 0;
        UBYTE *title = 0;
        struct Gadget *g = 0;
        int ismain = 0, ok;
        ULONG lock;

        if (!td_wait(W_IDLE, 0, 0)) {
            td_log("rescue: no idle window: ", td_why);
            break;
        }
        lock = LockIBase(0);
        td_scan();
        {
            struct tdwin *t = td_target();
            if (t) {
                w = t->w;
                title = t->title;
                ismain = t->main;
                if (!ismain && title)
                    g = td_labelgad(w, "Cancel");
                else if (!ismain) {
                    g = td_gadget(w, 1);
                    if (g && !(g->Activation & GACT_ENDGADGET)) g = 0;
                }
            }
        }
        UnlockIBase(lock);
        td_flush();
        td_lognew();
        if (!w) break;
        if (ismain) {
            td_log("rescue: menu QUIT", 0);
            ok = td_input(IDCMP_MENUPICK, 0 | 9 << 5 | 31 << 11, 0, 0, w, title);
        } else if (title) {
            td_log("rescue: file requester Cancel", 0);
            ok = g ? td_input(IDCMP_GADGETUP, 0, 0, g, w, title)
                   : td_input(IDCMP_CLOSEWINDOW, 0, 0, w, w, title);
        } else if (g) {
            td_log("rescue: gadget 1", 0);
            ok = td_input(IDCMP_GADGETUP, 0, 0, g, w, title);
        } else {
            td_log("rescue: Esc", 0);
            ok = td_input(IDCMP_RAWKEY, 0x45, 0, &rc_prevkeys, w, title);
        }
        if (!ok) td_log("rescue: ", td_why);
    }
    if (!td_exited) {
        td_timeout = 3 * TD_TICKS;
        td_wait(W_EXIT, 0, 0);
    }
    td_log(td_exited ? "rescue: program ended" : "rescue: program still running", 0);
    td_timeout = save;
}

/* the driver process */
static void td_main(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    char *line, *next;
    int failed = 0;

    me->pr_WindowPtr = (APTR)-1;    /* no DOS requesters from here */
    rc_port = CreateMsgPort();
    td_t0 = td_now();
    if (!rc_port) {
        td_writefile("result", "FAIL step 0 no message port\n");
        goto end;
    }
    for (line = td_script; line && !failed; line = next) {
        char *av[24], copy[300];
        int ac, ok, expectfail = 0;
        next = strchr(line, '\n');
        if (next) *next++ = 0;
        strncpy(copy, line, sizeof copy - 1);
        copy[sizeof copy - 1] = 0;
        ac = td_split(copy, av, 24);
        if (!ac) continue;
        td_step++;
        rc_cat("step ");
        rc_dec(td_step);
        rc_cat(" ");
        td_time();
        rc_cat(": ");
        rc_cat(line);
        rc_cat("\n");
        td_flush();
        if (!strcmp(av[0], "expectfail") && ac > 1) {
            expectfail = 1;
            ac--;
            memmove(av, av + 1, ac * sizeof av[0]);
        }
        ok = td_command(ac, av);
        rc_cat("  ");
        if (expectfail) {
            rc_cat(ok ? "succeeded, expected to fail " : "failed as expected: ");
            if (!ok) { rc_cat(td_why); rc_cat(" "); }
            ok = !ok;
            if (!ok) td_why = "expected failure did not happen";
        } else if (ok)
            rc_cat("ok ");
        else {
            rc_cat("FAILED: ");
            rc_cat(td_why);
            rc_cat(" ");
        }
        td_time();
        rc_cat("\n");
        td_flush();
        if (!ok) {
            char r[160];
            strcpy(r, "FAIL step ");
            {
                char *p = r + strlen(r);
                LONG v = td_step;
                char b[12], *q = b + 11;
                *q = 0;
                do { *--q = '0' + v % 10; v /= 10; } while (v);
                strcpy(p, q);
            }
            strcat(r, " ");
            strncat(r, td_why, 100);
            if (td_farg && (td_fseen & 2))
                strcat(r, " (#340: TED opened the file name split wrongly)");
            strcat(r, "\n");
            td_writefile("result", r);
            failed = 1;
        }
    }
    if (!failed) {
        if (!td_exited) {
            td_log("script ended while the program runs", 0);
            td_writefile("result", "FAIL end script ended while the program runs\n");
            failed = 1;
        } else {
            td_writefile("result", "OK\n");
            td_writefile("ok", "OK\n");    /* marker for the session script (If EXISTS) */
        }
    }
    if (failed && !td_exited)
        td_rescue();
    if (td_exited) {
        rc_cat("program returned rc=");
        rc_dec(td_rc);
        rc_cat(" ");
        td_time();
        rc_cat("\n");
        td_flush();
    }
    /* replies of messages still out (bounded); a port that may still get
       a reply is never deleted (leaked: a ReplyMsg to a freed port would
       crash the system) */
    if (td_replied(2 * TD_TICKS)) {
        DeleteMsgPort(rc_port);
        rc_port = 0;
    } else
        td_log("messages still unreplied at the end: reply port leaked", 0);
end:
    Forbid();                       /* exits before the parent runs */
    Signal(td_parent, 1UL << td_donesig);
}

static int td_readscript(const char *path)
{
    BPTR fh = Open((CONST_STRPTR)path, MODE_OLDFILE);
    LONG n;
    if (!fh) return 0;
    n = Read(fh, td_script, sizeof td_script - 1);
    Close(fh);
    if (n < 0) return 0;
    td_script[n] = 0;
    return 1;
}

static const char usage[] =
    "usage: teddrive SCRIPT PREFIX COMMAND [ARGS]\n"
    "  run COMMAND and play SCRIPT against its windows (TED A/B tests)\n";

int main(int argc, char **argv)
{
    struct CommandLineInterface *cli = Cli();
    struct Screen *s;
    ULONG lock;
    LONG rc;
    int i;

    if (argc == 2 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))) {
        Write(Output(), (APTR)usage, sizeof usage - 1);
        return 0;
    }
    if (argc < 4) {
        Write(Output(), (APTR)usage, sizeof usage - 1);
        return 20;
    }
    strncpy(td_prefix, argv[2], sizeof td_prefix - 1);
    strcpy(td_logpath, td_prefix);
    strcat(td_logpath, "log");
    td_cmd[0] = 0;
    for (i = 3; i < argc; i++) {
        if (strlen(td_cmd) + strlen(argv[i]) + 2 >= sizeof td_cmd) return 20;
        if (i > 3) strcat(td_cmd, " ");
        strcat(td_cmd, argv[i]);
    }
    out = Output();
    td_log("teddrive start: ", td_cmd);
    if (argc > 4 && argv[argc - 1][0] != '"' && strlen(argv[argc - 1]) >= 2
        && strlen(argv[argc - 1]) < sizeof td_fsplit - 1) {
        size_t n = strlen(argv[argc - 1]);
        td_farg = argv[argc - 1];
        memcpy(td_fsplit, td_farg, n - 1);
        td_fsplit[n - 1] = '/';
        td_fsplit[n] = td_farg[n - 1];
        td_fsplit[n + 1] = 0;
    }
    td_log("script: ", argv[1]);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((CONST_STRPTR)"graphics.library", 39);
    KeymapBase = OpenLibrary((CONST_STRPTR)"keymap.library", 37);
    if (!IntuitionBase || !GfxBase || !KeymapBase || !td_readscript(argv[1])) {
        td_log("FATAL: libraries or script missing", 0);
        td_writefile("result", "FAIL step 0 libraries or script missing\n");
        return 20;
    }
    /* the program's stack: Stack of the calling shell (SystemTags) */
    if (cli) {
        if (cli->cli_DefaultStack < 40000 / 4) cli->cli_DefaultStack = 40000 / 4;
        rc_cat("stack ");
        rc_dec(cli->cli_DefaultStack * 4);
        rc_cat("\n");
        td_flush();
    }
    /* screens of the start (the program's screen is a new one) */
    lock = LockIBase(0);
    for (s = IntuitionBase->FirstScreen; s && td_noldscr < TD_MAXSCR; s = s->NextScreen)
        td_oldscr[td_noldscr++] = s;
    UnlockIBase(lock);
    td_close = (struct pbclose *)PB_INSTALL((struct Library *)IntuitionBase, -72, close,
                                            sizeof(struct pbclose), 0);
    td_open = PB_INSTALL((struct Library *)DOSBase, -30, open, sizeof(struct pbhead), td_openc);
    if (!td_close || !td_open) {
        if (td_open) PB_REMOVE(td_open, (struct Library *)DOSBase, -30, open, 1);
        if (td_close) PB_REMOVE(&td_close->h, (struct Library *)IntuitionBase, -72, close, 1);
        td_log("FATAL: no stubs for the patches", 0);
        td_writefile("result", "FAIL step 0 no stubs for the patches\n");
        return 20;
    }
    td_parent = FindTask(NULL);
    td_donesig = AllocSignal(-1);
    if (td_donesig < 0
        || !CreateNewProcTags(NP_Entry, (ULONG)td_main, NP_Name, (ULONG)"teddrive",
                              NP_Priority, 1, NP_StackSize, 16384, TAG_END)) {
        PB_REMOVE(td_open, (struct Library *)DOSBase, -30, open, 1);
        PB_REMOVE(&td_close->h, (struct Library *)IntuitionBase, -72, close, 1);
        td_log("FATAL: no driver process", 0);
        td_writefile("result", "FAIL step 0 no driver process\n");
        return 20;
    }
    rc = SystemTags((CONST_STRPTR)td_cmd, SYS_Input, Input(), SYS_Output, out, SYS_Asynch, FALSE,
                    NP_CloseInput, FALSE, NP_CloseOutput, FALSE, TAG_END);
    td_rc = rc;
    td_exited = 1;
    Wait(1UL << td_donesig);        /* the driver ends (all its waits are bounded) */
    /* a call still inside a stub (a CloseWindow, a handler) is waited for;
       the stubs and the ring stay in their block */
    if (PB_REMOVE(&td_close->h, (struct Library *)IntuitionBase, -72, close, 1)
        || PB_REMOVE(td_open, (struct Library *)DOSBase, -30, open, 1))
        td_log("WARNING: a call is still inside a patch", 0);
    FreeSignal(td_donesig);
    td_log("teddrive end", 0);
    CloseLibrary(KeymapBase);
    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary((struct Library *)IntuitionBase);
    return rc < 0 ? 20 : rc;
}
