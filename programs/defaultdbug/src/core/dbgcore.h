/*
 * dbgcore.h - the OS-free core of the debugger module defaultdbug: the
 * editor's line list and token list as the module reads them, detokenising
 * a line into a bounded buffer, the column of a statement, the history of
 * executed statements, the level test, the rows of the window's text
 * model and the growth of the window.  No AmigaOS header: built for the module (m68k) and for the host
 * tests (programs/defaultdbug/tests/host).
 *
 * The layouts are the ones of the editor and the compiler (on the Amiga
 * fixed, asserted in ../main.c): a line item (programs/ted/src/core/
 * tedcore.h, programs/blitz2/src/structs.h struct editem), a node of the
 * token list (debuglib's struct toke) and the 8-byte record the compiler
 * writes behind every TRAP #1 (compile.c debugstuff: the item, the offset
 * of the statement from the item's start, the distance to the next record).
 */
#ifndef DBGCORE_H
#define DBGCORE_H

#include <stddef.h>
#include <stdint.h>

#include "../dbgmodel.h"

/* a line of the editor's text: next/prev NULL at the ends of the list */
struct dbg_item {
    struct dbg_item *next;
    struct dbg_item *prev;
    uint8_t numchars;
    uint8_t chars[];            /* tokenised, 0 terminated */
};

/* a node of the editor's token list */
struct dbg_tok {
    struct dbg_tok *next;
    uint16_t num;
    char name[];
};

/* the record behind a TRAP #1 */
struct dbg_rec {
    struct dbg_item *item;
    uint16_t off;               /* from the item's start (chars at DBG_CHARS) */
    int16_t dist;
};

#define DBG_CHARS ((unsigned)offsetof(struct dbg_item, chars))

/* longest detokenised line kept (a longer one is cut) */
#define DBG_LINEMAX 400

/* the first byte of a literal character (spec editor/literal-characters) */
#define DBG_LITHI 0x90

/* the token name of number num (bit 15 clear), "?????" if the list has
   none (as debuglib) */
const char *dbg_tokname(const struct dbg_tok *toks, unsigned num);

/* src (0 terminated) as text into dst (at most cap - 1 characters and a 0):
   a token as its name, the pair $90 cc as cc, the codes 26-31 as the
   umlauts ä ö ü Ä Ö Ü (Latin-1).  *col (if col) = the column of the
   byte offset stop in src (the characters made from the bytes before it;
   -1 if src ends before it).  Returns the length written. */
size_t dbg_detoke(const struct dbg_tok *toks, const uint8_t *src, char *dst, size_t cap,
                  int stop, int *col);

/* the token numbers of Include and XInclude in the list (0 if none) */
struct dbg_inctoks {
    unsigned inc, xinc;
};
void dbg_findinc(const struct dbg_tok *toks, struct dbg_inctoks *it);

/* where the statement of record r is in its line.  A statement of an
   included file names the Include line with an offset into the include
   buffer: on a line with an Include/XInclude token, an offset outside the
   line or behind the first such token is one of the included file.  An
   offset outside a line without one (the records at the program's end)
   has no place.  Returns the byte offset in the line's chars,
   DBG_OFF_INCLUDED or DBG_OFF_NONE. */
#define DBG_OFF_INCLUDED (-1)
#define DBG_OFF_NONE (-2)
int dbg_recoff(const struct dbg_rec *r, const struct dbg_inctoks *it);

/* ------------------------------------------------------------ history */

#define DBG_RING 1024           /* entries (the original's 4096 bytes) */

/* the ring as the state handler writes it: pos = byte index (multiple of
   4) of the newest entry, count = entries written (at most DBG_RING) */
struct dbg_hist {
    const struct dbg_rec *const *ring;
    unsigned pos;               /* byte index of the newest entry */
    unsigned count;
    unsigned view;              /* 0 = the newest (current), k = k back */
};

/* the record shown (view); NULL if the ring is empty */
const struct dbg_rec *dbg_hist_rec(const struct dbg_hist *h);
/* one back / forward; 0 moved, -1 at the end of the buffer (not moved) */
int dbg_hist_back(struct dbg_hist *h);
int dbg_hist_fwd(struct dbg_hist *h);

/* ------------------------------------------------------------ level */

/* the state handler's level test (the assembler of ../main.c does the
   same): go on without a stop when a level is set and the program's stack
   pointer is below it (inside a For loop, a Gosub, a procedure) */
static inline int dbg_level_go(uint32_t level, uint32_t a7)
{
    return level != 0 && a7 < level;
}

/* ------------------------------------------------------------ the rows */

/* the first column shown of a line of len characters with the mark at
   column mcol (-1: none), in a row of cols cells of which the mark takes
   one: 0 if all fits, else the part that holds the mark near the middle */
int dbg_hscroll(int len, int mcol, int cols);

/* the source rows of the text model for record r shown as kind (DBGM_CUR
   or DBGM_HIST): nrows rows (at most DBGM_ROWS - 1), the shown line in row
   (nrows - 1) / 2 and the lines around it, each cut to cols cells.
   Rows without a line are DBGM_EMPTY.  r NULL: all rows empty. */
void dbg_rows(struct dbgm *m, int nrows, int cols, const struct dbg_rec *r, int kind,
              const struct dbg_tok *toks, const struct dbg_inctoks *it);

/* the message row (row nrows): text cut to cols */
void dbg_msgrow(struct dbgm *m, int nrows, int cols, const char *text);

/* drawing without clearing first (#1424): a row's text replaces the old
   one with its background, and behind it only the cells are cleared that
   the row covered before.  cells: what each row covers on the screen */
struct dbg_drawn {
    short cells[DBGM_ROWS];
};

/* the whole text area was cleared: no row covers anything */
void dbg_drawn_reset(struct dbg_drawn *d);

/* row number r is drawn as row: *cells is what it covers now (the text and
   the mark's cell; an empty row 0), the result the number of cells to
   clear behind them */
int dbg_rowtail(struct dbg_drawn *d, int r, const struct dbgm_row *row, int *cells);

/* ------------------------------------------------------------ the size */

/* growing the window for its text.  MoveWindow and SizeWindow are
   deferred: Intuition carries them out later (Kickstart 1.3 at its next
   input event, after several traced lines), and until then the window
   keeps its old box.  The box asked for is kept while it is pending, and
   a further request is computed from it, not from the window (#1387) */
struct dbg_grow {
    int pend;                   /* a request not yet carried out */
    int top, h;                 /* the top edge and height asked for */
};

/* the window with top edge top and height h (as Intuition has them) to
   the height need, at most the screen's height sh, its bottom inside the
   screen: the deltas for MoveWindow (*dmove) and SizeWindow (*dsize).
   Returns 1 when there is something to ask for (the request is then
   pending), 0 when the window is (or will be) high enough */
int dbg_grow_ask(struct dbg_grow *g, int top, int h, int need, int sh, int *dmove, int *dsize);

/* the window's box changed by other means (NEWSIZE, a new window):
   nothing pending */
static inline void dbg_grow_reset(struct dbg_grow *g)
{
    g->pend = 0;
}

/* ------------------------------------------------------------ the gadgets */

/* the gadget row: IDs 1 to DBG_NGAD in this order (design D7) */
#define DBG_NGAD 10
extern const char *const dbg_glabel[DBG_NGAD];

/* the window's title, and while the pointer is over gadget i (0-based)
   dbg_title[i + 1]: the title with a short help for it (static strings:
   Intuition keeps the pointer) */
#define DBG_TITLE "Blitz Debugger"
extern const char *const dbg_title[DBG_NGAD + 1];

/* a gadget's box in the window */
struct dbg_box {
    int16_t l, t, w, h;
};

/* the gadget under the point x, y: its index, -1 for none */
int dbg_hit(const struct dbg_box *b, int n, int x, int y);

#endif
