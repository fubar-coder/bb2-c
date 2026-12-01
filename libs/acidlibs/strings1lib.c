/*
 * strings1lib - system library 65235 ($C600-$C601): the string work
 * buffer and copying strings into it (token copstring, blitz2.s equate
 * 152; workstart $C601).
 *
 * C translation of bblibsrc/strings1lib.
 *   init:       allocate the string buffer (d0 = size from the compiler
 *               options, memlib globalloc); the init value is the buffer.
 *   $C601:      no code - loads this library's init value (the buffer)
 *               into a3 (!libs #strings1lib,#la3).
 *   stringmode: copy a string to the buffer at a3.
 */
#include "blitzlib.h"

/* entry points (thunks, defined below) */
void stringmode(void), strings1lib_codeinit(void);

BLITZ_ENTRY_DECL(init);

/* !syslibheader{#strings1lib,$c600,$c602,init,1,0,0} */
BLITZ_SYSLIBHEADER7(LIB_strings1lib, 0xc600, 0xc602, init, BL_LONGRET, 0, 0);
BLITZ_NULLSUB(stringmode, 0, 0);                        /* $C600 copstring */
BLITZ_NULLSUB(0, 0, 0, LIB_strings1lib, BL_LA3);        /* $C601 workstart */
BLITZ_NULLSUB_AT(init, strings1lib_codeinit, 0, 0);
BLITZ_LIBFIN();

/**
 * @brief init - allocate the string work buffer.
 *
 * MOVEQ #1,d1 (MEMF_PUBLIC): ALibJsr $c002 (memlib globalloc).  The
 * result is the library's init value, which $C601 (workstart) loads into
 * a3.
 *
 * @param size d0: the buffer size from the compiler options
 * @return d0: the buffer
 */
static ULONG BLITZ_ROUTINE codeinit_c(ULONG size BL_REG(d0))
{
    struct bl_regs r = { .d0 = size, .d1 = MEMF_PUBLIC };
    return BLITZ_ALIBJSR(TOK_globalloc, r);
}
BLITZ_THUNK(strings1lib_codeinit, codeinit_c, "a0-a1");

/**
 * @brief $C600 (copstring) - copy a string into the work buffer at a3.
 *
 * Copies `len` bytes from a0 to a3 and terminates with 0; a3 then points
 * to the 0.  The original copies in blocks of 8 bytes plus the rest;
 * BL_STRCOPY copies by longs where the parity of both addresses allows
 * it, otherwise by bytes, with the same result.  The compiler calls it
 * with every data register live (stvar, makelit: no save), so the entry
 * keeps d0/d1; the C function (only for 8 characters and more: the entry
 * copies the shorter strings, so the function does not test the length
 * again) uses only d0, d1, a0 and a3 (no save of its own, checked in the
 * disassembly).
 *
 * @param src a0: the characters
 * @param len d0: the length - the caller's stack argument (the compiler
 *            pushes it with move.l (a0)+,-(a7) before the call and removes
 *            it later), loaded by the entry
 */
static void BLITZ_ROUTINE stringmode_c(const UBYTE *src BL_REG(a0), ULONG len BL_REG(d0))
{
    if (len < 8)                                /* the entry copies these */
        __builtin_unreachable();
    BL_STRCOPY(blitz_string, src, len);
    *blitz_string = 0;                          /* CLR.b (a3) */
}
/* The entry: a string of 0 to 7 characters is copied here, byte by byte as
   the original does (the thunk and the C routine cost 40 cycles more than
   the original's routine for a 2-character string); from 8 characters on
   stringmode_c copies by longs.  d0-d1 are saved for both paths. */
BLITZ_ASM_ROUTINE(stringmode,
        "   movem.l d0-d1,-(sp)\n"
        "   move.l  12(sp),d0\n"               /* len */
        "   moveq   #7,d1\n"
        "   cmp.l   d0,d1\n"
        "   bcs.s   3f\n"                      /* 8 or more */
        "   subq.w  #1,d0\n"
        "   bmi.s   2f\n"
        "1: move.b  (a0)+,(a3)+\n"
        "   dbf     d0,1b\n"
        "2: clr.b   (a3)\n"
        "   movem.l (sp)+,d0-d1\n"
        "   rts\n"
        "3: jsr     _stringmode_c\n"
        "   movem.l (sp)+,d0-d1\n"
        "   rts");
