/*
 * blitzbomberslibtwo - RWE userlib 31 (Reflective Images): four drawing
 * routines of the space invaders game in Blitz Bombers 2.
 *
 * C translation of rwelibsrc/blitzbomberslib/blitzbombersTwo00.bb;
 * reference: the reference build of the source (no binary exists,
 * docs/rwelibs/README.md 3.3).  Notes:
 * docs/rwelibs/port/blitzbomberslibtwo.md.
 *
 *   KillInvader sprad,x,y,offset   clears 8 rows of an invader in four
 *       sprite images: the words at +0 and +8 of each 16-byte row, at
 *       image + (x&3)*2 + y*224 and the same + offset, the images being
 *       the longs at sprad + (x>>2)*16 and 48 bytes on
 *   DrawStarField table,bitplane   moves the stars of the table (words
 *       speed, bit, offset; speed < 0 ends it): clears the bit at the
 *       old offset, adds the speed (an offset from 236*40 on wraps back
 *       by 204*40) and sets the bit at the new one
 *   DrawBullet bitm,x,y / EraseBullet bitm,x,y   a 1x3 pixel bullet in
 *       planes 0-3 of a 320 pixel wide bitmap: colour 4 / colour 0
 *
 * No init or finit.  All four routines are assembler entries in the
 * original's form (speed: tests/perf bbomb; below); offsets are words
 * (x(an,dn.w)) as in the original.
 *
 * Original behaviour, not defects: nothing is checked (bitmap width 40
 * bytes and the 236-line playfield are the game's constants);
 * DrawStarField's bit numbers are taken modulo 8 (BCLR/BSET on memory
 * address a byte; the table gives the bit within the star's byte).
 */
#include "blitzlib.h"
#include <stddef.h>
#include <graphics/gfx.h>

/* entry points (assembler, below) */
void _KillInvader(void), _DrawStarField(void), _DrawBullet(void), _EraseBullet(void);

/* !libheader {#blitzbomberslibtwo,0,0,0,0} */
BLITZ_LIBHEADER(LIB_blitzbomberslibtwo, 0, BL_NORET, 0, 0);

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_KillInvader, 0, 0);
BLITZ_NAME("KillInvader", "sprad,x,y,offset");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_DrawStarField, 0, 0);
BLITZ_NAME("DrawStarField", "table,bitplane");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_DrawBullet, 0, 0);
BLITZ_NAME("DrawBullet", "bitm,x,y");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_EraseBullet, 0, 0);
BLITZ_NAME("EraseBullet", "bitm,x,y");

BLITZ_LIBFIN();

/*
 * The four routines are assembler entries without a thunk, for speed (a
 * game calls them every frame, tests/perf bbomb), in the original's form
 * with these changes:
 *
 * - KillInvader clears with a register holding 0 (MOVE.w d1,(a0) instead
 *   of MOVE.w #0,(a0)) and keeps two image pointers instead of four: the
 *   8 rows of the two images, then those `offset` bytes behind them (the
 *   same words cleared; every write is a zero, so the order does not
 *   matter).
 * - DrawStarField tests the speed at the end of the loop, compares the
 *   offset with a register and indexes BCLR with the offset itself.
 * - DrawBullet and EraseBullet add the offset to the four plane pointers
 *   and write the three rows unrolled (+0, +40, +80), the planes in the
 *   original's order within each row, instead of a DBRA loop with an
 *   index; where offset + 80 would pass $7FFF as a word (the original's
 *   index wraps there) they take the original's loop.
 *
 * Registers: KillInvader changes d0-d2/a0-a1 (the original also a2/a3),
 * DrawStarField d0-d3/a0-a1 and the bullets d0-d2/a0-a3 as the original;
 * they keep what the original keeps, which the register rule allows for a
 * statement (docs/libs/deviations.md, "Register preservation").  Word
 * arithmetic and word offsets added with their sign (ADDA.w, x(an,dn.w))
 * as in the original; nothing is checked.
 */

#define PLAYFIELD_Y_END 236             /* #playfield_y_start + _height */
#define PLAYFIELD_HEIGHT 204
#define INVADER_Y_DISP 14               /* #invader_height + _y_gap */
#define BM_PLANES 8                     /* struct BitMap: Planes */
#define BULLET_MAXOFF (0x7fff - 80)     /* the last offset without a wrap */

static_assert(offsetof(struct BitMap, Planes) == BM_PLANES);

/**
 * KillInvader sprad,x,y,offset (d0, d1.w, d2.w, d3.w): clear an invader in
 * four sprite images.  The images are the longs at sprad + (x>>2)*16 and
 * 48 bytes further; in each, the 8 rows of 16 bytes from (x&3)*2 + y*224,
 * and the same `offset` bytes behind, get the words at +0 and +8 cleared.
 */
BLITZ_ASM_ROUTINE(_KillInvader,
"   move.l  d0,a0\n"
"   move.w  d1,d0\n"
"   lsr.w   #2,d0\n"
"   lsl.w   #4,d0\n"
"   add.w   d0,a0\n"                    /* ADDA.w: the entry */
"   move.l  3*16(a0),a1\n"              /* the image 48 bytes on */
"   move.l  (a0),a0\n"
"   andi.w  #3,d1\n"
"   add.w   d1,d1\n"
"   mulu.w  #" BL_STR(INVADER_Y_DISP) "*16,d2\n"
"   add.w   d2,d1\n"                    /* the row offset (a word) */
"   add.w   d1,a0\n"
"   add.w   d1,a1\n"
"   moveq   #0,d1\n"                    /* the zero to store */
"   moveq   #1,d2\n"                    /* two passes: there, + offset */
"1: moveq   #8-1,d0\n"
"2: move.w  d1,(a0)\n"
"   move.w  d1,8(a0)\n"
"   lea     16(a0),a0\n"
"   move.w  d1,(a1)\n"
"   move.w  d1,8(a1)\n"
"   lea     16(a1),a1\n"
"   dbra    d0,2b\n"
"   lea     -8*16(a0),a0\n"
"   add.w   d3,a0\n"                    /* ADDA.w: + offset */
"   lea     -8*16(a1),a1\n"
"   add.w   d3,a1\n"
"   dbra    d2,1b\n"
"   rts");

/**
 * DrawStarField table,bitplane (d0, d1): move the stars of the table one
 * step.  A star is the words speed, bit, offset; a negative speed ends the
 * table.  Per star the bit is cleared at the old offset, the speed added
 * (an offset from 236*40 on wraps back by 204*40), the new offset stored
 * and the bit set there.  The bit numbers are taken modulo 8 (BCLR/BSET
 * on memory address a byte; not a defect).
 */
BLITZ_ASM_ROUTINE(_DrawStarField,
"   move.l  d0,a0\n"
"   move.l  d1,a1\n"
"   move.w  #" BL_STR(PLAYFIELD_Y_END) "*40,d3\n"
"   move.w  (a0)+,d0\n"                 /* the speed */
"   bmi.s   3f\n"
"1: move.w  (a0)+,d1\n"                 /* the bit */
"   move.w  (a0),d2\n"                  /* the offset */
"   bclr    d1,0(a1,d2.w)\n"
"   add.w   d0,d2\n"
"   cmp.w   d3,d2\n"
"   blt.s   2f\n"
"   sub.w   #" BL_STR(PLAYFIELD_HEIGHT) "*40,d2\n"
"2: move.w  d2,(a0)+\n"
"   bset    d1,0(a1,d2.w)\n"
"   move.w  (a0)+,d0\n"
"   bpl.s   1b\n"
"3: rts");

/*
 * The bullet (d0 the bitmap, d1.w x, d2.w y): a0-a3 the planes 0-3, d2.w
 * the offset y*40 + x>>3, d1 NOT x (the bit, modulo 8 on memory); then the
 * three rows plane by plane within each row as in the original, OP2 the
 * operation on plane 2.  The rows are +40 and +80 from plane + offset
 * unless offset + 80 passes $7FFF as a word: there the original's loop
 * (9:), whose index wraps.
 */
#define BULLET(op2)                                                         \
"   move.l  d0,a0\n"                                                       \
"   movem.l " BL_STR(BM_PLANES) "(a0),a0-a3\n"                             \
"   mulu.w  #40,d2\n"                                                      \
"   move.w  d1,d0\n"                                                       \
"   lsr.w   #3,d0\n"                                                       \
"   add.w   d0,d2\n"                                                       \
"   not.b   d1\n"                                                          \
"   cmp.w   #" BL_STR(BULLET_MAXOFF) ",d2\n"                               \
"   bgt.s   9f\n"                                                          \
"   add.w   d2,a0\n"                    /* ADDA.w: the offset */           \
"   add.w   d2,a1\n"                                                       \
"   add.w   d2,a2\n"                                                       \
"   add.w   d2,a3\n"                                                       \
"   bclr    d1,(a0)\n"                                                     \
"   bclr    d1,(a1)\n"                                                     \
"   " op2 "    d1,(a2)\n"                                                  \
"   bclr    d1,(a3)\n"                                                     \
"   bclr    d1,40(a0)\n"                                                   \
"   bclr    d1,40(a1)\n"                                                   \
"   " op2 "    d1,40(a2)\n"                                                \
"   bclr    d1,40(a3)\n"                                                   \
"   bclr    d1,80(a0)\n"                                                   \
"   bclr    d1,80(a1)\n"                                                   \
"   " op2 "    d1,80(a2)\n"                                                \
"   bclr    d1,80(a3)\n"                                                   \
"   rts\n"                                                                 \
"9: moveq   #2,d0\n"                                                       \
"1: bclr    d1,0(a0,d2.w)\n"                                               \
"   bclr    d1,0(a1,d2.w)\n"                                               \
"   " op2 "    d1,0(a2,d2.w)\n"                                            \
"   bclr    d1,0(a3,d2.w)\n"                                               \
"   add.w   #40,d2\n"                                                      \
"   dbra    d0,1b\n"                                                       \
"   rts"

/**
 * DrawBullet bitm,x,y (d0, d1.w, d2.w): a 1x3 pixel bullet in colour 4:
 * planes 0, 1 and 3 cleared, plane 2 set, at x,y and the two rows below,
 * in a bitmap 320 pixels (40 bytes) wide.
 */
BLITZ_ASM_ROUTINE(_DrawBullet, BULLET("bset"));

/**
 * EraseBullet bitm,x,y (d0, d1.w, d2.w): erase a bullet (colour 0: planes
 * 0-3 cleared), as DrawBullet.
 */
BLITZ_ASM_ROUTINE(_EraseBullet, BULLET("bclr"));
