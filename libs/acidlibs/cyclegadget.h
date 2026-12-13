/*
 * cyclegadget.h - clearing the text area of a cycling text gadget, shared
 * by gadgetslib (Redraw) and windowslib (a click on the gadget).
 *
 * A text gadget with "|" in its text (gadgetslib TextGadget) is as wide as
 * its widest part; cycling changes only the IntuiText's IText, and
 * RefreshGList draws the new part over the old one.  Fixed (intended
 * deviation, #1381): the text area of the gadget (its box without the
 * margins of the IntuiText, which hold the border) is cleared to pen 0
 * before the redraw, so a shorter part leaves no tail of a longer one.
 *
 * The including file defines INTUITION_BASE_NAME as `intbase` (with
 * __NOLIBBASE__) and includes <proto/intuition.h>.
 */
#ifndef BB2_ACIDLIBS_CYCLEGADGET_H
#define BB2_ACIDLIBS_CYCLEGADGET_H

#include <intuition/intuition.h>

/**
 * @brief Whether a gadget is a text gadget that a click cycles: a
 * gadgetslib boolean gadget ("bL") with a text, in no button group and
 * no toggle gadget (the gadgets windowslib's notbuttongad cycles).
 *
 * @param g the gadget.
 * @return nonzero for such a gadget.
 */
static inline int cyclegad_is(const struct Gadget *g)
{
    const UWORD *ud = (const UWORD *)&g->UserData;

    return (g->GadgetType & GTYP_GTYPEMASK) == GTYP_BOOLGADGET
        && ud[0] == ('b' << 8 | 'L') && ud[1] == 0
        && g->GadgetText && !(g->Activation & GACT_TOGGLESELECT);
}

/**
 * @brief Clear the text area of a cycling text gadget to pen 0 (fixed
 * (#1381): before its redraw).
 *
 * The area is the gadget's box (positions and sizes relative to the
 * window as Intuition computes them, GZZ gadgets in the border layer of a
 * GIMMEZEROZERO window) without the IntuiText's LeftEdge/TopEdge on each
 * side.  Drawn as an Image without data (PlanePick 0, PlaneOnOff 0):
 * Intuition only, from Kickstart 1.2 on.
 *
 * @param g the gadget (cyclegad_is).
 * @param w the window it is in.
 * @param intbase intuition.library.
 */
static inline void cyclegad_clear(const struct Gadget *g, struct Window *w,
                                  struct Library *intbase)
{
    const struct IntuiText *it = g->GadgetText;
    struct RastPort *rp = w->RPort;
    struct Image im = { 0 };
    WORD cw = w->Width, ch = w->Height;
    WORD left = g->LeftEdge, top = g->TopEdge, wd = g->Width, ht = g->Height;

    if (w->Flags & WFLG_GIMMEZEROZERO) {
        if (g->GadgetType & GTYP_GZZGADGET) {
            rp = w->BorderRPort;
        } else {
            cw = w->GZZWidth;
            ch = w->GZZHeight;
        }
    }
    if (g->Flags & GFLG_RELRIGHT)
        left += cw - 1;
    if (g->Flags & GFLG_RELBOTTOM)
        top += ch - 1;
    if (g->Flags & GFLG_RELWIDTH)
        wd += cw;
    if (g->Flags & GFLG_RELHEIGHT)
        ht += ch;
    wd -= it->LeftEdge + it->LeftEdge;
    ht -= it->TopEdge + it->TopEdge;
    if (wd <= 0 || ht <= 0 || !rp)
        return;
    im.Width = wd;
    im.Height = ht;
    DrawImage(rp, &im, left + it->LeftEdge, top + it->TopEdge);
}

#endif
