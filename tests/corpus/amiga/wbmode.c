/*
 * wbmode - put the Workbench into another screen mode, then run a command:
 * the tests of what depends on the Workbench's mode (TED's own screen,
 * environlib).  Kickstart 3.0 on.
 *
 * usage: wbmode WIDTH HEIGHT DEPTH ID COMMAND [ARGS]
 *   ID       the display ID in hex, e.g. 29004 (PAL high res laced);
 *            WIDTH x HEIGHT may be larger than the mode's display (the
 *            Workbench then scrolls).  An ID from 40000000 on is a mode of
 *            the graphics card (uaegfx, Picasso96): wbmode itself adds the
 *            resolution WIDTH x HEIGHT with that ID and starts the monitor
 *            (the machine needs the options gfxcard_size and gfxcard_type,
 *            and the Workbench without a started monitor of the card:
 *            workbench-311.hdf, not workbench-311-rtg.hdf).  The low 12 bits
 *            are the pixel format as Picasso96 gives them: $000 8 bit,
 *            $100 16 bit, $302 32 bit (DEPTH 24)
 *   COMMAND  run as a shell runs it, same input and output; its return code
 *            is wbmode's
 * The Workbench keeps the mode until the machine ends (a session of its
 * own).  Without the mode (no card, no monitor, a window that keeps the
 * Workbench open) a line "wbmode: ..." and return code 20, COMMAND does not
 * run.
 *
 * Why the resolution is added here: the card's driver gets its list of
 * resolutions from the emulator, and the emulator from the display it runs
 * on; with SDL's offscreen driver (amiga_emulation) the list is empty, and
 * Picasso96 refuses every mode.  The driver fills the list in its InitCard;
 * while the monitor starts, InitCard is patched to add one entry of the
 * same kind behind its own.  Everything behind it (the mode's entry in the
 * display database, the screens, their bitmaps) is the real Picasso96.
 */
#include <exec/memory.h>
#include <dos/dostags.h>
#include <intuition/screens.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <stdlib.h>
#include <string.h>
#include <boardinfo.h>
#include <settings.h>

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;

static const char usage[] =
    "usage: wbmode WIDTH HEIGHT DEPTH ID COMMAND [ARGS]\n"
    "Put the Workbench into the mode with the display ID (hex), then run COMMAND.\n"
    "An ID from 40000000 on is a mode of the graphics card (uaegfx), which wbmode\n"
    "adds and starts. The return code is COMMAND's, 20 without the mode.\n";

#define MONITOR  "SYS:Storage/Monitors/UAE"
#define PREFS    "ENV:sys/screenmode.prefs"
#define INITCARD (-36)                  /* LVO of a Picasso96 card driver */

static UWORD width, height;
static ULONG modeid;
static int added;
APTR wbmode_oldinit;                    /* the driver's InitCard (the stub) */

static int fail(const char *why)
{
    static const char head[] = "wbmode: ";

    Write(Output(), (APTR)head, sizeof head - 1);
    Write(Output(), (APTR)why, strlen(why));
    Write(Output(), (APTR)"\n", 1);
    return 20;
}

/* one resolution in the 8, 16, 24 and 32 bit modes, with the timing values
   the emulator's driver gives its own (they set nothing there); Picasso96
   keeps the entries, they are never freed */
__attribute__((used)) void wbmode_add(struct BoardInfo *bi)
{
    static const UBYTE depths[MAXMODES] = { 0, 8, 16, 24, 32 };
    struct LibResolution *r = AllocMem(sizeof *r, MEMF_PUBLIC | MEMF_CLEAR);
    int i;

    if (!r)
        return;
    strcpy(r->P96ID, "P96-0:");
    strcpy(r->Name, "uaegfx:wbmode");
    r->Node.ln_Name = r->P96ID;
    r->DisplayID = modeid & 0xFFFFF000;
    r->Width = width;
    r->Height = height;
    r->Flags = P96F_PUBLIC;
    r->BoardInfo = bi;
    for (i = CHUNKY; i < MAXMODES; i++) {
        struct ModeInfo *m = AllocMem(sizeof *m, MEMF_PUBLIC | MEMF_CLEAR);

        if (!m)
            return;
        m->OpenCount = 1;
        m->Active = TRUE;
        m->Width = m->HorTotal = width;
        m->Height = m->VerTotal = height;
        m->Depth = depths[i];
        m->HorBlankSize = m->HorSyncSize = 1;
        m->VerBlankSize = m->VerSyncSize = 1;
        m->pll1.Clock = 98;
        m->pll2.ClockDivide = 14;
        m->PixelClock = (ULONG)width * height * 60;
        r->Modes[i] = m;
    }
    AddTail((struct List *)&bi->ResolutionsList, (struct Node *)r);
    added = 1;
}

/* InitCard(a0 = BoardInfo, a1 = tool types): the driver's own, then
   wbmode_add; d0 = the driver's result */
void wbmode_init(void);
__asm__("\t.text\n"
        "\t.even\n"
        "\t.globl\t_wbmode_init\n"
        "_wbmode_init:\n"
        "\tmove.l\ta0,-(sp)\n"
        "\tpea\t.Lback\n"
        "\tmove.l\t_wbmode_oldinit,-(sp)\n"
        "\trts\n"
        ".Lback:\n"
        "\tmove.l\t(sp)+,a0\n"
        "\tmovem.l\td0/a0,-(sp)\n"
        "\tmove.l\ta0,-(sp)\n"
        "\tjsr\t_wbmode_add\n"
        "\taddq.l\t#4,sp\n"
        "\tmovem.l\t(sp)+,d0/a0\n"
        "\trts\n");

/* the monitor of the card with the resolution added */
static const char *startcard(void)
{
    struct Library *card = OpenLibrary("uaegfx.card", 0);

    if (!card)
        return "no uaegfx.card (gfxcard_size, gfxcard_type)";
    wbmode_oldinit = SetFunction(card, INITCARD, (APTR)wbmode_init);
    SystemTags(MONITOR, TAG_END);
    SetFunction(card, INITCARD, wbmode_oldinit);
    CloseLibrary(card);
    return added ? NULL : MONITOR " did not start the card (already started?)";
}

/* the ScreenMode preferences (prefs/screenmode.h): IPrefs sees the new
   file and resets the Workbench */
static int writeprefs(UWORD depth)
{
    struct {
        ULONG form, size, pref, prhd, prhdsize;
        UWORD prefheader[3];
        ULONG scrm, scrmsize, reserved[4], id;
        UWORD width, height, depth, control;
    } __attribute__((packed)) p;
    BPTR f;
    int ok;

    memset(&p, 0, sizeof p);
    p.form = 0x464F524D;                /* FORM */
    p.size = sizeof p - 8;
    p.pref = 0x50524546;                /* PREF */
    p.prhd = 0x50524844;                /* PRHD */
    p.prhdsize = sizeof p.prefheader;
    p.scrm = 0x5343524D;                /* SCRM */
    p.scrmsize = 28;
    p.id = modeid;
    p.width = width;
    p.height = height;
    p.depth = depth;
    p.control = 1;                      /* SMF_AUTOSCROLL */
    f = Open(PREFS, MODE_NEWFILE);
    if (!f)
        return 0;
    ok = Write(f, &p, sizeof p) == sizeof p;
    Close(f);
    return ok;
}

/* has the Workbench the mode and the size? */
static int there(void)
{
    struct Screen *s = LockPubScreen("Workbench");
    int ok;

    if (!s)
        return 0;
    ok = s->Width == width && s->Height == height;
    /* a mode of the default monitor comes without the monitor's bits */
    if (ok)
        ok = ((GetVPModeID(&s->ViewPort) ^ modeid) & (modeid >> 28 ? ~0UL : 0xFFFF)) == 0;
    UnlockPubScreen(NULL, s);
    return ok;
}

int main(int argc, char **argv)
{
    static char cmd[512];
    const char *why = NULL;
    LONG rc;
    int i;

    if (argc == 2 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))) {
        Write(Output(), (APTR)usage, sizeof usage - 1);
        return 0;
    }
    if (argc < 6)
        return fail("WIDTH HEIGHT DEPTH ID COMMAND missing");
    width = (UWORD)atoi(argv[1]);
    height = (UWORD)atoi(argv[2]);
    modeid = strtoul(argv[4], NULL, 16);
    for (i = 5; i < argc; i++) {
        if (strlen(cmd) + strlen(argv[i]) + 2 >= sizeof cmd)
            return fail("COMMAND too long");
        if (i > 5)
            strcat(cmd, " ");
        strcat(cmd, argv[i]);
    }
    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 39);
    if (!IntuitionBase || !GfxBase)
        why = "needs Kickstart 3.0";
    else if (modeid >= 0x40000000)
        why = startcard();
    if (!why && !writeprefs((UWORD)atoi(argv[3])))
        why = "cannot write " PREFS;
    if (!why) {
        for (i = 0; i < 100 && !there(); i++)
            Delay(5);
        if (i == 100)
            why = "the Workbench did not change to the mode";
        else
            Delay(25);                  /* IPrefs is done with the screen */
    }
    if (GfxBase)
        CloseLibrary((struct Library *)GfxBase);
    if (IntuitionBase)
        CloseLibrary((struct Library *)IntuitionBase);
    if (why)
        return fail(why);
    rc = SystemTags(cmd, SYS_Input, Input(), SYS_Output, Output(), SYS_Asynch, FALSE,
                    NP_CloseInput, FALSE, NP_CloseOutput, FALSE, TAG_END);
    return rc < 0 ? 20 : rc;
}
