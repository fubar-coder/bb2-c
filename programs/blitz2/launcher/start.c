/*
 * start.c - the first code of the launcher blitz2 (launcher.c).  MUST be
 * the first object of the link: AmigaDOS calls the first byte of the
 * first hunk (no libnix startup, -nostartfiles).
 *
 *   hunk+0  _start      d0/a0 = the argument line, the stack size at
 *                       4(sp) (the CLI), or nothing (the Workbench); calls
 *                       launch(args, len, stack), returns its d0
 *
 * call_prog runs the program the launcher loaded: its first hunk called
 * as the CLI calls a command, in this process.
 */
__asm__(
"   .text\n"
"   .even\n"
"   .globl  _start\n"
"_start:\n"
"   move.l  4(sp),-(sp)\n"              /* the stack size */
"   move.l  d0,-(sp)\n"                 /* the length of the line */
"   move.l  a0,-(sp)\n"                 /* the line */
"   bsr.w   _launch\n"
"   lea     12(sp),sp\n"
"   rts\n"

/* LONG call_prog(APTR entry, UBYTE *args, LONG len, ULONG stack): the
   program's entry as the CLI calls a command - d0 = len, a0 = args, the
   stack size at 4(sp); every register but d0 kept, the stack pointer
   restored even if the program leaves it wrong */
"   .even\n"
"   .globl  _call_prog\n"
"_call_prog:\n"
"   movem.l d2-d7/a2-a6,-(sp)\n"        /* 44 bytes; entry at 48(sp) */
"   move.l  sp,_call_prog_sp\n"
"   move.l  48(sp),a1\n"
"   move.l  52(sp),a0\n"
"   move.l  56(sp),d0\n"
"   move.l  60(sp),-(sp)\n"
"   jsr     (a1)\n"
"   move.l  _call_prog_sp,sp\n"
"   movem.l (sp)+,d2-d7/a2-a6\n"
"   rts\n"
);
