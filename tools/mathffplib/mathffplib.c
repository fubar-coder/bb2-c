/*
 * mathffplib.c - the port's mathffp.library (README.md here): the C FFP of
 * tools/lib/ffp (the ROM's results and condition codes) as an Amiga shared
 * library for the 68000, which volamos loads with --libs-dir in place of
 * its built-in mathffp for the host compiles of the tests
 * (tools/lib/volamos).
 *
 * The load file: first `moveq #-1,d0; rts` (run as a program it ends),
 * then the resident tag (RTF_AUTOINIT, NT_LIBRARY, version 40) and the
 * library's code.  The vectors: Open, Close, Expunge, Reserved, then
 * mathffp's twelve functions at their LVOs -30 to -96 with mathffp's
 * registers (ndk lib/sfd/mathffp_lib.sfd):
 *   -30 SPFix(d0)  -36 SPFlt(d0)  -42 SPCmp(d1, d0)  -48 SPTst(d1)
 *   -54 SPAbs(d0)  -60 SPNeg(d0)  -66 SPAdd(d1, d0)  -72 SPSub(d1, d0)
 *   -78 SPMul(d1, d0)  -84 SPDiv(d1, d0)  -90 SPFloor(d0)  -96 SPCeil(d0)
 * each returning d0 with the condition codes of ffp.h (CCR = N Z V C as
 * the ROM leaves them, X clear); d1, a0 and a1 are scratch, the other
 * registers kept.  SPSub gives d0 - d1, SPDiv d0 / d1, SPCmp compares d1
 * with d0 (ffp.h).
 *
 * Each entry is a stub in assembler: it pushes the registers as C
 * arguments, calls the C function (ffp_*: the result in the high, the
 * condition codes in the low longword of a 64-bit return, d0:d1) and
 * sets the CCR from d1.  The library is never expunged (it holds no
 * memory of its own, like the ROM's).
 */
#include <exec/libraries.h>
#include <exec/resident.h>
#include <exec/nodes.h>
#include <stdint.h>
#include "ffp.h"

#define LIB_VERSION 40
#define LIB_REVISION 1

/* the entry, the resident tag and the strings: at the start of the first hunk */
__asm__(
    "	.text\n"
    "	.globl	_mathffplib_start\n"
    "_mathffplib_start:\n"
    "	moveq	#-1,%d0\n"
    "	rts\n"
    "_mathffplib_romtag:\n"
    "	.word	0x4afc\n"                       /* RTC_MATCHWORD */
    "	.long	_mathffplib_romtag\n"
    "	.long	_mathffplib_end\n"
    "	.byte	0x80\n"                         /* RTF_AUTOINIT */
    "	.byte	40\n"                           /* LIB_VERSION */
    "	.byte	9\n"                            /* NT_LIBRARY */
    "	.byte	0\n"
    "	.long	_mathffplib_name\n"
    "	.long	_mathffplib_id\n"
    "	.long	_mathffplib_inittab\n"
    "_mathffplib_name:\n"
    "	.asciz	\"mathffp.library\"\n"
    "_mathffplib_id:\n"
    "	.asciz	\"mathffp 40.1 (7.12.2026) bb2-c port: the C FFP with the ROM's results\\r\\n\"\n"
    "	.even\n");

/* the entries: d0 [, d1] as C arguments, the result d0, the CCR from d1 */
#define STUB1(name, fn)                                                                                     \
    __asm__("	.text\n"                                                                                    \
            "	.even\n"                                                                                    \
            "_" #name ":\n"                                                                                 \
            "	move.l	%d0,-(%sp)\n"                                                                       \
            "	jsr	_" #fn "\n"                                                                         \
            "	addq.l	#4,%sp\n"                                                                           \
            "	move.w	%d1,%ccr\n"                                                                         \
            "	rts\n")
#define STUB2(name, fn)                                                                                     \
    __asm__("	.text\n"                                                                                    \
            "	.even\n"                                                                                    \
            "_" #name ":\n"                                                                                 \
            "	move.l	%d0,-(%sp)\n"                                                                       \
            "	move.l	%d1,-(%sp)\n"                                                                       \
            "	jsr	_" #fn "\n"                                                                         \
            "	addq.l	#8,%sp\n"                                                                           \
            "	move.w	%d1,%ccr\n"                                                                         \
            "	rts\n")

/* d0 = the result, d1 = the condition codes */
static uint64_t pair(uint32_t r, unsigned cc)
{
    return (uint64_t)r << 32 | cc;
}

/* the C side of the entries (r1 = d1, r0 = d0); called only from the stubs */
uint64_t mfl_fix(uint32_t r0);
uint64_t mfl_flt(uint32_t r0);
uint64_t mfl_cmp(uint32_t r1, uint32_t r0);
uint64_t mfl_tst(uint32_t r1);
uint64_t mfl_abs(uint32_t r0);
uint64_t mfl_neg(uint32_t r0);
uint64_t mfl_add(uint32_t r1, uint32_t r0);
uint64_t mfl_sub(uint32_t r1, uint32_t r0);
uint64_t mfl_mul(uint32_t r1, uint32_t r0);
uint64_t mfl_div(uint32_t r1, uint32_t r0);
uint64_t mfl_floor(uint32_t r0);
uint64_t mfl_ceil(uint32_t r0);

uint64_t mfl_fix(uint32_t r0)
{
    unsigned cc;
    int32_t r = ffp_fix((ffp_t){ r0 }, &cc);

    return pair((uint32_t)r, cc);
}

uint64_t mfl_flt(uint32_t r0)
{
    unsigned cc;
    ffp_t r = ffp_flt((int32_t)r0, &cc);

    return pair(r.bits, cc);
}

uint64_t mfl_cmp(uint32_t r1, uint32_t r0)
{
    unsigned cc;
    int r = ffp_cmp((ffp_t){ r1 }, (ffp_t){ r0 }, &cc);

    return pair((uint32_t)r, cc);
}

uint64_t mfl_tst(uint32_t r1)
{
    unsigned cc;
    int r = ffp_tst((ffp_t){ r1 }, &cc);

    return pair((uint32_t)r, cc);
}

uint64_t mfl_abs(uint32_t r0)
{
    unsigned cc;
    ffp_t r = ffp_abs((ffp_t){ r0 }, &cc);

    return pair(r.bits, cc);
}

uint64_t mfl_neg(uint32_t r0)
{
    unsigned cc;
    ffp_t r = ffp_neg((ffp_t){ r0 }, &cc);

    return pair(r.bits, cc);
}

uint64_t mfl_add(uint32_t r1, uint32_t r0)
{
    unsigned cc;
    ffp_t r = ffp_add((ffp_t){ r1 }, (ffp_t){ r0 }, &cc);

    return pair(r.bits, cc);
}

uint64_t mfl_sub(uint32_t r1, uint32_t r0)
{
    unsigned cc;
    ffp_t r = ffp_sub((ffp_t){ r0 }, (ffp_t){ r1 }, &cc);

    return pair(r.bits, cc);
}

uint64_t mfl_mul(uint32_t r1, uint32_t r0)
{
    unsigned cc;
    ffp_t r = ffp_mul((ffp_t){ r1 }, (ffp_t){ r0 }, &cc);

    return pair(r.bits, cc);
}

uint64_t mfl_div(uint32_t r1, uint32_t r0)
{
    unsigned cc;
    ffp_t r = ffp_div((ffp_t){ r0 }, (ffp_t){ r1 }, &cc);

    return pair(r.bits, cc);
}

uint64_t mfl_floor(uint32_t r0)
{
    unsigned cc;
    ffp_t r = ffp_floor((ffp_t){ r0 }, &cc);

    return pair(r.bits, cc);
}

uint64_t mfl_ceil(uint32_t r0)
{
    unsigned cc;
    ffp_t r = ffp_ceil((ffp_t){ r0 }, &cc);

    return pair(r.bits, cc);
}

STUB1(mathffplib_SPFix, mfl_fix);
STUB1(mathffplib_SPFlt, mfl_flt);
STUB2(mathffplib_SPCmp, mfl_cmp);
/* SPTst: its operand in d1 */
__asm__("	.text\n"
        "	.even\n"
        "_mathffplib_SPTst:\n"
        "	move.l	%d1,-(%sp)\n"
        "	jsr	_mfl_tst\n"
        "	addq.l	#4,%sp\n"
        "	move.w	%d1,%ccr\n"
        "	rts\n");
STUB1(mathffplib_SPAbs, mfl_abs);
STUB1(mathffplib_SPNeg, mfl_neg);
STUB2(mathffplib_SPAdd, mfl_add);
STUB2(mathffplib_SPSub, mfl_sub);
STUB2(mathffplib_SPMul, mfl_mul);
STUB2(mathffplib_SPDiv, mfl_div);
STUB1(mathffplib_SPFloor, mfl_floor);
STUB1(mathffplib_SPCeil, mfl_ceil);

/* the library's own vectors: a6 the base */
struct Library *mathffplib_init(struct Library *base __asm("d0"), void *seglist __asm("a0"));
struct Library *mathffplib_open(struct Library *base __asm("a6"));
void *mathffplib_close(struct Library *base __asm("a6"));
void *mathffplib_expunge(struct Library *base __asm("a6"));
void *mathffplib_reserved(void);

extern const char mathffplib_name[], mathffplib_id[];

struct Library *mathffplib_init(struct Library *base __asm("d0"), void *seglist __asm("a0"))
{
    (void)seglist;
    base->lib_Node.ln_Type = NT_LIBRARY;
    base->lib_Node.ln_Name = (char *)mathffplib_name;
    base->lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    base->lib_Version = LIB_VERSION;
    base->lib_Revision = LIB_REVISION;
    base->lib_IdString = (APTR)mathffplib_id;
    return base;
}

struct Library *mathffplib_open(struct Library *base __asm("a6"))
{
    base->lib_OpenCnt++;
    base->lib_Flags &= ~LIBF_DELEXP;
    return base;
}

void *mathffplib_close(struct Library *base __asm("a6"))
{
    base->lib_OpenCnt--;
    return 0;
}

void *mathffplib_expunge(struct Library *base __asm("a6"))
{
    (void)base;
    return 0;
}

void *mathffplib_reserved(void)
{
    return 0;
}

extern char mathffplib_SPFix[], mathffplib_SPFlt[], mathffplib_SPCmp[], mathffplib_SPTst[], mathffplib_SPAbs[],
    mathffplib_SPNeg[], mathffplib_SPAdd[], mathffplib_SPSub[], mathffplib_SPMul[], mathffplib_SPDiv[],
    mathffplib_SPFloor[], mathffplib_SPCeil[];

/* the vectors in LVO order, -1 the end */
const APTR mathffplib_vectors[] = {
    (APTR)mathffplib_open,   (APTR)mathffplib_close,  (APTR)mathffplib_expunge, (APTR)mathffplib_reserved,
    (APTR)mathffplib_SPFix,  (APTR)mathffplib_SPFlt,  (APTR)mathffplib_SPCmp,   (APTR)mathffplib_SPTst,
    (APTR)mathffplib_SPAbs,  (APTR)mathffplib_SPNeg,  (APTR)mathffplib_SPAdd,   (APTR)mathffplib_SPSub,
    (APTR)mathffplib_SPMul,  (APTR)mathffplib_SPDiv,  (APTR)mathffplib_SPFloor, (APTR)mathffplib_SPCeil,
    (APTR)-1,
};

/* RTF_AUTOINIT: the base's size, the vectors, no data table, the init routine */
const ULONG mathffplib_inittab[] = {
    sizeof(struct Library),
    (ULONG)mathffplib_vectors,
    0,
    (ULONG)mathffplib_init,
};

/* the end of the resident tag's range */
__asm__("	.text\n"
        "_mathffplib_end:\n");
