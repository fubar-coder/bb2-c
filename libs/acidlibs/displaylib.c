/*
 * displaylib - command library 143: the AGA aware Blitz mode display
 * ("coplists", bum5..bum7) - InitCopList, CreateDisplay, DisplayBitMap,
 * DisplaySprite, DisplayPalette, DisplayControls, DisplayAdjust,
 * CustomColors, CustomString, DisplayDblScan, DisplayRainbow, DisplayRGB,
 * DisplayUser, DisplayScroll, CustomSprites, CustomChunky,
 * CustomChunkySize, DisplayGenlock.
 *
 * C translation of bblibsrc/displaylib (binary checked instruction by
 * instruction: same as the source).  Object library "CopList" (128
 * bytes, maximum 10, Free = _freecoplist), NEWTYPE .mycop:
 *   +0 size.l (0 = not initialised)  +4 coppos.l (chip memory)
 *   +8 colors  +12 sprites  +16 bpcons  +20 bplanes  +24 dot
 *   +28 customs  +32 dob (pointers into the list)
 *   +36 bot.w  +38 numbp  +40 colpokes  +42 fetchwid  +44 xand
 *   +46 xshift  +48 ypos  +50 height  +52 res  +54 numsprites
 *   +56 numcols  +58 numcustoms  +60 cpline  +62 x0.q  +66 x1.q
 *   +70 bplcon3  +72 aga ($8000 24 bit, fetch $00-$c0 in the low byte)
 *   +74 resshift  +76 setup  +78 cblow  +80 sfetch  +82 spres
 *   +84 spif  +86 spwid  +88 sspwid  +90 ham8  +92 csprites.l
 *   +96 cchunky.l  +100 chy chw chh chr chc pad0  +112 cchunky2.l
 *   +116 chy2 chw2 chh2 chr2 chc2  +126 spri
 * InitCopList builds the list: 2 NOPs (later the start wait), FMODE/DIW/
 * DDF/BPLCON0 from a table (resolution x fetch mode, 64 bytes each),
 * colour NOPs, sprite moves, BPLCON2/3/4/1 and BPL1/2MOD, bitplane
 * pointers, a wait + DMA on, the custom area (NOPs, or per line a wait
 * $e1 and cpline/4-1 NOPs for negative numcustoms), a wait + DMA off.
 * CreateDisplay (Blitz mode only) fills the waits, links several lists
 * with COP2LC/COPJMP2 and puts the first on COP1LC (switchlib $C205).
 * Everything else writes into the list (Amiga mode too).  The init
 * allocates a blank sprite (`mysprite`, chip) and reads LISAID ($DFF07C)
 * for agamac.
 *
 * Fixed (intended deviation, docs/libs/deviations.md): the original's
 * error routines (MOVE.l #message,d0:TRAP #0) and their messages lie in
 * the error check area, and every error branches there from the normal
 * code - without the debugger behind the library.  Here they are in the
 * normal code: with the debugger the same runtime error, without it a
 * TRAP #0 with the message. (#412)  The !subs check _checkcoplist stays
 * in the error check area.
 * Fixed (intended deviation, #413): the init wrote mysprite's address
 *   into the data words of the SPR0POS/SPR0CTL moves of `spp` (+2/+6):
 *   the unused sprite channels of every CopList fetched from address 0.
 *   Here it goes into those of SPR0PTH/PTL (+10/+14).
 * Fixed (intended deviation, #411): DisplayBitMap without x,y stored the
 *   caller's d2/d3 in x0/x1, the start of DisplayScroll; here 0 (as the
 *   double form and the smooth scrolling resolutions do).
 * Fixed (intended deviation, #949): CustomChunky with a split position
 *   copied 16 bytes from cchunky to cchunky2: the last word (pad0, 0)
 *   overwrote spri, so a later DisplaySprite with hires/superhires
 *   sprites positioned by a wrong x handle.  Here the 14 bytes of the
 *   description are copied.
 * Fixed (intended deviation, #951): CustomColors with thru256flag set
 *   bot = 257 without reading the flag: 0 acted as 1, and a later custom
 *   command below line 256 got no wait for line 255.  Here only a flag
 *   other than 0 sets bot = 257 (programs that passed 0 change).
 * Fixed (intended deviation, #324): CustomSprites was declared with the
 *   !libs of DisplaySprite (#spriteslib,$1181): the compiler treated
 *   CCOffset as a sprite number (maximum check, d1 shifted by 4) and the
 *   routine's ASL #2 made the offset CCOffset * 64 bytes instead of * 4.
 *   Here it is declared with the CopList only (programs that passed a
 *   CCOffset other than 0 change).
 * Fixed (intended deviation, #414): DisplaySprite checked the channels of
 *   a sprite against both sprite banks together when the CopList has
 *   CustomSprites, but wrote into the bank of the first channel: a sprite
 *   on the last normal channels wrote its other channels over the BPLCON
 *   moves.  Here the channels must fit into the bank of the first one
 *   ("Not Enough Sprite Channels" otherwise, as without CustomSprites).
 *
 * Fixed (intended deviation, #1051): DisplaySprite of a sprite above or
 *   below the display on a channel of the CustomSprites bank wrote the
 *   blank sprite (spriteoff) into the normal sprite moves at channel x 16,
 *   behind them (over the BPLCON moves), and the custom channel kept the
 *   sprite.  Here spriteoff chooses the bank as a visible sprite does.
 *
 * Kept from the original:
 *   - Not a bug (only with out-of-range arguments that do not occur):
 *     word arithmetic, DBF counters (a 0/negative count runs 65536 times,
 *     e.g. cpline 4 per line), ADDA.w of colour offsets (palette entries
 *     >= 2731 go backwards), signed CMPA.l in the overrun checks.
 *   - Not a bug (statements: the compiler reloads a3 for every string
 *     expression): DisplayBitMap / the double form leave a3 on the bp1
 *     table, CreateDisplay on the last coplist - reproduced.
 * DIFF: a2 stays unchanged where it is the argument stack (port
 * convention, notes/cmdlibs-port.md); the error branches are JSRs (a
 * return address more on the stack); indexes outside the data tables
 * (sprite mode > 5, mode table beyond resolution 2 / fetch 3, double
 * scan mode > 6) read other data than the original (which reads its own
 * code there).
 */
#include "blitzlib.h"
#include "blitzobj.h"
#include <stddef.h>

/* entry points (aliases / thunks / C routines, defined below) */
void _initcoplist2(void), _initcoplist(void), _createdisplay(void);
void _displaybmap(void), _displaybmap2(void), _displaydbmap(void);
void _displaydbmap2(void), _displaysprite(void), _displaypalette(void);
void _displaypalette2(void), _displaypalette3(void), _dobplcons(void);
void _doadjust(void), _customcols2(void), _customcols(void);
void _customstring(void), _displaydblscan0(void), _displaydblscan(void);
void _displayrainbow0(void), _displayrainbow(void), _displayrgb0(void);
void _displayrgb(void), _displayuser0(void), _displayuser(void);
void _displayscroll0(void), _displayscroll(void), _customsprites(void);
void _customchunky(void), _customchunky2(void), _customchunkysize(void);
void _setgenlock(void), displaylib_codeinit(void), _checkcoplist(void);
void BLITZ_ROUTINE _freecoplist(void);
static void BLITZ_ROUTINE _codefinit(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);
BLITZ_ENTRY_DECL(_load);
BLITZ_ENTRY_DECL(_save);
BLITZ_ENTRY_DECL(_use);
BLITZ_ENTRY_DECL(_free);

/* !libheader{#displaylib,init,0,finit,errs} */
BLITZ_LIBHEADER(LIB_displaylib, init, BL_NORET, finit, BLITZ_ERROR_AREA);

BLITZ_DUMTOKE(_toke, "CopList", "");

#define COP (BL_IA3|BL_PD0)             /* #displaylib,$1380: a3 = coplist */

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_LONG);
BLITZ_LIBS(LIB_displaylib, COP, LIB_spriteslib, BL_LA0, LIB_displaylib, BL_LD6|BL_USEDOFF);
BLITZ_SUBS(_initcoplist2, 0, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_LONG, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_spriteslib, BL_LA0, LIB_displaylib, BL_LD6|BL_USEDOFF);
BLITZ_SUBS(_initcoplist, 0, 0);
BLITZ_NAME("InitCopList", "CopList#[,type]|[,ypos,height,type,sprites,colors,numcustoms]");

BLITZ_ASTATEMENT();
BLITZ_REPARGS(0, 1, BL_PUSH | BL_WORD);
BLITZ_LIBS(LIB_displaylib, BL_BA0);
BLITZ_SUBS(_createdisplay, (void *)1, 0);
BLITZ_NAME("CreateDisplay", "CopList#[,CopList#..]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_bitmaplib, BL_IA0|BL_PD1);
BLITZ_SUBS(_displaybmap, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_QUICK, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_bitmaplib, BL_IA0|BL_PD1);
BLITZ_SUBS(_displaybmap2, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_bitmaplib, BL_IA0|BL_PD1, LIB_bitmaplib, BL_IA1|BL_PD2);
BLITZ_SUBS(_displaydbmap, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_QUICK, BL_WORD, BL_WORD, BL_QUICK, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_bitmaplib, BL_IA0|BL_PD1, LIB_bitmaplib, BL_IA1|BL_PD4);
BLITZ_SUBS(_displaydbmap2, _checkcoplist, 0);
BLITZ_NAME("DisplayBitMap", "CopList#,bmap[,x,y] [,bmap[,x,y]]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_QUICK, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_spriteslib, BL_IA1|BL_PD1, LIB_displaylib, COP);
BLITZ_SUBS(_displaysprite, _checkcoplist, 0);
BLITZ_NAME("DisplaySprite", "CopList#,Sprite#,X,Y,Sprite Channel");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_palettelib, BL_IA0|BL_PD1);
BLITZ_SUBS(_displaypalette, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_palettelib, BL_IA0|BL_PD1);
BLITZ_SUBS(_displaypalette2, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_palettelib, BL_IA0|BL_PD1);
BLITZ_SUBS(_displaypalette3, _checkcoplist, 0);
BLITZ_NAME("DisplayPalette", "CopList#,Palette# [,coloroffset] [,coloroffset,bankoffset]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_dobplcons, _checkcoplist, 0);
BLITZ_NAME("DisplayControls", "CopList#,BPLCON2,BPLCON3,BPLCON4");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_doadjust, _checkcoplist, 0);
BLITZ_NAME("DisplayAdjust", "CopList#,fetchwid,ddfstrt,ddfstop,diwstrt,diwstop");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_palettelib, BL_IA0|BL_PD3);
BLITZ_SUBS(_customcols2, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_palettelib, BL_IA0|BL_PD3);
BLITZ_SUBS(_customcols, _checkcoplist, 0);
BLITZ_NAME("CustomColors", "CopList#,CCOffset,YPos,Palette,startcol,numcols[,thru256flag]  ;ecs=2+n aga=2+n+n+n/16");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_STRING);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_customstring, _checkcoplist, 0);
BLITZ_NAME("CustomString", "CopList#,CCOffset,YPos,Copper$  ;2+n {n=len(a$)/4}");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_displaydblscan0, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_displaydblscan, _checkcoplist, 0);
BLITZ_NAME("DisplayDblScan", "CopList#,Mode[,copoffset]   ;2");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_palettelib, BL_IA2|BL_PD2);
BLITZ_SUBS(_displayrainbow0, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP, LIB_palettelib, BL_IA2|BL_PD2);
BLITZ_SUBS(_displayrainbow, _checkcoplist, 0);
BLITZ_NAME("DisplayRainbow", "CopList#,Register,Palette[,copoffset] ;ecs=1 aga=4");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_displayrgb0, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_displayrgb, _checkcoplist, 0);
BLITZ_NAME("DisplayRGB", "CopList#,Register,line,r,g,b[,copoffset] ;ecs=1 aga=4");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_STRING);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_displayuser0, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_STRING, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_displayuser, _checkcoplist, 0);
BLITZ_NAME("DisplayUser", "CopList#,Line,String[,Offset]");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_LONG, BL_LONG);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_displayscroll0, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_LONG, BL_LONG, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_displayscroll, _checkcoplist, 0);
BLITZ_NAME("DisplayScroll", "CopList#,&xpos.q(n),&xpos.q(n)[,Offset]   ;3");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD);
/* Fixed (#324): the original has DisplaySprite's !libs {#spriteslib,$1181,...},
   which loads a sprite object for CCOffset (d1 shifted by 4, checked against
   the sprite maximum); here only the CopList */
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_customsprites, _checkcoplist, 0);
BLITZ_NAME("CustomSprites", "CopList#,CCOffset,YPos,NumSprites ;4n+2");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_customchunky, _checkcoplist, 0);
BLITZ_ARGS(BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD, BL_WORD);
BLITZ_LIBS(LIB_displaylib, COP);
BLITZ_SUBS(_customchunky2, _checkcoplist, 0);
BLITZ_NAME("CustomChunky", "CopList#,CCOffset,YPos,width,height,res[,splitpos] ;4n+2");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_customchunkysize, 0, 0);
BLITZ_NAME("CustomChunkySize", "width,height");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_setgenlock, 0, 0);
BLITZ_NAME("DisplayGenlock", "BPLCON0     ;2=use external sync 4=interlace");

BLITZ_NULLSUB_AT(_load, 0, 0, 0);
BLITZ_NULLSUB_AT(_save, 0, 0, 0);
BLITZ_NULLSUB_AT(_use, 0, 0, 0);
BLITZ_NULLSUB_AT(_free, _freecoplist, 0, 0);
BLITZ_NULLSUB_AT(init, displaylib_codeinit, 0, 0);
BLITZ_NULLSUB_AT(finit, _codefinit, 0, 0);

BLITZ_LIBFIN7(_toke.n, _load, _save, _use, _free, 10, 7);

/* --------------------------------------------- constants and helpers */

#define W(p, o) (*(UWORD *)((UBYTE *)(p) + (o)))
#define L(p, o) (*(ULONG *)((UBYTE *)(p) + (o)))
#define B(p, o) (*(UBYTE *)((UBYTE *)(p) + (o)))

/* the CopList object, NEWTYPE .mycop (128 bytes, 2^7): struct bb_coplist
   (blitzobj.h) */

/* member m of the coplist at the UBYTE pointer p (the original's
   !m{m}(a3): the code keeps the address arithmetic of the pointer) */
#define CMOFF(m) ((int)offsetof(struct bb_coplist, m))
#define CM(p, m) (*(__typeof__(((struct bb_coplist *)0)->m) *)((UBYTE *)(p) + CMOFF(m)))

#define DMAOFF  0x00960120
#define DMAON   0x00968120
#define WAITBH  0xffe1fffe
#define NOWCOP  0x01fe0000
#define COPNOP  0x01fe0000
#define WAITEND 0xfffffffe
#define STROBE1 0x008a0001

#define TOK_setcoplist 0xc205

/* register shifts/rotates with the 68000's count (mod 64) and sizes */
#define SHIFTOP(name, insn)                                                 \
    static inline ULONG name(ULONG x, ULONG n)                              \
    {                                                                       \
        __asm__(insn " %1,%0" : "+d"(x) : "d"(n) : "cc");                   \
        return x;                                                           \
    }
SHIFTOP(asl_l, "asl.l")
SHIFTOP(asr_w, "asr.w")
SHIFTOP(lsr_w, "lsr.w")

/* the same with a constant count of 1 to 8 as the instruction's immediate
   (ROL.w #4,dN; GCC would load the count into a register or mask) */
#define SHIFTOPI(name, insn)                                                \
    static inline ULONG name(ULONG x, int n)                                \
    {                                                                       \
        __asm__(insn " %1,%0" : "+d"(x) : "I"(n) : "cc");                   \
        return x;                                                           \
    }
SHIFTOPI(rol_li, "rol.l")
SHIFTOPI(rol_wi, "rol.w")
SHIFTOPI(ror_wi, "ror.w")
SHIFTOPI(asl_wi, "asl.w")
SHIFTOPI(lsr_wi, "lsr.w")

/* MULU.w as instruction (GCC would call __mulsi3) */
static inline ULONG mulu16(UWORD a, UWORD b)
{
    ULONG r = a;

    __asm__("mulu.w %1,%0" : "+d"(r) : "dmi"(b) : "cc");
    return r;
}

/* BLITZ_EP_CALL with a fixed marker name: its %= numbers differ between
   the compilations with and without -mregparm, and `blitzlib regparm`
   then takes the marker label for a function whose name changes; each
   routine here is called from one place, so its name is unique */
#define EP_CALL(cfunc) "___blitz_epcall_" #cfunc ":\n   jsr     _" #cfunc "\n"

/* keeps GCC from replacing a strided pointer walk by a multiplication
   (@__mulsi3, no libgcc in libraries) */
#define OPAQUE(x) __asm__("" : "+r"(x))

/* a branch to an error routine (never returns): a call of the
   noreturn label - JSR instead of the original's Bcc, only the stack
   differs (an inline BRA followed by __builtin_unreachable lets GCC
   drop the path) */
#define GOTO(label) label()
#define NORET __attribute__((noreturn))
void maxbperr(void) NORET, uniniterr(void) NORET, nopalerr(void) NORET;
void nosprierr(void) NORET, freakerr(void) NORET, linerr(void) NORET;
void agapalerr(void) NORET, toolowerr(void) NORET, overrunerr(void) NORET;
void spriterr(void) NORET;

/* CMP.l !m{dob},a1:BGT overrunerr (signed) */
#define OVERRUN(cop, ins) do {                                              \
        if ((LONG)(ULONG)(ins) > (LONG)CM(cop, dob))                       \
            GOTO(overrunerr);                                               \
    } while (0)

/* data in the original's order (out of range indexes read neighbours) */
static const UWORD colup[16] = { 0, 2, 4, 8, 16, 32, 64, 128, 256, 256, 256, 256,
                                 256, 256, 256, 256 };
static struct BL_PACKED {
    UWORD genlock;
    UWORD slup[3], shup[3], swup[3];
    UWORD agaflag;
    ULONG mysprite;
    UWORD agamac;
} d = { 0, { 0, 4, 12 }, { 2, 1, 0 }, { 8, 16, 32 }, 0, 0, 0 };

static const UWORD bpb[16] = { 0, 0x1000, 0x2000, 0x3000, 0x4000, 0x5000, 0x6000, 0x7000,
                               0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 };
static const ULONG bcp[6] = { 0x01040224, 0x01060c00, 0x010c0011, 0x01020000,
                              0x01080000, 0x010a0000 };
static ULONG spp[4] = { 0x01400000, 0x01420000, 0x01200000, 0x01220000 };

/* the mode table (resolution x fetch mode): 64 bytes per entry */
struct modeent {
    UWORD maxbp, fetchwid, xmask, xrshift, adjwid, adjstop;
    ULONG ctrl[6];              /* moves FMODE, DIWSTRT, DIWSTOP, DDFSTRT,
                                   DDFSTOP, BPLCON0 */
    UWORD pad[14];
};
static_assert(sizeof(struct modeent) == 64);
#define T(maxbp, fetchwid, xmask, xrshift, adjwid, adjstop, fmode,          \
          diwstrt, diwstop, ddfstrt, ddfstop, bplcon0)                      \
    { maxbp, fetchwid, xmask, xrshift, adjwid, adjstop,                     \
      { 0x1fc0000 | fmode, 0x8e0000 | diwstrt, 0x900000 | diwstop,          \
        0x920000 | ddfstrt, 0x940000 | ddfstop, 0x1000000 | bplcon0 } }
static const struct modeent table[12] = {
    T(8, 40, 0x3f, 5, 2, 8, 0, 0x81, 0x70c1, 0x38, 0xd0, 0x201),
    T(8, 40, 0x7f, 5, 4, 16, 1, 0x81, 0x70c1, 0x38, 0xc0, 0x201),
    T(8, 40, 0x7f, 5, 4, 16, 2, 0x81, 0x70c1, 0x38, 0xc0, 0x201),
    T(8, 40, 0xff, 5, 8, 32, 3, 0x81, 0x70c1, 0x38, 0xb8, 0x201),
    T(8, 80, 0x1f, 4, 4, 4, 0, 0x81, 0x70c1, 0x3c, 0xd4, 0x8201),
    T(8, 80, 0x3f, 4, 4, 8, 1, 0x81, 0x70c1, 0x38, 0xd0, 0x8201),
    T(8, 80, 0x3f, 4, 4, 8, 2, 0x81, 0x70c1, 0x38, 0xd0, 0x8201),
    T(8, 80, 0x7f, 4, 8, 16, 3, 0x81, 0x70c1, 0x38, 0xc0, 0x8201),
    T(8, 160, 0x0f, 3, 0, 0, 0, 0x81, 0x70c1, 0x3e, 0xd6, 0x241),
    T(8, 160, 0x1f, 3, 4, 4, 1, 0x81, 0x70c1, 0x38, 0xd0, 0x241),
    T(8, 160, 0x1f, 3, 4, 4, 2, 0x81, 0x70c1, 0x38, 0xd0, 0x241),
    T(8, 160, 0x3f, 3, 8, 8, 3, 0x81, 0x70c1, 0x38, 0xd0, 0x241),
};
#undef T

/* bp1: BPLCON1 scroll values (index = fine x position) */
static const UWORD bp1[256] = {
    0xFFFF, 0xEEFF, 0xDDFF, 0xCCFF, 0xFFEE, 0xEEEE, 0xDDEE, 0xCCEE,
    0xFFDD, 0xEEDD, 0xDDDD, 0xCCDD, 0xFFCC, 0xEECC, 0xDDCC, 0xCCCC,
    0xFFBB, 0xEEBB, 0xDDBB, 0xCCBB, 0xFFAA, 0xEEAA, 0xDDAA, 0xCCAA,
    0xFF99, 0xEE99, 0xDD99, 0xCC99, 0xFF88, 0xEE88, 0xDD88, 0xCC88,
    0xFF77, 0xEE77, 0xDD77, 0xCC77, 0xFF66, 0xEE66, 0xDD66, 0xCC66,
    0xFF55, 0xEE55, 0xDD55, 0xCC55, 0xFF44, 0xEE44, 0xDD44, 0xCC44,
    0xFF33, 0xEE33, 0xDD33, 0xCC33, 0xFF22, 0xEE22, 0xDD22, 0xCC22,
    0xFF11, 0xEE11, 0xDD11, 0xCC11, 0xFF00, 0xEE00, 0xDD00, 0xCC00,
    0xBBFF, 0xAAFF, 0x99FF, 0x88FF, 0xBBEE, 0xAAEE, 0x99EE, 0x88EE,
    0xBBDD, 0xAADD, 0x99DD, 0x88DD, 0xBBCC, 0xAACC, 0x99CC, 0x88CC,
    0xBBBB, 0xAABB, 0x99BB, 0x88BB, 0xBBAA, 0xAAAA, 0x99AA, 0x88AA,
    0xBB99, 0xAA99, 0x9999, 0x8899, 0xBB88, 0xAA88, 0x9988, 0x8888,
    0xBB77, 0xAA77, 0x9977, 0x8877, 0xBB66, 0xAA66, 0x9966, 0x8866,
    0xBB55, 0xAA55, 0x9955, 0x8855, 0xBB44, 0xAA44, 0x9944, 0x8844,
    0xBB33, 0xAA33, 0x9933, 0x8833, 0xBB22, 0xAA22, 0x9922, 0x8822,
    0xBB11, 0xAA11, 0x9911, 0x8811, 0xBB00, 0xAA00, 0x9900, 0x8800,
    0x77FF, 0x66FF, 0x55FF, 0x44FF, 0x77EE, 0x66EE, 0x55EE, 0x44EE,
    0x77DD, 0x66DD, 0x55DD, 0x44DD, 0x77CC, 0x66CC, 0x55CC, 0x44CC,
    0x77BB, 0x66BB, 0x55BB, 0x44BB, 0x77AA, 0x66AA, 0x55AA, 0x44AA,
    0x7799, 0x6699, 0x5599, 0x4499, 0x7788, 0x6688, 0x5588, 0x4488,
    0x7777, 0x6677, 0x5577, 0x4477, 0x7766, 0x6666, 0x5566, 0x4466,
    0x7755, 0x6655, 0x5555, 0x4455, 0x7744, 0x6644, 0x5544, 0x4444,
    0x7733, 0x6633, 0x5533, 0x4433, 0x7722, 0x6622, 0x5522, 0x4422,
    0x7711, 0x6611, 0x5511, 0x4411, 0x7700, 0x6600, 0x5500, 0x4400,
    0x33FF, 0x22FF, 0x11FF, 0x00FF, 0x33EE, 0x22EE, 0x11EE, 0x00EE,
    0x33DD, 0x22DD, 0x11DD, 0x00DD, 0x33CC, 0x22CC, 0x11CC, 0x00CC,
    0x33BB, 0x22BB, 0x11BB, 0x00BB, 0x33AA, 0x22AA, 0x11AA, 0x00AA,
    0x3399, 0x2299, 0x1199, 0x0099, 0x3388, 0x2288, 0x1188, 0x0088,
    0x3377, 0x2277, 0x1177, 0x0077, 0x3366, 0x2266, 0x1166, 0x0066,
    0x3355, 0x2255, 0x1155, 0x0055, 0x3344, 0x2244, 0x1144, 0x0044,
    0x3333, 0x2233, 0x1133, 0x0033, 0x3322, 0x2222, 0x1122, 0x0022,
    0x3311, 0x2211, 0x1111, 0x0011, 0x3300, 0x2200, 0x1100, 0x0000,
};
#define BP1(i) (*(const UWORD *)((const UBYTE *)bp1 + (WORD)(i)))   /* 0(a2,dN.w) */

static struct BL_PACKED { UWORD lastwait; ULONG topcop; } cd;
static struct BL_PACKED { UWORD dloop[5], loopd; } dl = { { 0, 1, 5, 13, 29 }, 0 };
/* DisplayScroll's data (assembler): the two standard modulos */
static UWORD sc[2] __attribute__((used));
static const UWORD shifs[8] __attribute__((used)) = { 1, 4, 2, 5, 2, 5, 3, 6 };
static const UBYTE flups[4] __attribute__((used)) = { 0, 1, 1, 2 };
static const UWORD blah[1] = { 0 };     /* DisplayRGB's offset 0 */

static ULONG globalloc(ULONG size, ULONG flags)
{
    struct bl_regs r = { .d0 = size, .d1 = flags };

    return BLITZ_ALIBJSR(TOK_globalloc, r);
}

/* a wait at line d1 (bit 8: the line 256 wait unless `prev` has bit 8);
   putwait_i inline (CustomColors), putwait a call for the others */
BL_ALWAYS_INLINE ULONG *putwait_i(ULONG *ins, UWORD line, UWORD prev, UBYTE h)
{
    UBYTE *b = (UBYTE *)ins;

    /* the original's MOVE.l d0,(a1)+:MOVE.b d1,(a1)+:MOVE.b #h,(a1)+:
       MOVE #$fffe,(a1)+ */
    *(ULONG *)b = ((line & 0x100) && !(prev & 0x100)) ? WAITBH : NOWCOP;
    b += 4;
    __asm__("" : "+a"(b));
    *b++ = (UBYTE)line;
    __asm__("" : "+a"(b));
    *b++ = h;
    __asm__("" : "+a"(b));
    {
        UWORD *w = (UWORD *)b;

        *w++ = 0xfffe;
        __asm__("" : "+a"(w));
        return (ULONG *)w;
    }
}

static ULONG *putwait(ULONG *ins, UWORD line, UWORD prev, UBYTE h)
{
    return putwait_i(ins, line, prev, h);
}

/* ------------------------------------------------- main initialisation */

/**
 * @brief Library init: allocates the blank sprite and checks for AGA.
 *
 * mysprite = 32 bytes of cleared chip memory (memlib globalloc); its
 * address goes into the sprite move template spp.  agamac = -1 if LISAID
 * ($DFF07C) has 248 in the low byte, else 0.
 * Fixed (#413): the original put the address into the data words of the
 * SPR0POS/SPR0CTL moves (spp+6/spp+2); here it goes into SPR0PTH/PTL.
 */
static void BLITZ_ROUTINE _codeinit_c(void)
{
    ULONG m = globalloc(32, 65538);

    d.mysprite = m;
    ((UWORD *)spp)[7] = (UWORD)m;               /* fixed #413: spp+14, spp+10 */
    ((UWORD *)spp)[5] = (UWORD)(m >> 16);
    if ((*(volatile UWORD *)0xdff07c & 255) == 248)
        d.agamac = 0xffff;
    else
        d.agamac = 0;
}
BLITZ_THUNK(displaylib_codeinit, _codeinit_c, "a0-a1");

/**
 * @brief Library finit: nothing.
 */
static void BLITZ_ROUTINE _codefinit(void)
{
}

/**
 * @brief DisplayAdjust CopList#,fetchwid,ddfstrt,ddfstop,diwstrt,diwstop:
 *        adds the values to the coplist's fetch width and to the DDF and
 *        DIW moves of its list.
 *
 * The moves are the control moves behind the list's start (coppos+8).
 * a3 = the coplist (!libs {#displaylib,$1380}).
 * Errors (debugger only): uninitialised coplist ("Uninitialised
 * CopList").
 *
 * @param fetchwid  d1: added to the fetch width
 * @param ddfstrt   d2: added to the DDFSTRT data
 * @param ddfstop   d3: added to the DDFSTOP data
 * @param diwstrt   d4: added to the DIWSTRT data
 * @param diwstop   d5: added to the DIWSTOP data
 */
static void BLITZ_ROUTINE _doadjust_c(UWORD fetchwid BL_REG(d1), UWORD ddfstrt BL_REG(d2),
                                      UWORD ddfstop BL_REG(d3), UWORD diwstrt BL_REG(d4),
                                      UWORD diwstop BL_REG(d5))
{
    UBYTE *cop = blitz_string;
    UBYTE *ctrl = (UBYTE *)CM(cop, coppos) + 8;

    CM(cop, fetchwid) += fetchwid;
    W(ctrl, 14) += ddfstrt;
    W(ctrl, 18) += ddfstop;
    W(ctrl, 6) += diwstrt;
    W(ctrl, 10) += diwstop;
}
BLITZ_ALIAS(_doadjust, _doadjust_c);

/**
 * @brief DisplayControls CopList#,BPLCON2,BPLCON3,BPLCON4: changes the
 *        BPLCON2/3/4 moves of the list.
 *
 * The values are XORed into the data of the three moves (and BPLCON3
 * into the coplist's copy, which the palette routines use for their bank
 * moves).  a3 = the coplist.
 * Errors (debugger only): uninitialised coplist.
 *
 * @param bplcon2  d1: XORed into the BPLCON2 data
 * @param bplcon3  d2: XORed into the BPLCON3 data
 * @param bplcon4  d3: XORed into the BPLCON4 data
 */
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE _dobplcons_c(UWORD bplcon2 BL_REG(d1),
                                                        UWORD bplcon3 BL_REG(d2),
                                                        UWORD bplcon4 BL_REG(d3))
{
    UBYTE *cop = blitz_string;
    UBYTE *moves = (UBYTE *)CM(cop, bpcons);

    /* EOR.w into the data words in memory: the original's MOVEM of the
       three moves through d4-d6 needs registers GCC would save first */
    W(moves, 2) ^= bplcon2;
    W(moves, 6) ^= bplcon3;
    W(moves, 10) ^= bplcon4;
    CM(cop, bplcon3) ^= bplcon3;
}
BLITZ_ALIAS_EP(_dobplcons, _dobplcons_c);

/**
 * @brief DisplayGenlock BPLCON0: bits that later InitCopLists OR into
 *        their BPLCON0 move (2 = external sync, 4 = interlace).
 *
 * @param v  d0: the BPLCON0 bits
 */
static void BLITZ_ROUTINE _setgenlock_c(UWORD v BL_REG(d0))
{
    d.genlock = v;
}
BLITZ_ALIAS(_setgenlock, _setgenlock_c);

/**
 * @brief Free CopList: frees the list's memory (memlib globfree).
 *
 * Also called by InitCopList before it builds a new list.  Nothing
 * happens for an uninitialised coplist (size 0); size and cpline are
 * cleared.  a3 = the coplist.
 */
void BLITZ_ROUTINE _freecoplist(void)
{
    UBYTE *cop = blitz_string;
    struct bl_regs r;

    if (!CM(cop, size))
        return;
    r.d0 = CM(cop, size);
    r.d1 = 0;
    r.a0 = 0;
    r.a1 = CM(cop, coppos);
    BLITZ_ALIBJSR(TOK_globfree, r);
    CM(cop, size) = 0;
    CM(cop, cpline) = 0;
}

/* _initcoplist: d1 = ypos, d2 = height, d3 = type, d4 = sprites, d5 =
   colours, -2(a2) = numcustoms, a0 = spriteslib's value, d6 = used
   offset, a3 = coplist */
static void initcoplist(ULONG ypos, ULONG height, ULONG type, ULONG sprites, ULONG colours,
                        const UWORD *args, const UWORD *sprmode, WORD used)
{
    UBYTE *cop = blitz_string;
    ULONG customs, *ins;
    UWORD spmode;                               /* d0: the sprite mode */
    UWORD spoff;                                /* d0: its table offset */
    ULONG aga;                                  /* d0: the AGA flags */
    UWORD banks;                                /* d7: the AGA bank moves */
    UWORD nbp;                                  /* d3: the bitplanes */
    UWORD bpmoves;                              /* d3: their moves */
    ULONG size;                                 /* d0: the list size */
    UWORD res;                                  /* d0: the resolution */
    ULONG bpmove;                               /* d0: MOVE BPLxPT */
    ULONG dotoff;                               /* d0: the dot offset */
    ULONG nop;                                  /* d7: COPNOP */
    const struct modeent *mode;
    UWORD i;

    *(UBYTE **)(blitz_globals + used) = cop;    /* make used */
    spmode = *sprmode;
    CM(cop, spif) = spmode;
    CM(cop, spif) += 2;
    spoff = (UWORD)(spmode + spmode);
    CM(cop, sfetch) = *(const UWORD *)((const UBYTE *)d.slup + (WORD)spoff);
    CM(cop, spres) = *(const UWORD *)((const UBYTE *)d.shup + (WORD)spoff);
    CM(cop, spwid) = *(const UWORD *)((const UBYTE *)d.swup + (WORD)spoff);
    CM(cop, ham8) = 0;
    if ((UBYTE)(type & 0x8f) == 0x88)
        CM(cop, ham8) = 0xffff;
    CM(cop, ypos) = (UWORD)ypos;               /* MOVEM d1-d5 */
    CM(cop, height) = (UWORD)height;
    CM(cop, res) = (UWORD)type;
    CM(cop, numsprites) = (UWORD)sprites;
    CM(cop, numcols) = (UWORD)colours;
    CM(cop, bot) = (UWORD)ypos;
    _freecoplist();
    /* calccustoms */
    customs = *--args;
    CM(cop, numcustoms) = (UWORD)customs;
    if ((WORD)customs < 0) {
        customs = (UWORD)(-(WORD)customs + 1);
        customs = (UWORD)(customs << 2);
        CM(cop, cpline) = (UWORD)customs;
        customs >>= 2;
        BL_SETW(height, (UWORD)height - 1);
        customs = mulu16((UWORD)height, (UWORD)customs);
        CM(cop, numcustoms) = (UWORD)customs;
    }
    /* checkaga */
    aga = type;
    aga = lsr_w(aga, 5);
    aga >>= 1;
    BL_SETW(aga, (UWORD)aga & 0x80c0);
    CM(cop, aga) = (UWORD)aga;
    if ((WORD)aga < 0 && (UWORD)colours) {
        banks = (UWORD)((UWORD)((UWORD)colours - 1) >> 5) + 1;
        banks = (UWORD)(banks + banks);
        BL_SETW(colours, (UWORD)colours + (UWORD)colours + banks);
    }
    /* calcsize */
    CM(cop, colpokes) = (UWORD)colours;
    nbp = (UWORD)type & 15;
    CM(cop, numbp) = nbp;
    bpmoves = nbp + nbp;
    BL_SETW(sprites, (UWORD)sprites << 2);
    size = (UWORD)(bpmoves + (UWORD)sprites + (UWORD)colours + (UWORD)customs + 44);
    size <<= 2;
    CM(cop, size) = size;
    ins = (ULONG *)globalloc(size, 65538);
    CM(cop, coppos) = (ULONG)ins;
    res = CM(cop, res);
    /* firstwait */
    nop = COPNOP;
    *ins++ = nop;
    *ins++ = nop;
    /* ctrl1 */
    {
        UWORD modeoff = (res & 0x300) | B(cop, CMOFF(aga) + 1); /* d1w */
        UWORD resindex = modeoff >> 8;          /* d1w */
        ULONG ctrl[6];
        int k;

        mode = (const struct modeent *)((const UBYTE *)table + (WORD)modeoff);
        CM(cop, resshift) = (UWORD)(2 - resindex);
        for (k = 0; k < 6; k++)         /* mode->ctrl[k] (this form keeps the code) */
            ctrl[k] = ((const ULONG *)((const UBYTE *)mode +
                                       offsetof(struct modeent, ctrl)))[k];
        BL_SETW(ctrl[0], (UWORD)ctrl[0] | CM(cop, sfetch));
        BL_SETW(ctrl[5], (UWORD)ctrl[5] | d.genlock);
        for (k = 0; k < 6; k++)
            ins[k] = ctrl[k];
        CM(cop, fetchwid) = mode->fetchwid;
        CM(cop, xand) = mode->xmask;
        CM(cop, xshift) = mode->xrshift;
        if (res & (1 << 4)) {
            CM(cop, fetchwid) += mode->adjwid;
            W((UBYTE *)ins, 14) -= mode->adjstop;  /* the DDFSTRT data */
        }
        if ((WORD)CM(cop, numbp) > (WORD)mode->maxbp)
            GOTO(maxbperr);
        i = bpb[CM(cop, numbp)];
        if (res & (1 << 7))
            i |= 1 << 11;
        if (res & (1 << 5))
            i |= 1 << 10;
        W((UBYTE *)ins, 22) |= i;
    }
    ins += 6;
    nop = COPNOP;
    /* cols */
    CM(cop, colors) = (ULONG)ins;
    i = CM(cop, colpokes);
    if (i) {
        i--;
        do
            *ins++ = nop;
        while ((WORD)--i != -1);
    }
    /* sprites */
    CM(cop, sprites) = (ULONG)ins;
    i = CM(cop, numsprites);
    if (i) {
        ULONG movpos = spp[0], movctl = spp[1], movpth = spp[2], movptl = spp[3];

        i--;
        do {
            ins[0] = movpos;
            ins[1] = movctl;
            ins[2] = movpth;
            ins[3] = movptl;
            ins += 4;
            movpos += 0x80000;
            movctl += 0x80000;
            movpth += 0x40000;
            movptl += 0x40000;
        } while ((WORD)--i != -1);
    }
    /* ctrl2 */
    CM(cop, bpcons) = (ULONG)ins;
    {
        ULONG mvcon2 = bcp[0], mvcon3 = bcp[1];
        UWORD sprbits;

        if (res & (1 << 6))
            mvcon2 &= ~(1UL << 9);
        sprbits = (res & 0xc00) >> 4;
        BL_SETW(mvcon3, (UWORD)mvcon3 | sprbits);
        sprbits >>= 6;
        if (sprbits)
            sprbits -= 1;
        CM(cop, spri) = sprbits;
        ins[0] = mvcon2;
        ins[1] = mvcon3;
        ins[2] = bcp[2];
        ins[3] = bcp[3];
        ins[4] = bcp[4];
        ins[5] = bcp[5];
        ins += 6;
        CM(cop, bplcon3) = (UWORD)mvcon3;
        CM(cop, sspwid) = (UWORD)lsr_w(CM(cop, spwid), sprbits);
    }
    /* bps */
    CM(cop, bplanes) = (ULONG)ins;
    bpmove = 0x00e00000;
    i = CM(cop, numbp);
    if (i) {
        i = i + i - 1;
        do {
            *ins++ = bpmove;
            bpmove += 0x20000;
        } while ((WORD)--i != -1);
    }
    /* dot */
    dotoff = (ULONG)ins - CM(cop, coppos);
    CM(cop, setup) = (UWORD)((UWORD)bl_divu_w(dotoff, 222) + 3);
    CM(cop, dot) = (ULONG)ins;
    *ins++ = nop;
    *ins++ = nop;
    *ins++ = DMAON;
    /* customs */
    CM(cop, customs) = (ULONG)ins;
    i = CM(cop, cpline);
    if (!i) {
        UWORD n = CM(cop, numcustoms);

        if (n) {
            n--;
            do
                *ins++ = nop;
            while ((WORD)--n != -1);
        }
    } else {
        /* lino */
        UWORD per = (i >> 2) - 2, y = CM(cop, ypos) - 1, n = CM(cop, height) - 2;

        do {
            UBYTE *b = (UBYTE *)ins;
            UWORD k = per;

            b[0] = (UBYTE)y;
            b[1] = 0xe1;
            ((UWORD *)ins)[1] = 0xfffe;
            ins++;
            do
                *ins++ = nop;
            while ((WORD)--k != -1);
            y++;
        } while ((WORD)--n != -1);
        CM(cop, bot) = y - 1;
    }
    /* dob */
    CM(cop, dob) = (ULONG)ins;
    *ins++ = nop;
    *ins++ = nop;
    *ins++ = DMAOFF;
}

/**
 * @brief InitCopList CopList#,ypos,height,type,sprites,colors,numcustoms:
 *        builds the coplist's copper list.
 *
 * Frees an old list, then allocates (chip, cleared) and builds the list
 * (see initcoplist): 2 NOPs (later the start wait), FMODE/DIW/DDF/
 * BPLCON0 from the mode table (resolution x fetch mode of the type),
 * colour NOPs (AGA: with the bank moves), sprite moves, BPLCON2/3/4/1
 * and BPL1/2MOD, the bitplane pointers, a wait + DMA on, the custom area
 * (numcustoms NOPs, or for negative numcustoms per line a wait $e1 and
 * cpline/4-1 NOPs), a wait + DMA off.  The coplist becomes the used one.
 * a3 = the coplist (!libs {#displaylib,$1380}).
 * Errors: more bitplanes than the resolution allows ("Illegal Number of
 * BitPlanes for Resolution"); fixed: in the normal code (#412).
 *
 * @param ypos     d1: the first line of the display
 * @param height   d2: the number of lines
 * @param type     d3: bitplanes (bits 0-3), resolution, fetch mode,
 *                 sprite resolution and AGA flags
 * @param sprites  d4: the number of sprite channels
 * @param colours  d5: the number of colours
 * @param used     d6: the offset of the "used" variable (!libs
 *                 {#displaylib,$0604})
 * @param args     a2: the argument stack, numcustoms below it
 * @param sprmode  a0: spriteslib's value (the sprite mode)
 */
static void BLITZ_ROUTINE _initcoplist_c(ULONG ypos BL_REG(d1), ULONG height BL_REG(d2),
                                         ULONG type BL_REG(d3), ULONG sprites BL_REG(d4),
                                         ULONG colours BL_REG(d5), ULONG used BL_REG(d6),
                                         const UWORD *args BL_REG(a2),
                                         const UWORD *sprmode BL_REG(a0))
{
    initcoplist(ypos, height, type, sprites, colours, args, sprmode, (WORD)used);
}

/**
 * @brief InitCopList CopList#,type: the quick form of InitCopList.
 *
 * ypos 44, height 256, 8 sprites, no custom area; the colours come from
 * the number of bitplanes (colup: 2^n, 256 for 8 and more), halved with
 * type bit 5, 32 with type bit 6.  d1 arrives as the type and becomes the
 * ypos (only its low word is set).
 * Errors: as the long form.
 *
 * @param type     d1: the type
 * @param height   d2: the caller's d2 (only its low word is set)
 * @param used     d6: the offset of the "used" variable
 * @param sprmode  a0: spriteslib's value (the sprite mode)
 */
static void BLITZ_ROUTINE _initcoplist2_c(ULONG type BL_REG(d1), ULONG height BL_REG(d2),
                                          ULONG used BL_REG(d6), const UWORD *sprmode BL_REG(a0))
{
    ULONG ypos = type, colours;

    BL_SETW(ypos, 44);
    BL_SETW(height, 256);
    colours = colup[(UWORD)type & 15];
    if (type & (1 << 5))
        colours >>= 1;
    if (type & (1 << 6))
        colours = 32;
    initcoplist(ypos, height, type, 8, colours, colup + 1, sprmode, (WORD)used);
}
BLITZ_ALIAS(_initcoplist, _initcoplist_c);
BLITZ_ALIAS(_initcoplist2, _initcoplist2_c);

/* ---------------------------------------- CreateDisplay (Blitz mode only) */

/**
 * @brief CreateDisplay CopList#[,CopList#..]: shows one or more coplists
 *        (Blitz mode only).
 *
 * Fills the waits of every list (start - setup lines, the display start,
 * the display end), links the lists with COP2LC/COPJMP2 moves, ends the
 * last with a wait for the end, waits for the blitter and puts the first
 * list on COP1LC (and switchlib's coplist, $C205).  a3 is left on the
 * last coplist (not a bug: the compiler reloads it).
 * Errors: an uninitialised coplist ("Uninitialised CopList"); fixed: in the normal code (#412).
 *
 * @param count     d7: the number of coplists
 * @param args      a2: the argument stack, the coplist numbers below it
 * @param coplists  a0: the coplist objects (!libs {#displaylib,$1001})
 */
static void BLITZ_ROUTINE _createdisplay_c(UWORD count BL_REG(d7), const UWORD *args BL_REG(a2),
                                           UBYTE *coplists BL_REG(a0))
{
    UBYTE *cop;
    ULONG *ins;
    UWORD line, height;

    if ((WORD)--count < 0)
        return;
    cop = coplists + (WORD)(UWORD)(*--args << 7);
    blitz_string = cop;
    if (!CM(cop, size))
        GOTO(uniniterr);
    cd.topcop = CM(cop, coppos);
    cd.lastwait = 0;
    for (;;) {
        /* nxlink */
        line = CM(cop, ypos);
        height = CM(cop, height);
        line -= CM(cop, setup);
        ins = putwait((ULONG *)CM(cop, coppos), line, cd.lastwait, 0xe1);
        cd.lastwait = line;
        line += CM(cop, setup);
        ins = putwait((ULONG *)CM(cop, dot), line, cd.lastwait, 0x01);
        line += height;
        ins = putwait((ULONG *)CM(cop, dob), line, CM(cop, bot), 0x01);
        cd.lastwait = line;
        /* dolink */
        ins++;
        if ((WORD)--count == -1)
            break;
        /* another */
        cop = coplists + (WORD)(UWORD)(*--args << 7);
        blitz_string = cop;
        if (!CM(cop, size))
            GOTO(uniniterr);
        {
            ULONG addr = CM(cop, coppos);
            UWORD *move = (UWORD *)ins;

            move[0] = 0x86;
            move[1] = (UWORD)addr;
            move[2] = 0x84;
            move[3] = (UWORD)(addr >> 16);
            ins += 2;
            *ins = STROBE1;
        }
    }
    *ins = WAITEND;
    {
        volatile UBYTE *dmaconr = (volatile UBYTE *)0xdff002;
        struct bl_regs r = { .a0 = cd.topcop };

        (void)(*dmaconr & (1 << 6));            /* BlitWait */
        while (*dmaconr & (1 << 6))
            ;
        __asm volatile("move.l %1,%0" : "=m"(*(volatile ULONG *)0xdff080) : "d"(cd.topcop));
        BLITZ_ALIBJSR(TOK_setcoplist, r);
    }
}
BLITZ_ALIAS(_createdisplay, _createdisplay_c);

/* ------------------------------------------------- display bitmap routines */

/* the bitplane pointer moves: one plane */
BL_ALWAYS_INLINE UWORD *setptr(UWORD *a2, ULONG v)
{
    a2[2] = (UWORD)v;
    a2[0] = (UWORD)(v >> 16);
    return a2 + 4;
}

/* The original's code (assembler: the C of DisplayBitMap stayed 19 %
   slower, GCC kept the plane pointer in a data register); offsets of
   struct bb_coplist: x0 62, x1 66, resshift 74, bplanes 20, numbp 38,
   fetchwid/xand/xshift 42-46 (MOVEM), ham8 90, res 52 */
#define CMAT(m, o) static_assert(offsetof(struct bb_coplist, m) == (o))
CMAT(colors, 8); CMAT(sprites, 12); CMAT(bplanes, 20); CMAT(dob, 32); CMAT(numbp, 38);
CMAT(fetchwid, 42); CMAT(xand, 44); CMAT(xshift, 46); CMAT(ypos, 48); CMAT(height, 50);
CMAT(res, 52); CMAT(numsprites, 54); CMAT(numcols, 56); CMAT(x0, 62); CMAT(x1, 66);
CMAT(bplcon3, 70); CMAT(aga, 72); CMAT(resshift, 74); CMAT(spif, 84); CMAT(sspwid, 88);
CMAT(ham8, 90); CMAT(csprites, 92); CMAT(spri, 126); CMAT(customs, 28); CMAT(cpline, 60);

/**
 * @brief DisplayBitMap CopList#,bmap,x,y: shows a bitmap at a position.
 *
 * Sets the modulos, the BPLCON1 scroll value (bp1 table) and the bitplane
 * pointers (HAM8: planes 7 and 8 first) for the position, and remembers
 * x in x0/x1 for DisplayScroll.  a3 is left on the bp1 table (not a bug:
 * the compiler reloads it).
 * Errors (debugger only): uninitialised coplist.
 *
 * @arg a0 bm, the bitmap (!libs {#bitmaplib,$1081})
 * @arg d2 x, the x position (quick)
 * @arg d3 y, the y position
 */
BLITZ_ASM_ROUTINE(_displaybmap2,
"   move.l  d2,62(a3)\n"                /* x0, x1 */
"   move.l  d2,66(a3)\n"
"   move.w  74(a3),d7\n"                /* resshift */
"   asl.l   d7,d2\n"
"   swap    d2\n"
"   move.l  20(a3),a2\n"                /* the bitplane moves */
"   move.w  38(a3),d0\n"                /* numbp */
"   beq.s   2f\n"
"   subq.w  #1,d0\n"
"   movem.w 42(a3),d5-d7\n"             /* fetchwid, xand, xshift */
"   move.w  (a0),d1\n"                  /* the modulos */
"   sub.w   d5,d1\n"
"   move.w  d1,-6(a2)\n"
"   move.w  d1,-2(a2)\n"
"   move.w  d2,d4\n"                    /* the fine scroll */
"   and.w   d6,d4\n"
"   move.w  90(a3),d5\n"                /* ham8 */
"   add.w   d4,d4\n"
"   lea     _bp1(pc),a3\n"              /* a3 stays here (not a bug) */
"   move.w  0(a3,d4.w),-10(a2)\n"
"   not.w   d6\n"
"   and.w   d6,d2\n"
"   ext.l   d2\n"
"   asr.w   d7,d2\n"
"   mulu.w  (a0),d3\n"                  /* the offset */
"   add.l   d3,d2\n"
"   lea     8(a0),a0\n"
"   addq.l  #2,a2\n"
"   tst.w   d5\n"
"   beq.s   1f\n"
"   move.l  24(a0),d1\n"                /* HAM8: planes 7 and 8 first */
"   add.l   d2,d1\n"
"   move.w  d1,4(a2)\n"
"   swap    d1\n"
"   move.w  d1,(a2)\n"
"   addq.l  #8,a2\n"
"   move.l  28(a0),d1\n"
"   add.l   d2,d1\n"
"   move.w  d1,4(a2)\n"
"   swap    d1\n"
"   move.w  d1,(a2)\n"
"   addq.l  #8,a2\n"
"   subq.w  #2,d0\n"
"1: move.l  (a0)+,d1\n"
"   add.l   d2,d1\n"
"   move.w  d1,4(a2)\n"
"   swap    d1\n"
"   move.w  d1,(a2)\n"
"   addq.l  #8,a2\n"
"   dbf     d0,1b\n"
"2: rts");

/**
 * @brief DisplayBitMap CopList#,bmap: shows a bitmap.
 *
 * Sets the modulos and the bitplane pointers (HAM8: planes 7 and 8
 * first); with smooth scrolling in the type (bit 4) the x,y form at 0,0.
 * Fixed (#411): without smooth scrolling x0/x1 (DisplayScroll's start)
 * are 0 too; the original stored the caller's d2/d3 there.
 * Errors (debugger only): uninitialised coplist.
 *
 * @arg a0 bm, the bitmap (!libs {#bitmaplib,$1081})
 */
/* the original's code (see _displaybmap2) with the fix of #411 */
BLITZ_ASM_ROUTINE(_displaybmap,
"   btst    #4,53(a3)\n"                /* smooth scrolling: the x,y form at 0,0 */
"   beq.s   1f\n"
"   moveq   #0,d2\n"
"   moveq   #0,d3\n"
"   bra     __displaybmap2\n"
"1: moveq   #0,d0\n"                    /* fixed (#411): x0/x1 0, not d2/d3 */
"   move.l  d0,62(a3)\n"
"   move.l  d0,66(a3)\n"
"   move.l  20(a3),a2\n"
"   move.w  38(a3),d0\n"
"   beq.s   3f\n"
"   subq.w  #1,d0\n"
"   move.w  (a0),d1\n"
"   sub.w   42(a3),d1\n"
"   move.w  d1,-6(a2)\n"
"   move.w  d1,-2(a2)\n"
"   lea     8(a0),a0\n"
"   addq.l  #2,a2\n"
"   tst.w   90(a3)\n"
"   beq.s   2f\n"
"   move.w  24(a0),(a2)\n"              /* HAM8: planes 7 and 8 first */
"   addq.l  #4,a2\n"
"   move.w  26(a0),(a2)\n"
"   addq.l  #4,a2\n"
"   move.w  28(a0),(a2)\n"
"   addq.l  #4,a2\n"
"   move.w  30(a0),(a2)\n"
"   addq.l  #4,a2\n"
"   subq.w  #2,d0\n"
"2: move.w  (a0)+,(a2)\n"
"   addq.l  #4,a2\n"
"   move.w  (a0)+,(a2)\n"
"   addq.l  #4,a2\n"
"   dbf     d0,2b\n"
"3: rts");

/* scludge: two bitmaps, d2/d5 = x (quick), d3/d6 = y */
static void displaydbmap2(UBYTE *cop, const UBYTE *bm1, const UBYTE *bm2,
                          ULONG xoff1, ULONG yoff1, ULONG xoff2, ULONG yoff2)
{
    UWORD *bplptr;
    ULONG fetchwid, bpr, xmask, shift;
    UWORD n;

    CM(cop, x0) = xoff1;
    CM(cop, x1) = xoff2;
    shift = CM(cop, resshift);
    xoff1 = BL_SWAP(asl_l(xoff1, shift));
    xoff2 = BL_SWAP(asl_l(xoff2, shift));
    bplptr = (UWORD *)CM(cop, bplanes);
    n = CM(cop, numbp);
    if (!n)
        return;
    fetchwid = BL_EXTL(CM(cop, fetchwid));
    xmask = BL_EXTL(CM(cop, xand));
    shift = BL_EXTL(CM(cop, xshift));
    blitz_string = (UBYTE *)bp1;                /* LEA bp1(pc),a3 */
    bpr = W(bm1, 0);
    yoff1 = mulu16((UWORD)bpr, (UWORD)yoff1);
    bplptr[-3] = (UWORD)(bpr - fetchwid);
    bpr = W(bm2, 0);
    yoff2 = mulu16((UWORD)bpr, (UWORD)yoff2);
    bplptr[-1] = (UWORD)(bpr - fetchwid);
    {
        UWORD scroll1 = BP1((UWORD)((UWORD)xoff1 & (UWORD)xmask) * 2);
        UWORD scroll2 = BP1((UWORD)((UWORD)xoff2 & (UWORD)xmask) * 2);

        bplptr[-5] = (scroll2 & 0xf0f0) | (scroll1 & 0x0f0f);
    }
    BL_SETW(xmask, ~(UWORD)xmask);
    BL_SETW(xoff1, (UWORD)xoff1 & (UWORD)xmask);
    xoff1 = asr_w(BL_EXTL(xoff1), shift) + yoff1;
    BL_SETW(xoff2, (UWORD)xoff2 & (UWORD)xmask);
    xoff2 = asr_w(BL_EXTL(xoff2), shift) + yoff2;
    n--;
    bm1 += 8;
    bm2 += 8;
    bplptr += 1;
    for (;;) {
        bplptr = setptr(bplptr, *(const ULONG *)bm1 + xoff1);
        bm1 += 4;
        if ((WORD)--n == -1)
            return;
        bplptr = setptr(bplptr, *(const ULONG *)bm2 + xoff2);
        bm2 += 4;
        if ((WORD)--n == -1)
            return;
    }
}

/**
 * @brief DisplayBitMap CopList#,bmap,x,y,bmap,x,y: shows two bitmaps
 *        (dual playfield) at positions.
 *
 * As the single form, the planes alternate between the two bitmaps; the
 * BPLCON1 value combines both scroll values.  a3 is left on the bp1
 * table.
 * Errors (debugger only): uninitialised coplist.
 *
 * @param bm1   a0: the first bitmap (!libs {#bitmaplib,$1081})
 * @param bm2   a1: the second bitmap (!libs {#bitmaplib,$1184})
 * @param x1    d2: the first x position (quick)
 * @param y1    d3: the first y position
 * @param x2    d5: the second x position (quick)
 * @param args  a2: the argument stack, the second y below it
 */
static void BLITZ_ROUTINE _displaydbmap2_c(const UBYTE *bm1 BL_REG(a0), const UBYTE *bm2 BL_REG(a1),
                                           ULONG x1 BL_REG(d2), ULONG y1 BL_REG(d3),
                                           ULONG x2 BL_REG(d5), const UWORD *args BL_REG(a2))
{
    displaydbmap2(blitz_string, bm1, bm2, x1, y1, x2, args[-1]);
}

/**
 * @brief DisplayBitMap CopList#,bmap,bmap: shows two bitmaps (dual
 *        playfield).
 *
 * The modulos and the bitplane pointers, alternating between the two
 * bitmaps; x0/x1 = 0.  With smooth scrolling (type bit 4) the x,y form at
 * 0,0.
 * Errors (debugger only): uninitialised coplist.
 *
 * @param bm1  a0: the first bitmap (!libs {#bitmaplib,$1081})
 * @param bm2  a1: the second bitmap (!libs {#bitmaplib,$1182})
 */
static void BLITZ_ROUTINE _displaydbmap_c(const UBYTE *bm1 BL_REG(a0), const UBYTE *bm2 BL_REG(a1))
{
    UBYTE *cop = blitz_string;
    UWORD *bplptr;
    UWORD planes, modulo;

    if (B(cop, CMOFF(res) + 1) & (1 << 4)) {
        displaydbmap2(cop, bm1, bm2, 0, 0, 0, 0);
        return;
    }
    CM(cop, x0) = 0;
    CM(cop, x1) = 0;
    bplptr = (UWORD *)CM(cop, bplanes);
    planes = CM(cop, numbp);
    if (!planes)
        return;
    planes--;
    modulo = W(bm1, 0) - CM(cop, fetchwid);
    bplptr[-3] = modulo;
    modulo = W(bm2, 0) - CM(cop, fetchwid);
    bplptr[-1] = modulo;
    bm1 += 8;
    bm2 += 8;
    bplptr += 1;
    for (;;) {
        bplptr = setptr(bplptr, *(const ULONG *)bm1);
        bm1 += 4;
        if ((WORD)--planes == -1)
            return;
        bplptr = setptr(bplptr, *(const ULONG *)bm2);
        bm2 += 4;
        if ((WORD)--planes == -1)
            return;
    }
}
BLITZ_ALIAS(_displaydbmap, _displaydbmap_c);
BLITZ_ALIAS(_displaydbmap2, _displaydbmap2_c);

/* ------------------------------------------------------ sprite routines */

/**
 * @brief DisplaySprite CopList#,Sprite#,X,Y,Sprite Channel: shows a
 *        sprite on one or more channels.
 *
 * Computes SPRxPOS/SPRxCTL from the position minus the handle (the x
 * handle scaled by spri), clips at the top and the bottom of the display
 * and writes position, control and data pointers into the channel's
 * sprite moves (attached sprites: two channels per part); channels from
 * numsprites on are those of CustomSprites.  A sprite completely above
 * or below the display gets the blank sprite (spriteoff).  Every register is
 * reused; the word loads into d2/d3 keep the upper word of the caller's
 * register (BL_SETW below).
 * Fixed (#414): the channels of the sprite must fit into the bank of its
 * first channel (the original checked them against both banks together,
 * so a sprite spanning the last normal channel and the CustomSprites bank
 * overwrote the BPLCON moves).  Fixed (#949): spri stays after
 * CustomChunky's split form (the original: 0).
 * Errors: an uninitialised sprite ("Uninitialised Sprite"), not enough
 * channels in the bank ("Not Enough Sprite Channels"); fixed: in the
 * normal code (#412).
 *
 * @arg a1 spr, the sprite (!libs {#spriteslib,$1181})
 * @arg d2 x, the x position (quick)
 * @arg d3 y, the y position
 * @arg d4 channel, the first sprite channel
 */
/* The original's code (assembler: the C stayed 1.56 times slower, it
   needs the carry of ASL/LSL/LSR for the control bits and the upper
   words of the registers), with the fix of #414 and the errors in the
   normal code (#412, by JSR as before).  Offsets of struct bb_coplist:
   sprites 12, numsprites 54, csprites 92, spri 126, resshift 74, height
   50, spif 84, ypos 48, sspwid 88; of d: mysprite 22, agamac 26 */
/* spriteoff (label 20) - the blank sprite into the channels of a sprite above or
   below the display.  Fixed (#1051): it chooses the bank as the visible
   path does (label 14); the original always wrote into the normal sprite
   moves at chan x 16, so a channel of the CustomSprites bank wrote behind
   them, over the BPLCON moves, and the custom channel kept the sprite
   (bug-orig test displaylib-spriteoff-custom-bank).  A visible sprite
   does not run this code */
static_assert(offsetof(__typeof__(d), mysprite) == 22);
static_assert(offsetof(__typeof__(d), agamac) == 26);
BLITZ_ASM_ROUTINE(_displaysprite,
"   tst.l   (a1)\n"
"   bne.s   1f\n"
"   jsr     _nosprierr\n"
"1: move.w  d4,d5\n"
"   move.w  54(a3),d6\n"                /* numsprites */
"   cmp.w   d6,d4\n"                    /* fixed (#414): the custom bank */
"   bcs.s   2f\n"                       /* only for a first channel in it */
"   tst.l   92(a3)\n"                   /* csprites */
"   beq.s   2f\n"
"   add.w   d6,d6\n"
"2: add.w   6(a1),d5\n"
"   cmp.w   d5,d6\n"
"   bpl.s   3f\n"
"   jsr     _spriterr\n"
"3: move.l  d2,d1\n"
"   move.w  d3,d2\n"
"   move.w  d4,d3\n"
"   movem.w 12(a1),d4-d5\n"             /* the handle */
"   move.w  126(a3),d6\n"               /* spri */
"   asl.w   #2,d4\n"
"   asr.w   d6,d4\n"
"   swap    d1\n"
"   move.w  74(a3),d6\n"                /* resshift */
"   rol.l   d6,d1\n"
"   add.w   #128*4,d1\n"
"   sub.w   d4,d1\n"
"   sub.w   d5,d2\n"
"   move.w  50(a3),d0\n"                /* height */
"   addq.w  #1,d0\n"
"   sub.w   d2,d0\n"
"   ble     20f\n"                      /* off bottom */
"   moveq   #0,d4\n"
"   move.w  4(a1),d5\n"
"   tst.w   d2\n"
"   bpl.s   4f\n"
"   add.w   d2,d5\n"
"   ble     20f\n"                      /* off top */
"   exg     d2,d4\n"
"   neg.w   d4\n"
"   move.w  84(a3),d7\n"                /* spif */
"   ext.l   d4\n"
"   asl.l   d7,d4\n"
"4: cmp.w   d5,d0\n"
"   bpl.s   5f\n"
"   move.w  d0,d5\n"
"5: add.w   48(a3),d2\n"                /* ypos: d2 = start, d5 = height */
"   moveq   #0,d7\n"                    /* pos/ctrl in d6/d7 */
"   move.w  d2,d6\n"
"   asl.w   #8,d6\n"
"   bcc.s   6f\n"
"   bset    #2,d7\n"
"6: tst.w   _d+26\n"                    /* agamac */
"   bne.s   7f\n"
"   and.w   #0xfffc,d1\n"
"7: lsr.w   #1,d1\n"
"   bcc.s   8f\n"
"   bset    #3,d7\n"
"8: lsr.w   #1,d1\n"
"   bcc.s   9f\n"
"   bset    #4,d7\n"
"9: lsr.w   #1,d1\n"
"   bcc.s   10f\n"
"   bset    #0,d7\n"
"10:tst.w   d1\n"
"   bpl.s   11f\n"
"   moveq   #0,d1\n"
"11:cmp.w   #256,d1\n"
"   bmi.s   12f\n"
"   move.w  #255,d1\n"
"12:move.b  d1,d6\n"
"   add.w   d5,d2\n"                    /* the end line - 1 */
"   subq.w  #1,d2\n"
"   lsl.w   #8,d2\n"
"   bcc.s   13f\n"
"   bset    #1,d7\n"
"13:or.w    d2,d7\n"
"   tst.w   8(a1)\n"
"   bpl.s   14f\n"
"   bset    #7,d7\n"
"14:move.l  12(a3),a0\n"                /* sprites */
"   cmp.w   54(a3),d3\n"
"   bcs.s   15f\n"
"   sub.w   54(a3),d3\n"
"   move.l  92(a3),a0\n"                /* the CustomSprites bank */
"15:lsl.w   #4,d3\n"
"   add.w   d3,a0\n"
"   move.l  (a1),d0\n"
"   add.l   d4,d0\n"
"   move.w  10(a1),d1\n"
"   ext.l   d1\n"
"   move.w  6(a1),d2\n"
"   subq.w  #1,d2\n"
"16:move.w  d6,2(a0)\n"
"   move.w  d7,6(a0)\n"
"   move.w  d0,14(a0)\n"
"   swap    d0\n"
"   move.w  d0,10(a0)\n"
"   swap    d0\n"
"   add.l   d1,d0\n"
"   lea     16(a0),a0\n"
"   tst.w   8(a1)\n"
"   bpl.s   17f\n"
"   move.w  d6,2(a0)\n"                 /* attached */
"   move.w  d7,6(a0)\n"
"   move.w  d0,14(a0)\n"
"   swap    d0\n"
"   move.w  d0,10(a0)\n"
"   swap    d0\n"
"   add.l   d1,d0\n"
"   lea     16(a0),a0\n"
"   subq.w  #1,d2\n"
"17:add.w   88(a3),d6\n"                /* sspwid */
"   dbf     d2,16b\n"
"   rts\n"
"20:move.w  6(a1),d2\n"                 /* spriteoff, see above */
"   subq.w  #1,d2\n"
"   move.l  12(a3),a0\n"                /* sprites */
"   cmp.w   54(a3),d3\n"                /* fixed (#1051): the bank as */
"   bcs.s   23f\n"                      /* for a visible sprite */
"   sub.w   54(a3),d3\n"
"   move.l  92(a3),a0\n"                /* the CustomSprites bank */
"23:lsl.w   #4,d3\n"
"   add.w   d3,a0\n"
"21:clr.w   2(a0)\n"
"   clr.w   6(a0)\n"
"   move.w  _d+22(pc),10(a0)\n"         /* mysprite */
"   move.w  _d+24(pc),14(a0)\n"
"   lea     16(a0),a0\n"
"   tst.w   8(a1)\n"
"   bpl.s   22f\n"
"   clr.w   2(a0)\n"
"   clr.w   6(a0)\n"
"   move.w  _d+22(pc),10(a0)\n"
"   move.w  _d+24(pc),14(a0)\n"
"   lea     16(a0),a0\n"
"   subq.w  #1,d2\n"
"22:dbf     d2,21b\n"
"   rts");

/* ------------------------------------------------ palette routines */

/* simple: ECS colour moves from the palette at a0 (inline in
   CustomColors: the loop in the original's form, MOVE.b into the low byte
   and the word shifts on the whole register) */
BL_ALWAYS_INLINE void simple(const UBYTE *pal, ULONG *ins, UWORD count)
{
    ULONG move = 0x01800000;                    /* MOVE #$180,d0:SWAP d0 (low
                                                   word replaced below) */
    ULONG step = 0x20000;                       /* MOVEQ #2,d1:SWAP d1 */

    if ((WORD)count > 32)
        GOTO(agapalerr);
    OPAQUE(step);
    count--;
    do {
        BL_SETW(move, W(pal, 0));
        move = lsr_wi(move, 4);
        BL_SETB(move, B(pal, 4));
        move = asl_wi(move, 4);
        BL_SETB(move, B(pal, 8));
        move = lsr_wi(move, 4);
        *ins++ = move;
        __asm__("" : "+a"(ins));                /* MOVE.l d0,(a1)+ */
        move += step;
        pal += 12;
    } while ((WORD)--count != -1);
    OVERRUN(blitz_string, ins);
}

/* complex2: AGA, banks of 32 colours, high and low nibbles */
static void complex2(const UBYTE *pal, ULONG *ins, ULONG bankmove, UWORD count)
{
    ULONG move;

    count--;
    do {
        UWORD last = 31, left;
        const UBYTE *bankpal = pal;

        if ((WORD)(count - last) < 0)           /* CMP d6,d7:BPL */
            last = count;
        *ins++ = bankmove;
        left = last;
        move = 0x01800000;                      /* MOVE #$180,d1:SWAP d1 */
        do {
            BL_SETW(move, W(pal, 0) >> 4);
            move = (move & 0xffffff00) | B(pal, 4);
            BL_SETW(move, (UWORD)move << 4);
            move = (move & 0xffffff00) | B(pal, 8);
            BL_SETW(move, (UWORD)move >> 4);
            *ins++ = move;
            move += 0x20000;
            pal += 12;
        } while ((WORD)--left != -1);
        bankmove ^= 1 << 9;
        *ins++ = bankmove;
        left = last;
        move = 0x01800000;
        pal = bankpal;
        do {
            UBYTE b = (UBYTE)(B(pal, 4) << 4);

            BL_SETW(move, W(pal, 0));
            move = (move & 0xffffff00) | (UBYTE)((B(pal, 8) & 15) | b);
            *ins++ = move;
            move += 0x20000;
            pal += 12;
        } while ((WORD)--left != -1);
        bankmove ^= 1 << 9;
        BL_SETW(bankmove, (UWORD)bankmove + 0x2000);
        count -= 32;
    } while ((WORD)count >= 0);
    OVERRUN(blitz_string, ins);
}

/**
 * @brief DisplayPalette CopList#,Palette#: puts a palette into the list's
 *        colour moves.
 *
 * numcols colours from colour 0; ECS: one move per colour (simple), AGA
 * (aga bit 15): per bank of 32 colours a bank move and the high and low
 * nibbles (complex2).
 * Errors: an uninitialised palette ("Uninitialised Palette"), a list
 * overrun ("Not Enough Custom Cops"); fixed: in the normal code (#412).
 *
 * @arg a0 pal, the palette (!libs {#palettelib,$1081})
 * @arg d1 palnum, the palette number (not used)
 */

/**
 * @brief DisplayPalette CopList#,Palette#,coloroffset: as DisplayPalette,
 *        from the palette's colour coloroffset.
 *
 * @arg a0 pal, the palette (!libs {#palettelib,$1081})
 * @arg d1 palnum, the palette number (not used)
 * @arg d2 coloff, the first colour taken from the palette (word
 *     offset of 12 bytes per entry: >= 2731 goes backwards)
 */

/**
 * @brief DisplayPalette CopList#,Palette#,coloroffset,bankoffset: as
 *        DisplayPalette, from colour coloroffset into colour bank
 *        bankoffset (AGA).
 *
 * @arg a0 pal, the palette (!libs {#palettelib,$1081})
 * @arg d1 palnum, the palette number (not used)
 * @arg d2 coloff, the first colour taken from the palette
 * @arg d3 bankoff, added to the bank bits of BPLCON3 (bits 13-15)
 */
/* The three forms of DisplayPalette: the original's code (assembler:
   the C of the colour loop stayed 1.8 times slower, its word and byte
   moves into one register are MOVE.b and LSR/ASL.w on the 68000); the
   errors in the normal code (#412), reached by JSR as from the C of
   CustomColors.  Offsets of struct bb_coplist: colors 8, numcols 56, aga
   72, bplcon3 70, dob 32 */
BLITZ_ASM_BLOCK(displaypalette,
"   .globl  __displaypalette, __displaypalette2, __displaypalette3\n"
"__displaypalette3:\n"
"   move.l  (a0),d0\n"
"   bne.s   1f\n"
"   jsr     _nopalerr\n"
"1: move.l  d0,a0\n"
"   addq.l  #4,a0\n"
"   mulu.w  #12,d2\n"                   /* the colour offset */
"   add.w   d2,a0\n"
"   move.l  8(a3),a1\n"                 /* colors */
"   move.w  56(a3),d7\n"                /* numcols */
"   beq     9f\n"
"   tst.w   72(a3)\n"                   /* aga */
"   bpl     10f\n"
"   asl.w   #8,d3\n"                    /* the bank offset */
"   asl.w   #5,d3\n"
"   move.l  #0x1060000,d0\n"
"   move.w  70(a3),d0\n"                /* bplcon3 */
"   add.w   d3,d0\n"
"   bra.s   5f\n"
"__displaypalette2:\n"
"   move.l  (a0),d0\n"
"   bne.s   1f\n"
"   jsr     _nopalerr\n"
"1: move.l  d0,a0\n"
"   addq.l  #4,a0\n"
"   mulu.w  #12,d2\n"
"   add.w   d2,a0\n"
"   bra.s   2f\n"
"__displaypalette:\n"
"   move.l  (a0),d0\n"
"   bne.s   1f\n"
"   jsr     _nopalerr\n"
"1: move.l  d0,a0\n"
"   addq.l  #4,a0\n"
"2: move.l  8(a3),a1\n"
"   move.w  56(a3),d7\n"
"   beq     9f\n"
"   tst.w   72(a3)\n"
"   bpl     10f\n"
"   move.l  #0x1060000,d0\n"            /* complex: AGA */
"   move.w  70(a3),d0\n"
"5: moveq   #2,d2\n"                    /* complex2: banks of 32 colours */
"   swap    d2\n"
"   moveq   #12,d3\n"
"   subq.w  #1,d7\n"
"6: moveq   #31,d6\n"                   /* nxbank */
"   cmp.w   d6,d7\n"
"   bpl.s   7f\n"
"   move.w  d7,d6\n"
"7: move.l  d0,(a1)+\n"
"   move.w  d6,d5\n"
"   move.w  #0x180,d1\n"
"   swap    d1\n"
"   move.l  a0,a2\n"
"8: move.w  (a0),d1\n"                  /* nxcb1: the high nibbles */
"   lsr.w   #4,d1\n"
"   move.b  4(a0),d1\n"
"   asl.w   #4,d1\n"
"   move.b  8(a0),d1\n"
"   lsr.w   #4,d1\n"
"   move.l  d1,(a1)+\n"
"   add.l   d2,d1\n"
"   add.w   d3,a0\n"
"   dbf     d5,8b\n"
"   bchg    #9,d0\n"
"   move.l  d0,(a1)+\n"
"   move.w  d6,d5\n"
"   move.w  #0x180,d1\n"
"   swap    d1\n"
"   move.l  a2,a0\n"
"11:move.w  (a0),d1\n"                  /* nxcb2: the low nibbles */
"   move.b  8(a0),d1\n"
"   and.b   #15,d1\n"
"   move.b  4(a0),d4\n"
"   asl.b   #4,d4\n"
"   or.b    d4,d1\n"
"   move.l  d1,(a1)+\n"
"   add.l   d2,d1\n"
"   add.w   d3,a0\n"
"   dbf     d5,11b\n"
"   bchg    #9,d0\n"
"   add.w   #0x2000,d0\n"
"   sub.w   #32,d7\n"
"   bpl     6b\n"
"9: cmp.l   32(a3),a1\n"                /* dunp: dob */
"   ble.s   12f\n"
"   jsr     _overrunerr\n"
"12:rts\n"
"10:cmp.w   #32,d7\n"                   /* simple: ECS */
"   ble.s   13f\n"
"   jsr     _agapalerr\n"
"13:move.w  #0x180,d0\n"
"   swap    d0\n"
"   moveq   #2,d1\n"
"   swap    d1\n"
"   moveq   #12,d2\n"
"   subq.w  #1,d7\n"
"14:move.w  (a0),d0\n"                  /* sloop */
"   lsr.w   #4,d0\n"
"   move.b  4(a0),d0\n"
"   asl.w   #4,d0\n"
"   move.b  8(a0),d0\n"
"   lsr.w   #4,d0\n"
"   move.l  d0,(a1)+\n"
"   add.l   d1,d0\n"
"   add.w   d2,a0\n"
"   dbf     d7,14b\n"
"   cmp.l   32(a3),a1\n"
"   ble.s   15f\n"
"   jsr     _overrunerr\n"
"15:rts");

/* CustomColors CopList#,CCOffset,YPos,Palette,startcol,numcols */
BL_ALWAYS_INLINE void customcols(UWORD ccoffset, UWORD ypos, const UBYTE *pal, UWORD startcol,
                                 UWORD numcols)
{
    ULONG *ins = (ULONG *)((UBYTE *)CM(blitz_string, customs) + (WORD)(UWORD)(ccoffset << 2));
    UWORD y = ypos + CM(blitz_string, ypos);
    ULONG bankmove;

    ins = putwait_i(ins, y, CM(blitz_string, bot), 0xe1);
    CM(blitz_string, bot) = y + 1;
    {
        ULONG p = L(pal, 0);

        if (!p)
            GOTO(nopalerr);
        pal = (const UBYTE *)p + 4;
    }
    {
        /* the original's MULU #12 (ADD.w of the low word): * 4 + * 8 */
        UWORD x4 = (UWORD)startcol << 2;

        pal += (WORD)(UWORD)(x4 + (UWORD)(x4 << 1));
    }
    if (!numcols) {
        OVERRUN(blitz_string, ins);
        return;
    }
    if ((WORD)CM(blitz_string, aga) >= 0) {
        simple(pal, ins, numcols);
        return;
    }
    bankmove = 0x01060000 | (UWORD)(CM(blitz_string, bplcon3) | (UWORD)((startcol & 0xe0) << 8));
    complex2(pal, ins, bankmove, numcols);
}

/**
 * @brief CustomColors CopList#,CCOffset,YPos,Palette,startcol,numcols:
 *        colour changes at a line in the custom area.
 *
 * At CCOffset (longs) in the custom area: a wait for the line (with the
 * line 256 wait if needed), then the colour moves of numcols colours from
 * startcol (ECS 1 per colour, AGA with bank moves and both nibbles).
 * Space: ECS 2+n, AGA 2+n+n+n/16 copper instructions.
 * Errors: an uninitialised palette, an overrun ("Not Enough Custom
 * Cops"); fixed: in the normal code (#412).
 *
 * @param ccoffset  d1: the offset in the custom area (longs)
 * @param ypos      d2: the line (from the display's ypos)
 * @param pal       a0: the palette (!libs {#palettelib,$1083})
 * @param startcol  d4: the first colour
 * @param numcols   d5: the number of colours
 */
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE _customcols_c(UWORD ccoffset BL_REG(d1),
                                                         UWORD ypos BL_REG(d2),
                                                         const UBYTE *pal BL_REG(a0),
                                                         UWORD startcol BL_REG(d4),
                                                         UWORD numcols BL_REG(d5))
{
    customcols(ccoffset, ypos, pal, startcol, numcols);
}

/**
 * @brief CustomColors CopList#,CCOffset,YPos,Palette,startcol,numcols,
 *        thru256flag: as CustomColors, then bot = 257 for a flag other
 *        than 0.
 *
 * bot = 257 means that the next wait does not add the line 256 wait.
 * Fixed (#951): a flag of 0 leaves bot as the form without the flag
 * does; the original did not read the flag (0 acted as 1).
 *
 * @param ccoffset  d1: the offset in the custom area (longs)
 * @param ypos      d2: the line
 * @param pal       a0: the palette (!libs {#palettelib,$1083})
 * @param startcol  d4: the first colour
 * @param numcols   d5: the number of colours
 * @param thru256   d6: thru256flag
 */
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE _customcols2_c(UWORD ccoffset BL_REG(d1),
                                                          UWORD ypos BL_REG(d2),
                                                          const UBYTE *pal BL_REG(a0),
                                                          UWORD startcol BL_REG(d4),
                                                          UWORD numcols BL_REG(d5),
                                                          UWORD thru256 BL_REG(d6))
{
#ifndef BL_CODE_MODEL
    /* the form without the flag as a call (BSR _customcols, as the
       original): it keeps only a3-a7 */
    register UWORD ra_off __asm("d1") = ccoffset;
    register UWORD ra_y __asm("d2") = ypos;
    register const UBYTE *ra_pal __asm("a0") = pal;
    register UWORD ra_start __asm("d4") = startcol;
    register UWORD ra_num __asm("d5") = numcols;
    BLITZ_EP_KEEP_A6();                         /* thru256 on the stack, not in a6 */

    __asm__ volatile(EP_CALL(_customcols_c)
        : "+d"(ra_off), "+d"(ra_y), "+a"(ra_pal), "+d"(ra_start), "+d"(ra_num), BL_A3_
        : : "d0", "d3", "d6", "d7", "a1", "a2", "cc", "memory");
    BLITZ_EP_KEEP_A6_END();
#else
    (void)ccoffset, (void)ypos, (void)pal, (void)startcol, (void)numcols;
#endif
    if (thru256)                                /* fixed #951: the flag's value */
        CM(blitz_string, bot) = 257;
}
BLITZ_ALIAS_EP(_customcols, _customcols_c);
BLITZ_ALIAS_EP(_customcols2, _customcols2_c);

/* ------------------------------------------------- custom copper routines */

/**
 * @brief CustomString CopList#,CCOffset,YPos,Copper$: copper instructions
 *        from a string at a line in the custom area.
 *
 * A wait for the line, then the string's longs.  Space: 2+n (n =
 * Len(Copper$)/4).
 * Errors: a length that is 0 or not a multiple of 4 ("Custom Copper
 * String Must Be Multiple Of 4 Bytes Silly!"), an overrun; fixed: in the normal code (#412).
 *
 * @param ccoffset  d1: the offset in the custom area (longs)
 * @param ypos      d2: the line
 * @param s         d3: the string
 * @param lens      a2: the argument stack, the string length below it
 */
static void BLITZ_ROUTINE _customstring_c(UWORD ccoffset BL_REG(d1), UWORD ypos BL_REG(d2),
                                          const ULONG *s BL_REG(d3), const ULONG *lens BL_REG(a2))
{
    UBYTE *cop = blitz_string;
    ULONG *ins = (ULONG *)((UBYTE *)CM(cop, customs) + ((LONG)(WORD)ccoffset << 2));
    UWORD y = ypos + CM(cop, ypos);
    ULONG size = lens[-1];

    ins = putwait(ins, y, CM(cop, bot), 0xe1);
    CM(cop, bot) = y + 1;
    if (size & 3)
        GOTO(freakerr);
    size >>= 2;
    if (!size)
        GOTO(freakerr);
    {
        UWORD n = (UWORD)(size - 1);            /* SUBQ #1,d0:DBRA (words) */

        do
            *ins++ = *s++;
        while ((WORD)--n != -1);
    }
    OVERRUN(cop, ins);
}
BLITZ_ALIAS(_customstring, _customstring_c);

/* DisplayDblScan CopList#,Mode[,copoffset] */
static void dblscan(UWORD mode, UWORD off)
{
    UBYTE *cop = blitz_string;
    UBYTE *ins;
    UWORD end = (UWORD)((off + 1) << 2), cpline = CM(cop, cpline), lines;
    WORD modeidx;
    ULONG dblmod1, dblmod2, mod1, mod2;

    ins = (UBYTE *)CM(cop, customs) + (WORD)end;
    end += 8;
    if ((WORD)end > (WORD)cpline)
        GOTO(linerr);
    lines = CM(cop, height) - 2;
    modeidx = (WORD)(mode - 1);
    if (modeidx < 0) {                                  /* clrdbl */
        do {
            L(ins, 0) = COPNOP;
            L(ins, 4) = COPNOP;
            ins += (WORD)cpline; OPAQUE(ins);
        } while ((WORD)--lines != -1);
        return;
    }
    {
        const ULONG *bplptr = (const ULONG *)CM(cop, bplanes);

        dblmod1 = bplptr[-2];
        dblmod2 = bplptr[-1];
    }
    mod1 = dblmod1;
    mod2 = dblmod2;
    BL_SETW(dblmod1, -(WORD)CM(cop, fetchwid));
    BL_SETW(dblmod2, (UWORD)dblmod1);
#define STORE() do {                                                    \
        L(ins, 0) = dblmod1; L(ins, 4) = dblmod2;                       \
        ins += (WORD)cpline; OPAQUE(ins);                               \
    } while (0)
#define SWAPMODS() do {                                                 \
        ULONG t_ = dblmod1; dblmod1 = mod1; mod1 = t_;                  \
        t_ = dblmod2; dblmod2 = mod2; mod2 = t_;                        \
    } while (0)
    if (!modeidx) {                                     /* nxline */
        do {
            STORE();
            SWAPMODS();
        } while ((WORD)--lines != -1);
        return;
    }
    /* dbldbl */
    dl.loopd = *(const UWORD *)((const UBYTE *)dl.dloop + (WORD)(UWORD)(modeidx + modeidx));
    for (;;) {
        UWORD k = dl.loopd;                             /* nux1 */

        for (;;) {
            STORE();                                    /* lbub */
            if ((WORD)--lines == -1)
                return;
            if ((WORD)--k == -1)                        /* nux2 */
                break;
        }
        STORE();
        SWAPMODS();
        if ((WORD)--lines == -1)
            return;
        STORE();                                        /* nux4 */
        SWAPMODS();
        if ((WORD)--lines == -1)
            return;
    }
#undef STORE
#undef SWAPMODS
}

/**
 * @brief DisplayDblScan CopList#,Mode: line doubling with modulo moves in
 *        the per line custom area.
 *
 * Two modulo moves per line: mode 0 clears them (NOPs), mode 1 swaps the
 * doubling modulos (-fetchwid) and the normal ones every line, modes 2-5
 * after runs set by the dloop table (1, 5, 13, 29 lines).
 * Errors: not enough space per line ("Not Enough Custom Copper Space");
 * fixed: in the normal code (#412).
 *
 * @param mode  d1: the mode
 */
static void BLITZ_ROUTINE _displaydblscan0_c(UWORD mode BL_REG(d1)) { dblscan(mode, 0); }
/**
 * @brief DisplayDblScan CopList#,Mode,copoffset: as DisplayDblScan, at an
 *        offset in each line's custom area.
 *
 * @param mode  d1: the mode
 * @param off   d2: the offset in the line's custom area (longs)
 */
static void BLITZ_ROUTINE _displaydblscan_c(UWORD mode BL_REG(d1), UWORD off BL_REG(d2))
{
    dblscan(mode, off);
}
BLITZ_ALIAS(_displaydblscan0, _displaydblscan0_c);
BLITZ_ALIAS(_displaydblscan, _displaydblscan_c);

/**
 * @brief CustomSprites CopList#,CCOffset,YPos,NumSprites: more sprite
 *        moves at a line in the custom area.
 *
 * A wait for the line, then NumSprites x 4 moves of the template spp
 * (channels from numsprites on for DisplaySprite).  Space: 4n+2.
 * Fixed (#324): d1 is CCOffset, the offset CCOffset * 4 bytes (the
 * original's declaration had DisplaySprite's !libs: d1 was CCOffset * 16,
 * the offset CCOffset * 64 bytes).  Fixed (#413): the moves of an unused
 * channel point at the blank sprite.
 * Errors: an overrun ("Not Enough Custom Cops"); fixed: in the normal code (#412).
 *
 * @param ccoffset  d1: CCOffset (longs)
 * @param ypos      d2: the line
 * @param count     d3: the number of sprite channels
 */
static void BLITZ_ROUTINE _customsprites_c(UWORD ccoffset BL_REG(d1), UWORD ypos BL_REG(d2),
                                           UWORD count BL_REG(d3))
{
    UBYTE *cop = blitz_string;
    ULONG *ins = (ULONG *)((UBYTE *)CM(cop, customs) + (WORD)(UWORD)(ccoffset << 2));
    UWORD y = ypos + CM(cop, ypos), n;
    ULONG movpos = spp[0], movctl = spp[1], movpth = spp[2], movptl = spp[3];

    ins = putwait(ins, y, CM(cop, bot), 0xe1);
    CM(cop, bot) = y + 1;
    CM(cop, csprites) = (ULONG)ins;
    n = count - 1;
    do {
        ins[0] = movpos;
        ins[1] = movctl;
        ins[2] = movpth;
        ins[3] = movptl;
        ins += 4;
        movpos += 0x80000;
        movctl += 0x80000;
        movpth += 0x40000;
        movptl += 0x40000;
    } while ((WORD)--n != -1);
    OVERRUN(cop, ins);
}
BLITZ_ALIAS(_customsprites, _customsprites_c);

/* ---------------------------------------------------- colour splits */

/* DisplayRainbow CopList#,Register,Palette[,copoffset]: a2 = palette */
static void rainbow(UWORD reg, const UBYTE *pal, UWORD off)
{
    UBYTE *cop = blitz_string;
    const ULONG *entries = (const ULONG *)(L(pal, 0) + 4);
    UWORD end = (UWORD)((off + 1) << 2), cpline = CM(cop, cpline), lines;
    UBYTE *ins = (UBYTE *)CM(cop, customs) + (WORD)end;

    if ((WORD)CM(cop, aga) < 0) {
        ULONG bankmove, bankmove2, move, red, green, blue;

        end += 16;
        if ((WORD)end > (WORD)cpline)
            GOTO(linerr);
        bankmove = 0x01060000 | (UWORD)(CM(cop, bplcon3) | (UWORD)((reg & 0xe0) << 8));
        /* the two bank moves of a line (the original toggles bit 9 twice
           a line): one register each */
        bankmove2 = bankmove ^ (1 << 9);
        OPAQUE(bankmove);
        OPAQUE(bankmove2);
        move = (ULONG)(UWORD)(((reg & 0x1f) << 1) + 0x180) << 16;
        lines = CM(cop, height) - 2;
        do {
            red = entries[0];
            green = entries[1];
            blue = entries[2];
            entries += 3;
            red = rol_li(red, 4);
            BL_SETW(green, (UWORD)red);
            green = rol_li(green, 4);
            BL_SETW(blue, (UWORD)green);
            blue = rol_li(blue, 4);
            BL_SETW(move, (UWORD)blue);
            L(ins, 0) = bankmove;
            L(ins, 4) = move;
            red = rol_li(red, 4);
            BL_SETW(green, (UWORD)red);
            green = rol_li(green, 4);
            BL_SETW(blue, (UWORD)green);
            blue = rol_li(blue, 4);
            BL_SETW(move, (UWORD)blue);
            L(ins, 8) = bankmove2;
            L(ins, 12) = move;
            ins += (WORD)cpline; OPAQUE(ins);
        } while ((WORD)--lines != -1);
    } else {
        ULONG red, green, blue, move;

        end += 4;
        if ((WORD)end > (WORD)cpline)
            GOTO(linerr);
        /* the move as one long (register and colour) */
        move = (ULONG)(UWORD)(reg + reg + 0x180) << 16;
        lines = CM(cop, height) - 2;
        do {
            red = entries[0];
            green = entries[1];
            blue = entries[2];
            entries += 3;
            red = rol_li(red, 4);
            BL_SETW(green, (UWORD)red);
            green = rol_li(green, 4);
            BL_SETW(blue, (UWORD)green);
            blue = rol_li(blue, 4);
            BL_SETW(move, (UWORD)blue);
            L(ins, 0) = move;
            ins += (WORD)cpline; OPAQUE(ins);
        } while ((WORD)--lines != -1);
    }
    ins -= (WORD)cpline;
    OVERRUN(cop, ins);
}

/**
 * @brief DisplayRainbow CopList#,Register,Palette: one colour per line
 *        from a palette, in the per line custom area.
 *
 * Colour register Register gets palette entry n on line n.  ECS 1, AGA 4
 * moves per line (bank moves and both nibbles).
 * Errors: not enough space per line, an overrun; fixed: in the normal code (#412).
 *
 * @param reg  d1: the colour register
 * @param pal  a2: the palette (!libs {#palettelib,$1282})
 */
static void BLITZ_ROUTINE _displayrainbow0_c(UWORD reg BL_REG(d1), const UBYTE *pal BL_REG(a2))
{
    rainbow(reg, pal, 0);
}
/**
 * @brief DisplayRainbow CopList#,Register,Palette,copoffset: as
 *        DisplayRainbow, at an offset in each line's custom area.
 *
 * @param reg  d1: the colour register
 * @param pal  a2: the palette (!libs {#palettelib,$1282})
 * @param off  d3: the offset in the line's custom area (longs)
 */
static void BLITZ_ROUTINE _displayrainbow_c(UWORD reg BL_REG(d1), const UBYTE *pal BL_REG(a2),
                                            UWORD off BL_REG(d3))
{
    rainbow(reg, pal, off);
}
BLITZ_ALIAS(_displayrainbow0, _displayrainbow0_c);
BLITZ_ALIAS(_displayrainbow, _displayrainbow_c);

/* DisplayRGB CopList#,Register,line,r,g,b[,copoffset]: inline in both
   forms (the offset 0 a constant there); the original's word rotates and
   MOVE.b into the low byte.  line is a long whose low word counts (MULU.w). */
BL_ALWAYS_INLINE void rgb(UWORD reg, ULONG line, UWORD red, UWORD green, UWORD blue, UWORD off)
{
    UWORD end = (UWORD)((off + 1) << 2), cpline = CM(blitz_string, cpline);
    UBYTE *ins = (UBYTE *)CM(blitz_string, customs) + (WORD)end;
    ULONG w;

    __asm__("mulu.w %1,%0" : "+d"(line) : "dmi"(cpline) : "cc");
    ins += line;
    if ((WORD)CM(blitz_string, aga) < 0) {
        ULONG bankmove, move;

        end += 16;
        if ((WORD)end > (WORD)cpline)
            GOTO(linerr);
        bankmove = 0x01060000;
        BL_SETW(bankmove, CM(blitz_string, bplcon3) | (UWORD)((reg & 0xe0) << 8));
        move = (ULONG)(UWORD)(((reg & 0x1f) << 1) + 0x180) << 16;
        w = move;
        BL_SETW(w, red);
        w = rol_wi(w, 4);
        BL_SETB(w, green);
        w = rol_wi(w, 4);
        BL_SETB(w, blue);
        w = lsr_wi(w, 4);
        L(ins, 0) = bankmove;
        L(ins, 4) = w;
        __asm__("bchg #9,%0" : "+d"(bankmove) : : "cc");
        BL_SETW(w, blue);
        w = ror_wi(w, 4);
        BL_SETB(w, green);
        w = ror_wi(w, 4);
        BL_SETB(w, red);
        w = rol_wi(w, 8);
        L(ins, 8) = bankmove;
        L(ins, 12) = w;
    } else {
        end += 4;
        if ((WORD)end > (WORD)cpline)
            GOTO(linerr);
        w = blue;
        w = ror_wi(w, 4);
        BL_SETB(w, green);
        w = ror_wi(w, 4);
        BL_SETB(w, red);
        w = rol_wi(w, 8);
        W(ins, 0) = (UWORD)(reg + reg + 0x180);
        W(ins, 2) = (UWORD)w;
    }
    OVERRUN(blitz_string, ins);
}

/**
 * @brief DisplayRGB CopList#,Register,line,r,g,b: one colour change at a
 *        line, in the per line custom area.
 *
 * ECS 1 move, AGA 4 (bank moves, high and low nibbles).
 * Errors: not enough space per line, an overrun; fixed: in the normal code (#412).
 *
 * @param reg    d1: the colour register
 * @param line   d2: the line (low word)
 * @param red    d3: red
 * @param green  d4: green
 * @param blue   d5: blue
 */
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE _displayrgb0_c(UWORD reg BL_REG(d1), ULONG line BL_REG(d2),
                                                          UWORD red BL_REG(d3),
                                                          UWORD green BL_REG(d4),
                                                          UWORD blue BL_REG(d5))
{
    rgb(reg, line, red, green, blue, blah[0]);
}
/**
 * @brief DisplayRGB CopList#,Register,line,r,g,b,copoffset: as
 *        DisplayRGB, at an offset in the line's custom area.
 *
 * @param reg    d1: the colour register
 * @param line   d2: the line (low word)
 * @param red    d3: red
 * @param green  d4: green
 * @param blue   d5: blue
 * @param args   a2: the argument stack, copoffset (longs) below it
 */
static BLITZ_ENTRYPOINT void BLITZ_ROUTINE _displayrgb_c(UWORD reg BL_REG(d1), ULONG line BL_REG(d2),
                                                         UWORD red BL_REG(d3),
                                                         UWORD green BL_REG(d4),
                                                         UWORD blue BL_REG(d5),
                                                         const UWORD *args BL_REG(a2))
{
    rgb(reg, line, red, green, blue, args[-1]);
}
BLITZ_ALIAS_EP(_displayrgb0, _displayrgb0_c);
BLITZ_ALIAS_EP(_displayrgb, _displayrgb_c);

/* DisplayUser CopList#,Line,String[,Offset] */
static void user(UWORD line, const ULONG *s, UWORD off, ULONG len)
{
    UBYTE *cop = blitz_string;
    UWORD end = (UWORD)((off + 1) << 2), cpline = CM(cop, cpline), count;
    ULONG *ins = (ULONG *)((UBYTE *)CM(cop, customs) + (WORD)end);

    ins = (ULONG *)((UBYTE *)ins + mulu16(cpline, line));
    end += (UWORD)len;
    if ((WORD)end > (WORD)cpline)
        GOTO(linerr);
    count = (UWORD)len;
    if (count & 3)
        GOTO(freakerr);
    count >>= 2;
    if (count) {
        count--;
        do
            *ins++ = *s++;
        while ((WORD)--count != -1);
    }
    OVERRUN(cop, ins);
}

/**
 * @brief DisplayUser CopList#,Line,String: copper instructions from a
 *        string into a line's custom area.
 *
 * Errors: not enough space per line, a length that is not a multiple of
 * 4, an overrun; fixed: in the normal code (#412).
 *
 * @param line  d1: the line
 * @param text  d2: the string
 * @param lens  a2: the argument stack, the string length below it
 */
static void BLITZ_ROUTINE _displayuser0_c(UWORD line BL_REG(d1), const ULONG *text BL_REG(d2),
                                          const ULONG *lens BL_REG(a2))
{
    user(line, text, 0, lens[-1]);
}
/**
 * @brief DisplayUser CopList#,Line,String,Offset: as DisplayUser, at an
 *        offset in the line's custom area.
 *
 * @param line  d1: the line
 * @param text  d2: the string
 * @param off   d3: the offset in the line's custom area (longs)
 * @param lens  a2: the argument stack, the string length below it
 */
static void BLITZ_ROUTINE _displayuser_c(UWORD line BL_REG(d1), const ULONG *text BL_REG(d2),
                                         UWORD off BL_REG(d3), const ULONG *lens BL_REG(a2))
{
    user(line, text, off, lens[-1]);
}
BLITZ_ALIAS(_displayuser0, _displayuser0_c);
BLITZ_ALIAS(_displayuser, _displayuser_c);

/**
 * @brief DisplayScroll CopList#,&xpos.q(n),&xpos.q(n): per line horizontal
 *        scrolling of the two playfields.
 *
 * Per line a BPLCON1 move and the two modulo moves (3 moves): from the
 * positions x0/x1 of the last DisplayBitMap, each line adds the next
 * value of the two arrays.  height - 1 lines (at least one), the first
 * with the list's BPLCON1 move.
 * Errors: not enough space per line ("Not Enough Custom Copper Space");
 * fixed: in the normal code (#412).
 *
 * @arg d1 xpos1, the first array (quick, one per line)
 * @arg d2 xpos2, the second array
 */

/**
 * @brief DisplayScroll CopList#,&xpos.q(n),&xpos.q(n),Offset: as
 *        DisplayScroll, at an offset in each line's custom area.
 *
 * @arg d1 xpos1, the first array (quick, one per line)
 * @arg d2 xpos2, the second array
 * @arg d3 off, the offset in the line's custom area (longs)
 */
/* Both forms in assembler for speed (perf bdisp.dispscroll): the loop
   keeps eight values in d0-d7 and needs four address registers (the two
   arrays, the bp1 table, the list); in C, with a0-a2/a6, GCC kept the
   shifts, the rotate count and an array pointer on the stack (1.50 times
   the original).  The original's loop (nxlisc) with two changes: CLR.w
   instead of MOVE.w #0, and the end of the loop by the address of the
   line behind the last (a6) instead of the counter ycont in memory: the
   same height - 1 lines, at least one.  Offsets of struct bb_coplist:
   customs 28, bplanes 20, height 50, res 52, cpline 60, x0 62 (x1 66). */
BLITZ_ASM_BLOCK(displayscroll,
"   .globl  __displayscroll0, __displayscroll\n"
"__displayscroll0:\n"
"   moveq   #0,d3\n"
"__displayscroll:\n"
"   movem.l a4/a6,-(sp)\n"
"   move.b  52(a3),d0\n"                /* res (its high byte) */
"   move.w  d0,d6\n"
"   and.w   #3,d0\n"
"   move.l  #0xfffff,d4\n"
"   and.w   #0x30,d6\n"
"   lsr.w   #2,d6\n"
"   lea     _shifs(pc),a0\n"
"   move.l  0(a0,d6.w),d5\n"            /* the shifts: fetch, modulo */
"   lsr.w   #2,d6\n"
"   lea     _flups(pc),a0\n"
"   move.b  0(a0,d6.w),d6\n"
"   asl.l   d6,d4\n"
"   addq.w  #6,d6\n"
"   sub.w   d0,d6\n"                    /* the rotate count */
"   move.l  28(a3),a4\n"                /* customs */
"   addq.w  #1,d3\n"
"   asl.w   #2,d3\n"
"   add.w   d3,a4\n"
"   add.w   #12,d3\n"
"   cmp.w   60(a3),d3\n"                /* cpline */
"   ble.s   1f\n"
"   jsr     _linerr\n"
"1: move.w  50(a3),d7\n"                /* height - 2 (ycont) */
"   subq.w  #2,d7\n"
"   bpl.s   2f\n"
"   moveq   #0,d7\n"
"2: addq.w  #1,d7\n"                    /* the lines: at least one */
"   mulu.w  60(a3),d7\n"
"   lea     0(a4,d7.l),a6\n"            /* the end */
"   move.l  d1,a0\n"
"   move.l  d2,a1\n"
"   movem.l 62(a3),d0-d1\n"             /* x0, x1 */
"   and.l   d4,d0\n"
"   and.l   d4,d1\n"
"   move.l  20(a3),a2\n"                /* the BPLCON1 and modulo moves */
"   movem.l -12(a2),d2-d4\n"
"   lea     _sc(pc),a2\n"
"   movem.w d3-d4,(a2)\n"               /* mods */
"   lea     _bp1(pc),a2\n"
"3: move.l  d2,(a4)\n"                  /* nxlisc */
"   add.l   (a0)+,d0\n"                 /* add delta */
"   add.l   (a1)+,d1\n"
"   asr.l   d5,d0\n"                    /* shift to fetch width */
"   asr.l   d5,d1\n"
"   swap    d5\n"
"   swap    d0\n"                       /* stick in modulo */
"   swap    d1\n"
"   move.w  d0,d3\n"
"   move.w  d1,d4\n"
"   asl.w   d5,d3\n"                    /* raise to correct power */
"   asl.w   d5,d4\n"
"   swap    d5\n"
"   add.w   _sc(pc),d3\n"               /* add std modulo */
"   add.w   _sc+2(pc),d4\n"
"   clr.w   d0\n"
"   rol.l   d6,d0\n"
"   move.w  d0,d2\n"
"   ror.l   d6,d0\n"
"   swap    d0\n"
"   asl.l   d5,d0\n"
"   clr.w   d1\n"
"   rol.l   d6,d1\n"
"   move.w  d1,d7\n"
"   ror.l   d6,d1\n"
"   swap    d1\n"
"   asl.l   d5,d1\n"
"   add.w   d2,d2\n"
"   move.w  0(a2,d2.w),d2\n"
"   and.w   #0x0f0f,d2\n"
"   add.w   d7,d7\n"
"   move.w  0(a2,d7.w),d7\n"
"   and.w   #0xf0f0,d7\n"
"   or.w    d7,d2\n"
"   movem.l d3-d4,4(a4)\n"
"   add.w   60(a3),a4\n"
"   cmp.l   a6,a4\n"
"   bne.s   3b\n"
"   movem.l (sp)+,a4/a6\n"
"   rts");

/* ------------------------------------------- chunky copper routines (AGA) */

/**
 * @brief CustomChunkySize(width,height): the custom copper space that
 *        CustomChunky needs.
 *
 * @param width   d0: the width (colour moves per line)
 * @param height  d1: the height
 * @return d0: (width + (width+31)/32 + 3) * height + 2 copper
 *         instructions (low word arithmetic)
 */
static ULONG BLITZ_ROUTINE _customchunkysize_c(ULONG width BL_REG(d0), UWORD height BL_REG(d1))
{
    UWORD banks = (UWORD)((UWORD)((UWORD)width + 31) >> 5);
    ULONG size;                         /* d0 */

    size = mulu16((UWORD)((UWORD)width + banks + 3), height);
    BL_SETW(size, (UWORD)size + 2);
    return size;
}
BLITZ_ALIAS(_customchunkysize, _customchunkysize_c);

/* CustomChunky CopList#,CCOffset,YPos,width,height,res */
static void customchunky(UWORD ccoffset, UWORD ypos, UWORD width, UWORD height, UWORD res)
{
    UBYTE *cop = blitz_string;
    ULONG *ins, waitmove, waitstep, con4move, bankmove;
    UWORD y, lines;
    UWORD linebytes;                    /* d3: the bytes per line */

    CM(cop, chy) = ypos;
    CM(cop, chw) = width;
    CM(cop, chh) = height;
    CM(cop, chr) = res;
    ins = (ULONG *)((UBYTE *)CM(cop, customs) + (WORD)(UWORD)(ccoffset << 2));
    y = ypos - res;
    if ((WORD)y < 0)
        GOTO(toolowerr);
    y += CM(cop, ypos);
    ypos += CM(cop, ypos);
    ins = putwait(ins, y, CM(cop, bot), 0xe1);
    CM(cop, cchunky) = (ULONG)ins + 6;
    CM(cop, bot) = (UWORD)(mulu16(res, height) + ypos);
    linebytes = (UWORD)(width + (width >> 5) + 3);
    linebytes = (UWORD)(linebytes << 2);
    CM(cop, chc) = linebytes;
    waitmove = BL_SWAP(BL_EXTL((UWORD)(y + res)));
    waitmove <<= 8;
    waitmove |= 0xe1fffe;
    waitstep = BL_SWAP((ULONG)(UWORD)(res << 8) | (BL_EXTL(res) & 0xffff0000));
    lines = height - 1;
    con4move = 0x010c0011;
    bankmove = 0x01066c00;
    do {
        UWORD cols = CM(cop, chw) - 1, r = 0x17e;
        ULONG bank = bankmove;

        bankmove ^= 1UL << 15;
        do {
            if (r == 0x17e) {
                r = 0x1be;
                *ins++ = bank;
                BL_SETW(bank, (UWORD)bank - 0x2000);
            }
            ((UWORD *)ins)[0] = r;
            ((UWORD *)ins)[1] = 0;
            ins++;
            r -= 2;
        } while ((WORD)--cols != -1);
        *ins++ = waitmove;
        *ins++ = con4move;
        con4move ^= 1UL << 15;
        waitmove += waitstep;
    } while ((WORD)--lines != -1);
    OVERRUN(cop, ins);
}

/**
 * @brief CustomChunky CopList#,CCOffset,YPos,width,height,res: a copper
 *        chunky area (AGA) in the custom area.
 *
 * A wait for the line, then per chunky line width colour moves (registers
 * from $1BE down, a bank move before every 32), a wait for the next line
 * (res lines on) and a BPLCON4 move; position, size and modulo are remembered in the coplist
 * (cchunky, chy, chw, chh, chr, chc).  Space: CustomChunkySize.
 * Errors: YPos lower than res ("CustomChunky must start at ypos greater
 * than res"), an overrun; fixed: in the normal code (#412).
 *
 * @param ccoffset  d1: the offset in the custom area (longs)
 * @param ypos      d2: the first line
 * @param width     d3: the width
 * @param height    d4: the height (chunky lines)
 * @param res       d5: the lines per chunky line
 */
static void BLITZ_ROUTINE _customchunky_c(UWORD ccoffset BL_REG(d1), UWORD ypos BL_REG(d2),
                                          UWORD width BL_REG(d3), UWORD height BL_REG(d4),
                                          UWORD res BL_REG(d5))
{
    customchunky(ccoffset, ypos, width, height, res);
}

/**
 * @brief CustomChunky CopList#,CCOffset,YPos,width,height,res,splitpos: as
 *        CustomChunky, split into two parts at splitpos.
 *
 * The description is copied to the second one (cchunky2...): the first
 * part gets the height splitpos, the second the rest, starting splitpos
 * lines later.
 * Fixed (#949): 14 bytes are copied; the original's 16 byte copy
 * overwrote spri (see below).
 *
 * @param ccoffset  d1: the offset in the custom area (longs)
 * @param ypos      d2: the first line
 * @param width     d3: the width
 * @param height    d4: the height (chunky lines)
 * @param res       d5: the lines per chunky line
 * @param args      a2: the argument stack, splitpos below it
 */
static void BLITZ_ROUTINE _customchunky2_c(UWORD ccoffset BL_REG(d1), UWORD ypos BL_REG(d2),
                                           UWORD width BL_REG(d3), UWORD height BL_REG(d4),
                                           UWORD res BL_REG(d5), const UWORD *args BL_REG(a2))
{
    UBYTE *cop = blitz_string;
    ULONG saved[3];
    UWORD chc;
    UWORD split;
    int k;

    customchunky(ccoffset, ypos, width, height, res);
    /* the original: MOVEM.l !m{cchunky},d0-d3 ... MOVEM.l d0-d3,
       !m{cchunky2}, 16 bytes, whose last word (pad0, always 0) overwrote
       spri, the sprite resolution shift of DisplaySprite's x handle.
       Fixed (#949): the 14 bytes cchunky..chc to cchunky2..chc2 */
    for (k = 0; k < 3; k++)
        saved[k] = L(cop, CMOFF(cchunky) + 4 * k);
    chc = CM(cop, chc);
    split = args[-1];
    CM(cop, chh) = split;
    for (k = 0; k < 3; k++)
        L(cop, CMOFF(cchunky2) + 4 * k) = saved[k];
    CM(cop, chc2) = chc;
    CM(cop, chh2) -= split;
    CM(cop, cchunky2) += mulu16(CM(cop, chc), split);
}
BLITZ_ALIAS(_customchunky, _customchunky_c);
BLITZ_ALIAS(_customchunky2, _customchunky2_c);

/* ---------------------------------------------------------- error handling */

/* The error routines and their messages are in the normal code (fixed,
   #412): the original has them in the error check area, so without the
   debugger every error branched behind the library.  With the debugger
   the same runtime error; without it the TRAP #0 with the message (no
   handler: a clean crash, not a silent error value). */
#define MESSAGE(label, text)                                                \
    extern const char label[];                                              \
    BLITZ_ASM_BLOCK(label, "_" #label ":\n   .asciz \"" text "\"\n   .even\n")

BLITZ_ASM_BLOCK(errors,
        "   .globl  _maxbperr, _uniniterr, _nopalerr, _nosprierr, _freakerr\n"
        "   .globl  _linerr, _agapalerr, _toolowerr, _overrunerr, _spriterr\n"
        "_maxbperr:   move.l  #_mess1,d0\n   trap    #0\n"
        "_uniniterr:  move.l  #_mess2,d0\n   trap    #0\n"
        "_nopalerr:   move.l  #_mess3,d0\n   trap    #0\n"
        "_nosprierr:  move.l  #_mess4,d0\n   trap    #0\n"
        "_freakerr:   move.l  #_mess5,d0\n   trap    #0\n"
        "_linerr:     move.l  #_mess6,d0\n   trap    #0\n"
        "_agapalerr:  move.l  #_mess7,d0\n   trap    #0\n"
        "_toolowerr:  move.l  #_mess8,d0\n   trap    #0\n"
        "_overrunerr: move.l  #_mess9,d0\n   trap    #0\n"
        "_spriterr:   move.l  #_mess10,d0\n   trap    #0\n");

MESSAGE(mess1, "Illegal Number of BitPlanes for Resolution");
MESSAGE(mess2, "Uninitialised CopList");
MESSAGE(mess3, "Uninitialised Palette");
MESSAGE(mess4, "Uninitialised Sprite");
MESSAGE(mess5, "Custom Copper String Must Be Multiple Of 4 Bytes Silly!");
MESSAGE(mess6, "Not Enough Custom Copper Space");
MESSAGE(mess7, "Need AGA palette mode ($10000) for this many colors");
MESSAGE(mess8, "CustomChunky must start at ypos greater than res");
MESSAGE(mess9, "Not Enough Custom Cops");
MESSAGE(mess10, "Not Enough Sprite Channels");

/* _checkcoplist: TST.l !m{size}:BEQ uniniterr */
BLITZ_ERRCHK_ASM(checkcoplist,
        "   .globl  __checkcoplist\n"
        "__checkcoplist:\n"
        "   tst.l   (a3)\n"
        "   beq.w   _uniniterr\n"
        "   rts");
