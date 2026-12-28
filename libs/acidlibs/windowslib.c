/*
 * windowslib - command library 138: Intuition windows, their events and
 * text in/output - Window, WaitEvent, Event, GadgetHit, EventWindow,
 * DefaultIDCMP, MenuHit, ItemHit, SubHit, WindowFont, WPlot, WBox,
 * WCircle, WEllipse, WCls, WLocate, WindowInput, WindowOutput, Qualifier,
 * RawKey, Cursor, Editat, EditFrom, EditExit, WScroll, WMouseX, WMouseY,
 * WColour, WJam, WLine, Activate, WindowX, WindowY, MButtons, Menus,
 * WCursX, WCursY, WPointer, MenusOn, MenusOff, WMove, WSize, WindowWidth,
 * WindowHeight, InnerWidth, InnerHeight, InnerCls, WTopOff, WLeftOff,
 * SizeLimits, EMouseX, EMouseY, AddIDCMP, SubIDCMP, FlushEvents,
 * CatchDosErrs, RastPort, SetEventFilter, WTitle, CloseWindow,
 * WPrintScroll, WBlit, BitMaptoWindow, EventCode, EventQualifier,
 * PositionSuperBitMap, GetSuperBitMap, PutSuperBitMap, WindowTags.
 *
 * C translation of bblibsrc/windowslib ("RESURRECTED WINDOWS LIBRARY",
 * BUM6; binary checked: same as the source).  An object library
 * (!libfin{_toke,...,5,5}): the Blitz object "Window" (the name of the
 * first token), objects of 2^5 = 32 bytes:
 *   +0 struct Window *, +4.w/+6.w text cursor x/y, +8 pointer data,
 *   +12 its size, +16.w/+18.w super bitmap position; here also +20/+24
 *   the title copies (not in the original, fixed #318).
 * _use = WindowInput + WindowOutput, _free = CloseWindow.  Many entries
 * are Amiga mode only (code address + 1 in !subs).
 *
 *   init (a0 = graphics, a1 = intuition): one message port for all
 *         windows (myport, signal of the program's task), the event
 *         list, defaults; the init value (#long) is the port's address.
 *   finit: FreeSignal, pr_WindowPtr back.
 *   Every window gets myport as UserPort before ModifyIDCMP(idcmp).
 *   Events: updateevents moves all messages from the port to an own
 *         list of 24 byte nodes {next, class, code.w, qualifier.w,
 *         iaddress, mousex.w, mousey.w, window} (memlib globalloc) and
 *         replies them at once; MENUVERIFY gets MENUCANCEL, key-up
 *         RAWKEYs are dropped; SetEventFilter's routines run before (d0 =
 *         message, 0 back = drop) and after (d0 = message or 0).
 *   Event/WaitEvent take the first node: gadget up/down (gadgetslib's
 *         button groups and cycle texts, UserData "bL"), menu numbers,
 *         a key (converted with rawkeylib, then "outstanding" for
 *         Inkey$), mouse buttons (outstanding for MButtons).
 *   WindowInput/WindowOutput hand inputoutputlib handlers (ALibJsr
 *         #inputoutputlib LSL 7+3/+4) with BRA entries in front:
 *         input -4 = line editor (inputstr), 0 = one key (windowinp);
 *         output -8 = 0-terminated string, -4 = string with length,
 *         0 = one character (windowprint).
 *
 * Kept from the original, not bugs:
 *   - Not a bug (same result: IDCMP classes are single bits): class
 *     comparisons in Event are word compares.
 *   - Not a bug (those words are cleared or reset before use): CLR.l
 *     outmouse/MOVE.l #-1,eventgnum/... write the following word as well
 *     (the variables are kept in the original order).
 * Fixed (intended deviation, #316): WindowTags without tags wrote no
 *   TAG_DONE and so took over the user tags of the last WindowTags; here
 *   it ends the user tags with TAG_DONE.
 * Fixed (intended deviation, #319): Window with flag $80 (super bitmap)
 *   took the bitmap of the last Window with BitMap# (kept in bmapbase),
 *   also in the forms without BitMap#; here only the form with BitMap#
 *   gives a bitmap, the others none.
 * Fixed (intended deviation, #321): calcwidth (the line editor, Edit$
 *   in a window) tested the index into the tables of a proportional font
 *   with SUB.b/BMI: characters from lo+128 on (the Latin-1 characters of
 *   a font from 32) got tf_XSize instead of their width.  Here the test
 *   is unsigned (lo..hi).
 * Fixed (intended deviation, #313): Qualifier, a #long function, set
 *   only the low word of d0 (the upper word was what d0 held before);
 *   here the whole long.
 * Fixed (intended deviation, #311): a gadget down of a string gadget
 *   gives an artificial "gadget up" ($40) on the next Event (kludgegnum)
 *   unless that is the real one (on purpose, kept); when another message
 *   came in between, the real gadget up came later as a second report.
 *   Here the real gadget up of that gadget after an artificial one is
 *   taken without a report (Event 0), until the next gadget down.
 * Fixed (intended deviation, #312): MENUPICK appends one more MENUPICK
 *   node for the item's NextSelect (if not $FFFF); the original left its
 *   qualifier and iaddress unset (memlib memory, not cleared), here they
 *   are those of the picked event.
 * Fixed (intended deviation, #961): WindowTags ...,Tag,Data... copies
 *   its pairs without a limit into the 16 user tags, then TAG_DONE: 16
 *   pairs or more write behind them.  An invalid argument: the command
 *   is unchanged, the error check (wtagschk, debugger only) stops more
 *   than 15 pairs with "Too Many Tags"; the original had no check.
 * Fixed (intended deviation, #317): WindowTags ...,&TagList copied the
 *   program's list without a limit into usertags (32 longs = 16 pairs),
 *   a longer list overwrote bmapbase and the code behind it.  Here at
 *   most 15 pairs are copied; if the list goes on, the 16th entry is
 *   TAG_MORE to the rest of it (AmiBlitz3 links the whole list with
 *   TAG_MORE; copying the short lists keeps them as before, also for
 *   #316).
 * Fixed (intended deviation, #310): Menus/MenusOn/MenusOff stepped
 *   through the window objects with 16 bytes (the objects were 16 bytes
 *   once: "was 4 (16)"), i.e. object 0, the second half of object 0,
 *   object 1 ... and only `maximum` slots: half of the windows were not
 *   reached.  Here they step with the object size, 32 bytes.
 * Fixed (intended deviation, #314): WCls filled the window from y = 1,
 *   the top pixel line stayed; here from y = 0.
 * Fixed (intended deviation, #315): WScroll/WPrintScroll called
 *   ScrollRaster through setpen2 with the colour 0 and so set the
 *   window's A pen to 0; here only the B pen (which ScrollRaster fills
 *   with) and the draw mode are set, the A pen stays.
 * Fixed (intended deviation, #318): Window, WindowTags and WTitle copy
 *   the titles (maxslib allocst) and never freed the copies in the
 *   original.  Here the object keeps its copies (+20 window title, +24
 *   screen title of WTitle): WTitle frees the old ones after
 *   SetWindowTitles, CloseWindow (and a failed open) frees them.
 *   AmiBlitz3 only frees the old window title in WTitle (read back from
 *   the Window).
 * Fixed (intended deviation, #320): WMove/WSize waited in a loop until
 *   the window had exactly the new position/size, without an end if
 *   Intuition limits the values (size limits, screen edge; the checks
 *   caught only the screen edge).  Here the wait also ends once Intuition
 *   has changed the window at all, and after 50 frames (WaitTOF) without
 *   a change.  AmiBlitz3 drops the wait; it is kept here, so WindowX etc.
 *   still give the new values right after WMove/WSize.  A size beyond the
 *   window's size limits is a programming error: with runtime error
 *   checking wsizechk also refuses it ("Can't Size Window") for a window
 *   with a sizing gadget, the only windows Intuition limits.
 * Fixed (intended deviation, #322): CloseWindow replied every message of
 *   the shared port and dropped the whole event list in the original: the
 *   events of the other windows were lost too.  Here only the messages
 *   and events of the closed window go (as AmiBlitz3's windowslib does).
 * Fixed (intended deviation, #1383): Window opened every window with
 *   OpenWindow, without WA_NewLookMenus: on Kickstart 3.x the menus had
 *   the old look, whose check mark and Amiga-key images keep their own
 *   pens (a black box with a grey check on the Workbench's white panel).
 *   On V39 and later a window whose pens are the screen's bar pens opens
 *   with OpenWindowTagList and WA_NewLookMenus (barpens; the user's
 *   variant C); other pens and Kickstart 1.x/2.x keep the old look.
 * Extension (#1389): the pens -1,-1 fit the Workbench on every
 *   Kickstart.  Window with Dpen and Bpen -1 (and WindowTags whose tags
 *   give no other WA_DetailPen/WA_BlockPen) take on intuition V39 and
 *   later the screen's bar pens, and with them new-look menus (#1383);
 *   below V39 the pens stay -1 and Intuition takes the screen's
 *   DetailPen/BlockPen (Kickstart 1.3: blue on white, 2.x: light on
 *   black, the Workbench's own menu look).  The original passes -1 to
 *   Intuition on every Kickstart: on 2.0 and later old-look menus in the
 *   pens 0,1 (a black bar).  menuslib's SetMenu gives the item texts the
 *   window's DetailPen where its default pen 1 would be the BlockPen.
 * Fixed (intended deviation, #1381): a click on a cycling text gadget
 *   (gadgetslib) drew the next part over the old one: a shorter part left
 *   the tail of a longer one ("Organgle").  The text area is cleared
 *   before the redraw (cyclegadget.h).
 * DIFF:
 *   - err6/err7 (invalid input/output window) are jumps from the normal
 *     code into the error check area in the original (cut away without
 *     the debugger); here they are raised from the normal code.
 *   - The original changes a3 (WBlit, inputstr), d7 (several), a4
 *     (Window), the C version does not; WindowTags with tag pairs does
 *     not write the title length back onto the argument stack, and
 *     WindowTags with &TagList does not park it behind the TAG_DONE pair
 *     in the caller's memory (the original overwrites the 4 bytes after
 *     the list, observable with an array: K).
 *   - Upper words of coordinates passed to graphics/intuition: the
 *     values are the same words; where the original leaves an unknown
 *     upper word (zcursor), the word is sign extended.
 */
#include "blitzlib.h"
#include "blitzobj.h"
#include "blitzexec.h"
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/rastport.h>
#include <graphics/text.h>
#include <graphics/gfx.h>
#include <stddef.h>
#include <dos/dosextens.h>
#define __NOLIBBASE__
#define INTUITION_BASE_NAME intbase
#define GRAPHICS_BASE_NAME gfxbase
#define LAYERS_BASE_NAME layersbase
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/layers.h>
#undef __NOLIBBASE__
#include "cyclegadget.h"

/* maxslib: string copies in global memory */
/* rawkeylib: d0 = code, d1 = qualifier -> d0 = character (0 = none) */

/* a window object, 2^5 bytes */
struct bwin {
    struct Window *win;         /* +0 */
    WORD cx, cy;                /* +4/+6 text cursor */
    UWORD *ptrdata;             /* +8 pointer data */
    ULONG ptrsize;              /* +12 */
    WORD sbx, sby;              /* +16/+18 super bitmap position */
    UBYTE *title;               /* +20 our copy of the window title (#318) */
    UBYTE *stitle;              /* +24 our copy of WTitle's screen title */
} BL_PACKED;
static_assert(sizeof(struct bwin) <= 1 << 5);

/* the window number and the cursor origin in the Window's UserData (the
   long at +120 is used as these four bytes) */
struct wuserdata {
    UWORD num;                  /* +120 the window number */
    BYTE orgx, orgy;            /* +122/+123 the cursor origin */
} BL_PACKED;
static_assert(offsetof(struct Window, UserData) == 120);
static_assert(sizeof(struct wuserdata) == sizeof(APTR));
#define WUD(w) ((struct wuserdata *)&((struct Window *)(w))->UserData)

/* an event node (24 bytes) */
struct evnode {
    struct evnode *next;        /* 00 */
    ULONG class;                /* 04 */
    UWORD code;                 /* 08 */
    UWORD qual;                 /* 10 */
    APTR iaddr;                 /* 12 */
    WORD mx, my;                /* 16/18 */
    struct Window *win;         /* 20 */
};
static_assert(sizeof(struct evnode) == 24);

/* the shape and the IntuiFont (intuifontlib, +8 the opened font) objects:
   struct bb_shape, struct bb_intuifont (blitzobj.h) */

/* entry points (aliases / thunks / C / asm, defined below) */
void dogadgethit(void), doeventwindow(void), dowindowidcmp(void);
void domenuhit(void), doitemhit(void), dosubhit(void), dowlocate(void);
void doinwindow(void), dooutwindow(void), doqual(void), dorawkey(void);
void docursor(void), doeditat(void), doeditfrom(void), doeditfrom2(void);
void doeditexit(void), dowmousex(void), dowmousey(void), dosetpens(void);
void dosetpens2(void), dosetjam(void), dowindowx(void), dowindowy(void);
void dowcursx(void), dowcursy(void), dowindowwidth(void), dowindowheight(void);
void dogzzwidth(void), dogzzheight(void), dowtopoff(void), dowleftoff(void);
void doslimits(void), doslimits2(void), doemousex(void), doemousey(void);
void doaddidcmp(void), dosubidcmp(void), doflushevents(void);
void docatchdoserrs(void), dowrport(void), dosetevfilter(void);
void doeventcode(void), doeventqualifier(void), dousewindow(void);
void idcmpchk(void), wfontchk(void), windowslib_wchk(void), wlinechk(void);
void wpointerchk(void), wmovechk(void), wsizechk(void), wblitchk(void);
void wbtowchk(void), wtagschk(void);
void BLITZ_ROUTINE doactivate(struct bwin *w BL_REG(a1),
                              struct Library *intbase BL_REG(a6));
ULONG BLITZ_ROUTINE doevent(void);
ULONG BLITZ_ROUTINE dowaitevent(void);
ULONG BLITZ_ROUTINE buttons(void);
void BLITZ_ROUTINE dowplot(WORD x BL_REG(d0), WORD y BL_REG(d1), UWORD c BL_REG(d2),
                           struct bwin *w BL_REG(a1),
                           struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dowbox(ULONG x0 BL_REG(d0), ULONG y0 BL_REG(d1),
                          ULONG x1 BL_REG(d2), ULONG y1 BL_REG(d3), UWORD c BL_REG(d4),
                          struct bwin *w BL_REG(a1),
                          struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dowcls(struct bwin *w BL_REG(a1),
                          struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dowcls2(UWORD c BL_REG(d0), struct bwin *w BL_REG(a1),
                           struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE doinnercls(struct bwin *w BL_REG(a1),
                              struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE doinnercls2(UWORD c BL_REG(d0), struct bwin *w BL_REG(a1),
                               struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dowellipse(WORD x BL_REG(d0), WORD y BL_REG(d1),
                              ULONG rx BL_REG(d2), ULONG ry BL_REG(d3),
                              UWORD c BL_REG(d4), struct bwin *w BL_REG(a1),
                              struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dowcircle(WORD x BL_REG(d0), WORD y BL_REG(d1), ULONG r BL_REG(d2),
                             UWORD c BL_REG(d3), struct bwin *w BL_REG(a1),
                             struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dowscroll(ULONG x0 BL_REG(d0), ULONG y0 BL_REG(d1),
                             ULONG x1 BL_REG(d2), ULONG y1 BL_REG(d3),
                             WORD dx BL_REG(d4), WORD dy BL_REG(d5),
                             struct bwin *w BL_REG(a1),
                             struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dowprintscroll(struct bwin *w BL_REG(a1),
                                  struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dowline(UWORD c BL_REG(d0), UWORD n BL_REG(d7),
                           UBYTE *args BL_REG(a2), struct bwin *w BL_REG(a1),
                           struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE doflushevents2(ULONG class BL_REG(d0));
void BLITZ_ROUTINE dowtitle(const UBYTE *wt BL_REG(d0), const UBYTE *st BL_REG(d1),
                            const ULONG *lens BL_REG(a2), struct bwin *w BL_REG(a1),
                            struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE dowmove(ULONG x BL_REG(d0), ULONG y BL_REG(d1),
                           struct bwin *w BL_REG(a0),
                           struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE dowsize(ULONG x BL_REG(d0), ULONG y BL_REG(d1),
                           struct bwin *w BL_REG(a0),
                           struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE domenuson(UBYTE *objs BL_REG(a2), UWORD max BL_REG(d2),
                             struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE domenusoff(UBYTE *objs BL_REG(a2), UWORD max BL_REG(d2),
                              struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE domenusok(UWORD on BL_REG(d0), UBYTE *objs BL_REG(a2),
                             UWORD max BL_REG(d2), struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE dowpointer(const struct bb_shape *shape BL_REG(a2), ULONG xoff_reg BL_REG(d2),
                              ULONG yoff_reg BL_REG(d3), struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE dowfont(const struct bb_intuifont *font BL_REG(a0),
                           struct bwin *w BL_REG(a1),
                           struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dowfont2(ULONG style BL_REG(d1), const struct bb_intuifont *font BL_REG(a0),
                            struct bwin *w BL_REG(a1),
                            struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dobtow1(struct bwin *w BL_REG(a0), struct BitMap *bm BL_REG(a1),
                           struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dobtow2(ULONG sx_reg BL_REG(d0), ULONG sy_reg BL_REG(d1),
                           ULONG sx BL_REG(d2), ULONG sy BL_REG(d3),
                           ULONG dx BL_REG(d4), ULONG dy BL_REG(d5),
                           const UWORD *args BL_REG(a2), struct bwin *w BL_REG(a0),
                           struct BitMap *bm BL_REG(a1),
                           struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE dowblit(ULONG xpos BL_REG(d1), ULONG ypos BL_REG(d2),
                           ULONG y_reg BL_REG(d3), struct bwin *w BL_REG(a0),
                           const struct bb_shape *shape BL_REG(a2),
                           struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE _showsuper(WORD x BL_REG(d0), WORD y BL_REG(d1),
                              struct bwin *w BL_REG(a1),
                              struct Library *layersbase BL_REG(a6));
void BLITZ_ROUTINE _windowtobitmap(struct bwin *w BL_REG(a0),
                                   struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE _bitmaptowindow(struct bwin *w BL_REG(a0),
                                   struct Library *gfxbase BL_REG(a6));
void BLITZ_ROUTINE freewindow(struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE dowindow(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                            const UBYTE *title BL_REG(d2), UBYTE dpen BL_REG(d3),
                            UBYTE bpen BL_REG(d4), ULONG *glist BL_REG(a0),
                            struct Screen **scr BL_REG(a1), WORD usedoff BL_REG(d6),
                            const ULONG *lens BL_REG(a2),
                            struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE dowindow2(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                             const UBYTE *title BL_REG(d2), UBYTE dpen BL_REG(d3),
                             UBYTE bpen BL_REG(d4), struct Screen **scr BL_REG(a1),
                             WORD usedoff BL_REG(d6), const ULONG *lens BL_REG(a2),
                             struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE dowindow3(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                             const UBYTE *title BL_REG(d2), ULONG *glist BL_REG(a0),
                             struct Screen **scr BL_REG(a1), WORD usedoff BL_REG(d6),
                             const ULONG *lens BL_REG(a2),
                             struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE dowindowtags1(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                                 const UBYTE *title BL_REG(d2),
                                 struct Screen **scr BL_REG(a1),
                                 WORD usedoff BL_REG(d6), const ULONG *lens BL_REG(a2),
                                 struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE dowindowtags2(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                                 const UBYTE *title BL_REG(d2), UWORD n BL_REG(d7),
                                 struct Screen **scr BL_REG(a1),
                                 WORD usedoff BL_REG(d6), const ULONG *lens BL_REG(a2),
                                 struct Library *intbase BL_REG(a6));
void BLITZ_ROUTINE dowindowtags3(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                                 const UBYTE *title BL_REG(d2),
                                 const ULONG *tl BL_REG(d3),
                                 struct Screen **scr BL_REG(a1),
                                 WORD usedoff BL_REG(d6), const ULONG *lens BL_REG(a2),
                                 struct Library *intbase BL_REG(a6));
static ULONG BLITZ_ROUTINE codeinit(struct Library *gfx BL_REG(a0),
                                    struct Library *intb BL_REG(a1));
static void BLITZ_ROUTINE codefinit(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !libheader{#windowslib,init,#long,finit,errors} - returns the port */
BLITZ_LIBHEADER(LIB_windowslib, init, BL_LONG, finit, BLITZ_ERROR_AREA);

#define W42 (BL_PUSH | BL_WORD)

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, W42, W42, W42, W42, BL_LONG, BL_STRING, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_IA3|BL_PD0, LIB_screenslib, BL_UA1, LIB_windowslib, BL_LD6|BL_USEDOFF,
           LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(dowindow2), 0, 0);
BLITZ_ARGS(BL_WORD, W42, W42, W42, W42, BL_LONG, BL_STRING, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_IA3|BL_PD0, LIB_screenslib, BL_UA1, LIB_gadgetslib, BL_IA0|BL_PD5,
           LIB_windowslib, BL_LD6|BL_USEDOFF, LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(dowindow), 0, 0);
BLITZ_ARGS(BL_WORD, W42, W42, W42, W42, BL_LONG, BL_STRING, W42, W42, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_IA3|BL_PD0, LIB_screenslib, BL_UA1, LIB_gadgetslib, BL_IA0|BL_PD3,
           LIB_windowslib, BL_LD6|BL_USEDOFF, LIB_intuitionlib, BL_LA6,
           LIB_bitmaplib, 0x1484);      /* a4 = bitmap of d4: the original's $1484 */
BLITZ_SUBS(BLITZ_AMIGAONLY(dowindow3), 0, 0);
BLITZ_NAME_AT(_toke, "Window",
    "Window#,X,Y,Width,Height,Flags,Title$,Dpen,Bpen[,GadgetList#[,BitMap#]]");

/* Dc 3 LSL 8+3,0,0: statement OR function (#long) */
BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(dowaitevent), 0, 0);
BLITZ_NAME("WaitEvent", "");

#define SIMPLE_FN(type, code, name)                     \
    BLITZ_AFUNCTION(type);                              \
    BLITZ_ARGS0();                                      \
    BLITZ_LIBS0();                                      \
    BLITZ_SUBS(code, 0, 0);                             \
    BLITZ_NAME(name, "")

SIMPLE_FN(BL_LONG, BLITZ_AMIGAONLY(doevent), "Event");
SIMPLE_FN(BL_WORD, dogadgethit, "GadgetHit");
SIMPLE_FN(BL_WORD, doeventwindow, "EventWindow");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(dowindowidcmp, idcmpchk, 0);
BLITZ_NAME("DefaultIDCMP", "IDCMP_Flags");

SIMPLE_FN(BL_WORD, domenuhit, "MenuHit");
SIMPLE_FN(BL_WORD, doitemhit, "ItemHit");
SIMPLE_FN(BL_WORD, dosubhit, "SubHit");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_UA1, LIB_intuifontlib, BL_IA0|BL_PD0, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(dowfont), wfontchk, 0);
BLITZ_ARGS(BL_WORD, BL_LONG);
BLITZ_LIBS(LIB_windowslib, BL_UA1, LIB_intuifontlib, BL_IA0|BL_PD0, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(dowfont2), wfontchk, 0);
BLITZ_NAME("WindowFont", "IntuiFont# [,SoftStyle]");

#define GFX_STMT(code, chk, name, help, ...)                     \
    BLITZ_ASTATEMENT();                                          \
    BLITZ_ARGS(__VA_ARGS__);                                     \
    BLITZ_LIBS(LIB_windowslib, BL_UA1, LIB_graphicslib, BL_LA6); \
    BLITZ_SUBS(BLITZ_AMIGAONLY(code), chk, 0);                   \
    BLITZ_NAME(name, help)

GFX_STMT(dowplot, windowslib_wchk, "WPlot", "X,Y,Colour", BL_WORD, BL_WORD, BL_WORD);
GFX_STMT(dowbox, windowslib_wchk, "WBox", "X1,Y1,X2,Y2,Colour", BL_WORD, BL_WORD, BL_WORD, BL_WORD,
         BL_WORD);
GFX_STMT(dowcircle, windowslib_wchk, "WCircle", "X,Y,Radius,Colour", BL_WORD, BL_WORD, BL_WORD, BL_WORD);
GFX_STMT(dowellipse, windowslib_wchk, "WEllipse", "X,Y,X Radius,Y Radius,Colour", BL_WORD, BL_WORD,
         BL_WORD, BL_WORD, BL_WORD);

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS(LIB_windowslib, BL_UA1, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(dowcls), windowslib_wchk, 0);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_UA1, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(dowcls2), windowslib_wchk, 0);
BLITZ_NAME("WCls", "[Colour]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_UA1);
BLITZ_SUBS(dowlocate, windowslib_wchk, 0);
BLITZ_NAME("WLocate", "Cursor x,Cursor y");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_IA3|BL_PD0);
BLITZ_SUBS(doinwindow, 0, 0);
BLITZ_NAME("WindowInput", "Window#");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_IA3|BL_PD0);
BLITZ_SUBS(dooutwindow, 0, 0);
BLITZ_NAME("WindowOutput", "Window#");

SIMPLE_FN(BL_LONG, doqual, "Qualifier");
SIMPLE_FN(BL_WORD, dorawkey, "RawKey");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(docursor, 0, 0);
BLITZ_NAME("Cursor", "Thickness : <0 - block, >=0 - underline thickness");

SIMPLE_FN(BL_WORD, doeditat, "Editat");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(doeditfrom, 0, 0);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(doeditfrom2, 0, 0);
BLITZ_NAME("EditFrom", "[Characterpos]");

SIMPLE_FN(BL_WORD, doeditexit, "EditExit");

GFX_STMT(dowscroll, windowslib_wchk, "WScroll", "X1,Y1,X2,Y2,Delta X,Delta Y", BL_WORD, BL_WORD, BL_WORD,
         BL_WORD, BL_WORD, BL_WORD);

#define USED_FN(code, name)                             \
    BLITZ_AFUNCTION(BL_WORD);                           \
    BLITZ_ARGS0();                                      \
    BLITZ_LIBS(LIB_windowslib, BL_UA1);                 \
    BLITZ_SUBS(code, windowslib_wchk, 0);               \
    BLITZ_NAME(name, "")

USED_FN(dowmousex, "WMouseX");
USED_FN(dowmousey, "WMouseY");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(dosetpens, 0, 0);
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(dosetpens2, 0, 0);
BLITZ_NAME("WColour", "Foreground Colour[,Background Colour]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(dosetjam, 0, 0);
BLITZ_NAME("WJam", "Jammode");

BLITZ_ASTATEMENT();
BLITZ_REPARGS(0, 2, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_UA1, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(dowline), wlinechk, 0);
BLITZ_NAME("WLine", "X1,Y1,X2,Y3[,Xn,Yn...],Colour");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_IA1|BL_PD0, LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(doactivate), windowslib_wchk, 0);
BLITZ_NAME("Activate", "Window#");

USED_FN(dowindowx, "WindowX");
USED_FN(dowindowy, "WindowY");

SIMPLE_FN(BL_WORD, BLITZ_AMIGAONLY(buttons), "MButtons");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_BA2, LIB_windowslib, BL_MD2, LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(domenusok), 0, 0);
BLITZ_NAME("Menus", "On|Off");

USED_FN(dowcursx, "WCursX");
USED_FN(dowcursy, "WCursY");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(LIB_shapeslib, BL_IA2|BL_PD0, LIB_windowslib, BL_UA3, LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(dowpointer), wpointerchk, 0);
BLITZ_NAME("WPointer", "Shape#");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS(LIB_windowslib, BL_BA2, LIB_windowslib, BL_MD2, LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(domenuson), 0, 0);
BLITZ_NAME("MenusOn", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS(LIB_windowslib, BL_BA2, LIB_windowslib, BL_MD2, LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(domenusoff), 0, 0);
BLITZ_NAME("MenusOff", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_UA0, LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(dowmove, wmovechk, 0);
BLITZ_NAME("WMove", "X,Y");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_UA0, LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(dowsize, wsizechk, 0);
BLITZ_NAME("WSize", "Width,Height");

USED_FN(dowindowwidth, "WindowWidth");
USED_FN(dowindowheight, "WindowHeight");
USED_FN(dogzzwidth, "InnerWidth");
USED_FN(dogzzheight, "InnerHeight");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS(LIB_windowslib, BL_UA1, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(doinnercls), windowslib_wchk, 0);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_UA1, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(doinnercls2), windowslib_wchk, 0);
BLITZ_NAME("InnerCls", "[Colour]");

USED_FN(dowtopoff, "WTopOff");
USED_FN(dowleftoff, "WLeftOff");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(doslimits2, 0, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(doslimits, 0, 0);
BLITZ_NAME("SizeLimits", "Min Width,Min Height,Max Width,Max Height");

SIMPLE_FN(BL_WORD, doemousex, "EMouseX");
SIMPLE_FN(BL_WORD, doemousey, "EMouseY");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(doaddidcmp, 0, 0);
BLITZ_NAME("AddIDCMP", "IDCMP_Flags");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(dosubidcmp, 0, 0);
BLITZ_NAME("SubIDCMP", "IDCMP_Flags");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(doflushevents, 0, 0);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(doflushevents2, 0, 0);
BLITZ_NAME("FlushEvents", "[IDCMP_Flag]");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS(LIB_windowslib, BL_UA1);
BLITZ_SUBS(docatchdoserrs, windowslib_wchk, 0);
BLITZ_NAME("CatchDosErrs", "");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_IA1|BL_PD0);
BLITZ_SUBS(dowrport, windowslib_wchk, 0);
BLITZ_NAME("RastPort", "(Window#)");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(dosetevfilter, 0, 0);
BLITZ_NAME("SetEventFilter", "preprocess,postprocess");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_STRING, BL_STRING);
BLITZ_LIBS(LIB_windowslib, BL_UA1, LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(dowtitle, windowslib_wchk, 0);
BLITZ_NAME("WTitle", "windowtitle$,screentitle$");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_IA3|BL_PD0, LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(freewindow, 0, 0);
BLITZ_NAME("CloseWindow", "Window#");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS(LIB_windowslib, BL_UA1, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(dowprintscroll, windowslib_wchk, 0);
BLITZ_NAME("WPrintScroll", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_UA0, LIB_shapeslib, BL_IA2|BL_PD0, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(dowblit, wblitchk, 0);
BLITZ_NAME("WBlit", "Shape#,x,y");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_IA0|BL_PD1, LIB_bitmaplib, BL_IA1|BL_PD0, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(dobtow1, wbtowchk, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_IA0|BL_PD1, LIB_bitmaplib, BL_IA1|BL_PD0, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(dobtow2, wbtowchk, 0);
BLITZ_NAME("BitMaptoWindow", "Bitmap#,Window#[,srcx,srcy,destx,desty,wid,height]");

SIMPLE_FN(BL_WORD, BLITZ_AMIGAONLY(doeventcode), "EventCode");
SIMPLE_FN(BL_WORD, BLITZ_AMIGAONLY(doeventqualifier), "EventQualifier");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_windowslib, BL_UA1, LIB_layerslib, BL_LA6);
BLITZ_SUBS(_showsuper, 0, 0);
BLITZ_NAME("PositionSuperBitMap", "x,y");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS(LIB_windowslib, BL_UA0, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(_windowtobitmap, 0, 0);
BLITZ_NAME("GetSuperBitMap", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS(LIB_windowslib, BL_UA0, LIB_graphicslib, BL_LA6);
BLITZ_SUBS(_bitmaptowindow, 0, 0);
BLITZ_NAME("PutSuperBitMap", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_LONG, BL_STRING);
BLITZ_LIBS(LIB_windowslib, BL_IA3|BL_PD0, LIB_screenslib, BL_UA1, LIB_windowslib, BL_LD6|BL_USEDOFF,
           LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(dowindowtags1), 0, 0);
BLITZ_ARGS(BL_WORD, BL_LONG, BL_STRING, BL_LONG);
BLITZ_LIBS(LIB_windowslib, BL_IA3|BL_PD0, LIB_screenslib, BL_UA1, LIB_windowslib, BL_LD6|BL_USEDOFF,
           LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(dowindowtags3), 0, 0);
BLITZ_REPARGS(3, 2, BL_WORD, BL_LONG, BL_STRING, BL_LONG | BL_PUSH, BL_LONG | BL_PUSH);
BLITZ_LIBS(LIB_windowslib, BL_IA3|BL_PD0, LIB_screenslib, BL_UA1, LIB_windowslib, BL_LD6|BL_USEDOFF,
           LIB_intuitionlib, BL_LA6);
BLITZ_SUBS(BLITZ_AMIGAONLY(dowindowtags2), wtagschk, 0);  /* check: fixed #961 */
BLITZ_NAME("WindowTags", "Window#,Flags,Title$ [,&TagList] or [[,Tag,Data]...]");

BLITZ_NULLSUB_AT(init, codeinit, 0, 0, LIB_graphicslib, BL_LA0, LIB_intuitionlib, BL_LA1);
BLITZ_NULLSUB_AT(finit, codefinit, 0, 0);

BLITZ_ENTRY_DECL(_load);
BLITZ_ENTRY_DECL(_save);
BLITZ_ENTRY_DECL(_use);
BLITZ_ENTRY_DECL(_free);
BLITZ_NULLSUB_AT(_load, 0, 0, 0);
BLITZ_NULLSUB_AT(_save, 0, 0, 0);
BLITZ_NULLSUB_AT(_use, dousewindow, 0, 0);
BLITZ_NULLSUB_AT(_free, freewindow, 0, 0, LIB_intuitionlib, BL_LA6);

/* !libfin{_toke,_load,_save,_use,_free,5,5} */
BLITZ_LIBFIN7(_toke.n, _load, _save, _use, _free, 5, 5);

/* ***************** Code Below ******************* */

static ULONG prefilter, postfilter;     /* JMP 0: SetEventFilter */

/* the variables in their original order: some are written as longs
   together with the following word (CLR.l outmouse, MOVE.l #-1,eventgnum,
   MOVE.l 8(a1),evcode, MOVE.l 16(a1),evmousex ...) */
static struct BL_PACKED {
    ULONG zero;                 /* the empty gadget list of Window */
    ULONG idcmp;
    UWORD evcode, evqualifier;
    WORD eventgnum;             /* event gadget number */
    struct Window *eventwin;    /* window the event came from */
    WORD menunum, itemnum, subnum;
    UWORD charbuf;              /* temp: one character for printtext */
    struct Library *gfxbase;
    struct bwin *prwindow;
    UWORD outkey;               /* outstanding keystroke */
    struct Window *outwindow;   /* its window */
    UWORD outq;
    UWORD outr;
    UWORD kqualifier;           /* qualifier of the last keystroke */
    UWORD lrawkey;              /* most recently got raw key */
    UWORD msgon;
    ULONG oldexcode, oldexbits;
    struct evnode *firstmess;   /* the event list */
    struct evnode **nextmess;   /* where to append */
    struct bwin *inwindow;      /* window to get inkeys from */
    WORD underline;             /* cursor: <0 block */
    UWORD efrom;                /* where to begin editing */
    UWORD eat;                  /* where the last edit finished */
    WORD emode;                 /* <>0: edit ends on any event */
    UWORD eexit;                /* ascii that ended the edit */
    UWORD fpen, bpen, tjam;
    UWORD outmouse;             /* outstanding mouse button event */
    struct Window *outmwin;     /* its window */
    ULONG linw;
    UWORD lflgs;
    WORD evmousex, evmousey;
} V = { .idcmp = 0x100 + 0x200 + 0x40 + 0x20 + 0x400 + 8 + 0x40000 + 0x80000 + 2 + 4,
        .nextmess = &V.firstmess, .underline = -1 };

#define LONGAT(field) (*(ULONG *)&V.field)

static struct MsgPort myport;
/* SizeLimits: the NewWindow limits of the next Window */
static struct { WORD minw, minh, maxw, maxh; } sizelimits = { 128, 64, 0, 0 };
static_assert(sizeof sizelimits == 8);
static WORD sizelimitsok = -1;
static APTR oldwptr;
static struct Library *intbase_g;
static UWORD kludgegnum;        /* <>0: outstanding gadget up event */
static struct Gadget *kludgegad;    /* the string gadget of kludgegnum */
static struct Gadget *swallowgad;   /* its real gadget up is not reported
                                       (fixed #311) */
static UWORD maxchars;          /* the line editor */
static ULONG origxy;

/* the NewWindow, static like the original's anewwindow */
static struct NewWindow anewwindow = {
    .MinWidth = 0x20, .MinHeight = 0x40, .MaxWidth = 0xffff, .MaxHeight = 0xffff };

/* wintags + usertags: one list; WindowTags copies the user tags behind
   the four fixed ones (&TagList: at most 15 pairs, then TAG_MORE to the
   rest, fixed #317; the tag pairs without a limit, at most 15 with the
   error check, fixed #961), and
   without tags writes TAG_DONE first (fixed #316: the original wrote
   none, the last user tags stayed) */
static struct {
    struct TagItem flags, title, screen, newlook;   /* wintags */
    struct TagItem user[16];                        /* usertags: 32 longs */
} tags = {
    { WA_Flags, 0 }, { WA_Title, 0 }, { WA_CustomScreen, 0 }, { WA_NewLookMenus, (ULONG)-1 } };
static_assert(sizeof tags == 40 * 4);

/* WBlit's bitmap */
static struct BitMap mybmap;

/* runtime errors reached from the normal code */
static const char mess1[] = "Couldn't Open Window";
static const char mess6[] = "Invalid Input Window";
static const char mess7[] = "Invalid Output Window";

#define THISPROC ((struct Process *)SysBase->ThisTask)

/* word functions: MOVE.w x,d0 in the original, which keeps the upper
   word of d0; here the entry is the C function and the upper word is
   undefined (the register rule, docs/libs/deviations.md "Register
   preservation"; the compiler uses only d0.w) */
#define WORD_FN(entry, cfunc) BLITZ_ALIAS(entry, cfunc)

/* memlib / maxslib */
static APTR globalloc(ULONG size, ULONG flags)
{
    struct bl_regs r = { .d0 = size, .d1 = flags };

    return (APTR)BLITZ_ALIBJSR(TOK_globalloc, r);
}

static void globfree(APTR mem, ULONG size)
{
    struct bl_regs r = { .d0 = size, .a1 = (ULONG)mem };

    BLITZ_ALIBJSR(TOK_globfree, r);
}

static UBYTE *allocst(const UBYTE *s, ULONG len)
{
    struct bl_regs r = { .d0 = (ULONG)s, .d1 = len };

    return (UBYTE *)BLITZ_ALIBJSR(TOK_allocst, r);
}

/* maxslib: free a copy of allocst (0: nothing) */
static void freest(UBYTE *s)
{
    struct bl_regs r = { .d0 = (ULONG)s };

    BLITZ_ALIBJSR(TOK_freest, r);
}

/* rawkeylib: the character of a key (0 = none) */
static UWORD rawkey(UWORD code, UWORD qual)
{
    struct bl_regs r = { .d0 = code, .d1 = qual };

    return (UWORD)BLITZ_ALIBJSR(TOK_convertkey, r);
}

/* ------------------------------------------------------- small ones */

/**
 * @brief SetEventFilter preprocess,postprocess - routines around every message.
 *
 * The pre routine runs before a message is taken into the event list (d0
 * = message, 0 back = drop it), the post routine after it (d0 = message or
 * 0); see callfilter.  0 = none.
 *
 * @param pre d0: the preprocess routine
 * @param post d1: the postprocess routine
 */
static void BLITZ_ROUTINE dosetevfilter_c(ULONG pre BL_REG(d0), ULONG post BL_REG(d1))
{
    prefilter = pre;
    postfilter = post;
}
BLITZ_ALIAS(dosetevfilter, dosetevfilter_c);

/**
 * @brief RastPort(Window#) - the RastPort of a window (inline).
 *
 * MOVE.l (a1),a1:MOVE.l 50(a1),d0 (Window->RPort).
 *
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @arg w a1: the window object
 * @par Result
 * d0: the RastPort
 */
BLITZ_INLINE(dowrport, "move.l (a1),a1\n   move.l 50(a1),d0");

/**
 * @brief CatchDosErrs - DOS requesters appear on the used window.
 *
 * Sets pr_WindowPtr of the program's process; finit restores the old one.
 *
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 */
static void BLITZ_ROUTINE docatchdoserrs_c(struct bwin *w BL_REG(a1))
{
    THISPROC->pr_WindowPtr = w->win;
}
BLITZ_ALIAS(docatchdoserrs, docatchdoserrs_c);

/**
 * @brief AddIDCMP IDCMP_Flags - add flags to the IDCMP of the next windows.
 * @param f d0: the IDCMP flags
 */
static void BLITZ_ROUTINE doaddidcmp_c(ULONG f BL_REG(d0))
{
    V.idcmp |= f;
}
BLITZ_ALIAS(doaddidcmp, doaddidcmp_c);

/**
 * @brief SubIDCMP IDCMP_Flags - remove flags from the IDCMP of the next windows.
 *
 * NOT.l d0 - d0 comes back inverted.
 *
 * @param f d0: the IDCMP flags
 * @return d0: ~f (no result for Blitz)
 */
static ULONG BLITZ_ROUTINE dosubidcmp_c(ULONG f BL_REG(d0))
{
    V.idcmp &= ~f;
    return ~f;
}
BLITZ_ALIAS(dosubidcmp, dosubidcmp_c);

/**
 * @brief DefaultIDCMP IDCMP_Flags - the IDCMP of the windows opened next.
 *
 * Errors (debugger only, idcmpchk): 0 -> "IDCMP must not be 0".
 *
 * @param f d0: the IDCMP flags
 */
static void BLITZ_ROUTINE dowindowidcmp_c(ULONG f BL_REG(d0))
{
    V.idcmp = f;
}
BLITZ_ALIAS(dowindowidcmp, dowindowidcmp_c);

/**
 * @brief SizeLimits Min Width,Min Height,Max Width,Max Height - the size
 * limits of the windows opened next.
 * @param a d0: minimum width
 * @param b d1: minimum height
 * @param c d2: maximum width
 * @param d d3: maximum height
 */
static void BLITZ_ROUTINE doslimits_c(WORD a BL_REG(d0), WORD b BL_REG(d1), WORD c BL_REG(d2),
                                      WORD d BL_REG(d3))
{
    sizelimits.minw = a;
    sizelimits.minh = b;
    sizelimits.maxw = c;
    sizelimits.maxh = d;
}
BLITZ_ALIAS(doslimits, doslimits_c);

/**
 * @brief SizeLimits Flag (the one argument form) - whether the next
 * windows get the SizeLimits.
 *
 * 0: Window opens with all limits 0.
 *
 * @param on d0: <>0 = use the limits (a word)
 */
static void BLITZ_ROUTINE doslimits2_c(WORD on BL_REG(d0))
{
    sizelimitsok = on;
}
BLITZ_ALIAS(doslimits2, doslimits2_c);

/**
 * @brief WTopOff - the height of the used window's top border.
 *
 * MOVEQ #0,d0:MOVE.b border,d0.
 *
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: BorderTop (unsigned byte)
 */
static ULONG BLITZ_ROUTINE dowtopoff_c(struct bwin *w BL_REG(a1))
{
    return (UBYTE)w->win->BorderTop;
}
BLITZ_ALIAS(dowtopoff, dowtopoff_c);

/**
 * @brief WLeftOff - the width of the used window's left border.
 *
 * MOVEQ #0,d0:MOVE.b border,d0.
 *
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: BorderLeft (unsigned byte)
 */
static ULONG BLITZ_ROUTINE dowleftoff_c(struct bwin *w BL_REG(a1))
{
    return (UBYTE)w->win->BorderLeft;
}
BLITZ_ALIAS(dowleftoff, dowleftoff_c);

/**
 * @brief WindowWidth - the width of the used window.
 *
 * Word functions (WORD_FN): MOVE.w into d0 in the original.
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: Width (low word)
 */
static UWORD BLITZ_ROUTINE dowindowwidth_c(struct bwin *w BL_REG(a1))
{
    return w->win->Width;
}
WORD_FN(dowindowwidth, dowindowwidth_c);

/**
 * @brief WindowHeight - the height of the used window.
 *
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: Height (low word)
 */
static UWORD BLITZ_ROUTINE dowindowheight_c(struct bwin *w BL_REG(a1))
{
    return w->win->Height;
}
WORD_FN(dowindowheight, dowindowheight_c);

/**
 * @brief InnerWidth - the inner width of the used window (GZZWidth).
 *
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: GZZWidth (low word)
 */
static UWORD BLITZ_ROUTINE dogzzwidth_c(struct bwin *w BL_REG(a1))
{
    return w->win->GZZWidth;
}
WORD_FN(dogzzwidth, dogzzwidth_c);

/**
 * @brief InnerHeight - the inner height of the used window (GZZHeight).
 *
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: GZZHeight (low word)
 */
static UWORD BLITZ_ROUTINE dogzzheight_c(struct bwin *w BL_REG(a1))
{
    return w->win->GZZHeight;
}
WORD_FN(dogzzheight, dogzzheight_c);

/**
 * @brief Activate Window# - activate a window (ActivateWindow).
 *
 * Amiga mode only.  Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the window object
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE doactivate(struct bwin *w BL_REG(a1), struct Library *intbase BL_REG(a6))
{
    ActivateWindow(w->win);
}

/**
 * @brief WColour Foreground Colour,Background Colour - the text pens of
 * the window output.
 * @param f d0: the foreground pen
 * @param b d1: the background pen
 */
static void BLITZ_ROUTINE dosetpens2_c(UWORD f BL_REG(d0), UWORD b BL_REG(d1))
{
    V.bpen = b;
    V.fpen = f;
}
BLITZ_ALIAS(dosetpens2, dosetpens2_c);

/**
 * @brief WColour Foreground Colour - the foreground pen of the window output.
 * @param f d0: the foreground pen
 */
static void BLITZ_ROUTINE dosetpens_c(UWORD f BL_REG(d0))
{
    V.fpen = f;
}
BLITZ_ALIAS(dosetpens, dosetpens_c);

/**
 * @brief WJam Jammode - the drawing mode of the window output and drawing.
 * @param j d0: the draw mode (SetDrMd)
 */
static void BLITZ_ROUTINE dosetjam_c(UWORD j BL_REG(d0))
{
    V.tjam = j;
}
BLITZ_ALIAS(dosetjam, dosetjam_c);

/* WindowX/WindowY: the window position, + border for GIMMEZEROZERO;
   WMouseX/WMouseY: the mouse in the window, - border for GZZ */

/**
 * @brief WindowX - the x position of the used window.
 *
 * + BorderLeft for a GIMMEZEROZERO window.
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: the x position (low word)
 */
static UWORD BLITZ_ROUTINE dowindowx_c(struct bwin *w BL_REG(a1))
{
    struct Window *win = w->win;
    UWORD x = win->LeftEdge;

    if (win->Flags & WFLG_GIMMEZEROZERO)
        x += (UBYTE)win->BorderLeft;
    return x;
}
WORD_FN(dowindowx, dowindowx_c);

/**
 * @brief WMouseX - the mouse x position in the used window.
 *
 * - BorderLeft for a GIMMEZEROZERO window.
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: MouseX (low word)
 */
static UWORD BLITZ_ROUTINE dowmousex_c(struct bwin *w BL_REG(a1))
{
    struct Window *win = w->win;
    UWORD x = win->MouseX;

    if (win->Flags & WFLG_GIMMEZEROZERO)
        x -= (UBYTE)win->BorderLeft;
    return x;
}
WORD_FN(dowmousex, dowmousex_c);

/**
 * @brief WindowY - the y position of the used window.
 *
 * + BorderTop for a GIMMEZEROZERO window.
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: the y position (low word)
 */
static UWORD BLITZ_ROUTINE dowindowy_c(struct bwin *w BL_REG(a1))
{
    struct Window *win = w->win;
    UWORD y = win->TopEdge;

    if (win->Flags & WFLG_GIMMEZEROZERO)
        y += (UBYTE)win->BorderTop;
    return y;
}
WORD_FN(dowindowy, dowindowy_c);

/**
 * @brief WMouseY - the mouse y position in the used window.
 *
 * - BorderTop for a GIMMEZEROZERO window.
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: MouseY (low word)
 */
static UWORD BLITZ_ROUTINE dowmousey_c(struct bwin *w BL_REG(a1))
{
    struct Window *win = w->win;
    UWORD y = win->MouseY;

    if (win->Flags & WFLG_GIMMEZEROZERO)
        y -= (UBYTE)win->BorderTop;
    return y;
}
WORD_FN(dowmousey, dowmousey_c);

/* the editor's variables; word functions (WORD_FN) */

/** @brief Editat - where the last Edit$ in a window ended (cursor position).
    @return d0: the position (low word) */
static UWORD BLITZ_ROUTINE doeditat_c(void)   { return V.eat; }
/** @brief EditExit - the character that ended the last Edit$ in a window
    ($FFFF: another event in EditFrom mode).
    @return d0: the character (low word) */
static UWORD BLITZ_ROUTINE doeditexit_c(void) { return V.eexit; }
/** @brief RawKey - the raw key code of the last key read from a window.
    @return d0: the code (low word) */
static UWORD BLITZ_ROUTINE dorawkey_c(void)   { return V.lrawkey; }
/** @brief Qualifier - the qualifier of the last key read from a window.
    Fixed (#313): a #long function, d0 is set as a long; the original set
    only its low word.
    @return d0: the qualifier & 255 (a long) */
static ULONG BLITZ_ROUTINE doqual_c(void)     { return V.kqualifier & 255; }
WORD_FN(doeditat, doeditat_c);
WORD_FN(doeditexit, doeditexit_c);
WORD_FN(dorawkey, dorawkey_c);
BLITZ_ALIAS(doqual, doqual_c);     /* fixed, #313: a #long function */

/**
 * @brief EditFrom - the next Edit$ in a window starts at position 0 and
 * ends only with Return.
 */
static void BLITZ_ROUTINE doeditfrom_c(void)
{
    V.emode = 0;
    V.efrom = 0;
}
BLITZ_ALIAS(doeditfrom, doeditfrom_c);

/**
 * @brief EditFrom Characterpos - the next Edit$ in a window starts at that
 * position and also ends on any other event (EditExit $FFFF).
 * @param at d0: the cursor position in the text
 */
static void BLITZ_ROUTINE doeditfrom2_c(UWORD at BL_REG(d0))
{
    V.emode = -1;
    V.efrom = at;
}
BLITZ_ALIAS(doeditfrom2, doeditfrom2_c);

/**
 * @brief Cursor Thickness - the cursor of Edit$ in a window.
 * @param u d0: < 0 a block, >= 0 an underline of that thickness
 */
static void BLITZ_ROUTINE docursor_c(WORD u BL_REG(d0))
{
    V.underline = u;
}
BLITZ_ALIAS(docursor, docursor_c);

/* the offsets of the event fields in V, for the assembler entries below */
#define V_EVCODE 8
#define V_EVQUALIFIER 10
#define V_EVENTGNUM 12
#define V_MENUNUM 18
#define V_ITEMNUM 20
#define V_SUBNUM 22
#define V_EVMOUSEX 98
#define V_EVMOUSEY 100
static_assert(offsetof(__typeof__(V), evcode) == V_EVCODE);
static_assert(offsetof(__typeof__(V), evqualifier) == V_EVQUALIFIER);
static_assert(offsetof(__typeof__(V), eventgnum) == V_EVENTGNUM);
static_assert(offsetof(__typeof__(V), menunum) == V_MENUNUM);
static_assert(offsetof(__typeof__(V), itemnum) == V_ITEMNUM);
static_assert(offsetof(__typeof__(V), subnum) == V_SUBNUM);
static_assert(offsetof(__typeof__(V), evmousex) == V_EVMOUSEX);
static_assert(offsetof(__typeof__(V), evmousey) == V_EVMOUSEY);

/* The event data (word functions, see above): MOVE.w x(pc),d0:RTS as in
   the original.  GadgetHit, MenuHit, ItemHit, SubHit and EventQualifier
   have the form of EMouseX below: a program reads them after every
   event, and the assembler entry writes only the low word of d0 (keeps
   every other register) whatever GCC makes of the rest of the library. */

/** @brief GadgetHit - the gadget id of the last gadget event (-1 at init).
    @par Result
    d0.w: the id; every other register kept */
BLITZ_ASM_ROUTINE(dogadgethit,
"   move.w  _V+" BL_STR(V_EVENTGNUM) "(pc),d0\n"
"   rts");
/** @brief MenuHit - the menu number of the last menu event, -1 for none.
    @par Result
    d0.w: the number; every other register kept */
BLITZ_ASM_ROUTINE(domenuhit,
"   move.w  _V+" BL_STR(V_MENUNUM) "(pc),d0\n"
"   rts");
/** @brief ItemHit - the item number of the last menu event, -1 for none.
    @par Result
    d0.w: the number; every other register kept */
BLITZ_ASM_ROUTINE(doitemhit,
"   move.w  _V+" BL_STR(V_ITEMNUM) "(pc),d0\n"
"   rts");
/** @brief SubHit - the subitem number of the last menu event, -1 for none.
    @par Result
    d0.w: the number; every other register kept */
BLITZ_ASM_ROUTINE(dosubhit,
"   move.w  _V+" BL_STR(V_SUBNUM) "(pc),d0\n"
"   rts");
/** @brief EventQualifier - the qualifier of the last event.
    @par Result
    d0.w: the qualifier; every other register kept */
BLITZ_ASM_ROUTINE(doeventqualifier,
"   move.w  _V+" BL_STR(V_EVQUALIFIER) "(pc),d0\n"
"   rts");

/* EMouseX, EMouseY and EventCode are MOVE.w x,d0:RTS as in the original,
   assembler entries (not C functions) because a caller relies on what
   they keep: wzlib holds a0 across them and builds EMouseX<<16|EMouseY in
   d0 (WZInput, WZInputstr, WZGadHelp, WZGetNode, WZMenuHelp).  They write
   only the low word of d0 and keep every other register, whatever GCC
   makes of the rest of the library (the exceptions of the register rule,
   docs/libs/deviations.md "Register preservation"; KEEPS a0|d0u in
   libs/tests/systest_cmdlibs.c). */

/**
 * @brief EMouseX - the mouse x position of the last event.
 * @par Result
 * d0.w: the position; every other register (and the upper word
 * of d0) kept
 */
BLITZ_ASM_ROUTINE(doemousex,
"   move.w  _V+" BL_STR(V_EVMOUSEX) "(pc),d0\n"
"   rts");

/**
 * @brief EMouseY - the mouse y position of the last event.
 * @par Result
 * d0.w: the position; every other register (and the upper word
 * of d0) kept
 */
BLITZ_ASM_ROUTINE(doemousey,
"   move.w  _V+" BL_STR(V_EVMOUSEY) "(pc),d0\n"
"   rts");

/**
 * @brief EventCode - the IDCMP code of the last event.
 * @par Result
 * d0.w: the code; every other register (and the upper word of
 * d0) kept
 */
BLITZ_ASM_ROUTINE(doeventcode,
"   move.w  _V+" BL_STR(V_EVCODE) "(pc),d0\n"
"   rts");

/**
 * @brief EventWindow - the window number of the last event.
 *
 * MOVE.w into d0 after MOVE.l eventwin,d0: upper word = upper word of the
 * pointer.  Keeps a1, which wzlib holds across it (WZGadHelp, WZMenuHelp,
 * WZGadName, WZMenuName): the C function uses only d0 and a0 (checked in
 * the disassembly; KEEPS a1 in libs/tests/systest_cmdlibs.c).
 *
 * @return d0: the window number (low word), -1 if there was no event
 */
static ULONG BLITZ_ROUTINE doeventwindow_c(void)
{
    ULONG w = (ULONG)V.eventwin;

    if (!w)
        return (ULONG)-1;
    return (w & 0xffff0000UL) | WUD(w)->num;
}
BLITZ_ALIAS(doeventwindow, doeventwindow_c);

/* --------------------------------------------------- windows' text */

/**
 * @brief WCursX - the text cursor x of the used window.
 *
 * The cursor minus the origin of the window (the left border, 0 for
 * GIMMEZEROZERO).  Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: the cursor x (low word)
 */
static UWORD BLITZ_ROUTINE dowcursx_c(struct bwin *w BL_REG(a1))
{
    return w->cx - WUD(w->win)->orgx;
}
WORD_FN(dowcursx, dowcursx_c);

/**
 * @brief WCursY - the text cursor y of the used window.
 *
 * The cursor minus the origin of the window (the top border, 0 for
 * GIMMEZEROZERO).  Errors (debugger only, wchk): "Uninitialized Window".
 *
 * @param w a1: the used window object
 * @return d0: the cursor y (low word)
 */
static UWORD BLITZ_ROUTINE dowcursy_c(struct bwin *w BL_REG(a1))
{
    return w->cy - WUD(w->win)->orgy;
}
WORD_FN(dowcursy, dowcursy_c);

/**
 * @brief WLocate Cursor x,Cursor y - place the text cursor of the used window.
 *
 * Relative to the origin of the window.  Errors (debugger only, wchk):
 * "Uninitialized Window".
 *
 * @param x d0: the cursor x
 * @param y d1: the cursor y
 * @param w a1: the used window object
 */
static void BLITZ_ROUTINE dowlocate_c(WORD x BL_REG(d0), WORD y BL_REG(d1),
                                      struct bwin *w BL_REG(a1))
{
    w->cx = x + WUD(w->win)->orgx;
    w->cy = y + WUD(w->win)->orgy;
}
BLITZ_ALIAS(dowlocate, dowlocate_c);

/* setpcursor - move the rastport to the print position, set the pens;
   returns the rastport */
static struct RastPort *setpcursor(struct bwin *pw)
{
    struct Library *gfxbase = V.gfxbase;
    struct RastPort *rp;

    rp = pw->win->RPort;
    Move(rp, (UWORD)pw->cx, (UWORD)(pw->cy + rp->TxBaseline));
    SetAPen(rp, V.fpen);
    SetBPen(rp, V.bpen);
    SetDrMd(rp, V.tjam);
    return rp;
}

/* printtext - Text at the cursor, the cursor moves by its width */
static void printtext(struct bwin *pw, struct RastPort *rp, const UBYTE *s, UWORD n)
{
    struct Library *gfxbase = V.gfxbase;

    pw->cx += TextLength(rp, (STRPTR)s, n);
    Text(rp, (STRPTR)s, n);
}

/* the output window, err7 if there is none */
static struct bwin *outwin(void)
{
    struct bwin *pw = V.prwindow;

    if (!pw || !pw->win) {
        BLITZ_RUNERR(mess7);
        return NULL;
    }
    return pw;
}

/* windowprint - one character in d0; CR/LF: next line (y + TxHeight,
   x = the origin) */
static ULONG windowprint(ULONG c)
{
    struct bwin *pw;

    if ((UBYTE)c == 13 || (UBYTE)c == 10) {
        struct Window *win;

        pw = V.prwindow;
        if (!pw->win) {
            BLITZ_RUNERR(mess7);
            return c;
        }
        win = pw->win;
        pw->cy += win->RPort->TxHeight;
        pw->cx = (UBYTE)WUD(win)->orgx;     /* CLR.w:MOVE.b to the low byte */
        return (c & 0xffff0000UL) | (UWORD)pw->cy;
    }
    pw = outwin();
    if (pw) {
        struct RastPort *rp = setpcursor(pw);

        *(UBYTE *)&V.charbuf = (UBYTE)c;    /* MOVE.b d0,(a0): high byte */
        printtext(pw, rp, (const UBYTE *)&V.charbuf, 1);
    }
    return 0;
}

/* windowprint2 - a0 = string, d0 = length */
static void windowprint2(const UBYTE *s, ULONG n)
{
    struct bwin *pw;

    if (!n)
        return;
    pw = outwin();
    if (pw)
        printtext(pw, setpcursor(pw), s, (UWORD)n);
}

/* windowprint3 - a0 = 0-terminated string */
static void windowprint3(const UBYTE *s)
{
    ULONG n = 0;

    while (s[n])
        n++;
    windowprint2(s, n);
}

static ULONG BLITZ_ROUTINE windowprint_c(ULONG c BL_REG(d0))
{
    return windowprint(c);
}

static void BLITZ_ROUTINE windowprint2_c(const UBYTE *s BL_REG(a0), ULONG n BL_REG(d0))
{
    windowprint2(s, n);
}

static void BLITZ_ROUTINE windowprint3_c(const UBYTE *s BL_REG(a0))
{
    windowprint3(s);
}

/* ----------------------------------------------------------- events */

/* call a SetEventFilter routine: d0 = message, a2 = message, a6 =
   exec; d0 back */
static ULONG callfilter(ULONG code, ULONG msg)
{
    register ULONG _d0 __asm("d0") = msg;
    register ULONG _a0 __asm("a0") = code;
    register ULONG _a2 __asm("a2") = msg;
    register ULONG _a6 __asm("a6") = (ULONG)SysBase;
    __asm volatile("jsr (%1)"
        : "+d"(_d0), "+a"(_a0), "+a"(_a2), "+a"(_a6)
        :
        : "d1", "d2", "d3", "d4", "d5", "d6", "d7", "a1", "cc", "memory");
    return _d0;
}

/* readevent - one message from the port into the list; 0 = none.  The
   message replied is always the one GetMsg returned (mymess); checks and
   copy use the prefilter's result. */
static int readevent(void)
{
    struct IntuiMessage *mymess, *m;

    for (;;) {
        ULONG msg;

        mymess = (struct IntuiMessage *)GetMsg(&myport);
        if (!mymess)
            return 0;
        msg = (ULONG)mymess;
        if (prefilter) {
            msg = callfilter(prefilter, msg);
            if (!msg)
                goto dunmess;
        }
        m = (struct IntuiMessage *)msg;         /* yuck: MOVE.l d0,a2 */
        if ((UWORD)m->Class == 0x2000) {        /* MENUVERIFY */
            m->Code = 2;                        /* MENUCANCEL */
            goto dunmess;
        }
        if ((UWORD)m->Class == 0x400 && (m->Code & 0x80))   /* key up */
            goto dunmess;
        {
            /* domess */
            struct evnode *e = globalloc(24, MEMF_PUBLIC);

            *V.nextmess = e;
            V.nextmess = &e->next;
            e->next = NULL;
            e->class = m->Class;
            e->code = m->Code;
            e->qual = m->Qualifier;
            e->iaddr = m->IAddress;
            e->mx = m->MouseX;
            e->my = m->MouseY;
            e->win = m->IDCMPWindow;
            if (postfilter)
                callfilter(postfilter, (ULONG)m);
            ReplyMsg((struct Message *)mymess);
            return 1;
        }
dunmess:
        if (postfilter)
            callfilter(postfilter, msg);
        ReplyMsg((struct Message *)mymess);
    }
}

/* updateevents - all outstanding messages into the list */
static void updateevents(void)
{
    while (readevent())
        ;
}

/* unlinkmess - free the node after `prev` */
static void unlinkmess(struct evnode **prev, struct evnode *e)
{
    *prev = e->next;
    if (V.nextmess == &e->next)
        V.nextmess = prev;
    globfree(e, 24);
}

/* unlinkwin - free the nodes of one window (fixed, #322: the original's
   CloseWindow frees all of them) */
static void unlinkwin(struct Window *win)
{
    struct evnode **prev = &V.firstmess;

    while (*prev) {
        struct evnode *e = *prev;

        if (e->win == win)
            unlinkmess(prev, e);
        else
            prev = &e->next;
    }
}

/* unlinkall - free ALL nodes */
static void unlinkall(void)
{
    while (V.firstmess)
        unlinkmess(&V.firstmess, V.firstmess);
}

/**
 * @brief FlushEvents - drop all events.
 *
 * Takes the outstanding messages of the port into the list and frees the
 * whole list; no outstanding key or mouse button any more.
 */
static void BLITZ_ROUTINE doflushevents_c(void)
{
    updateevents();
    unlinkall();
    V.outkey = 0;
    V.outmouse = 0;
}
BLITZ_ALIAS(doflushevents, doflushevents_c);

/**
 * @brief FlushEvents IDCMP_Flag - drop all events of one class.
 *
 * Long compare of the class.  RAWKEY ($400) also drops the outstanding
 * key, MOUSEBUTTONS (8) the outstanding mouse button.
 *
 * @param class d0: the IDCMP class
 */
void BLITZ_ROUTINE doflushevents2(ULONG class BL_REG(d0))
{
    struct evnode **prev = &V.firstmess;

    updateevents();
    while (*prev) {
        struct evnode *e = *prev;

        if (e->class == class)
            unlinkmess(prev, e);
        else
            prev = &e->next;
    }
    if (class == 0x400)
        V.outkey = 0;
    if (class == 8)
        V.outmouse = 0;
}

/* redrawgad - RefreshGList(gadget, the event's window, 0, 1) */
static void redrawgad(struct Gadget *g, struct evnode *e)
{
    struct Library *intbase = intbase_g;

    RefreshGList(g, e->win, NULL, 1);
}

/* refgada3 - redraw a button; for GADGHCOMP/GADGHBOX without its
   imagery and SELECTED */
static void refgada3(struct Gadget *g, struct evnode *e)
{
    APTR render, select, text;
    UWORD f;

    if ((g->Flags & 3) > 1) {
        redrawgad(g, e);
        return;
    }
    render = g->GadgetRender;
    g->GadgetRender = NULL;
    select = g->SelectRender;
    g->SelectRender = NULL;
    text = g->GadgetText;
    g->GadgetText = NULL;
    f = g->Flags;
    g->Flags |= GFLG_SELECTED;
    redrawgad(g, e);
    g->Flags = f;
    g->GadgetText = text;
    g->SelectRender = select;
    g->GadgetRender = render;
}

/* gadgetslib's UserData of a gadget: "bL" and the button group */
struct gaduserdata {
    UWORD magic;                /* "bL": a Blitz gadget */
    UWORD group;                /* the button group, 0 = none */
};
static_assert(sizeof(struct gaduserdata) == sizeof(APTR));
#define GUD(g) ((struct gaduserdata *)&(g)->UserData)

/* gadgetslib's IntuiText (24 bytes): +20 = the start of its texts */
struct gadtext {
    struct IntuiText it;
    UBYTE *texts;
};
static_assert(sizeof(struct gadtext) == 24);

/* notbuttongad - a "bL" gadget without group: cycle its text (gadgetslib:
   the texts behind each other, their start at IntuiText+20, total length
   in front of it).  Fixed (#1381): the text area is cleared before the
   redraw (cyclegadget.h); the original drew the next part over the old
   one, a shorter part left the tail of a longer one */
static void notbuttongad(struct Gadget *g, struct evnode *e)
{
    struct gadtext *it = (struct gadtext *)g->GadgetText;
    UBYTE *cur, *base;
    LONG n;

    if (!it || (g->Activation & 0x100))
        return;
    cur = it->it.IText;
    base = it->texts;
    n = ((LONG *)base)[-1] - (cur - base);
    for (;;) {
        if (--n < 0) {
            it->it.IText = base;                /* wrap */
            break;
        }
        if (!*cur++) {
            it->it.IText = cur;
            break;
        }
    }
    if (cyclegad_is(g))
        cyclegad_clear(g, e->win, intbase_g);   /* fixed (#1381) */
    redrawgad(g, e);
}

/* gadgetevent - a1 = the node of a gadget up */
static void gadgetevent(struct evnode *e)
{
    struct Gadget *g = e->iaddr, *o;
    UWORD grp;

    V.eventgnum = g->GadgetID;
    if (GUD(g)->magic != ('b' << 8 | 'L'))
        return;
    grp = GUD(g)->group;
    if (!grp) {
        notbuttongad(g, e);
        return;
    }
    /* button style gadget: switch off the others of the group */
    for (o = e->win->FirstGadget; o; o = o->NextGadget) {
        if (GUD(o)->magic != ('b' << 8 | 'L') || GUD(o)->group != grp)
            continue;
        if (o == g || !(o->Flags & GFLG_SELECTED))
            continue;
        o->Flags &= ~GFLG_SELECTED;
        refgada3(o, e);
    }
    if (!(g->Flags & GFLG_SELECTED)) {
        g->Flags |= GFLG_SELECTED;
        refgada3(g, e);
    }
}

/* findmenuitem - the item (or subitem) of a menu code */
static struct MenuItem *findmenuitem(struct Menu *m, UWORD code)
{
    struct MenuItem *it;
    WORD n;

    n = code & 31;
    if (n) {
        n--;
        do
            m = m->NextMenu;
        while (n-- != 0);
    }
    it = m->FirstItem;                          /* 18(a0) */
    n = (code >> 5) & 63;
    if (n) {
        n--;
        do
            it = it->NextItem;
        while (n-- != 0);
    }
    n = (UWORD)(code << 5 | code >> 11) & 31;   /* ROL #5 */
    if (n != 31) {
        it = it->SubItem;                       /* 28(a0) */
        if (--n >= 0) {
            do
                it = it->NextItem;
            while (n-- != 0);
        }
    }
    return it;
}

/* the number of a menu code part: 31/63 (NOMENU ...) -> -1 */
static WORD menupart(UWORD v, UWORD all)
{
    return v == all ? -1 : v;
}

/* doevent2 - take the first event node; returns the class (0 = none
   or nothing to report) */
static ULONG doevent2(void)
{
    struct evnode *e = V.firstmess;
    ULONG class;
    UWORD c;

    if (!e)
        return 0;
    class = e->class;
    LONGAT(evcode) = *(ULONG *)&e->code;        /* code + qualifier */
    c = (UWORD)class;
    if (c == 0x40) {                            /* gadget up! */
        kludgegnum = 0;
        if (e->iaddr == swallowgad) {           /* fixed, #311: reported */
            swallowgad = NULL;                  /* already (the dummy) */
            class = 0;
            goto done3;
        }
        gadgetevent(e);
        goto done;
    }
    if (kludgegnum) {                           /* a dummy 'gadget up' */
        LONGAT(evmousex) = *(ULONG *)&e->mx;
        V.eventgnum = kludgegnum;
        kludgegnum = 0;
        swallowgad = kludgegad;                 /* fixed, #311 */
        return 0x40;
    }
    if (c == 0x20) {                            /* gadget down! */
        struct Gadget *g = e->iaddr;

        V.eventgnum = g->GadgetID;
        swallowgad = NULL;                      /* fixed, #311 */
        if (g->GadgetType & GTYP_STRGADGET) {
            kludgegnum = V.eventgnum;
            kludgegad = g;
        }
        goto done;
    }
    if (c == 0x100) {                           /* menu */
        UWORD code = e->code;
        UWORD qual = e->qual;                   /* fixed, #312 */
        APTR iaddr = e->iaddr;
        struct Menu *strip;
        struct MenuItem *it;

        if (code == 0xffff) {
            class = 0;
            goto done;
        }
        V.menunum = menupart(code & 31, 31);
        V.itemnum = menupart((code >> 5) & 63, 63);
        V.subnum = menupart((UWORD)(code << 5 | code >> 11) & 31, 31);
        /* multiple select: one more node for the NextSelect */
        strip = e->win->MenuStrip;
        V.eventwin = e->win;                    /* BSR 'done */
        LONGAT(evmousex) = *(ULONG *)&e->mx;
        unlinkmess(&V.firstmess, e);
        it = findmenuitem(strip, code);
        code = it->NextSelect;
        if (code != 0xffff) {
            struct evnode *n = globalloc(24, MEMF_PUBLIC);

            *V.nextmess = n;
            V.nextmess = &n->next;
            n->next = NULL;
            n->class = 256;
            n->code = code;
            n->qual = qual;                     /* fixed, #312: the original */
            n->iaddr = iaddr;                   /* left both unset */
            *(ULONG *)&n->mx = LONGAT(evmousex);
            n->win = V.eventwin;
        }
        return 256;
    }
    if (c == 0x400) {                           /* a key */
        UWORD k = rawkey(e->code, e->qual);

        if (!k) {
            class = 0;
            goto done3;
        }
        V.outkey = k;                           /* outstanding keystroke */
        V.outr = e->code;
        V.outq = e->qual;
        V.outwindow = e->win;
        goto done;
    }
    if (c == 8) {                               /* mouse buttons */
        V.outmouse = e->code;
        V.outmwin = e->win;
    }
done:
    V.eventwin = e->win;
    LONGAT(evmousex) = *(ULONG *)&e->mx;
done3:
    unlinkmess(&V.firstmess, e);
    return class;
}

/**
 * @brief Event - the next event, without waiting.
 *
 * Takes the first event node (doevent2): sets the data of EventWindow,
 * EventCode, EventQualifier, EMouseX/Y, GadgetHit (gadget up/down,
 * gadgetslib's button groups and cycle texts), MenuHit/ItemHit/SubHit,
 * the outstanding key (Inkey$) and mouse button (MButtons).  Amiga mode
 * only.
 *
 * A gadget down of a string gadget gives an artificial "gadget up" ($40)
 * on the next Event unless that is the real one; Fixed (#311): the real
 * gadget up that comes after an artificial one is taken without a report
 * (0; the original reported it a second time).  MENUPICK appends one more MENUPICK
 * node for the item's NextSelect, with the qualifier and iaddress of the
 * picked event (Fixed (#312): the original left them unset).
 *
 * @return d0: the IDCMP class, 0 = no event (or one with nothing to report)
 */
ULONG BLITZ_ROUTINE doevent(void)
{
    updateevents();
    return doevent2();
}

/**
 * @brief WaitEvent - wait for the next event (statement or function).
 *
 * As Event, but waits on the port until an event with a class <> 0 comes.
 * Amiga mode only.
 *
 * @return d0: the IDCMP class
 */
ULONG BLITZ_ROUTINE dowaitevent(void)
{
    for (;;) {
        ULONG c;

        updateevents();
        if (V.firstmess) {
            c = doevent2();
            if (c)
                return c;
            continue;
        }
        WaitPort(&myport);
    }
}

/**
 * @brief MButtons - the next mouse button event of the input window.
 *
 * EventWindow etc. are above.  Takes the outstanding button of Event or
 * the next MOUSEBUTTONS event of the input window; those of other windows
 * are dropped.  Amiga mode only.
 *
 * Errors: no input window -> "Invalid Input Window" (err6, DIFF: raised
 * from the normal code).
 *
 * @return d0: 0 = nothing, 1 left down, 2 right down, 5 left up, 6 right up
 */
ULONG BLITZ_ROUTINE buttons(void)
{
    struct bwin *iw = V.inwindow;
    struct Window *win;
    ULONG code, r;

    if (!iw || !(win = iw->win)) {
        BLITZ_RUNERR(mess6);                    /* err6 */
        return 0;
    }
    if (V.outmwin) {
        if (V.outmwin == win) {
            code = V.outmouse;
            LONGAT(outmouse) = 0;               /* also the high word of outmwin */
            goto mgot;
        }
        V.outmwin = NULL;                       /* outskip */
    }
    updateevents();
    {
        struct evnode **prev = &V.firstmess, *e;

        for (;;) {
            e = *prev;
            if (!e)
                return 0;
            if (e->class != 8) {
                prev = &e->next;
                continue;
            }
            if (e->win == win)
                break;
            unlinkmess(prev, e);                /* wrong window: away */
        }
        code = e->code;
        unlinkmess(prev, e);
    }
mgot:
    r = 0;
    if (code & 0x80) {
        code &= ~0x80;
        r = 4;
    }
    if ((UBYTE)code == 104)
        r |= 1;
    if ((UBYTE)code == 105)
        r |= 2;
    return r;
}

/* ------------------------------------------------- input handlers */

/* windowinp - one key of the input window: d0 = character, -1 = none */
static ULONG windowinp(void)
{
    struct evnode **prev, *e;
    struct Window *iw;

    if (V.outkey) {
        if (!V.inwindow->win) {
            BLITZ_RUNERR(mess6);                /* err6 */
            return (ULONG)-1;
        }
        if (V.inwindow->win == V.outwindow) {
            ULONG k = V.outkey;

            V.outkey = 0;
            V.lrawkey = V.outr;
            V.kqualifier = V.outq;
            V.eventwin = V.outwindow;
            return k;
        }
    }
    updateevents();
    prev = &V.firstmess;
again:
    iw = V.inwindow->win;
    for (;;) {
        UWORD k;

        e = *prev;
        if (!e)
            return (ULONG)-1;
        if (e->class != 0x400) {
            prev = &e->next;
            continue;
        }
        if (iw && e->win != iw)
            goto notme;
        k = rawkey(e->code, e->qual);
        if (!k)
            goto notme;
        V.eventwin = e->win;
        V.lrawkey = e->code;
        V.kqualifier = e->qual;
        unlinkmess(prev, e);
        return k;
notme:
        unlinkmess(prev, e);                    /* wrong window: away */
        goto again;
    }
}

static ULONG BLITZ_ROUTINE windowinp_c(void)
{
    return windowinp();
}

/* calcwidth - width of a character in the font (fixed #321: the index
   test is unsigned, the original's SUB.b:BMI gave the characters from
   lo+128 on tf_XSize) */
static WORD calcwidth(struct TextFont *f, UBYTE c)
{
    WORD w = f->tf_XSize;

    if ((f->tf_Flags & FPF_PROPORTIONAL) && c <= f->tf_HiChar && c >= f->tf_LoChar) {
        UBYTE i = (UBYTE)(c - f->tf_LoChar);

        w = ((WORD *)f->tf_CharSpace)[i];
        if (f->tf_CharKern)
            w += ((WORD *)f->tf_CharKern)[i];
    }
    return w;
}

/* the line editor's state */
struct ed {
    UBYTE *buf;                 /* a5 */
    WORD x;                     /* d7: cursor in the buffer */
    struct bwin *w;             /* a3 */
    struct TextFont *font;      /* a4 */
};

/* zcursor - the cursor (complement) at the cursor position */
static void zcursor(struct ed *ed)
{
    struct Library *gfxbase = V.gfxbase;
    struct RastPort *rp = ed->w->win->RPort;
    UBYTE mode = rp->DrawMode;
    WORD x0, y0, x1, y1;

    SetDrMd(rp, 3);
    x1 = calcwidth(ed->font, ed->buf[ed->x]) - 1;
    y1 = ed->font->tf_YSize - 1;
    x0 = ed->w->cx;
    y0 = ed->w->cy;
    x1 += x0;
    y1 += y0;
    if (V.underline >= 0)
        y0 = y1 - V.underline;
    RectFill(rp, x0, y0, x1, y1);
    SetDrMd(rp, mode);
}

/* update - redraw the characters from the cursor on (and a space) */
static void update(struct ed *ed)
{
    ULONG xy = *(ULONG *)&ed->w->cx;

    windowprint2(ed->buf + ed->x, (UWORD)(maxchars - ed->x));
    windowprint(32);
    *(ULONG *)&ed->w->cx = xy;
}

/* calclen - length without trailing spaces */
static UWORD calclen(struct ed *ed)
{
    WORD i = maxchars - 1;

    while (ed->buf[i] == 32 && --i != -1)       /* CMP.b:DBNE */
        ;
    return i + 1;
}

/* fill with spaces: DBF over maxchars - from - 1 */
static void blankfrom(UBYTE *buf, WORD from)
{
    UWORD n = maxchars - from - 1;

    buf += from;
    do
        *buf++ = 32;
    while (n-- != 0);
}

/* inputstr - the line editor: a0 = buffer, d0 = its length (maximum);
   returns the length of the line without trailing spaces */
static ULONG inputstr(UBYTE *buf, UWORD max)
{
    struct ed ed;
    UWORD c;
    WORD i;

    ed.buf = buf;
    maxchars = max;
    ed.w = V.prwindow;
    if (!ed.w || !ed.w->win) {
        BLITZ_RUNERR(mess7);                    /* err7 */
        return 0;
    }
    origxy = *(ULONG *)&ed.w->cx;
    ed.font = ed.w->win->RPort->Font;
    ed.x = 0;
    update(&ed);
    ed.x = V.efrom;
    if ((UWORD)ed.x >= maxchars)
        ed.x = maxchars - 1;
    for (i = 0; i < ed.x; i++)                  /* to the start position */
        ed.w->cx += calcwidth(ed.font, buf[i]);
    goto inmain2;

inmain:
    update(&ed);
inmain2:
    zcursor(&ed);
    {
        ULONG k = windowinp();

        if ((WORD)k >= 0) {
            c = k;
            goto gotone;
        }
    }
    for (;;) {                                  /* wloop */
        ULONG k;

        WaitPort(&myport);
        k = windowinp();
        if ((WORD)k >= 0) {
            c = k;
            goto gotone;
        }
        if (!V.firstmess) {
            k = windowinp();                    /* 'loop */
            if ((WORD)k >= 0) {
                c = k;
                goto gotone;
            }
            continue;
        }
        /* an event which wasn't a keypress: in editor mode, return */
        if (V.emode) {
            zcursor(&ed);
            c = 0xffff;                         /* MOVEQ #-1,d6 */
            goto doreturn;
        }
    }

gotone:
    zcursor(&ed);
    if (c < 32)
        goto lowchar;
    if (c > 126)
        goto hichar;
    if (V.kqualifier & 0x80) {                  /* right Amiga */
        if (c == 'd') {                         /* clear the line */
            blankfrom(buf, 0);
            *(ULONG *)&ed.w->cx = origxy;
            ed.x = 0;
            goto inmain;
        }
        if (c == 'y') {                         /* clear to the end */
            blankfrom(buf, ed.x);
            goto inmain;
        }
    }
    /* ascii: insert */
    for (i = maxchars; ; ) {
        i--;
        if ((UWORD)ed.x >= (UWORD)i)
            break;
        buf[i] = buf[i - 1];
    }
    buf[ed.x] = c;
    update(&ed);
    goto cursrite;

lowchar:
    if (c == 31)
        goto cursleft;
    if (c == 30)
        goto docursrite;
    if (c == 8)
        goto backspace;
    if (c == 13 || c == 10)
        goto doreturn;
    goto funnychar;

hichar:
    if (c == 127)
        goto delete;
funnychar:
    if (!V.emode)
        goto inmain2;                           /* ignore */
doreturn:
    V.eexit = c;
    V.eat = ed.x;
    windowprint(10);
    return calclen(&ed);

backspace:
    if (!ed.x)
        goto inmain2;
    ed.x--;                                     /* docursleft2 */
    ed.w->cx -= calcwidth(ed.font, buf[ed.x]);
delete:
    for (i = ed.x + 1; (UWORD)i < maxchars; i++)
        buf[i - 1] = buf[i];
    buf[i - 1] = 32;
    goto inmain;

cursleft:
    if (ed.x) {
        if (V.kqualifier & 3) {                 /* shift: to the start */
            *(ULONG *)&ed.w->cx = origxy;
            ed.x = 0;
        } else {
            ed.x--;
            ed.w->cx -= calcwidth(ed.font, buf[ed.x]);
        }
    }
    goto inmain2;

docursrite:
    if (V.kqualifier & 3) {                     /* shrite: to the end */
        WORD n = calclen(&ed), x;

        if ((UWORD)n >= maxchars)
            n--;
        ed.x = 0;
        x = (WORD)(origxy >> 16);
        while (--n >= 0)
            x += calcwidth(ed.font, buf[ed.x++]);
        ed.w->cx = x;
        goto inmain2;
    }
cursrite:
    ed.x++;
    if ((UWORD)ed.x >= maxchars) {
        ed.x--;
        goto inmain2;
    }
    ed.w->cx += calcwidth(ed.font, buf[ed.x - 1]);
    goto inmain2;
}

static ULONG BLITZ_ROUTINE inputstr_c(UBYTE *buf BL_REG(a0), UWORD max BL_REG(d0))
{
    return inputstr(buf, max);
}

/* The handlers with their BRA entries in front.  Each keeps what the
   original keeps (GCC keeps d2-d7/a2-a6 anyway). */
BLITZ_THUNK(inputstr_h, inputstr_c, "d1/a1");
BLITZ_THUNK(windowprint2_h, windowprint2_c, "d1/a1");
BLITZ_THUNK(windowprint3_h, windowprint3_c, "d1/a1");
BLITZ_ASM_BLOCK(handlers,
        "   bra.w   _inputstr_h\n"                /* -4 */
        "   .globl  _windowinp_h\n"
        "_windowinp_h:\n"                         /*  0 */
        "   movem.l d1/a0-a1,-(sp)\n"
        "   jsr     _windowinp_c\n"
        "   movem.l (sp)+,d1/a0-a1\n"
        "   rts\n"
        "   bra.w   _windowprint3_h\n"            /* -8 */
        "   bra.w   _windowprint2_h\n"            /* -4 */
        "   .globl  _windowprint_h\n"
        "_windowprint_h:\n"                       /*  0 */
        "   movem.l d1/a0-a1,-(sp)\n"
        "   jsr     _windowprint_c\n"
        "   movem.l (sp)+,d1/a0-a1\n"
        "   rts\n");
void windowinp_h(void), windowprint_h(void);

/* WindowInput / WindowOutput / _use (both) - a3 = the window object */

/**
 * @brief WindowInput Window# - Inkey$/Edit$ etc. read from a window.
 *
 * Hands windowinp_h (inputoutputlib's input handler, -4 = the line
 * editor) to inputoutputlib (setin).
 *
 * a3: the window object (blitz_string)
 */
static void BLITZ_ROUTINE doinwindow_c(void)
{
    struct bl_regs r = { .a0 = (ULONG)windowinp_h };

    V.inwindow = (struct bwin *)blitz_string;
    BLITZ_ALIBJSR(TOK_setin, r);
}
BLITZ_ALIAS(doinwindow, doinwindow_c);

/**
 * @brief WindowOutput Window# - Print/NPrint write to a window.
 *
 * Hands windowprint_h (-8 = 0-terminated string, -4 = string with
 * length, 0 = one character) to inputoutputlib (setout).
 *
 * a3: the window object (blitz_string)
 */
static void BLITZ_ROUTINE dooutwindow_c(void)
{
    struct bl_regs r = { .a0 = (ULONG)windowprint_h };

    V.prwindow = (struct bwin *)blitz_string;
    BLITZ_ALIBJSR(TOK_setout, r);
}
BLITZ_ALIAS(dooutwindow, dooutwindow_c);

static void dousewindow2(void)
{
    dooutwindow_c();
    doinwindow_c();
}

/**
 * @brief _use (Use Window) - WindowOutput and WindowInput of a window.
 *
 * a3: the window object (blitz_string)
 */
static void BLITZ_ROUTINE dousewindow_c(void)
{
    dousewindow2();
}
BLITZ_THUNK(dousewindow, dousewindow_c, "d1/a1");

/* ---------------------------------------------------------- drawing */

/* setpen2 - the window's rastport with pen, bpen and jam mode */
static struct RastPort *setpen2(struct bwin *w, UWORD pen, struct Library *gfxbase)
{
    struct RastPort *rp = w->win->RPort;

    SetAPen(rp, pen);
    SetBPen(rp, V.bpen);
    SetDrMd(rp, V.tjam);
    return rp;
}

/* scrollpen - the pens of WScroll/WPrintScroll: the B pen (ScrollRaster
   fills the area left free with it) and the draw mode as setpen2, the A
   pen left as it is (Fixed (#315): the original set it to 0) */
static struct RastPort *scrollpen(struct bwin *w, struct Library *gfxbase)
{
    struct RastPort *rp = w->win->RPort;

    SetBPen(rp, V.bpen);
    SetDrMd(rp, V.tjam);
    return rp;
}

/* The drawing commands draw into the used window with the pen given, the
   WColour background pen and the WJam mode (setpen2); they are Amiga
   mode only, and with the debugger wchk checks the window ("Uninitialized
   Window"). */

/**
 * @brief WPlot X,Y,Colour - a point in the used window.
 * @param x d0: x
 * @param y d1: y
 * @param c d2: the colour (pen)
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowplot(WORD x BL_REG(d0), WORD y BL_REG(d1), UWORD c BL_REG(d2),
                             struct bwin *w BL_REG(a1), struct Library *gfxbase BL_REG(a6))
{
    WritePixel(setpen2(w, c, gfxbase), x, y);
}

/* dowbox2 - RectFill */
static void dowbox2(struct bwin *w, UWORD c, WORD x0, WORD y0, ULONG x1, ULONG y1,
                    struct Library *gfxbase)
{
    RectFill(setpen2(w, c, gfxbase), x0, y0, x1, y1);
}

/**
 * @brief WBox X1,Y1,X2,Y2,Colour - a filled box in the used window.
 *
 * The corners are sorted (unsigned word compare), then RectFill.
 *
 * @param x0 d0: x1
 * @param y0 d1: y1
 * @param x1 d2: x2
 * @param y1 d3: y2
 * @param c d4: the colour (pen)
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowbox(ULONG x0 BL_REG(d0), ULONG y0 BL_REG(d1), ULONG x1 BL_REG(d2),
                            ULONG y1 BL_REG(d3), UWORD c BL_REG(d4),
                            struct bwin *w BL_REG(a1), struct Library *gfxbase BL_REG(a6))
{
    ULONG t;

    if ((UWORD)x0 > (UWORD)x1) {                /* EXG d0,d2 */
        t = x0; x0 = x1; x1 = t;
    }
    if ((UWORD)y0 > (UWORD)y1) {
        t = y0; y0 = y1; y1 = t;
    }
    dowbox2(w, c, x0, y0, x1, y1, gfxbase);
}

/**
 * @brief WCls Colour - clear the used window with a colour.
 *
 * RectFill 0,0,Width-1,Height-1.  Fixed (#314): the original filled from
 * y = 1.
 *
 * @param c d0: the colour (pen)
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowcls2(UWORD c BL_REG(d0), struct bwin *w BL_REG(a1),
                             struct Library *gfxbase BL_REG(a6))
{
    struct Window *win = w->win;

    dowbox2(w, c, 0, 0, (WORD)(win->Width - 1), (WORD)(win->Height - 1), gfxbase);
}

/**
 * @brief WCls - clear the used window with colour 0 (see dowcls2, #314).
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowcls(struct bwin *w BL_REG(a1), struct Library *gfxbase BL_REG(a6))
{
    dowcls2(0, w, gfxbase);
}

/**
 * @brief InnerCls Colour - clear the inside of the used window's borders.
 * @param c d0: the colour (pen)
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE doinnercls2(UWORD c BL_REG(d0), struct bwin *w BL_REG(a1),
                                 struct Library *gfxbase BL_REG(a6))
{
    struct Window *win = w->win;
    WORD x1 = win->Width - win->BorderRight - 1;
    WORD y1 = win->Height - win->BorderBottom - 1;

    dowbox2(w, c, (UBYTE)win->BorderLeft, (UBYTE)win->BorderTop, x1, y1, gfxbase);
}

/**
 * @brief InnerCls - clear the inside of the used window's borders with
 * colour 0.
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE doinnercls(struct bwin *w BL_REG(a1), struct Library *gfxbase BL_REG(a6))
{
    doinnercls2(0, w, gfxbase);
}

/**
 * @brief WEllipse X,Y,X Radius,Y Radius,Colour - an ellipse in the used
 * window (DrawEllipse).
 * @param x d0: centre x
 * @param y d1: centre y
 * @param rx d2: x radius
 * @param ry d3: y radius
 * @param c d4: the colour (pen)
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowellipse(WORD x BL_REG(d0), WORD y BL_REG(d1), ULONG rx BL_REG(d2),
                                ULONG ry BL_REG(d3), UWORD c BL_REG(d4),
                                struct bwin *w BL_REG(a1), struct Library *gfxbase BL_REG(a6))
{
    DrawEllipse(setpen2(w, c, gfxbase), x, y, rx, ry);
}

/**
 * @brief WCircle X,Y,Radius,Colour - a circle in the used window (an
 * ellipse with both radii r).
 * @param x d0: centre x
 * @param y d1: centre y
 * @param r d2: the radius
 * @param c d3: the colour (pen)
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowcircle(WORD x BL_REG(d0), WORD y BL_REG(d1), ULONG r BL_REG(d2),
                               UWORD c BL_REG(d3), struct bwin *w BL_REG(a1),
                               struct Library *gfxbase BL_REG(a6))
{
    dowellipse(x, y, r, r, c, w, gfxbase);
}

/**
 * @brief WScroll X1,Y1,X2,Y2,Delta X,Delta Y - scroll an area of the used
 * window (ScrollRaster).
 *
 * Fixed (#315): sets the B pen and the draw mode only (scrollpen); the
 * original set the A pen to 0 as well.
 *
 * @param x0 d0: x1
 * @param y0 d1: y1
 * @param x1 d2: x2
 * @param y1 d3: y2
 * @param dx d4: delta x
 * @param dy d5: delta y
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowscroll(ULONG x0 BL_REG(d0), ULONG y0 BL_REG(d1), ULONG x1 BL_REG(d2),
                               ULONG y1 BL_REG(d3), WORD dx BL_REG(d4), WORD dy BL_REG(d5),
                               struct bwin *w BL_REG(a1), struct Library *gfxbase BL_REG(a6))
{
    ScrollRaster(scrollpen(w, gfxbase), dx, dy, x0, y0, x1, y1);
}

/**
 * @brief WPrintScroll - scroll the used window if the text cursor is below
 * its inner height.
 *
 * Scrolls the inner area up so that the cursor line fits, and moves the
 * cursor up by the same amount.  Not Amiga mode only.  Errors (debugger
 * only, wchk): "Uninitialized Window".
 *
 * Fixed (#315): sets the B pen and the draw mode only (scrollpen); the
 * original set the A pen to 0 as well.
 *
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowprintscroll(struct bwin *w BL_REG(a1),
                                    struct Library *gfxbase BL_REG(a6))
{
    struct Window *win = w->win;
    WORD d = w->cy - win->GZZHeight + win->RPort->TxHeight;

    if (d <= 0)
        return;
    w->cy -= d;
    ScrollRaster(scrollpen(w, gfxbase), 0, d, 0, 0, win->GZZWidth, win->GZZHeight);
}

/**
 * @brief WLine X1,Y1,X2,Y2[,Xn,Yn...],Colour - lines through the points in
 * the used window (Move + PolyDraw).
 *
 * The point pairs are on the argument stack and are swapped in place to
 * x,y.  Errors (debugger only, wlinechk): fewer than 2 points -> "Not
 * Enough Coordinates", "Uninitialized Window".
 *
 * @param c d0: the colour (pen)
 * @param n d7: the number of points
 * @param args a2: the argument stack (the points below it)
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowline(UWORD c BL_REG(d0), UWORD n BL_REG(d7), UBYTE *args BL_REG(a2),
                             struct bwin *w BL_REG(a1), struct Library *gfxbase BL_REG(a6))
{
    struct RastPort *rp = setpen2(w, c, gfxbase);
    WORD *pts = (WORD *)(args - (WORD)(n << 2));
    WORD *p = pts;
    UWORD i = n - 1;

    do {                                        /* cswap */
        WORD t = p[0];

        p[0] = p[1];
        p[1] = t;
        p += 2;
    } while (i-- != 0);
    Move(rp, pts[0], pts[1]);
    PolyDraw(rp, (WORD)(n - 1), pts + 2);
}

/* the drawing entries are Amiga-only (+1 in !subs) and end in a graphics
   JMP: no registers to keep */

/* ------------------------------------------------- window operations */

/**
 * @brief WTitle windowtitle$,screentitle$ - the titles of the used window
 * and its screen (SetWindowTitles).
 *
 * Errors (debugger only, wchk): "Uninitialized Window".
 *
 * Copies of both strings (allocst), kept in the object; the old copies
 * are freed after SetWindowTitles.  Fixed (intended deviation, #318): the
 * original never frees them.
 *
 * @param wt d0: the window title
 * @param st d1: the screen title
 * @param lens a2: the argument stack, the string lengths below it
 * @param w a1: the used window object
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE dowtitle(const UBYTE *wt BL_REG(d0), const UBYTE *st BL_REG(d1),
                              const ULONG *lens BL_REG(a2), struct bwin *w BL_REG(a1),
                              struct Library *intbase BL_REG(a6))
{
    struct Window *win = w->win;
    const ULONG *sp = lens;
    UBYTE *wtitle, *stitle;

    wtitle = allocst(wt, BL_POPL(sp));
    stitle = allocst(st, BL_POPL(sp));
    SetWindowTitles(win, (STRPTR)wtitle, (STRPTR)stitle);
    freest(w->title);                           /* fixed, #318 */
    freest(w->stitle);
    w->title = wtitle;
    w->stitle = stitle;
}

/* the most frames WMove/WSize wait for Intuition (fixed, #320) */
#define MAXWAIT 50

/* waitwin - wait until the pair a/b of the window is x/y or no longer
   ox/oy (Intuition did the deferred MoveWindow/SizeWindow, perhaps with
   limited values), at most MAXWAIT frames (fixed, #320: the original
   waits for x/y only, without an end) */
static void waitwin(volatile WORD *a, volatile WORD *b, ULONG x, ULONG y, WORD ox, WORD oy)
{
    struct Library *gfxbase = V.gfxbase;
    UWORD n = MAXWAIT;

    while ((*a != (WORD)x || *b != (WORD)y) && *a == ox && *b == oy && n-- != 0)
        WaitTOF();
}

/**
 * @brief WMove X,Y - move the used window (MoveWindow by the difference).
 *
 * Errors (debugger only, wmovechk): "Uninitialized Window"; a negative
 * position or the window outside its screen -> "Can't move Window".
 *
 * Waits until Intuition has moved the window: until it has the new
 * position or another one than before (Intuition limits the move), at most
 * MAXWAIT frames.  Fixed (#320): the original waits only for the new
 * position, without an end if Intuition limits it.
 *
 * @param x d0: the new x (the upper word goes to MoveWindow)
 * @param y d1: the new y
 * @param w a0: the used window object
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE dowmove(ULONG x BL_REG(d0), ULONG y BL_REG(d1), struct bwin *w BL_REG(a0),
                             struct Library *intbase BL_REG(a6))
{
    volatile struct Window *win = w->win;
    WORD ox = win->LeftEdge, oy = win->TopEdge;

    MoveWindow((struct Window *)win, (x & 0xffff0000UL) | (UWORD)(x - ox),
               (y & 0xffff0000UL) | (UWORD)(y - oy));
    waitwin(&win->LeftEdge, &win->TopEdge, x, y, ox, oy);
}

/**
 * @brief WSize Width,Height - resize the used window (SizeWindow by the
 * difference).
 *
 * Errors (debugger only, wsizechk): "Uninitialized Window"; a size <= 0,
 * the window outside its screen or (fixed, #320: not in the original) a
 * window with a sizing gadget sized beyond its size limits -> "Can't Size
 * Window".
 *
 * Waits until Intuition has sized the window: until it has the new size
 * or another one than before (Intuition limits the size), at most MAXWAIT
 * frames.  Fixed (#320): the original waits only for the new size,
 * without an end if Intuition limits it.
 *
 * @param x d0: the new width (the upper word goes to SizeWindow)
 * @param y d1: the new height
 * @param w a0: the used window object
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE dowsize(ULONG x BL_REG(d0), ULONG y BL_REG(d1), struct bwin *w BL_REG(a0),
                             struct Library *intbase BL_REG(a6))
{
    volatile struct Window *win = w->win;
    WORD ow = win->Width, oh = win->Height;

    SizeWindow((struct Window *)win, (x & 0xffff0000UL) | (UWORD)(x - ow),
               (y & 0xffff0000UL) | (UWORD)(y - oh));
    waitwin(&win->Width, &win->Height, x, y, ow, oh);
}

/* newidcmp - a2 = window objects (base), d2 = maximum; RMBTRAP and
   MENUVERIFY of every window (Fixed (#310): 32 byte steps, the object
   size; the original stepped 16 bytes) */
static void newidcmp(UBYTE *objs, UWORD max, UWORD verify, UWORD rmbtrap,
                     struct Library *intbase)
{
    UWORD n = max - 1;

    do {
        struct Window *win = *(struct Window **)objs;

        if (win) {
            ULONG f;

            ((UBYTE *)&win->Flags)[1] &= ~1;    /* BCLR #0,25(a0) */
            ((UWORD *)&win->Flags)[0] |= rmbtrap;
            f = win->IDCMPFlags & ~0x2000UL;
            f |= verify;                        /* OR.w */
            ModifyIDCMP(win, f);
        }
        objs += 1 << 5;                 /* Fixed (#310): the original 16 */
    } while (n-- != 0);
}

/**
 * @brief MenusOn - the menus of all windows work again.
 *
 * Clears RMBTRAP and MENUVERIFY of every window (newidcmp).  Amiga mode
 * only.
 *
 * Fixed (#310): the original stepped through the window objects with 16
 * bytes and only `maximum` slots: half of the windows were not reached.
 *
 * @param objs a2: the window objects (base)
 * @param max d2: the maximum of window objects
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE domenuson(UBYTE *objs BL_REG(a2), UWORD max BL_REG(d2),
                               struct Library *intbase BL_REG(a6))
{
    newidcmp(objs, max, 0, 0, intbase);
}

/**
 * @brief MenusOff - switch the menus of all windows off.
 *
 * Sets RMBTRAP and MENUVERIFY of every window (newidcmp; the event reader
 * answers MENUVERIFY with MENUCANCEL).  Amiga mode only.
 *
 * Fixed (#310): the original reached only half of the windows (16 byte
 * steps).
 *
 * @param objs a2: the window objects (base)
 * @param max d2: the maximum of window objects
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE domenusoff(UBYTE *objs BL_REG(a2), UWORD max BL_REG(d2),
                                struct Library *intbase BL_REG(a6))
{
    newidcmp(objs, max, 0x2000, 1, intbase);
}

/**
 * @brief Menus On|Off - MenusOn or MenusOff.
 *
 * Fixed (#310): the original reached only half of the windows (16 byte
 * steps).
 *
 * @param on d0: <>0 = on (a word)
 * @param objs a2: the window objects (base)
 * @param max d2: the maximum of window objects
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE domenusok(UWORD on BL_REG(d0), UBYTE *objs BL_REG(a2), UWORD max BL_REG(d2),
                               struct Library *intbase BL_REG(a6))
{
    if (on)
        newidcmp(objs, max, 0, 0, intbase);
    else
        newidcmp(objs, max, 0x2000, 1, intbase);
}

/**
 * @brief WPointer Shape# - a shape as the mouse pointer of the used window.
 *
 * A sprite pointer from the first two planes of the shape (one word
 * wide), in chip memory (memlib globalloc, kept in the window object; an
 * old one is cleared and freed first); SetPointer with the shape's
 * handle as offset.  a3 = the used window object (blitz_string).  Amiga
 * mode only.
 *
 * Errors (debugger only, wpointerchk): "Uninitialized Shape",
 * "Uninitialized Window".
 *
 * @param shape a2: the shape object
 * @param xoff_reg d2: the caller's d2 (its upper word goes to SetPointer)
 * @param yoff_reg d3: the caller's d3 (its upper word goes to SetPointer)
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE dowpointer(const struct bb_shape *shape BL_REG(a2), ULONG xoff_reg BL_REG(d2),
                                ULONG yoff_reg BL_REG(d3), struct Library *intbase BL_REG(a6))
{
    struct bwin *w = (struct bwin *)blitz_string;
    const UWORD *src;
    UWORD *dst, n, pl;
    ULONG size;

    if (w->ptrdata) {                           /* pointer already there? */
        ClearPointer(w->win);
        globfree(w->ptrdata, w->ptrsize);
        w->ptrdata = NULL;
    }
    size = (UWORD)((UWORD)(shape->height + 2) << 2);
    w->ptrsize = size;
    dst = globalloc(size, MEMF_CHIP);
    w->ptrdata = dst;
    *(ULONG *)dst = 0;
    dst += 2;
    src = (const UWORD *)shape->data;
    pl = shape->planesize;
    n = shape->height - 1;
    do {
        *dst++ = *src++;
        *dst++ = *(const UWORD *)((const UBYTE *)src - 2 + (WORD)pl);
    } while (n-- != 0);
    *(ULONG *)dst = 0;
    SetPointer(w->win, w->ptrdata, shape->height, shape->width,
               (xoff_reg & 0xffff0000UL) | (UWORD)shape->handlex,
               (yoff_reg & 0xffff0000UL) | (UWORD)shape->handley);
}

/**
 * @brief WindowFont IntuiFont# - the font of the used window (SetFont).
 *
 * Amiga mode only.  Errors (debugger only, wfontchk): "Uninitialized
 * Window", an IntuiFont without font -> "Uninitialized IntuiFont".
 *
 * @param font a0: the IntuiFont object (+8 = TextFont)
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowfont(const struct bb_intuifont *font BL_REG(a0), struct bwin *w BL_REG(a1),
                             struct Library *gfxbase BL_REG(a6))
{
    SetFont(w->win->RPort, font->font);
}

/**
 * @brief WindowFont IntuiFont#,SoftStyle - font and soft style of the used
 * window (SetFont, SetSoftStyle with all style bits enabled).
 *
 * Amiga mode only.  Errors as WindowFont IntuiFont#.
 *
 * @param style d1: the soft style
 * @param font a0: the IntuiFont object (+8 = TextFont)
 * @param w a1: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowfont2(ULONG style BL_REG(d1), const struct bb_intuifont *font BL_REG(a0),
                              struct bwin *w BL_REG(a1), struct Library *gfxbase BL_REG(a6))
{
    struct RastPort *rp = w->win->RPort;

    SetFont(rp, font->font);
    SetSoftStyle(rp, style, (ULONG)-1);
}

/**
 * @brief BitMaptoWindow Bitmap#,Window# - copy a whole bitmap into a
 * window at 0,0 (BltBitMapRastPort, minterm $C0).
 *
 * Errors (debugger only, wbtowchk): "Uninitialized Window",
 * "Ininitialised BitMap".
 *
 * @param w a0: the window object
 * @param bm a1: the bitmap object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dobtow1(struct bwin *w BL_REG(a0), struct BitMap *bm BL_REG(a1),
                             struct Library *gfxbase BL_REG(a6))
{
    BltBitMapRastPort(bm, 0, 0, w->win->RPort, 0, 0, (WORD)(bm->BytesPerRow << 3),
                      (WORD)bm->Rows, 0xc0);
}

/**
 * @brief BitMaptoWindow Bitmap#,Window#,srcx,srcy,destx,desty,wid,height -
 * copy an area of a bitmap into a window.
 *
 * The coordinates come in d2-d5, width and height from the argument
 * stack; MOVE.w: the upper words of the registers stay (each value keeps
 * the upper word of the register it is moved into).  Errors as the short
 * form.
 *
 * @param sx_reg d0: the bitmap number register (upper word of srcx)
 * @param sy_reg d1: the window number register (upper word of srcy)
 * @param sx d2: srcx
 * @param sy d3: srcy
 * @param dx d4: destx
 * @param dy d5: desty
 * @param args a2: the argument stack: width, height below it
 * @param w a0: the window object
 * @param bm a1: the bitmap object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dobtow2(ULONG sx_reg BL_REG(d0), ULONG sy_reg BL_REG(d1), ULONG sx BL_REG(d2),
                             ULONG sy BL_REG(d3), ULONG dx BL_REG(d4), ULONG dy BL_REG(d5),
                             const UWORD *args BL_REG(a2), struct bwin *w BL_REG(a0),
                             struct BitMap *bm BL_REG(a1), struct Library *gfxbase BL_REG(a6))
{
    const UWORD *sp = args;
    UWORD wd = BL_POPW(sp), ht = BL_POPW(sp);

    /* MOVE.w: the upper words of the registers stay */
    BltBitMapRastPort(bm, (sx_reg & 0xffff0000UL) | (UWORD)sx, (sy_reg & 0xffff0000UL) | (UWORD)sy,
                      w->win->RPort, (sx & 0xffff0000UL) | (UWORD)dx,
                      (sy & 0xffff0000UL) | (UWORD)dy, (dx & 0xffff0000UL) | wd,
                      (dy & 0xffff0000UL) | ht, 0xc0);
}

/**
 * @brief WBlit Shape#,x,y - draw a shape into the used window.
 *
 * The shape's planes as a BitMap (mybmap), with the cookie as mask if
 * there is one (BltMaskBitMapRastPort minterm $E0, else BltBitMapRastPort
 * $C0); the position is minus the shape's handle.
 *
 * Errors (debugger only, wblitchk): "Uninitialized Window", "Ininitialised
 * Shape".
 *
 * @param xpos d1: x
 * @param ypos d2: y (its upper word also becomes that of x)
 * @param y_reg d3: the caller's d3 (its upper word becomes that of y)
 * @param w a0: the used window object
 * @param shape a2: the shape object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE dowblit(ULONG xpos BL_REG(d1), ULONG ypos BL_REG(d2), ULONG y_reg BL_REG(d3),
                             struct bwin *w BL_REG(a0), const struct bb_shape *shape BL_REG(a2),
                             struct Library *gfxbase BL_REG(a6))
{
    struct RastPort *rp = w->win->RPort;
    UBYTE *plane = shape->data;
    WORD psize = (WORD)shape->planesize;
    ULONG x, y, cookie;
    int i;

    *(UWORD *)&mybmap.BytesPerRow = shape->ebwidth;
    *(UWORD *)&mybmap.Rows = shape->height;
    *(UWORD *)&mybmap.Flags = shape->depth;
    for (i = 0; i < 8; i++) {
        mybmap.Planes[i] = plane;
        plane += psize;
    }
    y = (y_reg & 0xffff0000UL) | (UWORD)(ypos - (UWORD)shape->handley);
    x = (ypos & 0xffff0000UL) | (UWORD)(xpos - (UWORD)shape->handlex);
    cookie = (ULONG)shape->cookie;
    if (cookie)
        BltMaskBitMapRastPort(&mybmap, 0, 0, rp, x, y, (WORD)shape->width, (WORD)shape->height,
                              0xe0, (PLANEPTR)cookie);
    else
        BltBitMapRastPort(&mybmap, 0, 0, rp, x, y, (WORD)shape->width, (WORD)shape->height, 0xc0);
}

/**
 * @brief PositionSuperBitMap x,y - the view of a super bitmap window.
 *
 * ScrollLayer by the difference to the last position (kept in the window
 * object).
 *
 * @param x d0: x
 * @param y d1: y
 * @param w a1: the used window object
 * @param layersbase a6: the layers base
 */
void BLITZ_ROUTINE _showsuper(WORD x BL_REG(d0), WORD y BL_REG(d1), struct bwin *w BL_REG(a1),
                                struct Library *layersbase BL_REG(a6))
{
    WORD ox = w->sbx, oy = w->sby;

    w->sbx = x;
    w->sby = y;
    ScrollLayer(0, w->win->RPort->Layer, (WORD)(x - ox), (WORD)(y - oy));
}

/**
 * @brief GetSuperBitMap - copy the window's contents into its super bitmap
 * (SyncSBitMap).
 * @param w a0: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE _windowtobitmap(struct bwin *w BL_REG(a0),
                                     struct Library *gfxbase BL_REG(a6))
{
    SyncSBitMap(w->win->RPort->Layer);
}

/**
 * @brief PutSuperBitMap - copy the super bitmap into the window
 * (CopySBitMap).
 * @param w a0: the used window object
 * @param gfxbase a6: the graphics base
 */
void BLITZ_ROUTINE _bitmaptowindow(struct bwin *w BL_REG(a0),
                                     struct Library *gfxbase BL_REG(a6))
{
    CopySBitMap(w->win->RPort->Layer);
}

/* ------------------------------------------------ opening, closing */

/**
 * @brief CloseWindow Window# (and _free) - close a window.
 *
 * Under Forbid: replies the messages of this window at the port, clears
 * pr_WindowPtr if it is this window, ClearMenuStrip, UserPort = 0 (the
 * port is shared), CloseWindow; then frees the events of this window and
 * the title copies of the object (fixed, #318: the original keeps them).
 * a3 = the window object (blitz_string); nothing happens if it is not
 * open.
 *
 * Fixed (intended deviation, #322): the original replies all messages of
 * the port and frees the whole event list (unlinkall): the events of the
 * other windows were lost.
 *
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE freewindow(struct Library *intbase BL_REG(a6))
{
    struct bwin *w = (struct bwin *)blitz_string;
    struct Window *win = w->win;
    struct Node *n, *next;

    if (!win)
        return;
    Forbid();
    /* only the messages of this window (fixed, #322) */
    for (n = myport.mp_MsgList.lh_Head; (next = n->ln_Succ) != NULL; n = next)
        if (((struct IntuiMessage *)n)->IDCMPWindow == win) {
            Remove(n);
            ReplyMsg((struct Message *)n);
        }
    if (THISPROC->pr_WindowPtr == win)
        THISPROC->pr_WindowPtr = NULL;
    if (win->MenuStrip)
        ClearMenuStrip(win);
    w->win = NULL;
    win->UserPort = NULL;
    CloseWindow(win);
    Permit();
    unlinkwin(win);
    freest(w->title);                           /* fixed, #318 */
    freest(w->stitle);
    w->title = w->stitle = NULL;
}

/* the end of Window/WindowTags: our port, window number, cursor origin */
static void windowopened(struct bwin *w, struct Window *win, UWORD num,
                         struct Library *intbase)
{
    win->UserPort = &myport;
    WUD(win)->num = num;
    /* orgx, orgy = BorderLeft, BorderTop (one word) */
    *(UWORD *)&WUD(win)->orgx = *(UWORD *)&win->BorderLeft;
    if (win->Flags & WFLG_GIMMEZEROZERO)
        *(UWORD *)&WUD(win)->orgx = 0;
    *(ULONG *)&w->cx = 0;
    *(ULONG *)&w->sbx = 0;
    ((UBYTE *)&w->cx)[1] = WUD(win)->orgx;
    ((UBYTE *)&w->cy)[1] = WUD(win)->orgy;
    ModifyIDCMP(win, V.idcmp);
}

/* Window - a3 = the object, a1 = used screen, a0 = gadget list, d6 =
   offset of the used window, d0 = object offset (number << 5), sbm = the
   super bitmap of the form with BitMap# (0 for the others; fixed #319:
   the original kept the last one in bmapbase for every later Window) */
/* barpens - the screen's bar pens (DrawInfo BARDETAILPEN, BARBLOCKPEN) in
   pens[0], pens[1]: 1 on intuition V39 and later when the DrawInfo has
   them, else 0 (pens not set) */
static int barpens(struct Screen *scr, UBYTE pens[2], struct Library *intbase)
{
    struct DrawInfo *dri;
    int r = 0;

    if (intbase->lib_Version < 39 || !scr)
        return 0;
    dri = GetScreenDrawInfo(scr);
    if (!dri)
        return 0;
    if (dri->dri_NumPens > BARBLOCKPEN) {
        pens[0] = (UBYTE)dri->dri_Pens[BARDETAILPEN];
        pens[1] = (UBYTE)dri->dri_Pens[BARBLOCKPEN];
        r = 1;
    }
    FreeScreenDrawInfo(scr, dri);
    return r;
}

static void openwindow(struct bwin *w, UWORD objoff, ULONG flags, const UBYTE *title,
                       UBYTE dpen, UBYTE bpen, ULONG *glist, struct Screen **scr,
                       WORD usedoff, const ULONG *lens, struct BitMap *sbm,
                       struct Library *intbase)
{
    struct NewWindow *nw = &anewwindow;
    const WORD *sp = (const WORD *)lens;
    struct Window *win;
    UWORD num;
    UBYTE bar[2];
    int newlook = 0;

    *(struct bwin **)(blitz_globals + usedoff) = w;     /* set used window! */
    num = objoff >> 5;
    freewindow(intbase);
    nw->MinWidth = nw->MinHeight = 0;
    nw->MaxWidth = nw->MaxHeight = 0;
    nw->DetailPen = dpen;
    nw->BlockPen = bpen;
    nw->FirstGadget = (struct Gadget *)*glist;
    if (sizelimitsok) {
        nw->MinWidth = sizelimits.minw;
        nw->MinHeight = sizelimits.minh;
        nw->MaxWidth = sizelimits.maxw;
        nw->MaxHeight = sizelimits.maxh;
    }
    nw->LeftEdge = BL_POPW(sp);
    nw->TopEdge = BL_POPW(sp);
    nw->Width = BL_POPW(sp);
    nw->Height = BL_POPW(sp);
    if (V.idcmp & 0x10)                         /* MOUSEMOVE: REPORTMOUSE */
        flags |= 0x200;
    if (flags & 0x80) {                         /* super bitmap */
        nw->BitMap = sbm;
        flags |= 0x20000;
    }
    nw->Flags = flags;
    nw->Title = allocst(title, *(const ULONG *)((const UBYTE *)lens - 12));
    nw->Screen = *scr;
    nw->Type = (*scr)->Flags & 15;
    /* fixed (#1383): new-look menus when the pens are the screen's bar
       pens (V39 and later), so that the new look paints the panel as the
       old look would and only the check mark and the Amiga key change (to
       the screen's images in the bar's pens); the original opened every
       window without WA_NewLookMenus, and the old-look images keep their
       own pens (a black box with a grey check on the Workbench's white
       panel).  Other pens and Kickstart 1.x/2.x keep the old look.
       Extension (#1389): the pens -1,-1 become the bar pens there; below
       V39 they stay -1 and Intuition takes the screen's pens */
    if (barpens(nw->Screen, bar, intbase)) {
        if (dpen == 0xFF && bpen == 0xFF) {     /* extension (#1389) */
            nw->DetailPen = bar[0];
            nw->BlockPen = bar[1];
        }
        newlook = nw->DetailPen == bar[0] && nw->BlockPen == bar[1];
    }
    if (newlook) {                              /* fixed (#1383) */
        static const struct TagItem newlooktags[] = {
            { WA_NewLookMenus, TRUE }, { TAG_DONE, 0 } };

        win = OpenWindowTagList(nw, newlooktags);
    } else {
        win = OpenWindow(nw);
    }
    w->win = win;
    if (!win) {
        freest(nw->Title);                      /* fixed, #318 */
        BLITZ_RUNERR(mess1);                    /* err1 */
        return;
    }
    w->title = nw->Title;                       /* freed at the close (#318) */
    windowopened(w, win, num, intbase);
    blitz_string = (UBYTE *)w;                  /* MOVE.l (a7)+,a3 */
    dousewindow2();
}

/* the three forms: d1 = flags, d2 = title, d3/d4 = pens */

/**
 * @brief Window Window#,X,Y,Width,Height,Flags,Title$,Dpen,Bpen,GadgetList# -
 * open a window with a gadget list.
 *
 * Closes the window object first, then opens the window on the used
 * screen with the static NewWindow (SizeLimits if on, flag $80 = super
 * bitmap, REPORTMOUSE if the IDCMP has MOUSEMOVE), gives it the shared
 * port and the DefaultIDCMP, and makes it the used, input and output
 * window.  X, Y, Width and Height come from the argument stack.  a3 =
 * the window object (blitz_string).  Amiga mode only.
 *
 * Errors: OpenWindow fails -> "Couldn't Open Window" (err1).
 *
 * The title is copied (allocst) and freed when the window is closed
 * (fixed, intended deviation, #318: the original never frees it).
 * Fixed (#319): flag $80 gets no bitmap in this form; the original used
 * the bitmap of the last Window with BitMap#.
 * Fixed (#1383): on V39 and later a window whose Dpen and Bpen are the
 * screen's bar pens opens with new-look menus (WA_NewLookMenus); the
 * original's old-look menus drew the check mark and the Amiga key in
 * their own pens.
 * Extension (#1389): Dpen and Bpen -1,-1 give a window in the Workbench's
 * look on every Kickstart: on V39 and later the screen's bar pens (with
 * new-look menus), below V39 the screen's pens, which Intuition takes for
 * -1 (Kickstart 1.3: 0,1, blue on white; 2.x: 0,1, light on black).  The
 * original passes -1 on every Kickstart.
 *
 * @param objoff d0: the object offset (window number << 5)
 * @param flags d1: the window flags
 * @param title d2: the title
 * @param dpen d3: the detail pen
 * @param bpen d4: the block pen
 * @param glist a0: the gadget list object
 * @param scr a1: the used screen object
 * @param usedoff d6: the offset of the used window in the globals
 * @param lens a2: the argument stack (position, size, title length)
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE dowindow(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                              const UBYTE *title BL_REG(d2), UBYTE dpen BL_REG(d3),
                              UBYTE bpen BL_REG(d4), ULONG *glist BL_REG(a0),
                              struct Screen **scr BL_REG(a1), WORD usedoff BL_REG(d6),
                              const ULONG *lens BL_REG(a2), struct Library *intbase BL_REG(a6))
{
    openwindow((struct bwin *)blitz_string, objoff, flags, title, dpen, bpen, glist, scr,
               usedoff, lens, NULL, intbase);
}

/**
 * @brief Window Window#,X,Y,Width,Height,Flags,Title$,Dpen,Bpen - open a
 * window without gadgets.
 *
 * As the form with GadgetList#, with the empty gadget list (V.zero).
 * Fixed (#319): flag $80 gets no bitmap in this form; the original used
 * the bitmap of the last Window with BitMap#.
 *
 * @param objoff d0: the object offset (window number << 5)
 * @param flags d1: the window flags
 * @param title d2: the title
 * @param dpen d3: the detail pen
 * @param bpen d4: the block pen
 * @param scr a1: the used screen object
 * @param usedoff d6: the offset of the used window in the globals
 * @param lens a2: the argument stack (position, size, title length)
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE dowindow2(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                               const UBYTE *title BL_REG(d2), UBYTE dpen BL_REG(d3),
                               UBYTE bpen BL_REG(d4),
                               struct Screen **scr BL_REG(a1), WORD usedoff BL_REG(d6),
                               const ULONG *lens BL_REG(a2), struct Library *intbase BL_REG(a6))
{
    openwindow((struct bwin *)blitz_string, objoff, flags, title, dpen, bpen, &V.zero, scr,
               usedoff, lens, NULL, intbase);
}

/**
 * @brief Window Window#,X,Y,Width,Height,Flags,Title$,Dpen,Bpen,GadgetList#,BitMap# -
 * open a window with a gadget list and a super bitmap.
 *
 * As the form with GadgetList#; the pens come from the stack
 * (-10/-12(a2)), a4 = the bitmap object, the super bitmap of flag $80 of
 * this window only (fixed #319: the original kept it in bmapbase for the
 * later windows too).
 *
 * @param objoff d0: the object offset (window number << 5)
 * @param flags d1: the window flags
 * @param title d2: the title
 * @param glist a0: the gadget list object
 * @param scr a1: the used screen object
 * @param usedoff d6: the offset of the used window in the globals
 * @param lens a2: the argument stack (position, size, pens, title length)
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE dowindow3(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                               const UBYTE *title BL_REG(d2), ULONG *glist BL_REG(a0),
                               struct Screen **scr BL_REG(a1), WORD usedoff BL_REG(d6),
                               const ULONG *lens BL_REG(a2), struct Library *intbase BL_REG(a6))
{
    const UWORD *sp = (const UWORD *)lens;

    openwindow((struct bwin *)blitz_string, objoff, flags, title, (UBYTE)sp[-5], (UBYTE)sp[-6],
               glist, scr, usedoff, lens, (struct BitMap *)blitz_locals, intbase);
}

/* tagpen - the pen a tag of the list gives (its low byte; as
   GetTagData: the first one, TAG_MORE/TAG_SKIP/TAG_IGNORE followed),
   $FF without the tag (Intuition's default -1) */
static UBYTE tagpen(const struct TagItem *t, Tag tag)
{
    for (;; t++) {
        if (t->ti_Tag == TAG_DONE)
            return 0xFF;
        if (t->ti_Tag == TAG_MORE) {
            t = (const struct TagItem *)t->ti_Data;
            if (!t)
                return 0xFF;
            t--;
        } else if (t->ti_Tag == TAG_SKIP) {
            t += t->ti_Data;
        } else if (t->ti_Tag == tag) {
            return (UBYTE)t->ti_Data;
        }
    }
}

/* WindowTags - d1 = flags, d2 = title (copied), screen, then the user
   tags behind the four fixed ones.  Extension (#1389): on V39 and later,
   when the user tags give the pens -1,-1 (WA_DetailPen and WA_BlockPen
   both $FF or not given), WA_DetailPen/WA_BlockPen with the screen's bar
   pens go in front of the list, as Window does for -1,-1 */
static void opentags(struct bwin *w, UWORD objoff, ULONG flags, const UBYTE *title, ULONG len,
                     struct Screen **scr, WORD usedoff, struct Library *intbase)
{
    UBYTE *wtitle = allocst(title, len);
    struct Window *win;
    UWORD num;
    UBYTE bar[2];

    *(struct bwin **)(blitz_globals + usedoff) = w;     /* set used window! */
    num = objoff >> 5;
    freewindow(intbase);
    tags.flags.ti_Data = flags;
    tags.title.ti_Data = (ULONG)wtitle;
    tags.screen.ti_Data = (ULONG)*scr;
    if (tagpen(tags.user, WA_DetailPen) == 0xFF && tagpen(tags.user, WA_BlockPen) == 0xFF
        && barpens(*scr, bar, intbase)) {       /* extension (#1389) */
        struct TagItem pens[3] = {
            { WA_DetailPen, bar[0] }, { WA_BlockPen, bar[1] },
            { TAG_MORE, (ULONG)&tags.flags } };

        win = OpenWindowTagList(NULL, pens);
    } else {
        win = OpenWindowTagList(NULL, &tags.flags);
    }
    w->win = win;
    if (!win) {
        freest(wtitle);                         /* fixed, #318 */
        BLITZ_RUNERR(mess1);                    /* err1 */
        return;
    }
    w->title = wtitle;                          /* freed at the close (#318) */
    windowopened(w, win, num, intbase);
    blitz_string = (UBYTE *)w;
    dousewindow2();
}

/**
 * @brief WindowTags Window#,Flags,Title$ - open a window with OpenWindowTagList.
 *
 * Closes the window object first; the tags are WA_Flags, WA_Title (a copy
 * of the title), WA_CustomScreen (the used screen), WA_NewLookMenus, then
 * the user tags.  The window gets the shared port and the DefaultIDCMP and
 * becomes the used, input and output window.  a3 = the window object
 * (blitz_string).  Amiga mode only.
 *
 * Errors: OpenWindowTagList fails -> "Couldn't Open Window" (err1).
 *
 * Fixed (#316): the user tags are ended with TAG_DONE; the original wrote
 * none and took over the user tags of the last WindowTags.  The title copy is freed when the window is
 * closed (fixed, #318: the original never frees it).
 * Extension (#1389): when the user tags give no WA_DetailPen and
 * WA_BlockPen (or both -1), the window gets on intuition V39 and later
 * the screen's bar pens, as Window with -1,-1; the original left the
 * pens to Intuition (the screen's pens 0,1).
 *
 * @param objoff d0: the object offset (window number << 5)
 * @param flags d1: the window flags
 * @param title d2: the title
 * @param scr a1: the used screen object
 * @param usedoff d6: the offset of the used window in the globals
 * @param lens a2: the argument stack, -4 = the title length
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE dowindowtags1(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                                   const UBYTE *title BL_REG(d2),
                                   struct Screen **scr BL_REG(a1), WORD usedoff BL_REG(d6),
                                   const ULONG *lens BL_REG(a2),
                                   struct Library *intbase BL_REG(a6))
{
    tags.user[0].ti_Tag = TAG_DONE;             /* fixed, #316 */
    opentags((struct bwin *)blitz_string, objoff, flags, title, lens[-1], scr, usedoff, intbase);
}

/**
 * @brief WindowTags Window#,Flags,Title$,&TagList - open a window with a
 * tag list of the program.
 *
 * As WindowTags Window#,Flags,Title$; the list is copied up to and
 * including TAG_DONE behind the fixed tags, at most 16 entries: a longer
 * list gets TAG_MORE to its 16th pair as the 16th entry.
 *
 * Fixed (intended deviation, #317): the original copies without a limit
 * into the 32 longs of usertags.
 *
 * @param objoff d0: the object offset (window number << 5)
 * @param flags d1: the window flags
 * @param title d2: the title
 * @param tl d3: the tag list
 * @param scr a1: the used screen object
 * @param usedoff d6: the offset of the used window in the globals
 * @param lens a2: the argument stack, -4 = the title length
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE dowindowtags3(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                                   const UBYTE *title BL_REG(d2), const ULONG *tl BL_REG(d3),
                                   struct Screen **scr BL_REG(a1), WORD usedoff BL_REG(d6),
                                   const ULONG *lens BL_REG(a2),
                                   struct Library *intbase BL_REG(a6))
{
    struct TagItem *d = tags.user;
    ULONG tag;

    do {
        tag = tl[0];
        if (d == &tags.user[15] && tag != TAG_DONE) {
            /* the last entry: the rest of the list (fixed, #317) */
            d->ti_Tag = TAG_MORE;
            d->ti_Data = (ULONG)tl;
            break;
        }
        d->ti_Tag = tag;
        d->ti_Data = tl[1];
        tl += 2;
        d++;
    } while (tag);
    /* DIFF (K): the original keeps the title length with MOVE.l -(a2),
       -(a7) / MOVE.l (a7)+,(a2)+ in the 4 bytes behind the TAG_DONE pair
       of the caller's list (a2 = the list) and reads it back there; the C
       version takes it from the argument stack and writes nothing */
    opentags((struct bwin *)blitz_string, objoff, flags, title, lens[-1], scr, usedoff, intbase);
}

/**
 * @brief WindowTags Window#,Flags,Title$,Tag,Data[,Tag,Data...] - open a
 * window with tag pairs.
 *
 * As WindowTags Window#,Flags,Title$; the pairs come from the argument
 * stack, then TAG_DONE (its data not set).
 *
 * No limit for the 16 user tags in the command (the pairs come from the
 * argument stack in reverse order and cannot be linked with TAG_MORE as
 * in the &TagList form, #317).  Errors (debugger only, wtagschk): more
 * than 15 pairs -> "Too Many Tags" (Fixed (#961): the original has no
 * check and writes behind the user tags).
 *
 * @param objoff d0: the object offset (window number << 5)
 * @param flags d1: the window flags
 * @param title d2: the title
 * @param n d7: the number of tag pairs
 * @param scr a1: the used screen object
 * @param usedoff d6: the offset of the used window in the globals
 * @param lens a2: the argument stack: the title length, then the pairs
 * @param intbase a6: the intuition base
 */
void BLITZ_ROUTINE dowindowtags2(UWORD objoff BL_REG(d0), ULONG flags BL_REG(d1),
                                   const UBYTE *title BL_REG(d2), UWORD n BL_REG(d7),
                                   struct Screen **scr BL_REG(a1), WORD usedoff BL_REG(d6),
                                   const ULONG *lens BL_REG(a2),
                                   struct Library *intbase BL_REG(a6))
{
    const ULONG *sp = lens;
    ULONG len = BL_POPL(sp);
    struct TagItem *d = tags.user;

    while (n-- != 0) {                          /* DBRA d7 */
        d->ti_Tag = BL_POPL(sp);
        d->ti_Data = BL_POPL(sp);
        d++;
    }
    d->ti_Tag = TAG_DONE;                       /* data not set */
    opentags((struct bwin *)blitz_string, objoff, flags, title, len, scr, usedoff, intbase);
}

/* ------------------------------------------------------ init, finit */

/**
 * @brief init - the shared message port and the defaults.
 *
 * One message port for all windows (signal of the program's task), the
 * empty event list, the default IDCMP, pens, cursor and size limits;
 * keeps the old pr_WindowPtr for finit.
 *
 * @param gfx a0: the graphics base
 * @param intb a1: the intuition base
 * @return d0: the port's address (the init value, #long)
 */
static ULONG BLITZ_ROUTINE codeinit(struct Library *gfx BL_REG(a0), struct Library *intb BL_REG(a1))
{
    struct List *l = &myport.mp_MsgList;

    V.gfxbase = gfx;
    intbase_g = intb;
    oldwptr = THISPROC->pr_WindowPtr;
    l->lh_TailPred = (struct Node *)l;          /* the list header */
    l->lh_Head = (struct Node *)&l->lh_Tail;
    l->lh_Tail = NULL;
    myport.mp_SigTask = FindTask(NULL);
    myport.mp_SigBit = AllocSignal(-1);
    myport.mp_Flags = 0;                        /* myact: PA_SIGNAL */
    V.firstmess = NULL;
    V.nextmess = &V.firstmess;
    *(ULONG *)&V.eventgnum = (ULONG)-1;         /* + high word of eventwin */
    LONGAT(menunum) = (ULONG)-1;                /* + itemnum */
    V.subnum = -1;
    V.prwindow = NULL;
    V.outkey = 0;
    V.eventwin = NULL;
    V.kqualifier = 0;
    V.underline = -1;
    V.emode = 0;
    V.efrom = 0;
    V.eexit = 0;
    V.fpen = 1;
    V.bpen = 0;
    V.tjam = 1;
    V.outmwin = NULL;
    V.linw = 0;
    sizelimits.minw = 128;
    sizelimits.minh = 64;
    sizelimits.maxw = -1;
    sizelimits.maxh = -1;
    sizelimitsok = -1;
    LONGAT(evmousex) = 0;
    return (ULONG)&myport;
}

/**
 * @brief finit - free the port's signal, restore the old pr_WindowPtr.
 */
static void BLITZ_ROUTINE codefinit(void)
{
    FreeSignal(myport.mp_SigBit);
    THISPROC->pr_WindowPtr = oldwptr;
}


/* ------------------------------------------- error checks (debugger only) */

BLITZ_ERRCHK_MESSAGE(mess2, "Uninitialized Screen");
BLITZ_ERRCHK_MESSAGE(mess3, "Uninitialized Window");
BLITZ_ERRCHK_MESSAGE(mess4, "Uninitialized IntuiFont");
BLITZ_ERRCHK_MESSAGE(mess5, "Not Enough Coordinates");
BLITZ_ERRCHK_MESSAGE(mess8, "Uninitialized Shape");
BLITZ_ERRCHK_MESSAGE(mess10, "Can't move Window");
BLITZ_ERRCHK_MESSAGE(mess11, "Can't Size Window");
BLITZ_ERRCHK_MESSAGE(mess12, "Ininitialised Shape");
BLITZ_ERRCHK_MESSAGE(mess13, "Ininitialised BitMap");
BLITZ_ERRCHK_MESSAGE(idcmpmess, "IDCMP must not be 0");
BLITZ_ERRCHK_MESSAGE(tagsmess, "Too Many Tags");          /* fixed, #961 */

/* wchk - a1 = used window, open */
static void BLITZ_ERRCHK wchk_c(const ULONG *w BL_REG(a1))
{
    if (!*w)
        BLITZ_RUNERR(mess3);
}

/* wfontchk - and a0 = an IntuiFont with font */
static void BLITZ_ERRCHK wfontchk_c(const ULONG *w BL_REG(a1),
                                    const struct bb_intuifont *font BL_REG(a0))
{
    if (!*w)
        BLITZ_RUNERR(mess3);
    else if (!font->font)
        BLITZ_RUNERR(mess4);
}

/* wlinechk - at least 2 points (d7, unsigned word) */
static void BLITZ_ERRCHK wlinechk_c(UWORD n BL_REG(d7), const ULONG *w BL_REG(a1))
{
    if (n < 2)
        BLITZ_RUNERR(mess5);
    else if (!*w)
        BLITZ_RUNERR(mess3);
}

/* wpointerchk - a2 = shape, a3 = window */
static void BLITZ_ERRCHK wpointerchk_c(const struct bb_shape *shape BL_REG(a2))
{
    if (!shape->width)
        BLITZ_RUNERR(mess8);
    else if (!*(const ULONG *)blitz_string)
        BLITZ_RUNERR(mess3);
}

/* wmovechk - a0 = used window; new position >= 0 and the window inside
   its screen (unsigned word compares) */
static void BLITZ_ERRCHK wmovechk_c(UWORD x BL_REG(d0), UWORD y BL_REG(d1),
                                    struct Window **w BL_REG(a0))
{
    struct Window *win = *w;

    if (!win) {
        BLITZ_RUNERR(mess3);
        return;
    }
    if ((WORD)x < 0 || (WORD)y < 0) {
        BLITZ_RUNERR(mess10);
        return;
    }
    if ((UWORD)(x + win->Width) > (UWORD)win->WScreen->Width
        || (UWORD)(y + win->Height) > (UWORD)win->WScreen->Height)
        BLITZ_RUNERR(mess10);
}

/* wsizechk - size > 0 and the window inside its screen; fixed (#320, not
   in the original): a window with a sizing gadget inside its size limits
   (Intuition limits only such a window, and WSize would wait for a size
   it never gets; MaxWidth/MaxHeight $FFFF: no limit) */
static void BLITZ_ERRCHK wsizechk_c(UWORD x BL_REG(d0), UWORD y BL_REG(d1),
                                    struct Window **w BL_REG(a0))
{
    struct Window *win = *w;

    if (!win) {
        BLITZ_RUNERR(mess3);
        return;
    }
    if ((WORD)x <= 0 || (WORD)y <= 0) {
        BLITZ_RUNERR(mess11);
        return;
    }
    if ((UWORD)(x + win->LeftEdge) > (UWORD)win->WScreen->Width
        || (UWORD)(y + win->TopEdge) > (UWORD)win->WScreen->Height) {
        BLITZ_RUNERR(mess11);
        return;
    }
    if ((win->Flags & WFLG_SIZEGADGET)
        && (x < (UWORD)win->MinWidth || x > (UWORD)win->MaxWidth
            || y < (UWORD)win->MinHeight || y > (UWORD)win->MaxHeight))
        BLITZ_RUNERR(mess11);
}

static void BLITZ_ERRCHK idcmpchk_c(ULONG f BL_REG(d0))
{
    if (!f)
        BLITZ_RUNERR(idcmpmess);
}

/* wblitchk - a0 = window, a2 = shape */
static void BLITZ_ERRCHK wblitchk_c(const ULONG *w BL_REG(a0),
                                   const struct bb_shape *shape BL_REG(a2))
{
    if (!*w)
        BLITZ_RUNERR(mess3);
    else if (!shape->width)
        BLITZ_RUNERR(mess12);
}

/* wbtowchk - a0 = window, a1 = bitmap (word at 62) */
static void BLITZ_ERRCHK wbtowchk_c(const ULONG *w BL_REG(a0), const UBYTE *bm BL_REG(a1))
{
    if (!*w)
        BLITZ_RUNERR(mess3);
    else if (!*(const UWORD *)(bm + 62))
        BLITZ_RUNERR(mess13);
}

/* wtagschk - WindowTags ...,Tag,Data...: d7 = the number of pairs, at
   most 15 (the 16 user tags and TAG_DONE; fixed #961, the original has
   no check) */
static void BLITZ_ERRCHK wtagschk_c(UWORD n BL_REG(d7))
{
    if (n > 15)
        BLITZ_RUNERR(tagsmess);
}

/* the original checks change d6/d7, a1/a2 (wmovechk, wsizechk); the C
   checks keep d0-d1/a0-a1 */
BLITZ_ERRCHK_THUNK(windowslib_wchk, wchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(wfontchk, wfontchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(wlinechk, wlinechk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(wpointerchk, wpointerchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(wmovechk, wmovechk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(wsizechk, wsizechk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(idcmpchk, idcmpchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(wblitchk, wblitchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(wbtowchk, wbtowchk_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(wtagschk, wtagschk_c, "d0-d1/a0-a1");
