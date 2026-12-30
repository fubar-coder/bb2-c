/*
 * memlib - system library 65530 ($C000-$C006): memory management of Blitz
 * programs (tokens localloc..freelast, blitz2.s equates 80-85).
 *
 * C translation of bblibsrc/memlib (v1.1).  From the original:
 *
 *   firstdata.l - points to current list header
 *   listheader - 8 bytes: 00.l next listheader, 04.l first memblock
 *   Memblocks are 8 bytes longer than normal:
 *     00.l next, 04.l length of memblock + 8, 08... mem returned to user
 *
 *   firstdata ---list---list---list...
 *                 !      !      !
 *                mem    mem    mem
 *
 *   first list is always the current local one (newmem at procedure entry
 *   adds one, freelast at the exit frees it with all its blocks); the last
 *   list is the global one.
 *
 * Intended deviation (kind B): the list headers are not allocated one by
 * one but taken from buckets of BUCKET_K entries (see there), so a
 * procedure call makes no exec call for its header; up to one empty
 * bucket stays allocated until the depth goes down further or the program
 * ends.
 *
 * Every routine keeps the registers of its contract: the compiler calls
 * them in the middle of generated code (newmem at procedure entry, with
 * the parameters in d0-d5; perf-analysis thunks.md 1.4), and third-party
 * libraries call globalloc and globfree with registers live
 * (analyse-internal-token-callers.md).  The entries $C000-$C005 are
 * assembler in the original's form (a thunk around a C function saved
 * the registers a second time, behind a second call level); the thunks of
 * init and finit (also $C006) save what GCC may change of those.
 *
 * Fixed (intended deviation, #956): "Out of Memory!" (err1) and "Unable
 * to Free Memory" (err2) trap in the normal code, but the original has
 * their messages in the error check area (without the debugger d0 points
 * behind the library); here the messages are in the normal code.  The
 * error check area is empty.
 *
 * Not in the original (#1471): release behind the four routines of
 * membase, which frees the local lists of the procedures an error has
 * left.  seterrlib calls it before a SetErr handler starts.  BL_RECOVER in
 * the header says that it is there.  setlive (#1472) behind it tells err1
 * how to ask whether a SetErr handler will take the error.
 */
#include "blitzlib.h"
#include "blitzexec.h"

/* entry points (the tokens in assembler, init/finit thunks; defined below) */
void localloc(void), locfree(void), globalloc(void), globfree(void);
void newmem(void), freelast(void), memlib_codeinit(void);
void memlib_codefinit(void), release(void), setlive(void);
extern char membase[];

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !syslibheader{#memlib,$c000,$c007,init,1,finit,errors,$2000} */
BLITZ_SYSLIBHEADER(LIB_memlib, 0xc000, 0xc007, init, BL_LONGRET, finit, BLITZ_ERROR_AREA,
                   BL_RECOVER);
BLITZ_NULLSUB(localloc, 0, 0);          /* $C000 */
BLITZ_NULLSUB(locfree, 0, 0);           /* $C001 */
BLITZ_NULLSUB(globalloc, 0, 0);         /* $C002 */
BLITZ_NULLSUB(globfree, 0, 0);          /* $C003 */
BLITZ_NULLSUB(newmem, 0, 0);            /* $C004 */
BLITZ_NULLSUB(freelast, 0, 0);          /* $C005 */
BLITZ_NULLSUB(memlib_codefinit, 0, 0);  /* $C006 - free ALL memory allocated! */
BLITZ_NULLSUB_AT(init, memlib_codeinit, 0, 0);
BLITZ_NULLSUB_AT(finit, memlib_codefinit, 0, 0);
BLITZ_LIBFIN();

struct memblock {
    struct memblock *next;              /* 00.l */
    ULONG len;                          /* 04.l length + 8 */
};                                      /* 08... user memory */

struct memlist {
    struct memlist *next;               /* 00.l next listheader */
    struct memblock *first;             /* 04.l first memblock */
};

/* The list headers live in buckets of BUCKET_K entries (one AllocMem
   per bucket, not per header): BUCKET_SIZE bytes, 00.l up (the empty
   spare bucket above this one, or 0), 04... the entries (8 bytes each,
   struct memlist).  Headers are taken and given back in stack order
   (freelast frees the newest list), so the used entries are the first
   ones of the buckets, the newest is firstdata, and the `next` of an
   entry that is not the first of its bucket is the entry right below it.
   bklast is the address of the last entry of firstdata's bucket (0: no
   list); newmem compares firstdata with it.  At most one empty bucket
   stays allocated: when a bucket becomes empty, a spare above it is
   freed; when the last list is freed, its bucket is too.  BUCKET_LAST
   is the offset of the last entry in the bucket.  The assembler of
   newmem and freelast gets both as text (BL_STR: the expressions, which
   GNU as evaluates) and has the entry layout written in: 8 bytes, next at 0, first at 4,
   the entries from 4.  The static assertions check what the assembler
   relies on and the C cannot see.

   Interrupts (#1474): the routine of a SetInt can call a procedure with a
   local list, whose newmem and freelast run between two instructions of
   these here.  They take the entry behind firstdata, or the first of the
   spare when firstdata is bklast, and give it back.  So
   - an entry above firstdata is not read any more (freelast reads the first
     block, and takes the spare off its bucket, before it gives the entry
     back) and not relied on yet (newmem clears `first` behind the write of
     firstdata);
   - firstdata is bklast only when it is the last entry of its bucket: newmem
     writes firstdata before bklast, freelast bklast before firstdata.
   Test regression/memlib-headers-interrupt. */
#define BUCKET_K                8
#define BUCKET_SIZE             (4+8*BUCKET_K)
#define BUCKET_LAST             (4+8*(BUCKET_K-1))
_Static_assert(BUCKET_SIZE <= 127, "moveq #BUCKET_SIZE");
_Static_assert(sizeof(struct memlist) == 8
               && __builtin_offsetof(struct memlist, next) == 0
               && __builtin_offsetof(struct memlist, first) == 4,
               "the entry layout of newmem and freelast");

/* firstdata, bklast, memerr, memlive and mess2 are also read by the assembler
   entries (used: GCC does not see those references) */
static struct memlist *firstdata __attribute__((used));
static struct memlist *bklast __attribute__((used));
static UWORD memerr __attribute__((used));
/* set through setlive: the routine err1 asks, 0: none */
static void *memlive __attribute__((used));

/* the messages of err1/err2 in the normal code (fixed, #956: in the
   original they lie after `errors`, in the error check area, although
   err1/err2 trap in the normal code) */
static const char mess1[] = "Out of Memory!";
static const char mess2[] __attribute__((used)) = "Unable to Free Memory";

/**
 * @brief Library finit and token $C006 - free ALL memory allocated: every
 * list (local and global) with all its blocks.
 *
 * freelast until there is no list (freelast's Z is firstdata = 0); the
 * freelast of the last list frees the buckets too.  Keeps all registers (the thunk; freelast keeps d0/d2-d7/a2-a6).
 */
static void BLITZ_ROUTINE codefinit_c(void)
{
    while (firstdata)
        __asm volatile("jsr     _freelast(pc)" : : : "d1", "a0", "a1", "cc", "memory");
}
BLITZ_THUNK(memlib_codefinit, codefinit_c, "d0-d1/a0-a1");

/* err1 - out of memory: free every block of every list, runtime error.
   Fixed (#1472): nothing is freed when a SetErr handler will take the error
   (memlive, asked with the caller's stack): the program goes on, and its
   global strings and arrays, the string work area and the memory of the
   libraries are blocks of the global list.  seterrlib frees the local lists
   then (release).  The original frees everything in any case.
   In a program of the original compiler, which has no seterrlib, nobody sets
   memlive: there everything is freed as before.
   Fixed (#1071): the global list header stays, empty, as the only list,
   so a program that catches the error (SetErr) and goes on still has a
   list; the original frees the headers too (codefinit), and the next
   localloc or globalloc linked its block into the list at address 0,
   writing over ExecBase at address 4.  The local lists are freed with
   freelast down to the global one; the global list is the first entry of
   the first bucket (from init), so its blocks are freed here, every
   bucket above the first one is freed through the `up` chain and bklast
   is the first bucket's last entry.  Nothing is allocated, so this cannot
   fail; only a failure of init's first bucket leaves no list (no program
   code has run then).
   DIFF: the original jumps here from localloc/newmem with their saved
   registers still on the stack and never returns (the runtime error ends
   the program, or SetErr continues at its handler with its own stack);
   here err1 returns if the trap does, and the caller returns 0.  Called
   from the assembler of newmem too (BLITZ_ROUTINE: GCC emits it). */
static void BLITZ_ROUTINE err1(void)
{
    struct memlist *g;
    struct memblock *b, *nb;
    ULONG *bk, *up;
    register ULONG live __asm("d0");

    __asm volatile("move.l  _memlive(pc),d0\n"
                   "   beq.s   1f\n"
                   "   move.l  d0,a0\n"
                   "   jsr     (a0)\n"
                   "1:" : "=d"(live) : : "a0", "cc", "memory");
    if (!live && firstdata) {
        while (firstdata->next)
            __asm volatile("jsr     _freelast(pc)" : : : "d1", "a0", "a1", "cc", "memory");
        g = firstdata;
        for (b = g->first; b; b = nb) {
            nb = b->next;
            FreeMem(b, b->len);
        }
        g->first = NULL;
        bk = (ULONG *)g - 1;            /* the first bucket */
        for (up = (ULONG *)*bk; up; up = bk) {
            bk = (ULONG *)*up;
            FreeMem(up, BUCKET_SIZE);
        }
        *((ULONG *)g - 1) = 0;
        bklast = g + BUCKET_K - 1;
    }
    BLITZ_RUNERR(mess1);
}

/**
 * @brief newmem ($C004, at procedure entry) - create a new node (for
 * local stuff): a new current local list.
 *
 * The list header (8 bytes, no blocks) in front of firstdata.  It is the
 * next entry of the top bucket (see the buckets above); only when that
 * bucket is full and has no spare is a new bucket allocated
 * (AllocMem(BUCKET_SIZE, MEMF_PUBLIC)).  Keeps d0-d7/a2-a6: the compiler
 * calls it in the procedure prologue with the parameters in d0-d5
 * (perf-analysis thunks.md 1.4); a0 and a1 are free (the original keeps
 * them), no third-party library calls it.
 *
 * An assembler entry: the fast path uses a0/a1 only; the bucket change
 * saves d0-d1/a6 around AllocMem.
 *
 * Errors: no memory for a bucket - err1: all blocks are freed (the empty
 * global list stays) and the runtime error "Out of Memory!" raised
 * (DIFF: err1 returns, see there).
 */
BLITZ_ASM_ROUTINE(newmem,
        "   move.l  _firstdata(pc),a1\n"
        "   cmpa.l  _bklast(pc),a1\n"
        "   beq.s   2f\n"                   /* the bucket is full, or none */
        "   lea     8(a1),a0\n"             /* the next entry */
        "   move.l  a1,(a0)\n"              /* next */
        "   move.l  a0,_firstdata\n"
        "   clr.l   4(a0)\n"                /* first: no blocks, an interrupt may have
                                               used the entry before */
        "   rts\n"
        "2: movem.l d0-d1/a6,-(sp)\n"
        "   move.l  a1,d0\n"
        "   beq.s   3f\n"                   /* no list: a first bucket */
        "   move.l  -" BL_STR(BUCKET_LAST) "(a1),d0\n"   /* the full bucket's spare */
        "   bne.s   4f\n"
        "3: moveq   #" BL_STR(BUCKET_SIZE) ",d0\n"
        "   moveq   #1,d1\n"                /* MEMF_PUBLIC */
        "   move.l  4.w,a6\n"
        "   jsr     -198(a6)\n"             /* AllocMem */
        "   tst.l   d0\n"
        "   beq.s   1f\n"
        "   move.l  d0,a0\n"
        "   clr.l   (a0)\n"                 /* up: no spare */
        "   move.l  _firstdata(pc),d1\n"
        "   beq.s   4f\n"
        "   move.l  d1,a1\n"
        "   move.l  d0,-" BL_STR(BUCKET_LAST) "(a1)\n"   /* above the full one */
        "4: move.l  d0,a0\n"                /* the bucket (empty) */
        "   lea     " BL_STR(BUCKET_LAST) "(a0),a1\n"
        "   addq.l  #4,a0\n"
        "   move.l  _firstdata(pc),(a0)\n"  /* its first entry: next */
        "   clr.l   4(a0)\n"                /* first: no blocks */
        "   move.l  a0,_firstdata\n"
        "   move.l  a1,_bklast\n"           /* behind firstdata, see above */
        "   movem.l (sp)+,d0-d1/a6\n"
        "   rts\n"
        "1: jsr     _err1(pc)\n"
        "   movem.l (sp)+,d0-d1/a6\n"
        "   rts");

/**
 * @brief Library init - start with one list (the global one).
 *
 * @return d0: the init value, the jump table membase (localloc, locfree,
 *         globalloc, globfree, release, setlive; !libs 65530,#la6 of other libraries).
 */
static ULONG BLITZ_ROUTINE codeinit_c(void)
{
    firstdata = NULL;
    bklast = NULL;
    __asm volatile("jsr     _newmem(pc)" : : : "a0", "a1", "cc", "memory");
    memerr = 0;
    memlive = NULL;
    return (ULONG)membase;
}
BLITZ_THUNK(memlib_codeinit, codeinit_c, "d1/a0-a1");

/* membase - the init value: BRA localloc / locfree / globalloc / globfree
   (4 bytes each, called through the table by other code); at 16 and 20,
   not in the original, release and setlive for seterrlib */
BLITZ_ASM_BLOCK(membase,
"   .globl  _membase\n"
"_membase:\n"
"   bra.w   _localloc\n"
"   bra.w   _locfree\n"
"   bra.w   _globalloc\n"
"   bra.w   _globfree\n"
"   bra.w   _release\n"
"   bra.w   _setlive\n"
);

/**
 * @brief localloc ($C000) - allocate some memory in the local region!
 *
 * The block (8 bytes longer: next, length + 8) goes into the current
 * (first) list.  Keeps d2-d7/a0-a3/a6 (exec keeps d2-d7/a2-a5).
 *
 * An assembler entry, the original's code: a thunk around a C function
 * saved a0/a1 and the C function a6 and d2 again, behind a second call
 * level.
 *
 * Errors: out of memory - err1: all blocks are freed (the empty global
 * list stays) and the runtime error "Out of Memory!" raised.  DIFF: the original never returns from err1
 * (its saved registers stay on the stack); here the result is 0.
 *
 * @arg d0 size, the size in bytes.
 * @arg d1 flags, the AllocMem flags.
 * @par Result
 * d0: the memory; Z clear after a successful allocation (the
 * flags of the final ADDQ, as in the original, whose failure does
 * not return; the same as globalloc), Z set with 0.
 */
BLITZ_ASM_ROUTINE(localloc,
        "   movem.l a0-a1/a6,-(sp)\n"
        "   addq.l  #8,d0\n"                /* we need this extra */
        "   move.l  d0,-(sp)\n"
        "   move.l  4.w,a6\n"
        "   jsr     -198(a6)\n"             /* AllocMem */
        "   tst.l   d0\n"
        "   beq.s   nomem\n"
        "   move.l  _firstdata,a1\n"
        "link:\n"                           /* globalloc: a1 = the global list */
        "   move.l  d0,a0\n"
        "   move.l  4(a1),(a0)\n"           /* next = the list's first */
        "   move.l  a0,4(a1)\n"
        "   move.l  (sp)+,4(a0)\n"          /* length + 8 */
        "   addq.l  #8,d0\n"                /* the user memory: Z = 0 */
        "   movem.l (sp)+,a0-a1/a6\n"       /* the CCR stays */
        "   rts\n"
        "nomem:\n"                          /* globalloc's too */
        "   addq.l  #4,sp\n"
        "   jsr     _err1(pc)\n"
        "   moveq   #0,d0\n"                /* Z = 1 */
        "   movem.l (sp)+,a0-a1/a6\n"
        "   rts");

/**
 * @brief locfree ($C001) - free memory of the current local list.
 *
 * The block is looked up in the list and freed with its stored length.
 * Keeps d1-d7/a0/a2-a3/a6.
 *
 * An assembler entry, the original's code (a thunk around a C function
 * saved d1/a0 and the C function a6 again).
 *
 * Errors: a block that is not in the list - the runtime error "Unable to
 * Free Memory", reported only once (memerr).  DIFF (K): if the trap
 * returns, the original runs on into newmem with locfree's saved
 * registers on the stack; here locfree returns.
 *
 * @arg a1 mem, the memory (d0 = length, ignored!).
 */
BLITZ_ASM_ROUTINE(locfree,
        "   movem.l d1/a0/a6,-(sp)\n"
        "   move.l  _firstdata,d1\n"
        "   beq.s   nolist\n"
        "   move.l  d1,a0\n"
        "unlink:\n"                         /* globfree: a0 = the global list */
        "   subq.l  #8,a1\n"                /* the block */
        "   addq.l  #4,a0\n"                /* first: a node whose next is at 0 */
        "1: cmp.l   (a0),a1\n"
        "   bne.s   2f\n"
        "   move.l  (a1),(a0)\n"            /* unlink */
        "   move.l  4(a1),d0\n"             /* its length + 8 */
        "   move.l  4.w,a6\n"
        "   jsr     -210(a6)\n"             /* FreeMem */
        "nolist:\n"                         /* globfree's too */
        "   movem.l (sp)+,d1/a0/a6\n"
        "   rts\n"
        "2: move.l  (a0),d1\n"
        "   move.l  d1,a0\n"
        "   bne.s   1b\n"
        "   tst.w   _memerr\n"              /* report only once */
        "   bne.s   nolist\n"
        "   not.w   _memerr\n"
        "   move.l  #_mess2,d0\n"           /* err2 */
        "   trap    #0\n"
        "   bra.s   nolist");

/**
 * @brief globalloc ($C002) - like localloc, but in the global (last)
 * list; globfree ($C003) - like locfree, in the global list.
 *
 * Both find the last list and go on in localloc or locfree.  globalloc keeps
 * d2-d7/a0-a3/a6, globfree d1-d7/a0/a2-a3/a6.  Errors as localloc / locfree.
 *
 * Fixed (#1473): firstdata stays on the current list.  The original points it
 * at the global list around the call of localloc / locfree, and an error that
 * a SetErr handler takes leaves it there: the local lists are lost, and their
 * memory stays allocated after the end of the program.
 *
 * Third-party libraries (XBCiaTrackerLib, XBSoundSystemLib, RIARexxLib,
 * EFMUILib, and banklib AllocMem's callers) test the result of globalloc
 * with `beq` right after the call, without a `tst`: the original leaves Z
 * clear (its last flag-setting instruction moves the list head, never 0,
 * and a failure does not return).  Fixed (#1059): the flags are those of
 * localloc and do not depend on the caller's registers.
 * Third-party callers keep a0/a1 across globalloc and d1/a0 across
 * globfree (analyse-internal-token-callers.md).
 *
 * globalloc:
 * @arg d0 size, the size in bytes.
 * @arg d1 flags, the AllocMem flags.
 * @par Result
 * d0: the memory; Z clear after a successful allocation, Z set with 0.
 *
 * globfree:
 * @arg a1 mem, the memory (d0 = length, ignored).
 */
BLITZ_ASM_ROUTINE(globalloc,
        "   movem.l a0-a1/a6,-(sp)\n"       /* localloc's frame */
        "   addq.l  #8,d0\n"
        "   move.l  d0,-(sp)\n"
        "   move.l  4.w,a6\n"
        "   jsr     -198(a6)\n"             /* AllocMem */
        "   tst.l   d0\n"
        "   beq.w   nomem\n"
        "   move.l  _firstdata(pc),d1\n"
        "1: move.l  d1,a1\n"                /* findglob */
        "   move.l  (a1),d1\n"
        "   bne.s   1b\n"
        "   bra.w   link");

BLITZ_ASM_ROUTINE(globfree,
        "   movem.l d1/a0/a6,-(sp)\n"       /* locfree's frame */
        "   move.l  _firstdata(pc),d1\n"
        "   beq.w   nolist\n"
        "1: move.l  d1,a0\n"                /* findglob */
        "   move.l  (a0),d1\n"
        "   bne.s   1b\n"
        "   bra.w   unlink");

/**
 * @brief freelast ($C005, at procedure exit) - free up most recent node
 * with all its blocks.
 *
 * The list's first block is read and the header goes back to its bucket,
 * then every block is freed with its stored length (FreeMem).  When the header was the first entry of
 * its bucket, that bucket is empty: the spare above it, if any, is freed
 * (the last two buckets were empty), and the bucket itself stays as the
 * spare, unless it held the last list (then it is freed too: no list, no
 * bucket).  Keeps d0 and d2-d7/a2-a6: the compiler calls it at the end of
 * a procedure with the result of a Function in d0 (perf-analysis
 * thunks.md 1.4); d1, a0 and a1 are free (the original keeps them), no
 * third-party library calls it.
 *
 * An assembler entry, the original's code with d0/a2/a6 saved: C cannot
 * keep d0 nor return a flag, and the thunk around the C function saved
 * d0-d1/a0-a1.
 *
 * @par Result
 * Z = 1 if there was none (the original's MOVEQ #-1,d0 / the
 * BEQ on firstdata; internal, not a Blitz truth value).
 */
BLITZ_ASM_ROUTINE(freelast,
        "   movem.l d0/a2/a6,-(sp)\n"
        "   move.l  4.w,a6\n"
        "   move.l  _firstdata(pc),d0\n"
        "   beq.s   2f\n"                   /* none: Z = 1 */
        "   move.l  d0,a1\n"
        "   move.l  (a1)+,d0\n"             /* next */
        "   move.l  (a1),a2\n"              /* the first block */
        "   lea     -12(a1),a0\n"           /* the entry below in the bucket */
        "   cmpa.l  d0,a0\n"
        "   bne.s   4f\n"                   /* the first entry: the bucket is empty */
        "   move.l  d0,_firstdata\n"
        "1: move.l  a2,d0\n"
        "   beq.s   3f\n"
        "   move.l  a2,a1\n"
        "   move.l  4(a2),d0\n"             /* its length + 8 */
        "   move.l  (a2),a2\n"
        "   jsr     -210(a6)\n"             /* FreeMem */
        "   bra.s   1b\n"
        "3: moveq   #-1,d0\n"               /* a list: Z = 0 */
        "2: movem.l (sp)+,d0/a2/a6\n"       /* the CCR stays */
        "   rts\n"
        "4: move.l  d0,a0\n"
        "   subq.l  #8,a1\n"                /* this bucket */
        "   move.l  (a1),d1\n"              /* its spare */
        "   clr.l   (a1)\n"
        "   move.l  a0,_bklast\n"           /* the full one below, or 0 */
        "   move.l  a0,_firstdata\n"        /* behind bklast, see above */
        "   tst.l   d1\n"
        "   beq.s   5f\n"
        "   move.l  a1,-(sp)\n"
        "   move.l  d1,a1\n"
        "   moveq   #" BL_STR(BUCKET_SIZE) ",d0\n"
        "   jsr     -210(a6)\n"             /* FreeMem the spare */
        "   move.l  (sp)+,a1\n"
        "5: move.l  _firstdata(pc),d0\n"
        "   bne.s   1b\n"                   /* this one is the spare now */
        "   moveq   #" BL_STR(BUCKET_SIZE) ",d0\n"
        "   jsr     -210(a6)\n"             /* the last list: FreeMem it */
        "   bra.s   1b");

/**
 * @brief release (membase + 16, not in the original) - free the local
 * lists down to a given one, the newest first.
 *
 * seterrlib calls it before a SetErr handler starts, in user mode on the
 * handler's stack: nothing of the procedures the error has left is read
 * (#1471).  Allocates nothing.  freelast takes each list out of firstdata
 * and reads its first block before it frees anything, so an error raised
 * inside a FreeMem starts the next release with the list below; what was
 * left of the interrupted one is lost.  The last list, the global one, is
 * never freed.  Keeps d0 and d2-d7/a2-a6.
 *
 * @arg a0 keep, the list to keep with all below it; 0: the global list.
 */
BLITZ_ASM_ROUTINE(release,
        "   move.l  a2,-(sp)\n"
        "   movea.l a0,a2\n"
        "1: move.l  _firstdata(pc),d1\n"
        "   beq.s   2f\n"                   /* no list: init has failed */
        "   cmpa.l  d1,a2\n"
        "   beq.s   2f\n"
        "   movea.l d1,a1\n"
        "   tst.l   (a1)\n"                 /* the last one */
        "   beq.s   2f\n"
        "   bsr.w   _freelast\n"
        "   bra.s   1b\n"
        "2: movea.l (sp)+,a2\n"
        "   rts");

/**
 * @brief setlive (membase + 20, not in the original) - the routine err1
 * asks before it frees anything (#1472).
 *
 * seterrlib's init calls it; memlib's init, which runs before, has cleared
 * the pointer.  The routine returns d0 = 0 when no handler will take an
 * error of its caller and keeps every other register.  Keeps all registers.
 *
 * @arg a0 live, the routine.
 */
BLITZ_ASM_ROUTINE(setlive,
        "   move.l  a0,_memlive\n"
        "   rts");
