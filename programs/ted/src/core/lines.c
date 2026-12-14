/*
 * lines.c - chunk 02 core (ted.s 1016-1980): see lines.h.
 *
 * Cursor up/down, insert/delete/join/split/return, top/bottom,
 * gotolined0/gd03 and the block operations kill/save/load/copy/forget.
 * The UI part of the chunk (escape, beepem, gadget, extmenu, menu, new) is
 * in src/edit.c.
 *
 * Handlers are `void name(void)` with asm a4 = thisitem at the entry.
 * Word arithmetic as in the asm: bcs/bcc/bhi/bls compare unsigned (UWORD
 * casts), blt/bgt/bmi/bpl signed (WORD casts).  Line numbers are
 * curstop + cursy (16 bit).  The block walk registers a5/d6/d5 of the asm
 * are a local struct bcur (fileio.h) of each block operation, passed to
 * bloksetup/getbchar.
 */
#include "tedcore.h"
#include "hooks.h"
#include "state.h"
#include "fileio.h"
#include "lines.h"
#include "loadsave.h"
#include "services.h"
#include "tokit.h"
#include "lineedit.h"
#include "keymap.h"
#include "literal.h"

/* line number of the cursor: move curstop,dN / add cursy,dN (16 bit) */
static UWORD curline(void)
{
    return (UWORD)(curstop + cursy);
}

/* bsr blokfix, plus: did it end in blokdis (no block any more)?  Join,
   Split and Block Copy then leave the block bounds alone (fixed #346:
   the original adjusts them further, a ghost block).  blokfix itself is
   chunk 06 (lineedit.c); whether it reached blokdis is seen at bstx,
   which blokdis always sets to -1 (bstx is not read by blokfix). */
static BOOL blokfix_dis(void)
{
    WORD save = bstx;
    BOOL dis;

    bstx = 0;
    blokfix();
    dis = bstx == -1;
    if (!dis)
        bstx = save;
    return dis;
}

/* ted.s:1041 cursdown */
void cursdown(void)
{
    struct item *cur = thisitem;
    UWORD line;

    if (qualifier & 3) {
        /* Shift: page down */
        line = (UWORD)(curstop + cursy + edrows);
        if (line < numlines) {                  /* bcs gotolined02 */
            gotolined02(line);
            return;
        }
        gotolined02((UWORD)(numlines - 1));
        return;
    }
    /* .skip */
    if (cur->nextitem) {
        cursdownok(cur->nextitem);              /* bne cursdownok */
        return;
    }
    beepem();                                   /* falls through into beepem */
}

/* ted.s:1058 cursdownok */
void cursdownok(struct item *next)
{
    thisitem = next;
    movecdown();                                /* falls through into movecdown */
}

/* ted.s:1061 movecdown */
void movecdown(void)
{
    if ((UWORD)(curstop + edrows) >= numlines) {    /* bcc godown */
        godown();
        return;
    }
    if ((UWORD)(cursy + 1 + vscmarg) < edrows) {    /* bcs godown */
        godown();
        return;
    }
    curstop++;
    scrupall();
    showbotitem();                              /* bra showbotitem */
}

/* ted.s:1074 cursup */
void cursup(void)
{
    struct item *cur = thisitem;
    UWORD line;

    if (qualifier & 3) {
        /* Shift: page up */
        line = curline();
        if (line >= edrows) {                   /* bcc .skip2 */
            gotolined02((UWORD)(line - edrows)); /* .skip2 */
            return;
        }
        gotolined02(0);
        return;
    }
    /* .skip */
    if (!cur->lastitem) {
        beepem();                               /* beq beepem */
        return;
    }
    cursupok(cur->lastitem);
}

/* the part of cursup (ted.s:1089ff) behind the test for a previous line;
   a function of its own as cursdownok (NEW for #1377: joinup) */
void cursupok(struct item *prev)
{
    thisitem = prev;
    if (curstop == 0 || cursy > vscmarg) {      /* beq goup / bhi goup */
        goup();
        return;
    }
    curstop--;
    scrdownall();
    showtopitem();                              /* bra showtopitem */
}

/* ted.s:1098 markindent - calulate indented block */
void markindent(void)
{
    struct item *cur = thisitem, *it;
    const UBYTE *p = cur->chars;
    WORD indent, ind;
    UWORD top, bot;

    if (*p == 0) {
        beepem();                               /* beq beepem */
        return;
    }
    indent = -1;
    do                                          /* .loop */
        indent++;
    while (*p++ == 32);
    /* .find - find above bits */
    it = cur;
    top = curline();
    bot = top;
    /* .uploop: beq tests Z of `move d1,d2` / `subq #1,d1` */
    while (top != 0) {
        it = it->lastitem;
        p = it->chars;
        ind = -1;
        do                                      /* .loop2 */
            ind++;
        while (*p++ == 32);
        if (p[-1] != 0 && ind < indent)         /* tst.b -(a0) / blt .dodown */
            break;
        /* .upline */
        top--;
    }
    /* .dodown - find down bits */
    it = cur;
    for (;;) {                                  /* .doloop */
        if (!it->nextitem)
            break;                              /* beq .downdone */
        it = it->nextitem;
        p = it->chars;
        ind = -1;
        do                                      /* .loop3 */
            ind++;
        while (*p++ == 32);
        if (p[-1] != 0 && ind < indent)         /* blt .downdone */
            break;
        /* .downline */
        bot++;
    }
    /* .downdone - d1 = top of block, d2 = bottom */
    btopy = top;
    btopx = 0;
    bboty = bot;
    bbotx = (WORD)(chcols - 1);
    bloken();
    showall();                                  /* bra showall */
}

/* ted.s:1153 insertline */
void insertline(void)
{
    struct item *cur = thisitem, *newl, *prev;

    newl = allocnull();
    if (!newl)
        outmem();                               /* beq outmem */
    allalt = (UWORD)-1;
    blokadj(curline());
    numlines++;
    prev = cur->lastitem;
    if (prev) {
        prev->nextitem = newl;
        newl->lastitem = prev;
    } else
        firstitem = newl;                       /* .skip */
    /* .skip2 */
    newl->nextitem = cur;
    cur->lastitem = newl;
    thisitem = newl;
    scrolldown(cursy);                          /* move cursy,d7 / bra scrolldown */
}

/* ted.s:1173 deleteline */
void deleteline(void)
{
    struct item *cur = thisitem, *next, *prev;
    UWORD line;

    allalt = (UWORD)-1;
    if (bboty != (UWORD)-1) {
        /* adjust block (survey-02 H).  Fixed (#353) survey-02 I.6: the
           original ends a one line block as bboty = -1 (clr bboty, then
           both -1) without blokdis: the block menu items, the "Block"
           status and bstx stayed.  The deleted line was the whole block:
           blokdis. */
        line = curline();
        if (line < btopy)                       /* bcs .skip0z */
            goto skip0z;
        if (line > bboty)                       /* bhi .skip0 */
            goto skip0;
        if (btopy == bboty) {
            blokdis();
            goto skip0;
        }
        bboty--;                                /* now >= btopy: .skip0 */
        goto skip0;
skip0z:
        btopy--;
        bboty--;
    }
skip0:
    next = cur->nextitem;
    if (!next) {
        freelast();                             /* beq freelast */
        return;
    }
    numlines--;
    prev = cur->lastitem;
    freethis();                                 /* frees thisitem = a4 */
    next->lastitem = prev;
    if (prev)
        prev->nextitem = next;                  /* .skip */
    else
        firstitem = next;
    /* .skip2 */
    thisitem = next;
    scrollup(cursy);                            /* move cursy,d7 */
    showbotitem();                              /* bra showbotitem */
}

/* ted.s:1208 freelast */
void freelast(void)
{
    struct item *cur = thisitem, *prev;

    prev = cur->lastitem;
    if (!prev) {
        freeonly();                             /* beq freeonly */
        return;
    }
    numlines--;
    freethis();
    thisitem = prev;
    enditem = prev;
    prev->nextitem = NULL;
    if (curstop != 0) {
        curstop--;
        scrollup(cursy);
        scrdownall();                           /* survey-02 I.17: both blits */
        showtopitem();                          /* bra showtopitem */
        return;
    }
    /* .skip */
    scrollup(cursy);
    goup();                                     /* bra goup */
}

/* ted.s:1226 freeonly.  Fixed (#1006): the new empty line is allocated
   before the only line is freed; without memory outmem reports it and the
   line stays (the original freed it first and allocfirst's afirst2
   ignored a failed allocnull: first/end/thisitem kept pointing at the
   freed line). */
void freeonly(void)
{
    struct item *item = allocnull();

    if (!item)
        outmem();
    freethis();
    memalt = (UWORD)-1;                         /* allocnull came last */
    firstitem = item;                           /* allocfirst: afirst2, cls */
    enditem = item;
    thisitem = item;
    cls();
}

/* the work of join (below) without its `bra showall` (NEW for #1377: joindown/
   joinup draw less).  FALSE: nothing changed (no next line or too long:
   beeped).  TRUE: joined; *at = the join column (the end of the text of
   the current line, the original's len). */
static BOOL joinwork(WORD *at)
{
    struct item *cur = thisitem, *next, *old, *after;
    UBYTE *row, *buf, *p;
    WORD len, width;
    UWORD line, size;

    if (!cur->nextitem) {
        beepem();                               /* beq beepem */
        return FALSE;
    }
    next = cur->nextitem;
    litrow_sync();                              /* NEW: literal characters */
    litclear();
    row = chmap + chloc;
    len = (WORD)chcols;
    for (;;) {                                  /* .loop */
        len--;
        if (len < 0)                            /* bmi .skip */
            break;
        if (row[len] != 32)
            break;
    }
    /* .skip */
    len++;                                      /* offset for join! */

    /* the joined line in charbuff2 (.loop2 - .skip3; the original builds
       it after the block adjustment, which does not use it) */
    buf = charbuff2;
    for (width = 0; width < len; width++) {     /* .loop2 */
        UBYTE l = litat(row + width);           /* NEW: marked (literal.h) */

        if (l)
            litput(buf + width, l);
        else
            buf[width] = row[width];
    }
    p = buf + len;
    if (tokenise) {
        /* .skip2a.  Fixed (#355) survey-02 I.3: the original's detok has no
           length check and can run past charbuff3, the end of TED's
           buffer block */
        p = detok(next->chars, p, charbuff4);
    } else if (haslit(next->chars)) {
        /* NEW: a literal character as one marked column (literal.h) */
        p = detolit(next->chars, p, charbuff4);
    } else {
        const UBYTE *s = next->chars;

        while (*s && p < charbuff4 - 1)         /* .loop3 */
            *p++ = *s++;
        *p = 0;
    }
    /* Fixed (#1005): the original goes on with a line longer than chcols
       and charstobuff drops everything behind column 128 without notice.
       Refused with the beep, before anything changes */
    if (p - buf > (WORD)chcols) {
        beepem();
        return FALSE;
    }
    /* NEW (literal characters, design D4a): the joined line is made here
       (charstobuff writes only charbuff and the scratch row; the block
       adjustment below does not use them); when a literal character does
       not fit its bytes (TED_LITLIMIT), refused with the beep as above */
    while (p < charbuff3)
        *p++ = 32;
    size = charstobuff(charbuff2);
    if (littrunc) {
        beepem();
        return FALSE;
    }
    allalt = (UWORD)-1;

    if (bboty != (UWORD)-1) {
        /* block adjust (survey-02 H) */
        line = curline();
        if (line >= bboty)                      /* bcc .sskip */
            goto sskip;
        line++;
        if (line == btopy)
            goto nexttop;
        if (line < btopy)                       /* bcs .sskip2 */
            goto sskip2;
        if (line == bboty)
            goto nextbot;
        goto sskip3;
nexttop:
        if (line == bboty)
            goto nextboth;
        btopx = (WORD)(btopx + len);
        goto sskip4;
nextbot:
        if (line == btopy)                      /* dead (survey-02 I.18) */
            goto nextboth;
        bbotx = (WORD)(bbotx + len);
        if (blokfix_dis())                      /* fixed #346 */
            goto sskip;
        goto sskip3;
nextboth:
        width = (WORD)(bbotx - btopx);
        btopx = (WORD)(btopx + len);
        bbotx = (WORD)(btopx + width);
sskip4:
        /* Fixed (#346) survey-02 I.5: the original goes on to btopy--/
           bboty-- after blokfix ended in blokdis: bboty = -2, a ghost
           block to the end of the text */
        if (blokfix_dis())
            goto sskip;
sskip2:
        btopy--;
sskip3:
        bboty--;
    }
sskip:
    /* .skip3 .skip4: the line made above */
    cur = makeline(cur, size);
    old = cur->nextitem;                        /* = a5 */
    after = old->nextitem;
    if (after) {
        cur->nextitem = after;
        after->lastitem = cur;
    } else {
        /* .end */
        enditem = cur;
        cur->nextitem = NULL;
    }
    /* .done.  Fixed (#364) survey-02 I.1: the original frees with size
       numchars, not numchars + lenitem (`moveq #0,d0 / add.b
       numchars(a1),d0`, "was move.b") - 8-16 bytes lost per join; here
       the size freethis uses (as a word).  Fixed (#365) survey-02 I.2:
       the original frees a label line without mforget2 - the label column
       keeps a node pointing to the freed line; here the label test of
       freethis. */
    {
        const UBYTE *lp = old->chars;

        while (*lp == ' ')
            lp++;
        if (*lp == label)
            mforget2();
    }
    size = (UWORD)(lenitem + old->numchars);
    memalt = size;
    ted_free(old, size);
    numlines--;
    *at = len;
    return TRUE;
}

/* ted.s:1229 join */
void join(void)
{
    WORD at;

    if (joinwork(&at))
        showall();                              /* bra showall */
}

/* NEW (#1377): the screen after joinwork for Del and Backspace: the
   joined row and the rows below one up, as deleteline scrolls, instead of
   join's showall.  A block that joinwork ended (blokdis) loses its fill
   on every row: then showall. */
static void joinshow(BOOL hadblock)
{
    if (hadblock && bboty == (UWORD)-1) {
        showall();
        return;
    }
    eraserow(cursy);
    showthisitem();
    if ((UWORD)(cursy + 1) < edrows) {          /* the next line was shown */
        scrollup((UWORD)(cursy + 1));
        showbotitem();
    }
}

/* the cursor on the join column; horizpos's limit is chcols - 1 as that
   of Shift+cursor right (gl_lastcol) */
static void joinpos(WORD at)
{
    if ((UWORD)at >= chcols)
        at = (WORD)(chcols - 1);
    horizpos(at);
}

/* NEW (#1377) key 127: Del behind the text of a line (getline leaves only
   then, and only if there is a next line) joins the next line as Amiga+J;
   the cursor goes to the join column.  Too long: joinwork beeps, nothing
   changes. */
void joindown(void)
{
    BOOL hadblock = bboty != (UWORD)-1;
    WORD at;

    if (!thisitem->nextitem)
        return;
    if (!joinwork(&at))
        return;
    joinshow(hadblock);
    if (at < (WORD)(cursoff + cursx))
        joinpos(at);
}

/* NEW (#1377) key 8: Backspace at column 0 (getline leaves only then, and
   only if there is a previous line) joins the line to the previous one as
   Amiga+J on that line; the cursor goes to the join column.  Too long:
   joinwork beeps and the cursor goes back down to the line. */
void joinup(void)
{
    BOOL hadblock = bboty != (UWORD)-1;
    WORD at;

    if (!thisitem->lastitem)
        return;
    cursupok(thisitem->lastitem);
    if (!joinwork(&at)) {
        cursdownok(thisitem->nextitem);
        return;
    }
    joinshow(hadblock);
    joinpos(at);
}

/* the work of split (below) without its `bra showall` (NEW for #1377: the line
   break of Return draws less).  Returns the new line (the part from the
   cursor on); thisitem = the current line (the part before it). */
static struct item *splitwork(void)
{
    struct item *cur = thisitem, *newl, *next;
    UBYTE *p, *row;
    const UBYTE *s;
    UWORD col, line, width, len;

    allalt = (UWORD)-1;
    col = (UWORD)(cursoff + cursx);
    if (bboty != (UWORD)-1) {
        /* block adjust (survey-02 H) */
        line = curline();
        if (line > bboty)                       /* bhi .sskip */
            goto sskip;
        if (line == bboty)
            goto sonbot;
        if (line < btopy)                       /* bcs .sskip2 */
            goto sskip2;
        if (line != btopy)
            goto sinmid;
        /* .sontop */
        if (line == bboty)                      /* dead: line < bboty here */
            goto sonboth;
        if (col > (UWORD)btopx)                 /* bhi .sinmid */
            goto sinmid;
        btopx = (WORD)(btopx - col);
        goto sskip2;
sonbot:
        if (line == btopy)
            goto sonboth;
        if (col > (UWORD)bbotx)                 /* bhi .sskip */
            goto sskip;
sskip3:
        bbotx = (WORD)(bbotx - col);
        goto sinmid;
sonboth:
        if (col > (UWORD)bbotx)                 /* bhi .sskip */
            goto sskip;
        if (col > (UWORD)btopx)                 /* bhi .sskip3 */
            goto sskip3;
        width = (UWORD)(bbotx - btopx);
        btopx = (WORD)(btopx - col);
        bbotx = (WORD)(btopx + width);
        /* Fixed (#346) survey-02 I.5: the original goes on to btopy++/
           bboty++ after blokfix ended in blokdis (not reached here as far
           as checked: btopx only gets smaller) */
        if (blokfix_dis())
            goto sskip;
sskip2:
        btopy++;
sinmid:
        bboty++;
    }
sskip:
    litrow_sync();                              /* NEW: literal characters */
    litclear();
    p = charbuff2;
    row = chmap + chloc;
    if (col >= chcols)
        ORIG_HAZARD("split: cursor column >= chcols (one byte behind the chmap row)");
    do {                                        /* .loop */
        UBYTE l = litat(row + col);             /* NEW: marked (literal.h) */

        if (l)
            litput(p, l);
        else
            *p = row[col];
        p++;
        row[col] = 32;
        litrow_set(col, 0);
        col++;
    } while (col < chcols);                     /* bcs .loop */
    while (p < charbuff3)                       /* .loop3 */
        *p++ = 32;
    /* .skipit */
    cur = makeline(cur, charstobuff(row));
    len = charstobuff(charbuff2);
    newl = alloc2((UWORD)(len + lenitem), TED_MEMF_PUBLIC);
    newl->numchars = (UBYTE)len;
    p = newl->chars;
    s = charbuff;
    while ((*p++ = *s++) != 0)                  /* .loop2 */
        ;
    /* survey-02 I.16: no remember for a label line */
    newl->lastitem = cur;
    next = cur->nextitem;
    if (next) {
        next->lastitem = newl;
        newl->nextitem = next;
    } else {
        /* .end */
        enditem = newl;
        newl->nextitem = NULL;
    }
    /* .skip */
    cur->nextitem = newl;
    numlines++;
    return newl;
}

/* ted.s:1313 split */
void split(void)
{
    splitwork();
    showall();                                  /* bra showall */
}

/* ted.s:1424ff (return .skip2 to the end): the cursor to column 0 of the
   new line newl after the current one, which has been linked in; the
   screen scrolls the rows below the current one down, or at the bottom
   margin the rows above it up */
static void return_down(struct item *newl)
{
    UWORD oldrows, oldpix, rows;

    thisitem = newl;
    cursx = 0;
    if (cursoff != 0) {
        cursoff = 0;
        refresh();
    }
    /* .skip4 */
    showhprop();
    if ((UWORD)(cursy + 1 + vscmarg) >= edrows) {   /* bcs .skip3 */
        curstop++;
        /* scroll only the rows above the new line: edrows/pixrows
           changed temporarily (asm: saved on the stack) */
        oldrows = edrows;
        rows = (UWORD)(cursy + 1);              /* d0 */
        edrows = rows;
        oldpix = pixrows;
        pixrows = (UWORD)((ULONG)rows * fontmul);   /* mulu fontmul,d0 */
        scrupall();
        pixrows = oldpix;
        edrows = oldrows;
        return;
    }
    /* .skip3 */
    scrolldown((UWORD)(cursy + 1));
    movecdown();                                /* bra movecdown */
}

/* NEW (#1377): Return with text from the cursor on breaks the line there
   (splitwork, as Shift+Return) and moves the cursor to column 0 of the new
   line (return_down, as Return).  Drawn: the current row again, the new
   one in the row return_down opens; a block that splitwork ended loses
   its fill on every row: then showall.  A new line that starts with a
   label tells the label column (remember, as makeline does). */
static void breakline(void)
{
    BOOL hadblock = bboty != (UWORD)-1;
    struct item *newl = splitwork();
    const UBYTE *lp = newl->chars;

    while (*lp == ' ')
        lp++;
    if (*lp == label)
        remember(newl);
    eraserow(cursy);
    showthisitem();
    return_down(newl);
    showthisitem();
    if (hadblock && bboty == (UWORD)-1)
        showall();
}

/* ted.s:1402 return */
void return_(void)
{
    struct item *cur = thisitem, *newl, *next;

    if (qualifier & 3) {
        split();                                /* bne split */
        return;
    }
    /* NEW (#1377): text from the cursor on: the line is broken there and
       the cursor goes to the new line.  Otherwise (at or behind the end of
       the text, an empty line) the original's new empty line, the same
       result. */
    if (!gl_restblank()) {
        breakline();
        return;
    }
    newl = allocnull();
    if (!newl)
        outmem();                               /* beq outmem */
    allalt = (UWORD)-1;
    blokadj((UWORD)(curline() + 1));
    numlines++;
    next = cur->nextitem;
    if (!next) {
        cur->nextitem = newl;
        newl->lastitem = cur;
        enditem = newl;
    } else {
        /* .skip */
        next->lastitem = newl;
        cur->nextitem = newl;
        newl->nextitem = next;
        newl->lastitem = cur;
    }
    /* .skip2 */
    return_down(newl);
}

/* NEW (#1378): lines the text scrolls per notch of the mouse wheel */
#define WHEELLINES 3

/* NEW (#1378, #1386): the text area drawn after curstop moved from
   `oldtop` (thisitem, cursy, curstop already the new ones, the rows on the
   screen those of `oldtop`): by fewer rows than the text area has, one
   scroll of all the rows (scrupn/scrdownn) and the new rows drawn
   (showbotitems/showtopitems); by a screen or more: showall.  The same
   picture as showall */
static void showmoved(UWORD oldtop)
{
    UWORD n;

    if (curstop > oldtop) {
        n = (UWORD)(curstop - oldtop);
        if (n < edrows) {
            scrupn(n);
            showbotitems(n);
            return;
        }
    } else if (curstop < oldtop) {
        n = (UWORD)(oldtop - curstop);
        if (n < edrows) {
            scrdownn(n);
            showtopitems(n);
            return;
        }
    } else
        return;
    showall();
}

/* NEW (#1378): the text `lines` lines up (> 0, towards its end) or down
   (< 0), as far as there are lines beyond the screen; the cursor stays in
   its screen row and column, on the line that comes there.  Drawn with
   one scroll of all the rows and the new rows (showmoved) */
static void wheelscroll(LONG lines)
{
    struct item *item = thisitem;
    ULONG n = 0;
    UWORD oldtop;

    if (lines > 0) {
        while (n < (ULONG)lines && curstop + n + edrows < numlines && item->nextitem) {
            item = item->nextitem;
            n++;
        }
    } else {
        while (n < (ULONG)-lines && curstop > n && item->lastitem) {
            item = item->lastitem;
            n++;
        }
    }
    if (!n)
        return;
    thisitem = item;
    oldtop = curstop;
    if (lines > 0)
        curstop = (UWORD)(curstop + n);
    else
        curstop = (UWORD)(curstop - n);
    showmoved(oldtop);
}

/* NEW (#1378) event EV_WHEELDOWN: the text WHEELLINES lines up per
   notch, the notches already queued behind this one taken with it
   (wheelqueued, hooks.h: down counts +1, up -1), so that a fast spin
   scrolls once by all of them (wheelscroll) */
void wheeldown(void)
{
    wheelscroll((LONG)WHEELLINES * (1 + wheelqueued()));
}

/* NEW (#1378) event EV_WHEELUP: the text WHEELLINES lines down per
   notch, the queued notches as in wheeldown */
void wheelup(void)
{
    wheelscroll((LONG)WHEELLINES * (wheelqueued() - 1));
}

/* ted.s:1453 top */
void top(void)
{
    gotolined0(0);
}

/* ted.s:1456 bottom */
void bottom(void)
{
    gotolined0((UWORD)(numlines - 1));
}

/* ted.s:1490 gotolined0 - move to line pointed at by d0 */
struct item *gotolined0(UWORD line)
{
    /* move #-1,-(a7): change hprop.  `clr cursoff` is commented out in
       the asm (survey-02 I.12). */
    cursx = 0;
    return gd03(line, -1);
}

/* ted.s:1495 gotolined02 */
struct item *gotolined02(UWORD line)
{
    return gd03(line, 0);                       /* clr -(a7): leave hprop, falls into gd03 */
}

/* ted.s:1496 gd03 */
struct item *gd03(UWORD line, WORD flag)
{
    struct item *it = thisitem;                 /* asm: a4 (= thisitem at all callers) */
    UWORD oldtop = curstop;                     /* move d1,-(a7) */
    UWORD at = (UWORD)(curstop + cursy);        /* d1: line of `it` */
    UWORD newtop, limit, lasttop;

    if (line != at) {
        /* survey-02 I.13: no range check - a target >= numlines
           walks over the NULL at the end of the list (no caller passes one) */
        if (line >= at) {                       /* bcc .skip2 */
            do {                                /* .skip2 */
                at++;
#ifdef TED_HOST
                if (!it->nextitem) {
                    /* host-only guard: the asm reads on from address 0 */
                    ORIG_HAZARD("gd03: target line behind the end of the list");
                    break;
                }
#endif
                it = it->nextitem;
            } while (at != line);
        } else {
            do {                                /* .loop */
                at--;
#ifdef TED_HOST
                if (!it->lastitem) {
                    ORIG_HAZARD("gd03: target line before the start of the list");
                    break;
                }
#endif
                it = it->lastitem;
            } while (at != line);
        }
    }
    /* .skip */
    thisitem = it;
    newtop = (UWORD)(line - vscmarg);           /* d0 (d2 = line, d1 = vscmarg) */
    if ((WORD)newtop < 0)                       /* bpl .skip3 */
        goto skip5;
    /* .skip3 */
    if (numlines <= edrows)                     /* bls .skip5 */
        goto skip5;
    limit = (UWORD)(numlines - edrows + vscmarg);   /* d3 */
    if (line < limit) {                         /* bcs .skip4 */
        /* .skip4 */
        cursy = vscmarg;
        curstop = newtop;
        goto done;
    }
    lasttop = (UWORD)(limit - vscmarg);         /* d3 */
    curstop = lasttop;
    cursy = (UWORD)(line - lasttop);
    goto done;
skip5:
    curstop = 0;
    cursy = line;
done:
    calcpos();
    /* move (a7)+,d1 / cmp curstop,d1 / bne showall.  NEW (#1386): a move
       by fewer rows than the text area has scrolls the text area and draws
       the new rows (showmoved), the same picture as showall */
    showmoved(oldtop);
    /* .noshowall */
    if (flag)                                   /* tst (a7)+ / bne showhprop */
        showhprop();
    return it;
}

/* ------------------------------------------------------------- blocks */

/* ted.s:1607 blokkill - kill the block */
void blokkill(void)
{
    struct item *cur, *next;
    UBYTE *p, *keep;
    WORD c;
    struct bcur bc;

    if (bboty == (UWORD)-1) {
        beepem();
        return;
    }
    blokop = 0;
    allalt = (UWORD)-1;
    litclear();                                 /* NEW: literal characters */
    bloksetup(&bc);
    bc.col = 0;                                 /* moveq #0,d5 */
    p = charbuff2;
    while ((UWORD)bc.col < (UWORD)btopx)        /* .loop: bcc .skip0 */
        litstore(&p, getbchar2(&bc));           /* NEW: litstore (marks) */
    /* .skip0 */
    keep = p;                                   /* move.l a0,-(a7) */
    while (bc.line < bboty) {                   /* .skip: bcc .done0 */
        next = bc.item->nextitem;
        freeupa5(bc.item);
        bc.item = next;
        bc.line++;
    }
    /* .done0 */
    /* Fixed (#354) survey-02 I.8: the original calls detoka5 also without
       tokenise (bytes >= $80 then went to findtoke, with tokens possibly
       0); getbchar2 reads chars(a5) then and needs no detoka5 */
    if (bc.line != btopy)
        blokline(bc.item);                      /* NEW: without tokenise
                                                   for a literal character */
    /* .done */
    p = keep;
    bc.col = bbotx;
    for (;;) {                                  /* .done3 */
        bc.col++;
        if ((UWORD)bc.col >= chcols)            /* bcc .done2 */
            break;
        c = getbchar2(&bc);
        bc.col--;
        litstore(&p, c);
    }
    /* .done2 */
    while (p < charbuff3)
        *p++ = 32;
    /* .done4 */
    if (btopx == 0 && (UWORD)(bbotx + 1) >= chcols) {
        freeupa5(bc.item);                      /* whole last line */
    } else {
        /* .doit */
        cur = bc.item;
        thisitem = cur;
        makefirst(cur);
    }
    /* .rest */
    blokdis();
    if (curline() < numlines) {                 /* bcs .done5 */
        /* .done5 */
        calcitem();
        showall();                              /* bra showall */
        return;
    }
    curstop = (UWORD)(numlines - 1);
    cursy = 0;
    calcitem();
    showall();
    gotolined02(curstop);                       /* bra gotolined02 */
}

/* ted.s:1671 blocksave */
void blocksave(void)
{
    if (qualifier & 3) {
        blokkill();
        showvprop();                            /* bra showvprop */
        return;
    }
    bloksave();                                 /* beq.s bloksave (falls through) */
}

/* write one byte through the asm's buffer: `move.b d0,bloktopx` writes the
   HIGH byte of the word bloktopx (harmless: the mouse anchor is the write
   buffer, survey-02 G); C writes from a local and keeps the side effect */
static void bsbyte(tedfh fh, UBYTE c)
{
    bloktopx = (WORD)((bloktopx & 0x00FF) | (c << 8));
    ted_write(fh, &c, 1);                       /* result unchecked (survey-02 I.9) */
}

/* ted.s:1677 bloksave */
void bloksave(void)
{
    const UBYTE *name;
    tedfh fh;
    WORD c;
    UWORD len;
    UBYTE *buf;
    LONG r;
    struct rdstate rd;
    struct bcur bc;

    /* cripple = 0: the full version */
    if (bboty == (UWORD)-1) {
        beepem();
        return;
    }
    name = getbname(bloktext2);
    if (!name)
        return;                                 /* asm: addq #4,a7 in getbname */
    if (!doopen(&rd, name, TED_MODE_NEWFILE))
        return;                                 /* asm: addq #4,a7 + error */
    fh = rd.fh;                                 /* d7 */
    bloksetup(&bc);                             /* a4 = thisitem */
    blokop = (UWORD)-1;
    for (;;) {
        /* .loop */
        c = getbchar(&bc);
        if (c < 0)                              /* bmi .done */
            break;
        if (c != 0) {
            /* NEW (design D6): without tokenise a text save - a literal
               character as its byte, 26-31 as the umlauts */
            if (!tokenise && !(c & TED_BLIT) && c >= 26 && c <= 31)
                c = (WORD)unmapgerms((UBYTE)c);
            bsbyte(fh, (UBYTE)c);
            continue;
        }
        /* .newline */
        bsbyte(fh, 10);
        bc.col = 0;
        for (;;) {
            /* .loop3 */
            if (bc.line >= bboty) {             /* bcs .bok */
                if (!tokenise && bc.item)
                    blokline(bc.item);          /* NEW: literal characters */
                if (tokenise) {
                    /* BUG(orig) (#350) survey-02 G: a block ending behind the
                       last text line arrives here with a5 = 0 */
                    if (!bc.item) {
                        ORIG_HAZARD("bloksave: detoka5 on a5 = 0");
#ifdef TED_HOST
                        /* host-only guard: the asm reads chars(0) */
                        bc.col = 0;
                        break;
#endif
                    }
                    detoka5(bc.item);
                    bc.col = 0;
                }
                break;                          /* bra .loop */
            }
            /* .bok: a whole line at once.  Fixed (#354) survey-02 I.8: the
               original detokenises the line also without tokenise (a
               Latin-1 character and the byte behind it became a token
               name); without tokenise the text is written from chars(a5)
               as it is, then the LF */
            if (tokenise) {
                detoka5(bc.item);
                buf = charbuff3;
                len = buf[0];
                buf[len] = 10;
                r = ted_write(fh, buf + 1, len);
            } else {
                /* NEW (design D6): a text save writes only text - tokens
                   as their names, a literal character as its byte, 26-31
                   as the umlauts (textline; dosbuff is free while
                   writing) */
                buf = textline(bc.item->chars, dosbuff, dosbuff + doslen - 1);
                *buf++ = 10;
                r = ted_write(fh, dosbuff, (LONG)(buf - dosbuff));
            }
            if (r < 0) {                        /* tst.l d0 / bpl .skip2 */
                error(error3);
                doclose(&rd);                   /* .done */
                return;
            }
            /* .skip2 */
            bc.item = bc.item->nextitem;
            bc.line++;
        }
    }
    /* .done */
    doclose(&rd);                               /* bra doclose (the rts behind
                                                   is cripple only) */
}

/* NEW (fixed #1010): the number of columns charbuff2's line shows - a
   token pair with the length of its name when the line is tokenised
   (pairs: tokenise on, as detok shows it), every other byte 1 */
static UWORD loadwidth(BOOL pairs)
{
    const UBYTE *p = charbuff2;
    UWORD w = 0;

    while (*p) {
        if (TED_ISLIT(p[0], p[1])) {            /* NEW: one column */
            w++;
            p += 2;
        } else if (pairs && (*p & 0x80) && p[1]) {
            const char *name = findtoke((UWORD)((p[0] << 8) | p[1]));

            while (*name++)
                w++;
            p += 2;
        } else {
            w++;
            p++;
        }
    }
    return w;
}

/* NEW (fixed #1010, #1012): the columns of the chmap row from `from` to
   its last character that is not a blank (the text behind the cursor) */
static UWORD tailwidth(const UBYTE *from, const UBYTE *end)
{
    const UBYTE *last = from, *p;

    for (p = from; p < end; p++)
        if ((*p & 0x7F) != ' ')
            last = p + 1;
    return (UWORD)(last - from);
}

/* NEW (fixed #1012): blanks in charbuff from dst up to chcols, so that
   charstobuff (which takes chcols bytes) takes only what blokload wrote */
static void blankfill(UBYTE *dst)
{
    while (dst < charbuff + chcols)
        *dst++ = ' ';
}

/* ted.s:1738 blokload - load block from disk.  Fixed (#375): readline
   returns RL_FULL for a line cut at the end of charbuff2 (the original
   returned "no eol" and the load stopped there as at the end of the
   file); RL_FULL is not RL_NOEOL, so the load goes on with the rest.
   Fixed (#1013): the line without end is read as text (rd.rawnoeol), as
   the original's readline left it: blalldone tokenises it with the tail
   (charstobuff), and tokit would destroy token pairs readline made.
   Fixed (#1010): the original appends the file's first line to the text
   in front of the cursor column without a check: a line of up to 256
   characters (wider than the row of the character map; numchars wraps
   from 255 on).  When the cursor column is above 0 and the column and
   the first line's shown width (with tokenise on as detok shows it) are
   more than chcols - for a file of one line without LF (done2) also with
   the text behind the cursor - the load is refused with the beep before
   anything changes; at column 0 the line is the one readline gives, as
   before.
   Fixed (#1012): the original appends the text behind the cursor to the
   last loaded line (done4, done2) and charstobuff cuts both at 128
   characters without notice; when they do not fit together, the line
   stays as it is and the text behind the cursor gets a line of its own,
   as for a file that ends with LF.  And charstobuff took 128 bytes of
   charbuff where blokload wrote fewer: the bytes behind them, left from
   the first line or older, were appended to the line behind the block;
   charbuff is filled with blanks up to 128. */
void blokload(void)
{
    struct item *cur, *newl;
    const UBYTE *name;
    UBYTE *src, *dst, *endp, *keep;
    UWORD col, i, len, t;
    ULONG l;
    int r;
    struct rdstate rd;

    blokop = 0;
    name = getbname(bloktext);
    if (!name)
        return;                                 /* asm: addq #4,a7 in getbname */
    cur = thisitem;
    if (!doopen(&rd, name, TED_MODE_OLDFILE))
        return;
    rd.rawnoeol = TRUE;                         /* fixed #1013 */
    if (fillbuff(&rd) == 0) {
        doclose(&rd);                           /* beq doclose */
        return;
    }
    litrow_sync();                              /* NEW: literal characters */
    litclear();
    src = chmap + chloc;
    endp = src + chcols;
    col = (UWORD)(cursoff + cursx);
    /* Fixed (#1010): the first line is read before anything changes (the
       original set mousealt/allalt and bloktopx/bloktopy first) */
    r = readline(&rd, &len);
    if (col > 0) {
        ULONG w = (ULONG)col + loadwidth(tokenise && r != RL_NOEOL);
        ULONG nlit = 0;

        if (r == RL_NOEOL)
            w += tailwidth(src + col, endp);    /* done2: the line and the tail */
        for (i = 0; i < col; i++)
            if (litat(src + i))
                nlit++;
        /* NEW: in front of a line stored as loaded, a literal character
           of the text in front of the cursor is a pair: the line must keep
           TED_LITLIMIT bytes (only with literal characters) */
        if (w > chcols
            || (nlit && r != RL_NOEOL && col + nlit + len - 1 > TED_LITLIMIT)) {
            doclose(&rd);
            beepem();
            return;
        }
    }
    mousealt = (UWORD)-1;
    allalt = (UWORD)-1;
    /* survey-02 G (harmless, see bsbyte): the end pointer is kept in bloktopx as a
       LONG (bloktopx/bloktopy get its halves) */
    l = (ULONG)(size_t)endp;
    bloktopx = (WORD)(l >> 16);
    bloktopy = (WORD)l;
    dst = charbuff;
    i = 0;
    while (i < col) {                           /* .loop: bcc .skip */
        UBYTE lc = litat(src);                  /* NEW: literal characters */

        if (lc && r == RL_NOEOL)
            litput(dst++, lc);                  /* done2: a column row */
        else if (lc) {
            *dst++ = TED_LITHI;                 /* stored as loaded: the pair */
            *dst++ = lc;
        } else
            *dst++ = *src & 0x7F;               /* bclr #7,d0 */
        src++;
        i++;
    }
    /* .skip */
    keep = src;                                 /* move.l a2,-(a7) */
    if (r == RL_NOEOL)                          /* beq done2 */
        goto done2;
    dst = bloadadd(dst);
    cur = makeline2(dst, cur);
    for (;;) {
        /* .big */
        r = readline(&rd, &len);
        if (r == RL_EOF)                        /* bmi done3 */
            goto done3;
        if (r == RL_NOEOL)                      /* beq done4 */
            goto done4;
        cur = linka0(allocline(len), cur);
    }

done3:
    /* ted.s:1778 done3 */
    newl = allocnull();
    if (!newl)
        outmem();
    cur = linka0(newl, cur);
    dst = charbuff;
    goto done;
done2:
    /* ted.s:1783 done2 */
    dst = bloadaddrow(dst);                     /* NEW: bloadaddrow (marks) */
    goto done;
done4:
    /* ted.s:1785 done4: the line is replaced by makeline in blalldone
       right away (survey-02 I.10) */
    cur = linka0(allocline(len), cur);
    dst = charbuff;
    dst = bloadaddrow(dst);                     /* NEW: bloadaddrow (marks) */
    /* falls through into done */
done:
    /* ted.s:1791 done */
    doclose(&rd);
    src = keep;
    t = tailwidth(keep, endp);
    if ((ULONG)(dst - charbuff) + t > chcols) {
        /* Fixed (#1012): the line and the tail do not fit together: the
           line as it is, the tail on a new line behind it */
        blankfill(dst);
        cur = makeline(cur, charstobuff(charbuff));
        newl = allocnull();
        if (!newl)
            outmem();
        cur = linka0(newl, cur);
        dst = charbuff;
    }
    while (src < endp && dst < charbuff2) {     /* cmp.l bloktopx,a2 / cmp.l charbuff2,a3 */
        UBYTE lc = litat(src);                  /* NEW: marked (literal.h) */

        if (lc)
            litput(dst, lc);
        else
            *dst = *src & 0x7F;
        dst++;
        src++;
    }
    blankfill(dst);                             /* fixed #1012 */
    /* ted.s:1801 blalldone: charstobuff in place over charbuff
       (survey-02 I.10) */
    cur = makeline(cur, charstobuff(charbuff));
    calcitem();
    blokdis();
    showall();                                  /* bra showall */
}

/* ted.s:1808 blokcopy2 */
void blokcopy2(void)
{
    blokcopy();
    showvprop();                                /* bra showvprop */
}

/* ted.s:1811 blokcopy - copy blok */
void blokcopy(void)
{
    UWORD line;

    if (bboty == (UWORD)-1) {
        beepem();
        return;
    }
    blokop = 0;
    allalt = (UWORD)-1;
    line = curline();
    if (line < btopy)                           /* bcs bcopyok */
        goto ok;
    if (line == btopy && inbloks())             /* same as first line before block */
        goto ok;
    /* .skip */
    if (line > bboty)                           /* bhi bcopyok */
        goto ok;
    if (line != bboty || inblokf()) {           /* bne beepem / beq beepem */
        beepem();
        return;
    }
ok:
    bcopyok();                                  /* falls through into bcopyok */
}

/* NEW (literal characters): **dst = the chmap cell *cell with bit 7
   cleared, a literal character of the cursor row marked (literal.h) */
static void litcell(UBYTE **dst, const UBYTE *cell)
{
    UBYTE l = litat(cell);

    if (l)
        litput(*dst, l);
    else
        **dst = *cell & 127;
    (*dst)++;
}

/* ted.s:1832 bcopyok */
void bcopyok(void)
{
    struct item *cur = thisitem, *newl, *prev;
    UBYTE *row, *dst, *keeprow;
    const UBYTE *s;
    UWORD col, curcol, len, line, keepcol, rows, shift;
    WORD c, x;
    struct bcur bc;

    litrow_sync();                              /* NEW: literal characters */
    litclear();
    bloksetup(&bc);
    /* a5 = btopy, d6 = btop line, d5 = btopx; a4 = thisy, d7 = this line */
    row = chmap + chloc;
    curcol = (UWORD)(cursoff + cursx);          /* d2 */
    col = 0;                                    /* d1 */
    dst = charbuff2;
    while (col < curcol) {                      /* .loop: bcc .skip2 */
        litcell(&dst, row++);                   /* NEW: marks (& 127) */
        col++;
    }
    /* .skip2 */
    keepcol = col;                              /* movem.l d1/a1,-(a7) */
    keeprow = row;
    for (;;) {
        /* .skip */
        c = getbchar(&bc);                      /* d0 */
        if (c < 0)                              /* bmi .oneline */
            break;
        if (c != 0) {
            /* .proc */
            if (col < chcols) {
                litstore(&dst, c);              /* NEW: litstore (marks) */
                col++;
            }
            continue;
        }
        /* .newline */
        while (col < chcols) {
            *dst++ = 32;
            col++;
        }
        /* .newline2 */
        len = charstobuff(charbuff2);
        newl = alloc2((UWORD)(len + lenitem), TED_MEMF_PUBLIC);
        dst = newl->chars;
        s = charbuff;
        while ((*dst++ = *s++) != 0)            /* .nloop */
            ;
        for (;;) {
            /* .insert - new line BEFORE a4 (survey-02 I.16: no remember) */
            numlines++;
            newl->numchars = (UBYTE)len;
            prev = cur->lastitem;
            if (!prev) {
                firstitem = newl;
                newl->lastitem = NULL;
            } else {
                /* .skipz */
                prev->nextitem = newl;
                newl->lastitem = prev;
            }
            /* .skipy */
            cur->lastitem = newl;
            newl->nextitem = cur;
            if (bc.line >= bboty)               /* bcc .skipx */
                break;
            /* a whole line in the middle: raw copy (tokenised) */
            len = bc.item->numchars;
            newl = alloc2((UWORD)(len + lenitem), TED_MEMF_PUBLIC);
            dst = newl->chars;
            s = bc.item->chars;
            while ((*dst++ = *s++) != 0)        /* .loopz */
                ;
            bc.line++;
            bc.item = bc.item->nextitem;
        }
        /* .skipx */
        blokline(bc.item);                      /* NEW: (tokenise: detoka5) */
        /* .skipx2 */
        dst = charbuff2;
        bc.col = 0;
        col = 0;
    }
    /* .oneline.  survey-02 I.4: col = the PREFIX length again,
       so chcols - prefix characters are appended behind the fragment
       (the line may run into charbuff3; charstobuff cuts it to the same line) */
    col = keepcol;
    row = keeprow;
    while (col < chcols) {                      /* .oneline3 */
        litcell(&dst, row++);                   /* NEW: marks (& 127) */
        col++;
    }
    if (dst > charbuff3)
        ORIG_HAZARD("blokcopy: line built past charbuff2 into charbuff3");
    while (dst < charbuff3)                     /* .oneline2 */
        *dst++ = 32;
    /* .line */
    makefirst(cur);
    x = (WORD)(cursoff + cursx);                /* d0 */
    line = curline();
    if (line > bboty)                           /* bhi .done2 */
        goto done2;
    if (line == bboty && (UWORD)x > (UWORD)bbotx)   /* bne .shit / bhi .done2 */
        goto done2;
    /* .shit - o.k., here we have to adjust the blocks position: first,
       calculate how far down the block has to go into d1 */
    rows = (UWORD)(bboty - btopy);              /* d1 */
    if ((UWORD)(bbotx + 1) >= chcols) {         /* bcs .shit2 */
        rows++;
        if (line < btopy)                       /* bcs .shit3 */
            goto shit3;
        btopx = (WORD)(btopx - x);
        goto shit3;
    }
    /* .shit2 */
    if (line < btopy)
        goto shit3;
    if (line != bboty) {
        shift = (UWORD)(bbotx - x + 1);         /* d2 */
        btopx = (WORD)(btopx + shift);
        goto shit4;
    }
    /* .shit5 */
    shift = (UWORD)(bbotx - btopx + 1);
    btopx = (WORD)(btopx + shift);
    bbotx = (WORD)(bbotx + shift);
    /* .shit4 */
shit4:
    /* Fixed (#346): the original goes on to .shit3 after blokfix ended in
       blokdis, with d1 clobbered by blokdis (pstats -> fontcalc: 256 for
       font 8, 192 for font 6): bboty = 255 or 191, a ghost block */
    if (blokfix_dis())
        goto done2;
shit3:
    btopy = (UWORD)(btopy + rows);
    bboty = (UWORD)(bboty + rows);
done2:
    calcitem();
    showall();                                  /* bra showall */
}

/* ted.s:1976 blokforget */
void blokforget(void)
{
    if (bboty == (UWORD)-1) {
        beepem();
        return;
    }
    blokdis();
    showall();                                  /* bra showall */
}
