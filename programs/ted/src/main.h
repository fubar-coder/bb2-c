/*
 * main.h - chunk 01, Amiga part (ted.s 1-1015 + wbheader, aboutreq,
 * specialreq): init/teardown (outside, .tomain, fail chain: the editor's
 * session, the master of the compiler: prog_session), mainedit/memcont, mouse pointer + busy pointer
 * (VBlank server), menus on/off, the options requester `defaults`,
 * printing, load/save requesters, about, find/replace requesters.
 * Core part of chunk 01: src/core/loadsave.h.
 * Hooks implemented here: pointeron, sleepon, showfname (hooks.h).
 * progmain.h implemented here: prog_session.
 */
#ifndef TED_MAIN_H
#define TED_MAIN_H

#include <exec/types.h>
#include <exec/interrupts.h>
#include <intuition/intuition.h>
#include "tedcore.h"

/* ---------------------------------------------------- library bases */

/* asm: `dos` (wbheader), `int`/`gr` (macros openint/opengr, ted.s:33/35,
   data inside the code).  SysBase and DOSBase are libnix's (its startup
   opens dos.library); IntuitionBase is the compiler's too (b2host.h). */
extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;          /* asm dos */
extern struct IntuitionBase *IntuitionBase; /* asm int */
extern struct GfxBase *GfxBase;             /* asm gr */

/* ------------------------------------------- start / init / end (master) */

/* prog_session (progmain.h): TED is the master of the compiler (design
   D1a, D4 of the change compiler-static-library): b2_create, outside
   (ted.s:24), b2_load, b2_ready, .tomain (ted.s:87) with the teardown,
   b2_destroy.  The fail chain allocfailed (ted.s:116), openfailed (118),
   fail5 (128), fail3 (130), fail2 (131), fail1 (132) is the teardown in
   main.c (tedend), shared by the failures of outside and the end of
   .tomain (keep the `ted.s:NNN label` markers).  wbheader's start of TED
   alone (edstart, ted.s:136) is blitz2main's (progmain.c). */

/* the compiler instance (b2api.h), from b2_create to b2_destroy: TED's
   COMPILER menu (extmenu) and the .xtra callbacks (glue.c) */
extern struct b2 *tedb2;

/* ted.s:142 mainedit: main loop - getline, charstobuff/makeline if anyalt,
   dispatch through jumptable (setjmp = memstack/memcont, ted.s:167), then
   printmem/showmice/showvprop as flagged.  Returns when escape set edquit.
   `funcs` (ted.s:182) is an empty label behind it. */
void mainedit(void);
/* Fixed (#1007): TED cannot go on (its screen could not be reopened;
   outmem found no text and could not make an empty one, #1009):
   longjmp to the frame of .tomain, which frees what escape
   frees (endfree), closes the screen if it is open and ends TED with
   return code -1, as a failed start (#357).  The caller shows the out of
   memory alert first (doalert, outmem).  Set from .tomain to the end of the
   editor (also over the compiler's frames: ed_screenopen2 after a CloseEd
   run). */
NORETURN void tedfail(void);

/* ------------------------------------------------ pointer / busy pointer */

/* ted.s:184 mouseinit: chip copy of pointer+dumsleep (152 bytes).  FALSE
   when the AllocMem fails (fixed #367: the original did not check it,
   survey-01 I.5) */
BOOL mouseinit(void);
/* ted.s:200 mousefinit: ClearPointer, FreeMem (VBlank server not removed,
   survey-01 I.6) */
void mousefinit(void);
/* pointeron (ted.s:209), sleepon (ted.s:223): hooks.h - also the
   compiler's ed_pointeron/ed_sleepon (b2host.h, host.c) */
/* ted.s:242 setpoint: SetPointer(a1 chip data, height d0) on req_window
   (if any) and mywindow, falls into makemenus */
void setpoint(UWORD *data, WORD height);
/* ted.s:258 makemenus: req_window or sleepcurr -> menusoff, else menuson
   (also from closereq) */
void makemenus(void);
void menuson(void);             /* ted.s:263 clear WFLG_RMBTRAP (byte +25 bit 0) */
void menusoff(void);            /* ted.s:271 set WFLG_RMBTRAP */
/* ted.s:281 makedum: copy sleep frame a0 (20 longs from +4) to dumat+4 */
void makedum(const UBYTE *frame);
/* ted.s:291 myroutine: VBlank code (called by myint_stub, glue.c):
   animate the busy pointer every sleepwait+1 frames */
void myroutine(void);

extern struct Interrupt myint;  /* ted.s:306 NT_INTERRUPT, is_Code = myint_stub */
extern UWORD *pointerat;        /* ted.s:311 chip copy of pointer (152 bytes) */
extern UWORD *dumat;            /* ted.s:312 = pointerat + 64 bytes */
extern const UBYTE *volatile sleepcurr; /* ted.s:313 current frame in sleep_ (0 = off) */
extern volatile WORD sleepdelay;        /* ted.s:314 */
extern UBYTE dumsleep[88];      /* ted.s:322 template of the chip sleep frame */
/* sleep (316) / pointer (319) / srcinfo (827): keymap.h (generated res.c);
   sleepf (317), pointerf (320), dumsleepf (323), finish (325), srcinfof
   (828) are end labels: sizeof(). */

/* -------------------------------------------------- menu handlers */

/* ted.s:401 defaults - menu $30: the options requester */
void defaults(void);
/* ted.s:570 prtfile - menu $50: print requester, Open(prtname), lines via
   prtfile_line (loadsave.h), Write, Close */
void prtfile(void);
/* ted.s:678 fileopen - menu $10: erase (cancel: return), getfname
   (cancel: return), falls into fileopen2 (loadsave.h) */
void fileopen(void);
/* showfname (ted.s:731): hooks.h */
/* ted.s:737 showme: ShowTitle(myscreen, TRUE) (title changed in place) */
void showme(void);
/* ted.s:745 filesave - menu $20: getfname2, .bak (DeleteFile + Rename),
   falls into realsave (loadsave.h) */
void filesave(void);
/* ted.s:834 doabout - menu $40: aboutreq / specialreq */
void doabout(void);
/* ted.s:853 find - menu $03: find requester; actions are tail calls of
   next/previous/replace/replaceall */
void find(void);
/* ted.s:902 replaceall - menu $43: repall requester, replace2 per line */
void replaceall(void);

/* aboutreq / specialreq (include files, chunk 01): requester templates for
   openreq, generated by tools/req2c.py in phase 2b */
extern struct Requester aboutreq, specialreq;

#endif
