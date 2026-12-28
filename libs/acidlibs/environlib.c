/*
 * environlib - command library 193: facts about the environment, read
 * once at program start - WBWidth, WBHeight, WBDepth, WBViewMode,
 * Processor, cr_vbr, ExecVersion, WBExtViewMode.
 *
 * C translation of bblibsrc/environlib (binary checked: same as the
 * source).
 *   init (a6 = intuition base, !libs #intuitionlib,#la6):
 *     - ExecVersion = SysBase->LibNode.lib_Version
 *     - GetScreenData(scdata, 346, WBENCHSCREEN, 0): copy of the
 *       Workbench screen; width (+12), height (+14), depth of its bitmap
 *       (RastPort.BitMap at +88, Depth at +5), the long at +76 =
 *       ViewPort.Modes (WBViewMode, high word) and SpritePriority/
 *       ExtendedModes (WBExtViewMode, low word).  The result of
 *       GetScreenData is not checked.
 *       Fixed (#1419), from Kickstart 2.0 on: GetScreenData gives
 *       substitute values of a native mode for a Workbench that Kickstart
 *       1.x could not have (on a graphics card, in a mode of another
 *       monitor, larger than its display).  The values are read from the
 *       Workbench screen itself (LockPubScreen), the depth from
 *       Kickstart 3.0 on by GetBitMapAttr (BitMap.Depth is 8 for a true
 *       colour screen), and WBViewMode is a long, the display ID of the
 *       screen (GetVPModeID).
 *     - Processor = number of shifts until AttnFlags & 15 is 0
 *       (0 = 68000, 1 = 68010, 2 = 68020, 3 = 68030, 4 = 68040).
 *     - cr_vbr = the VBR (MOVEC in supervisor state, SuperState/
 *       UserState), from Processor >= 1 on (68010+); 0 on the 68000.
 *       Fixed (intended deviation, #42): the original reads it only for
 *       Processor >= 2, so a 68010, which has a VBR too, gets 0.
 * The functions only return the stored values.  The word functions load
 * the word into d0 with MOVE.w, the upper word of d0 stays as it was
 * (thunks with "move.w d0,2(sp)").
 */
#include "blitzlib.h"
#include "blitzexec.h"
#include <graphics/displayinfo.h>
#include <intuition/screens.h>

/* entry points (aliases / thunks, defined below) */
void environlib_codeinit(void), dowbwidth(void), dowbhite(void);
void dowbdepth(void), dowbviewmode(void), doprocessor(void), docr_vbr(void);
void doexecversion(void), doextwbviewmode(void);

BLITZ_ENTRY_DECL(init);

/* !libheader{#environlib,init,0,0,0} */
BLITZ_LIBHEADER(LIB_environlib, init, BL_NORET, 0, 0);

#define ENV_FUNC(type, code, name)                          \
    BLITZ_AFUNCTION(type);                                  \
    BLITZ_ARGS0();                                          \
    BLITZ_LIBS0();                                          \
    BLITZ_SUBS(code, 0, 0);                                 \
    BLITZ_NAME(name, "")

ENV_FUNC(BL_LONG, dowbwidth, "WBWidth");
ENV_FUNC(BL_LONG, dowbhite, "WBHeight");
ENV_FUNC(BL_WORD, dowbdepth, "WBDepth");
ENV_FUNC(BL_LONG, dowbviewmode, "WBViewMode");   /* fixed, #1419: a word in the original */
ENV_FUNC(BL_WORD, doprocessor, "Processor");
ENV_FUNC(BL_LONG, docr_vbr, "cr_vbr");
ENV_FUNC(BL_WORD, doexecversion, "ExecVersion");
ENV_FUNC(BL_WORD, doextwbviewmode, "WBExtViewMode");

BLITZ_NULLSUB_AT(init, environlib_codeinit, 0, 0, LIB_intuitionlib, BL_LA6);

BLITZ_LIBFIN();

#define SCDATA_SIZE 346                                 /* new screen size */
#define GetScreenData (-426)                            /* intuition */
#define LockPubScreen (-510)                            /* intuition V36 */
#define UnlockPubScreen (-516)                          /* intuition V36 */
#define GetVPModeID (-792)                              /* graphics V36 */
#define GetBitMapAttr (-960)                            /* graphics V39 */

/* scdata: GetScreenData's copy of the Workbench screen */
static struct Screen scdata;
static_assert(sizeof scdata == SCDATA_SIZE);
static ULONG wbwidth_, wbhite_, wbview_, vbr_;
static UWORD wbdepth_, wbext_, cpu_, execver_;

/* MOVEC VBR,D2 (Dc $4e7a,$2801) - only in supervisor state; there is no
   C for a control register */
static ULONG getvbr(void)
{
    register ULONG v __asm("d2");
    __asm__ volatile(".word 0x4e7a,0x2801" : "=d"(v));   /* 68000 assembler */
    return v;
}

/* the values of a screen: GetScreenData's copy or the Workbench itself */
static void screenvalues(const struct Screen *s)
{
    wbwidth_ = (UWORD)s->Width;
    wbhite_ = (UWORD)s->Height;
    wbdepth_ = s->RastPort.BitMap->Depth;
    wbview_ = s->ViewPort.Modes;
    /* the word behind Modes: SpritePriority and ExtendedModes */
    wbext_ = (&s->ViewPort.Modes)[1];
}

/* Fixed (#1419): the values of the Workbench screen itself, Kickstart 2.0
   on; without a lock those of GetScreenData stay */
static void workbench(const struct Library *intuition)
{
    struct Library *gfx;
    struct bl_regs r;
    struct Screen *wb;
    ULONG id;

    if (intuition->lib_Version < 36)
        return;
    r = (struct bl_regs){ .a0 = (ULONG)"Workbench" };
    wb = (struct Screen *)BLITZ_SYSJSR(intuition, LockPubScreen, r);
    if (!wb)
        return;
    screenvalues(wb);
    gfx = OpenLibrary((STRPTR)"graphics.library", 36);
    if (gfx) {
        r = (struct bl_regs){ .a0 = (ULONG)&wb->ViewPort };
        id = BLITZ_SYSJSR(gfx, GetVPModeID, r);
        if (id != (ULONG)INVALID_ID)
            wbview_ = id;
        if (gfx->lib_Version >= 39) {
            r = (struct bl_regs){ .a0 = (ULONG)wb->RastPort.BitMap, .d1 = BMA_DEPTH };
            wbdepth_ = BLITZ_SYSJSR(gfx, GetBitMapAttr, r);
        }
        CloseLibrary(gfx);
    }
    r = (struct bl_regs){ .a0 = 0, .a1 = (ULONG)wb };
    BLITZ_SYSJSR(intuition, UnlockPubScreen, r);
}

static void BLITZ_ROUTINE codeinit_c(const void *intuition BL_REG(a6))
{
    struct bl_regs r;
    UWORD flags;
    UWORD cpu = 0;

    execver_ = SysBase->LibNode.lib_Version;            /* MOVE 20(a0),execver_ */
    r = (struct bl_regs){ .d0 = SCDATA_SIZE, .d1 = 1 /* WBENCHSCREEN */,
                          .a0 = (ULONG)&scdata, .a1 = 0 };
    BLITZ_SYSJSR(intuition, GetScreenData, r);
    screenvalues(&scdata);
    workbench(intuition);

    flags = SysBase->AttnFlags & 15;                    /* AND #15,d0 */
    while (flags) {                                     /* 'loop */
        cpu++;
        flags >>= 1;
    }
    cpu_ = cpu;

    {
        ULONG vbr = 0;                                  /* MOVEQ #0,d2 */
        /* fixed (#42): from the 68010 on; the original's CMP #2,d1:BCS
           'skip leaves a 68010 (cpu == 1) at 0 */
        if (cpu >= 1) {
            APTR ssp = SuperState();                    /* supervisor state! */
            vbr = getvbr();
            UserState(ssp);
        }
        vbr_ = vbr;
    }
}
BLITZ_THUNK(environlib_codeinit, codeinit_c, "a0-a1");

/**
 * @brief WBWidth: the width of the Workbench screen.
 *
 * The value read at program start, the width of the screen itself, which
 * may be larger than its display.  Fixed (#1419): the original returns
 * substitute values (640 x 512) for a Workbench on a graphics card, in a
 * mode of another monitor or larger than its display.
 *
 * @return d0: the width (long)
 */
static ULONG BLITZ_ROUTINE wbwidth_c(void) { return wbwidth_; }

/**
 * @brief WBHeight: the height of the Workbench screen.
 *
 * The value read at program start, see WBWidth (fixed, #1419).
 *
 * @return d0: the height (long)
 */
static ULONG BLITZ_ROUTINE wbhite_c(void) { return wbhite_; }

/**
 * @brief cr_vbr: the vector base register.
 *
 * Read at program start in supervisor state, on a 68010 or higher; 0 on
 * the 68000.  Fixed (#42): the original reads it only from the 68020 on
 * (0 on a 68010).
 *
 * @return d0: the VBR (long)
 */
static ULONG BLITZ_ROUTINE cr_vbr_c(void) { return vbr_; }

/**
 * @brief WBDepth: the depth of the Workbench screen's bitmap.
 *
 * The value read at program start.  On a graphics card it is the real
 * depth, 15 to 32 for a high or true colour Workbench (from Kickstart 3.0
 * on; fixed, #1419: the original returns at most 8).  Such a number is no
 * depth for a BitMap, which has at most 8 bitplanes, nor for a palette of
 * 2^WBDepth colours; a program limits it:
 * `d.w=WBDepth : If d>8 Then d=8`.
 *
 * @return d0: the depth (zero-extended)
 */
static ULONG BLITZ_ROUTINE wbdepth_c(void) { return wbdepth_; }

/**
 * @brief WBViewMode: the display mode of the Workbench screen, a long.
 *
 * Read at program start: from Kickstart 2.0 on the display ID of the
 * screen (graphics GetVPModeID), e.g. $8000 for a PAL or NTSC high
 * resolution Workbench on its default monitor, $29004 for PAL high
 * resolution laced with the PAL monitor, $50971302 on a graphics card.
 * It is the value the long form of Screen takes as its view mode.  On
 * Kickstart 1.3, which has no display IDs, and for a screen without one
 * it is ViewPort.Modes, the upper word 0 (the word of the original is
 * negative as a long: $FFFFC000).
 *
 * Fixed (#1419), an incompatible change: the original returns the word
 * ViewPort.Modes, which is not the mode (the same Workbench gives $C000)
 * and a substitute on a graphics card.  A program keeps the value in a
 * long (`v.l=WBViewMode`): a word variable gets the low word only, which
 * loses the monitor or the card, and with overflow checking on the
 * assignment is an overflow error from $8000 on.  A program that tests
 * bits of ViewPort.Modes reads them from the screen instead.
 *
 * @return d0: the display ID (long)
 */
static ULONG BLITZ_ROUTINE wbviewmode_c(void) { return wbview_; }

/**
 * @brief WBExtViewMode: the word behind ViewPort.Modes of the Workbench
 * screen.
 *
 * Read at program start: ViewPort.SpritePriority and ExtendedModes.
 *
 * @return d0.w: the word (the upper word of d0 is undefined)
 */
static ULONG BLITZ_ROUTINE extwbviewmode_c(void) { return wbext_; }

/**
 * @brief Processor: the CPU, from exec's AttnFlags.
 *
 * The number of shifts until AttnFlags & 15 is 0: 0 = 68000, 1 = 68010,
 * 2 = 68020, 3 = 68030, 4 = 68040.
 *
 * @return d0.w: the number (the upper word of d0 is undefined)
 */
static ULONG BLITZ_ROUTINE processor_c(void) { return cpu_; }

/**
 * @brief ExecVersion: exec.library's version (SysBase->LibNode.lib_Version).
 *
 * @return d0: the version, a zero-extended long (ElmoreSysLib's checkrom
 *         and ElmoreLib compare it as a long, CMP.l #36,d0)
 */
static ULONG BLITZ_ROUTINE execversion_c(void) { return execver_; }

/* The entries are the C functions (the register rule,
   docs/libs/deviations.md "Register preservation"): MOVE.l x,d0 or
   MOVEQ #0,d0:MOVE.w x,d0, nothing else.  WBWidth, WBHeight and WBDepth
   keep a0 and a1, which the CD program WBDEMO.BB2 holds across them
   (inline assembler); ExecVersion returns a zero-extended long (checked
   in the disassembly; KEEPS in libs/tests/systest_cmdlibs.c). */
BLITZ_ALIAS(dowbwidth, wbwidth_c);
BLITZ_ALIAS(dowbhite, wbhite_c);
BLITZ_ALIAS(docr_vbr, cr_vbr_c);
BLITZ_ALIAS(dowbdepth, wbdepth_c);
BLITZ_ALIAS(dowbviewmode, wbviewmode_c);
BLITZ_ALIAS(doextwbviewmode, extwbviewmode_c);
BLITZ_ALIAS(doprocessor, processor_c);
BLITZ_ALIAS(doexecversion, execversion_c);
