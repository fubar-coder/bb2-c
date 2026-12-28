/*
 * inject - run a command in this process with faults injected, for the
 * bug-orig tests (tests/bug-orig, pass file keys wrap= for the compiler
 * and runwrap= for the programs): conditions the original reacts to
 * wrongly but that a normal system never shows - no free signal, an
 * allocation that fails, a read error.
 *
 * usage: inject [OPTION...] COMMAND [ARGS]
 *   signals                every free signal bit of the process allocated
 *                          before COMMAND starts (AllocSignal(-1) fails)
 *   allocfail=MIN-MAX[/chip|/f=FLAGS][/COUNT][+SKIP]
 *                          AllocMem of MIN..MAX bytes (with /chip: only
 *                          with MEMF_CHIP, with /f=FLAGS: only with exactly
 *                          these flags, hex) returns 0, the first COUNT
 *                          times (default every time); with +SKIP only
 *                          after SKIP such allocations went through
 *   readfail=NAME/N[+SKIP] the N-th Read on a file opened under a name that
 *                          ends in NAME (case ignored) returns -1, once per
 *                          open; a file opened by OpenFromLock of a lock
 *                          that Lock gave for such a name counts too; with
 *                          +SKIP the first SKIP such opens are not counted
 *                          (blitz2 reads blitz2:acidlibs at its start and
 *                          again in each compile)
 *   writefail=NAME/N       the same for Write (without +SKIP)
 *   alerts                 DisplayAlert returns FALSE at once (as if the
 *                          right mouse button was pressed: a recoverable
 *                          alert does not wait), its text is written
 *   alertlog               exec's Alert, called by the process (not from
 *                          an interrupt or by another task), is recorded
 *                          and not shown: a recoverable alert returns at
 *                          once (exec raises such alerts itself, e.g.
 *                          AN_SemCorrupt for one ReleaseSemaphore too many,
 *                          and shows them later at a random moment, when
 *                          whatever runs then may hang); a dead-end alert
 *                          (AT_DeadEnd) writes its line at once and the
 *                          process then waits for ever (the session ends
 *                          by its time limit: returning from it is
 *                          undefined, the real one reboots).  Alerts of
 *                          other tasks go through
 *   ctxwrite               with alerts or alertlog: the lines of the alert
 *                          handlers are written by a writer process of
 *                          inject, not by the task that raises the alert
 *                          (no DOS call in its context, a re-entry of a
 *                          task is not recorded and counted: ctxwrite.h).
 *                          Without it the handlers write in the caller's
 *                          context and no process is started
 *   wbfrontfail           WBenchToFront returns FALSE (as with the
 *                          Workbench closed)
 *   openwindowfail=N[/COUNT]
 *                          the N-th OpenWindow of the process (also
 *                          OpenWindowTagList; a call made inside another
 *                          one counts once) returns 0, as without memory
 *                          or room for the window; then the following
 *                          ones, COUNT in all (default 1).  The windows
 *                          asked for are reported, to find N
 *   datestamp=YYYY-MM-DD   dos.library's DateStamp returns that date (days
 *                          since 1978-01-01, minute 0, tick 0) to COMMAND:
 *                          what a program takes as the system date
 *                          (SystemDate, a compiler's __DATE__); 1978-01-01
 *                          or later, an existing day
 *   nullnode=NUM/NAME      while COMMAND runs, the long word at address 0
 *                          (normally 0) points to a node {next 0, word NUM
 *                          (hex), NAME}: a list walked through a null
 *                          pointer (head at address 0) finds it; restored
 *                          afterwards
 *   libs=PATH              the directory PATH is added to the LIBS: assign
 *                          while COMMAND runs (AssignAdd; removed behind
 *                          COMMAND): a library of the test, e.g. a real
 *                          req.library from the Aminet, that the Workbench
 *                          does not have, is found by OpenLibrary
 *   examinefail=NAME       Examine of a lock on a name that ends in NAME
 *                          returns DOSFALSE
 *   ownedunlock            UnLock of a lock that an OpenFromLock of the
 *                          process took over (the file handle owns it, its
 *                          Close frees it) is counted and not done (a
 *                          second free of the lock would corrupt memory)
 *   openlibfail=NAME       OpenLibrary/OldOpenLibrary of a library whose
 *                          name ends in NAME (case ignored) returns 0
 *   opendevfail=NAME       OpenDevice of a device whose name ends in NAME
 *                          returns IOERR_OPENFAIL (io_Error set, io_Device
 *                          0)
 *   createprocfail         CreateProc returns 0 (no process: as without
 *                          memory for it or its stack)
 *   track                  the process's AllocMem/FreeMem are recorded; what
 *                          is still allocated when COMMAND ends is reported
 *                          and every FreeMem whose size differs from the
 *                          allocation's.  A block that another task frees
 *                          (input.device frees the window data of a
 *                          requester) leaves the record too (the table is
 *                          accessed under Forbid) and is counted in
 *                          "allocations freed by another task" (only
 *                          shown when there are some); a later allocation
 *                          at an address of a stale entry replaces it
 *   pad                    every AllocMem of the process gets 64 bytes
 *                          more, zeroed, behind the bytes asked for (also
 *                          a LoadSeg in the process: a pointer just past
 *                          the end of a hunk finds zeros); FreeMem of the
 *                          allocation frees them too.  A FreeMem inside an
 *                          allocation of the process (or in its 64 bytes),
 *                          not at its start, is not done and reported once
 *                          (the count could depend on garbage) - e.g. a
 *                          list followed past the end of a hunk.  Other
 *                          memory (allocated before COMMAND, by another
 *                          task, ...) is freed as asked.  A FreeMem whose
 *                          64 bytes behind are no longer zero is reported
 *                          (written behind the allocation)
 *   guard                  as pad, but the 64 bytes get a pattern that
 *                          depends on their address instead of zeros; at
 *                          FreeMem and when COMMAND ends they are checked:
 *                          the sizes of the allocations written behind are
 *                          reported (a write past the end of a block, also
 *                          a copy from one padded block to another; a write
 *                          of the pattern's own value at an address changes
 *                          nothing and is not seen)
 *   pad=SIZE, guard=SIZE   as pad and guard, with SIZE bytes (decimal,
 *                          1-1048576) instead of 64 behind every allocation
 *                          (chip memory too): a write far behind a block
 *                          lands in memory of the process, e.g. guard=65536
 *                          for an original that writes up to 64768 bytes
 *                          behind a shape's data (#1193).  Every block of
 *                          the process costs SIZE bytes more; with
 *                          guardseg the hunks of COMMAND keep their 32 KB
 *   guardseg               as guard, and COMMAND's own hunks get 32 KB of
 *                          the pattern behind them (its LoadSeg and
 *                          UnLoadSeg run with AllocMem/FreeMem patched and
 *                          recorded, no fault injected; without guardseg
 *                          COMMAND is loaded before the patches): a write
 *                          past the end of the program's hunk, e.g. a data
 *                          block of a library at the end of a Blitz program
 *                          overrun by up to 32 KB
 *   fill=XX                every AllocMem of the process without MEMF_CLEAR
 *                          gets its bytes (the size asked, not the 64 of
 *                          pad/guard) set to the byte XX (two hex digits):
 *                          what COMMAND reads from memory it did not
 *                          initialise is the same in every run, not what
 *                          the reused memory happened to hold.  Nothing is
 *                          reported (how many allocations a program makes
 *                          differs between the original and the port)
 *   freefill=XX            the allocations are recorded (as track, without
 *                          its report), and every FreeMem of one of them
 *                          first sets the bytes freed (the size given to
 *                          FreeMem) to the byte XX, as a memory checker
 *                          does: a read of a block after its FreeMem
 *                          finds XX at once, not the old contents
 *                          (only blocks of the record are filled)
 * What COMMAND leaves behind:
 *   opencount=NAME         how often the process opened a library whose
 *                          name ends in NAME (OpenLibrary, OldOpenLibrary)
 *                          minus how often it closed it (CloseLibrary of
 *                          that base); up to 4 times.  Only this process
 *                          counts (lib_OpenCnt would count the background
 *                          tools of the Workbench too)
 *   cd[=PATH]              COMMAND runs with a lock of its own as current
 *                          directory (a DupLock of inject's or a lock on
 *                          PATH); afterwards: is it still the current
 *                          directory, did COMMAND UnLock it (inject's own
 *                          current directory is restored in any case)
 *   handles                after COMMAND: are the process's input and
 *                          output handles (pr_CIS, pr_COS) the ones it
 *                          started with
 *   inuse=PATH             after COMMAND: is PATH still in use (an
 *                          exclusive Lock fails with ERROR_OBJECT_IN_USE,
 *                          e.g. a lock left over); up to 4 times
 *   doslist                after COMMAND: can the DOS list (devices,
 *                          volumes, assigns) be locked for writing
 *                          (AttemptLockDosList)?  If not, a read lock that
 *                          COMMAND left is released (UnLockDosList, up to
 *                          8 times, the Forbid nest count back to -1), so
 *                          that the session goes on instead of the next
 *                          writer (Assign, a disk change) waiting for ever
 *   freesignal             FreeSignal of the process on a signal it has not
 *                          allocated (its bit clear in tc_SigAlloc, a
 *                          number above 31) or on one of the system's
 *                          signals 0-15 is counted and not done (e.g. a
 *                          cleanup that frees the signal of a port it never
 *                          set up); the numbers are written, up to 8
 *   closedevice            CloseDevice of the process on a request without
 *                          a device (io_Device 0: OpenDevice failed or was
 *                          never called) is counted and not done
 * Input while COMMAND runs (by a second process, the driver):
 *   click=TITLE/TEXT       GADGETUP on the gadget with the text TEXT
 *                          (GadgetText->IText) of the window with the title
 *                          TITLE: a synthetic IntuiMessage put into the
 *                          window's UserPort, as reqclose does
 *                          (tests/corpus/amiga/reqclose.h); the requester
 *                          replies to the driver.  Up to 8, sent in this
 *                          order, each after the reply of the one before
 *                          (the first 0.5 s after its window appeared,
 *                          the others 0.2 s after the reply); a '_' in TEXT
 *                          also matches a blank, as in TITLE (the arguments
 *                          carry no blanks), e.g. req.library's "Forget it"
 *                          TITLE "*": any window, also one without a title,
 *                          that has a gadget with that text; the title the
 *                          window had is written behind the answer:
 *                          inject: click window: "TITLE"
 *   doslocked              the clicks are sent while the driver holds the
 *                          DOS list locked for writing (LockDosList); a
 *                          click not answered within 1 s ends the lock and
 *                          the clicks behind it are sent without it (a
 *                          program that locks the DOS list waits for it,
 *                          one that walks it without a lock does not)
 *   cacheflush=NAME        CreateProc of a process whose name contains
 *                          NAME: did the calling task call CacheClearU or
 *                          CacheClearE after its last AllocMem (and since
 *                          CreateProc made it)?
 *                          Code written into memory and started without a
 *                          flush may run stale on a 68020+ with caches
 *   undobuf                before every click (after the first) the
 *                          UndoBuffer pointers of the string gadgets of the
 *                          window are compared with those before the click
 *                          ahead of it: did that click change them (e.g.
 *                          a requester that clears a word of a StringInfo)
 *   keys=TITLE/CODE@SECS[,CODE@SECS]...   (in TITLE of click= and keys=,
 *                          '_' also matches a blank)
 *                          an input handler (priority 100, before
 *                          Intuition and the handlers of the program)
 *                          stamps every input event with a clock of its
 *                          own instead of the real time: 1000 s, standing
 *                          still.  0.5 s after a window TITLE appeared, its
 *                          next call puts RAWKEY events (CODE hex, up to 8)
 *                          in front of the incoming events, in one list,
 *                          each stamped with the clock + its SECS; then the
 *                          clock stands at the last of them.  So a handler
 *                          behind it sees several events at controlled
 *                          times in one call (input.device's IND_WRITEEVENT
 *                          writes one event per call, with the real time)
 * racehold[=nowait]        self test of the patch removal (inject_race): when
 *                          COMMAND has ended, a helper process is held
 *                          inside a patch (Read) while the patches are
 *                          removed.  The removal waits for it (the
 *                          patches run from a block of memory that is
 *                          never freed, patchblock.h) and inject reports
 *                          "racehold: ..." lines: a task was inside, the
 *                          calls still inside after the removal, whether
 *                          the task returned.  With =nowait the removal
 *                          does not wait: the broken input of the test
 * COMMAND is loaded with LoadSeg and run with RunCommand in this process
 * (the signals and the recorded allocations are the process's); the
 * patches are system-wide but act only for this process.  Behind COMMAND
 * it writes (lines "inject: ..."): how often each fault was injected,
 * rc=N of COMMAND, with track the allocations left (sorted by size:
 * the addresses differ between runs), with pad the allocations written
 * behind ("pad: written behind an allocation of N bytes"), then
 *   alertlog: N alerts           (alertlog) then, in the order raised:
 *   alert XXXXXXXX               the number (hex; up to 16)
 *   opencount: NAME +N           opened minus closed
 *   freesignal: N calls on a signal not allocated   (freesignal) then:
 *   freesignal N                 the number (decimal; up to 8)
 *   closedevice: N calls on a request without a device
 *   current dir at end: start | other
 *   current dir: the start lock was unlocked   (only if so)
 *   in use: PATH | not in use: PATH | missing: PATH
 *   doslist: free | doslist: locked (N read locks released)
 *   click TITLE/TEXT: answered | answered after the DOS list was unlocked
 *                | not answered | no gadget | no window | not sent
 *   click TITLE/TEXT: UndoBuffer of the string gadgets kept | changed
 *                (undobuf; not for the last click)
 *   keys: sent | keys: no window | keys: not sent
 *   CreateProc NAME: caches flushed before | caches not flushed before
 *                | not called          (cacheflush)
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/errors.h>
#include <exec/alerts.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define PB_THRU
#include "../../corpus/amiga/patchblock.h"
#include "../../corpus/amiga/ctxwrite.h"

#define LVO_ALLOCMEM (-198)
#define LVO_FREEMEM  (-210)
#define LVO_OPEN     (-30)
#define LVO_DATESTAMP (-192)
#define LVO_READ     (-42)
#define LVO_WRITE    (-48)
#define LVO_DISPLAYALERT (-90)
#define LVO_ALERT    (-108)
#define LVO_WBENCHTOFRONT (-342)
#define LVO_OPENWINDOW (-204)
#define LVO_OPENWINDOWTAGLIST (-606)
#define LVO_LOCK     (-84)
#define LVO_UNLOCK   (-90)
#define LVO_EXAMINE  (-102)
#define LVO_CREATEPROC (-138)
#define LVO_OLDOPENLIBRARY (-408)
#define LVO_CLOSELIBRARY   (-414)
#define LVO_OPENLIBRARY    (-552)
#define LVO_CACHECLEARU    (-636)
#define LVO_CACHECLEARE    (-642)
#define LVO_OPENDEVICE     (-444)
#define LVO_OPENFROMLOCK   (-378)
#define LVO_FREESIGNAL     (-336)
#define LVO_CLOSEDEVICE    (-450)

struct IntuitionBase *IntuitionBase;

static BPTR out;
static struct Task *me;
static volatile int active;             /* COMMAND runs */
static int in_seg;                      /* guardseg: its LoadSeg/UnLoadSeg runs */

static void put(const char *s) { Write(out, (APTR)s, strlen(s)); }

/* -------------------------------------------------------------- options */

static int o_ctxwrite, o_signals, o_track, o_pad, o_guard, o_allocfail, o_createprocfail, o_alerts;
static int o_openwindowfail, o_wbfrontfail, o_handles, o_alertlog, o_ownedunlock, o_fill, o_datestamp;
static int o_doslist;
static int o_guardseg, o_freefill;
static int o_racehold, o_racenowait;     /* self test: a task inside a patch at removal */
static struct Task *race_task;
static volatile int race_in, race_done;
static UBYTE fill_byte, freefill_byte;
static ULONG ds_days, ds_done;
static ULONG nn_num;
static char nn_name[40];
static ULONG wbf_done;
static ULONG ow_n, ow_count = 1, ow_seen, ow_done, ow_depth;
static ULONG af_min, af_max, af_chip, af_count, af_done, af_skip, af_seen, af_flags;
static int af_flags_set;
static char rf_name[108], wf_name[108], ef_name[108], olf_name[108], odf_name[108];
static ULONG rf_n, rf_skip, rf_done, wf_n, wf_done, ef_done, olf_done, cpf_done, alerts_done, odf_done;

/* the patches: asm entry, C decision (only for this process while COMMAND
   runs); the original is called with the registers it got */
APTR old_allocmem, old_freemem, old_open, old_read, old_lock, old_examine;
APTR old_oldopenlib, old_openlib, old_createproc, old_closelib, old_unlock;
APTR old_cacheclearu, old_cachecleare;
void cacheclearu_patch(void), cachecleare_patch(void);
APTR old_write, old_alert, old_opendev, old_wbfront;
void write_patch(void), alert_patch(void), opendev_patch(void), wbfront_patch(void);
APTR old_execalert, old_openfromlock, old_datestamp, old_openwindow, old_openwindowtl;
void openwindow_patch(void), openwindowtl_patch(void);
void datestamp_patch(void);
void execalert_patch(void), openfromlock_patch(void);
void allocmem_patch(void), freemem_patch(void), open_patch(void), read_patch(void);
void lock_patch(void), examine_patch(void), oldopenlib_patch(void), openlib_patch(void);
void createproc_patch(void), closelib_patch(void), unlock_patch(void), keys_stub(void);
APTR old_freesignal, old_closedevice;
void freesignal_patch(void), closedevice_patch(void);

__asm__(
"   .text\n"
"   .even\n"
/* AllocMem(d0 size, d1 flags): alloc_pre != 0 -> 0, else the original and
   alloc_post(result, size, flags) */
"_allocmem_patch:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  d1,-(sp)\n"
"   move.l  d0,-(sp)\n"
"   jsr     _alloc_pre\n"
"   addq.l  #8,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"     /* movem leaves the flags */
"   bne.s   1f\n"
"   movem.l d0-d1,-(sp)\n"
"   movem.l d1/a0-a1,-(sp)\n"
"   move.l  d0,-(sp)\n"
"   jsr     _alloc_size\n"            /* d0 = the size allocated */
"   addq.l  #4,sp\n"
"   movem.l (sp)+,d1/a0-a1\n"
"   move.l  _old_allocmem,a0\n"
"   jsr     (a0)\n"
"   move.l  d0,-(sp)\n"
"   jsr     _alloc_post\n"
"   move.l  (sp)+,d0\n"
"   addq.l  #8,sp\n"
"   rts\n"
"1: moveq   #0,d0\n"
"   rts\n"
/* FreeMem(a1 memory, d0 size): d0 = free_pre(memory, size), the original
   with that size (0: not done) */
"   .even\n"
"_freemem_patch:\n"
"   movem.l d1/a0-a1,-(sp)\n"
"   move.l  d0,-(sp)\n"
"   move.l  a1,-(sp)\n"
"   jsr     _free_pre\n"
"   addq.l  #8,sp\n"
"   movem.l (sp)+,d1/a0-a1\n"
"   tst.l   d0\n"
"   beq.s   7f\n"
"   move.l  _old_freemem,-(sp)\n"
"7: rts\n"
/* Open(d1 name, d2 mode) / Lock(d1 name, d2 mode): the original, then
   named_post(result, name, which) */
"   .even\n"
"_open_patch:\n"
"   move.l  #0,-(sp)\n"
"   move.l  _old_open,a0\n"
"   bra.s   2f\n"
"   .even\n"
"_lock_patch:\n"
"   move.l  #1,-(sp)\n"
"   move.l  _old_lock,a0\n"
"2: move.l  d1,-(sp)\n"
"   jsr     (a0)\n"
"   move.l  (sp)+,d1\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  16(sp),-(sp)\n"          /* which */
"   move.l  d1,-(sp)\n"
"   move.l  d0,-(sp)\n"
"   jsr     _named_post\n"
"   lea     12(sp),sp\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   addq.l  #4,sp\n"
"   rts\n"
/* Read(d1 file, d2 buffer, d3 length): read_pre != 0 -> -1 */
"   .even\n"
"_read_patch:\n"
"   movem.l d1/a0-a1,-(sp)\n"
"   move.l  d1,-(sp)\n"
"   jsr     _read_pre\n"
"   addq.l  #4,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d1/a0-a1\n"
"   bne.s   3f\n"
"   move.l  _old_read,-(sp)\n"
"   rts\n"
"3: moveq   #-1,d0\n"
"   rts\n"
/* Write(d1 file, d2 buffer, d3 length): write_pre != 0 -> -1 */
"   .even\n"
"_write_patch:\n"
"   movem.l d1/a0-a1,-(sp)\n"
"   move.l  d1,-(sp)\n"
"   jsr     _write_pre\n"
"   addq.l  #4,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d1/a0-a1\n"
"   bne.s   3b\n"
"   move.l  _old_write,-(sp)\n"
"   rts\n"
/* OpenDevice(a0 name, d0 unit, a1 ioreq, d1 flags): opendev_pre(name,
   ioreq) != 0 -> IOERR_OPENFAIL (set there) */
"   .even\n"
"_opendev_patch:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  a1,-(sp)\n"
"   move.l  a0,-(sp)\n"
"   jsr     _opendev_pre\n"
"   addq.l  #8,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   bne.s   9f\n"
"   move.l  _old_opendev,-(sp)\n"
"   rts\n"
"9: moveq   #-1,d0\n"
"   rts\n"
/* WBenchToFront(): wbfront_pre != 0 -> FALSE (Z=1) */
"   .even\n"
"_wbfront_patch:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   jsr     _wbfront_pre\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   bne.s   10f\n"
"   move.l  _old_wbfront,-(sp)\n"
"   rts\n"
"10: moveq  #0,d0\n"
"   rts\n"
/* OpenWindow(a0) / OpenWindowTagList(a0, a1): openwindow_pre() != 0 -> 0,
   else the original (d1 holds its address) and openwindow_post() */
"   .even\n"
"_openwindow_patch:\n"
"   move.l  _old_openwindow,d1\n"
"   bra.s   12f\n"
"   .even\n"
"_openwindowtl_patch:\n"
"   move.l  _old_openwindowtl,d1\n"
"12: movem.l d0-d1/a0-a1,-(sp)\n"
"   jsr     _openwindow_pre\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   bne.s   13f\n"
"   pea     14f\n"
"   move.l  d1,-(sp)\n"
"   rts\n"
"14: movem.l d0-d1/a0-a1,-(sp)\n"
"   jsr     _openwindow_post\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   rts\n"
"13: moveq   #0,d0\n"
"   rts\n"
/* DateStamp(d1 date): datestamp_pre(date) != 0 -> date filled in, d0 = d1 */
"   .even\n"
"_datestamp_patch:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  d1,-(sp)\n"
"   jsr     _datestamp_pre\n"
"   addq.l  #4,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   bne.s   11f\n"
"   move.l  _old_datestamp,-(sp)\n"
"   rts\n"
"11: move.l d1,d0\n"
"   rts\n"
/* DisplayAlert(d0 number, a0 string, d1 height): alert_pre != 0 -> FALSE */
"   .even\n"
"_alert_patch:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  a0,-(sp)\n"
"   jsr     _alert_pre\n"
"   addq.l  #4,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   bne.s   8f\n"
"   move.l  _old_alert,-(sp)\n"
"   rts\n"
"8: moveq   #0,d0\n"
"   rts\n"
/* exec Alert(d7 number): execalert_pre(number) != 0 -> back without the
   alert */
"   .even\n"
"_execalert_patch:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  d7,-(sp)\n"
"   jsr     _execalert_pre\n"
"   addq.l  #4,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   bne.s   11f\n"
"   move.l  _old_execalert,-(sp)\n"
"11: rts\n"
/* Examine(d1 lock, d2 fib): examine_pre != 0 -> DOSFALSE */
"   .even\n"
"_examine_patch:\n"
"   movem.l d1/a0-a1,-(sp)\n"
"   move.l  d1,-(sp)\n"
"   jsr     _examine_pre\n"
"   addq.l  #4,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d1/a0-a1\n"
"   bne.s   4f\n"
"   move.l  _old_examine,-(sp)\n"
"   rts\n"
"4: moveq   #0,d0\n"
"   rts\n"
/* OldOpenLibrary(a1 name) / OpenLibrary(a1 name, d0 version):
   openlib_pre != 0 -> 0, else the original and openlib_post(result,
   name) */
"   .even\n"
"_oldopenlib_patch:\n"
"   move.l  _old_oldopenlib,a0\n"
"   bra.s   5f\n"
"   .even\n"
"_openlib_patch:\n"
"   move.l  _old_openlib,a0\n"
"5: movem.l d0/a0-a1,-(sp)\n"
"   move.l  a1,-(sp)\n"
"   jsr     _openlib_pre\n"
"   addq.l  #4,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0/a0-a1\n"
"   bne.s   6f\n"
"   move.l  a1,-(sp)\n"
"   jsr     (a0)\n"                  /* the original */
"   move.l  (sp)+,a1\n"
"   move.l  d0,-(sp)\n"
"   move.l  a1,-(sp)\n"
"   move.l  d0,-(sp)\n"
"   jsr     _openlib_post\n"
"   addq.l  #8,sp\n"
"   move.l  (sp)+,d0\n"
"   rts\n"
"6: moveq   #0,d0\n"
"   rts\n"
/* CloseLibrary(a1 library): closelib_pre(library), the original */
"   .even\n"
"_closelib_patch:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  a1,-(sp)\n"
"   jsr     _closelib_pre\n"
"   addq.l  #4,sp\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   move.l  _old_closelib,-(sp)\n"
"   rts\n"
/* UnLock(d1 lock): unlock_pre(lock) != 0 -> not done, else the original */
"   .even\n"
"_unlock_patch:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  d1,-(sp)\n"
"   jsr     _unlock_pre\n"
"   addq.l  #4,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   bne.s   12f\n"
"   move.l  _old_unlock,-(sp)\n"
"12: rts\n"
/* FreeSignal(d0 number): freesignal_pre(number) != 0 -> not done, else
   the original */
"   .even\n"
"_freesignal_patch:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  d0,-(sp)\n"
"   jsr     _freesignal_pre\n"
"   addq.l  #4,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   bne.s   13f\n"
"   move.l  _old_freesignal,-(sp)\n"
"13: rts\n"
/* CloseDevice(a1 ioreq): closedevice_pre(ioreq) != 0 -> not done, else
   the original */
"   .even\n"
"_closedevice_patch:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  a1,-(sp)\n"
"   jsr     _closedevice_pre\n"
"   addq.l  #4,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   bne.s   14f\n"
"   move.l  _old_closedevice,-(sp)\n"
"14: rts\n"
/* OpenFromLock(d1 lock): the original, then openfromlock_post(result,
   lock) */
"   .even\n"
"_openfromlock_patch:\n"
"   move.l  d1,-(sp)\n"
"   move.l  _old_openfromlock,a0\n"
"   jsr     (a0)\n"
"   move.l  (sp)+,d1\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  d1,-(sp)\n"
"   move.l  d0,-(sp)\n"
"   jsr     _openfromlock_post\n"
"   addq.l  #8,sp\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   rts\n"
/* the input handler of keys=: a0 events -> d0 events */
"   .even\n"
"_keys_stub:\n"
"   move.l  a0,-(sp)\n"
"   jsr     _keys_handler\n"
"   addq.l  #4,sp\n"
"   rts\n"
/* CreateProc(d1 name, d2 pri, d3 seglist, d4 stack): createproc_pre(name)
   != 0 -> 0, else the original and createproc_post(result) */
"   .even\n"
"_createproc_patch:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  d1,-(sp)\n"
"   jsr     _createproc_pre\n"
"   addq.l  #4,sp\n"
"   tst.l   d0\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   bne.s   7f\n"
"   move.l  _old_createproc,a0\n"
"   jsr     (a0)\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   move.l  d0,-(sp)\n"
"   jsr     _createproc_post\n"
"   addq.l  #4,sp\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   rts\n"
"7: moveq   #0,d0\n"
"   rts\n"
/* CacheClearU() / CacheClearE(a0, d0, d1): cacheclear_pre(), the
   original */
"   .even\n"
"_cacheclearu_patch:\n"
"   move.l  _old_cacheclearu,-(sp)\n"
"   bra.s   8f\n"
"   .even\n"
"_cachecleare_patch:\n"
"   move.l  _old_cachecleare,-(sp)\n"
"8: tst.l   (sp)\n"                 /* SetFunction flushes the caches */
"   bne.s   9f\n"                   /* itself, before the old vector */
"   addq.l  #4,sp\n"                /* is stored: nothing to call */
"   rts\n"
"9: movem.l d0-d1/a0-a1,-(sp)\n"
"   jsr     _cacheclear_pre\n"
"   movem.l (sp)+,d0-d1/a0-a1\n"
"   rts\n"
);

static int ours(void) { return active && SysBase->ThisTask == me; }

/* ----------------------------------------------------- allocations */

#define SLOTS 16384                     /* power of 2 */
static struct { ULONG addr, size, flags, pad; } slot[SLOTS];   /* pad: the bytes behind */
static ULONG nalloc, tbl_full, nother;   /* nother: blocks another task freed */
static ULONG nwrong, wrong_alloc[16], wrong_free[16];   /* FreeMem of another size */
#define TOMB 1UL                        /* removed (odd: no allocation) */
#define PAD 64                          /* pad: the bytes behind (default) */
#define PADMAX 1048576                  /* pad=SIZE, guard=SIZE: the largest SIZE */
static ULONG pad_bytes = PAD;           /* pad, guard: the bytes behind an allocation */
#define SEGPAD 32768                    /* guardseg: the bytes behind a hunk of COMMAND */
static ULONG bad_free;                  /* pad: a FreeMem not done */
static ULONG npadw, padw_size[16];      /* pad: written behind */
#define GUARDS 8
static ULONG nguard, guard_size[GUARDS];  /* guard: sizes written behind */

/* guard: the pattern byte at address a (never 0) */
static UBYTE guard_byte(ULONG a) { return (UBYTE)((a * 2654435761UL) >> 24) | 1; }

/* guard: are the bytes behind the allocation intact; if not, record
   its size (once per size) */
static void guard_check(ULONG mem, ULONG size, ULONG pad)
{
    ULONG a, i;

    for (a = mem + size; a < mem + size + pad; a++)
        if (*(UBYTE *)a != guard_byte(a)) {
            for (i = 0; i < nguard && guard_size[i] != size; i++)
                ;
            if (i == nguard && nguard < GUARDS)
                guard_size[nguard++] = size;
            return;
        }
}

static ULONG hash(ULONG a) { return ((a >> 3) * 2654435761UL) >> 18 & (SLOTS - 1); }

void cf_alloc(void);

ULONG alloc_pre(ULONG size, ULONG flags)
{
    cf_alloc();
    if (!o_allocfail || in_seg || !ours() || size < af_min || size > af_max
        || (af_chip && !(flags & MEMF_CHIP)) || (af_flags_set && flags != af_flags)
        || (af_count && af_done >= af_count))
        return 0;
    if (af_seen < af_skip) {
        af_seen++;
        return 0;
    }
    af_done++;
    return 1;
}

/* the bytes behind an allocation: pad_bytes, SEGPAD for a hunk of COMMAND */
static ULONG padsize(void) { return in_seg ? SEGPAD : pad_bytes; }

/* the size AllocMem allocates (pad: pad_bytes or SEGPAD bytes more) */
ULONG alloc_size(ULONG size)
{
    return o_pad && ours() ? size + padsize() : size;
}

void alloc_post(ULONG mem, ULONG size, ULONG flags)
{
    ULONG h, i, tomb = SLOTS;

    if (o_fill && mem && !(flags & MEMF_CLEAR) && ours())
        memset((UBYTE *)mem, fill_byte, size);
    if ((!o_track && !o_pad && !o_freefill) || !mem || !ours())
        return;
    if (o_guard) {
        ULONG a;

        for (a = mem + size; a < mem + size + padsize(); a++)
            *(UBYTE *)a = guard_byte(a);
    } else if (o_pad)
        memset((UBYTE *)mem + size, 0, padsize());
    Forbid();                           /* another task's FreeMem reads the table too */
    for (h = hash(mem), i = 0; i < SLOTS && slot[h].addr; i++, h = (h + 1) & (SLOTS - 1)) {
        if (slot[h].addr == mem) {      /* stale: freed without our knowing */
            slot[h].size = size;
            slot[h].flags = flags;
            slot[h].pad = padsize();
            Permit();
            return;
        }
        if (slot[h].addr == TOMB && tomb == SLOTS)
            tomb = h;
    }
    if (tomb != SLOTS)
        h = tomb;
    if (i < SLOTS || tomb != SLOTS) {
        slot[h].addr = mem;
        slot[h].size = size;
        slot[h].flags = flags;
        slot[h].pad = padsize();
        nalloc++;
    } else
        tbl_full++;
    Permit();
}

/* the table part of free_pre (under Forbid); mine: the process frees */
static ULONG free_slot(ULONG mem, ULONG size, int mine)
{
    ULONG h, i;

    for (h = hash(mem), i = 0; i < SLOTS && slot[h].addr; i++, h = (h + 1) & (SLOTS - 1))
        if (slot[h].addr == mem) {
            if (slot[h].size != size && nwrong < 16) {
                wrong_alloc[nwrong] = slot[h].size;
                wrong_free[nwrong++] = size;
            }
            if (o_pad && !o_guard) {    /* guard: its pattern, checked below */
                const UBYTE *p = (const UBYTE *)mem + slot[h].size;

                for (i = 0; i < slot[h].pad && !p[i]; i++)
                    ;
                if (i < slot[h].pad && npadw < 16)
                    padw_size[npadw++] = slot[h].size;
            }
            if (o_guard)
                guard_check(mem, slot[h].size, slot[h].pad);
            if (o_freefill)
                memset((UBYTE *)mem, freefill_byte, size);
            slot[h].addr = TOMB;
            nalloc--;
            if (!mine)
                nother++;
            return o_pad ? size + slot[h].pad : size;
        }
    /* not the start of an allocation of the process: inside one or in
       its pad not done, else (memory from elsewhere) as it is */
    if (o_pad && mine)
        for (i = 0; i < SLOTS; i++)
            if (slot[i].addr > TOMB && mem > slot[i].addr && mem < slot[i].addr + slot[i].size + slot[i].pad) {
                bad_free = 1;
                return 0;
            }
    return size;
}

/* the size FreeMem frees (pad: with the bytes behind; 0: not done); a
   block of the process that another task frees (input.device frees the
   window data of a requester) leaves the table as well */
ULONG free_pre(ULONG mem, ULONG size)
{
    ULONG r;

    if ((!o_track && !o_pad && !o_freefill) || !mem || !active)
        return size;
    Forbid();
    r = free_slot(mem, size, ours());
    Permit();
    return r;
}

/* ---------------------------------------------------- dos.library */

#define NAMED 8
static ULONG rf_fh[NAMED], rf_reads[NAMED], ef_lock[NAMED], wf_fh[NAMED], wf_writes[NAMED];
/* readfail: the locks Lock gave for the name (for OpenFromLock);
   ownedunlock: the locks an OpenFromLock took over */
static ULONG rf_lock[NAMED], owned_lock[NAMED], ou_done;

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

/* does name end in suffix (case ignored) */
static int ends(const char *name, const char *suffix)
{
    ULONG n = strlen(name), k = strlen(suffix), i;

    if (!k || k > n)
        return 0;
    for (i = 0; i < k; i++)
        if (lower(name[n - k + i]) != lower(suffix[i]))
            return 0;
    return 1;
}

/* a new file handle: a counted one of the same value was closed - else
   the reads or writes on another file, which got the freed memory, would
   count as the old file's (how often depends on the system's allocator) */
static void fh_new(ULONG fh)
{
    int i;

    for (i = 0; i < NAMED; i++) {
        if (rf_fh[i] == fh)
            rf_fh[i] = 0;
        if (wf_fh[i] == fh)
            wf_fh[i] = 0;
    }
}

void named_post(ULONG result, const char *name, ULONG which)
{
    ULONG *list = which ? ef_lock : rf_fh;
    const char *want = which ? ef_name : rf_name;
    int i;

    /* a new lock: an owned one of the same value was freed by Close */
    if (which && result)
        for (i = 0; i < NAMED; i++)
            if (owned_lock[i] == result)
                owned_lock[i] = 0;
    if (!which && result)
        fh_new(result);
    if (which && result && name && rf_name[0] && ours() && ends(name, rf_name))
        for (i = 0; i < NAMED; i++)
            if (!rf_lock[i]) {
                rf_lock[i] = result;
                break;
            }
    if (!which && result && name && wf_name[0] && ours() && ends(name, wf_name))
        for (i = 0; i < NAMED; i++)
            if (!wf_fh[i]) {
                wf_fh[i] = result;
                wf_writes[i] = 0;
                break;
            }
    if (!result || !name || !*want || !ours() || !ends(name, want))
        return;
    if (!which && rf_skip) {
        rf_skip--;                      /* readfail +SKIP: not counted */
        return;
    }
    for (i = 0; i < NAMED; i++)
        if (!list[i]) {
            list[i] = result;
            if (!which)
                rf_reads[i] = 0;
            return;
        }
}

/* OpenFromLock: the file handle owns the lock now */
void openfromlock_post(ULONG fh, ULONG lock)
{
    int i;

    if (fh)
        fh_new(fh);
    if (!fh || !lock || !ours())
        return;
    if (o_ownedunlock)
        for (i = 0; i < NAMED; i++)
            if (!owned_lock[i]) {
                owned_lock[i] = lock;
                break;
            }
    for (i = 0; i < NAMED; i++)
        if (rf_lock[i] == lock) {
            rf_lock[i] = 0;
            if (rf_skip) {
                rf_skip--;              /* readfail +SKIP: not counted */
                return;
            }
            for (i = 0; i < NAMED; i++)
                if (!rf_fh[i]) {
                    rf_fh[i] = fh;
                    rf_reads[i] = 0;
                    break;
                }
            return;
        }
}

ULONG read_pre(ULONG fh)
{
    int i;

    if (race_task && SysBase->ThisTask == race_task) {
        race_in = 1;                    /* racehold: stay inside the stub */
        Delay(50);
        return 0;
    }
    if (!rf_name[0] || !ours() || !fh)
        return 0;
    for (i = 0; i < NAMED; i++)
        if (rf_fh[i] == fh) {
            if (++rf_reads[i] != rf_n)
                return 0;
            rf_fh[i] = 0;               /* once per open */
            rf_done++;
            return 1;
        }
    return 0;
}

ULONG write_pre(ULONG fh)
{
    int i;

    if (!wf_name[0] || !ours() || !fh)
        return 0;
    for (i = 0; i < NAMED; i++)
        if (wf_fh[i] == fh) {
            if (++wf_writes[i] != wf_n)
                return 0;
            wf_fh[i] = 0;               /* once per open */
            wf_done++;
            return 1;
        }
    return 0;
}

/* DisplayAlert: the text (behind the x position and y byte of each line:
   lines of 0-terminated text with a continuation byte) */
ULONG alert_pre(const UBYTE *s)
{
    CW_MSG(m);

    if (!o_alerts || !ours())
        return 0;
    alerts_done++;
    /* in the context of the task that raises the alert: no DOS call here
       (ctxwrite.h), the line is written by the writer process */
    if (cw_begin(m)) {
        cw_add(m, "inject: alert:");
        while (s) {
            s += 3;
            cw_add(m, " ");
            cw_add(m, (const char *)s);
            s += strlen((const char *)s) + 1;
            if (!*s)
                break;
            s++;
        }
        cw_add(m, "\n");
        cw_end(m);
    }
    return 1;
}

/* alertlog: the alerts of the process (exec raises them under Forbid,
   e.g. in ReleaseSemaphore: only recorded here, written at the end) */
#define MAXALERT 16
static ULONG al_num[MAXALERT], al_count;

ULONG execalert_pre(ULONG num)
{
    static char line[80];
    CW_MSG(m);

    /* SetSR(0, 0) reads SR: the S bit is set when an interrupt or a trap
       handler runs while the process is the current task */
    if (!o_alertlog || !ours() || (SetSR(0, 0) & 0x2000))
        return 0;
    if (al_count < MAXALERT)
        al_num[al_count] = num;
    al_count++;
    if (num & AT_DeadEnd) {
        sprintf(line, "inject: alert %08lx (dead end: COMMAND stopped)\n", num);
        if (cw_begin(m)) {              /* ctxwrite.h */
            cw_add(m, line);
            cw_end(m);
        }
        Wait(0);                        /* for ever */
    }
    return 1;
}

ULONG wbfront_pre(void)
{
    if (!o_wbfrontfail || !ours())
        return 0;
    wbf_done++;
    return 1;
}

/* OpenWindow/OpenWindowTagList: counted (not the call inside another of
   them); the N-th, COUNT in all, fails.  Every call that is passed on
   raises ow_depth until openwindow_post */
ULONG openwindow_pre(void)
{
    if (!o_openwindowfail || !ours())
        return 0;
    if (!ow_depth++) {
        ow_seen++;
        if (ow_seen >= ow_n && ow_seen < ow_n + ow_count) {
            ow_depth--;
            ow_done++;
            return 1;
        }
    }
    return 0;
}

void openwindow_post(void)
{
    if (o_openwindowfail && ours() && ow_depth)
        ow_depth--;
}

ULONG datestamp_pre(struct DateStamp *ds)
{
    if (!o_datestamp || !ours() || !ds)
        return 0;
    ds->ds_Days = (LONG)ds_days;
    ds->ds_Minute = 0;
    ds->ds_Tick = 0;
    ds_done++;
    return 1;
}

ULONG opendev_pre(const char *name, struct IORequest *io)
{
    if (!odf_name[0] || !ours() || !name || !ends(name, odf_name))
        return 0;
    odf_done++;
    io->io_Device = NULL;
    io->io_Error = IOERR_OPENFAIL;
    return 1;
}

/* freesignal: a FreeSignal on a signal the process has not allocated or
   on a system signal; closedevice: a CloseDevice without a device */
#define MAXFS 8
static int o_freesignal, o_closedevice;
static ULONG fs_done, fs_num[MAXFS], cd_done;

ULONG freesignal_pre(LONG num)
{
    if (!o_freesignal || !ours())
        return 0;
    if (num >= 16 && num <= 31 && (SysBase->ThisTask->tc_SigAlloc & (1UL << num)))
        return 0;
    if (fs_done < MAXFS)
        fs_num[fs_done] = (ULONG)num;
    fs_done++;
    return 1;
}

ULONG closedevice_pre(struct IORequest *io)
{
    if (!o_closedevice || !ours() || !io || io->io_Device)
        return 0;
    cd_done++;
    return 1;
}

ULONG examine_pre(ULONG lock)
{
    int i;

    if (!ef_name[0] || !ours() || !lock)
        return 0;
    for (i = 0; i < NAMED; i++)
        if (ef_lock[i] == lock) {
            ef_lock[i] = 0;             /* once per lock */
            ef_done++;
            return 1;
        }
    return 0;
}

/* ---------------------------------------------------- exec libraries */

#define MAXOC 4
static char oc_name[MAXOC][40];
static ULONG oc_base[MAXOC];
static LONG oc_count[MAXOC];
static int noc;
static ULONG ol_depth;                  /* OldOpenLibrary calls OpenLibrary */

ULONG openlib_pre(const char *name)
{
    if (!ours())
        return 0;
    if (!olf_name[0] || !name || !ends(name, olf_name)) {
        ol_depth++;
        return 0;
    }
    olf_done++;
    return 1;
}

/* cacheflush=NAME: the tasks that called CacheClearU/CacheClearE since
   their last AllocMem (any task while COMMAND runs; a task leaves the list
   with its next AllocMem - new memory, e.g. for code to be written - and
   when CreateProc makes a new process at its address) */
#define CF_TASKS 16
static struct Task *volatile cf_task[CF_TASKS];
static volatile int cf_next, cf_result;
static int o_cacheflush;
static char cf_name[40];
enum { CF_NOTCALLED, CF_FLUSHED, CF_NOTFLUSHED };

void cacheclear_pre(void)
{
    struct Task *t = SysBase->ThisTask;
    int i;

    if (!o_cacheflush || !active)
        return;
    for (i = 0; i < CF_TASKS; i++)
        if (cf_task[i] == t)
            return;
    cf_task[cf_next++ % CF_TASKS] = t;
}

void cf_alloc(void)
{
    struct Task *t = SysBase->ThisTask;
    int i;

    if (!o_cacheflush || !active)
        return;
    for (i = 0; i < CF_TASKS; i++)
        if (cf_task[i] == t)
            cf_task[i] = NULL;
}

void createproc_post(struct MsgPort *port)
{
    struct Task *t;
    int i;

    if (!o_cacheflush || !port)
        return;
    t = (struct Task *)((UBYTE *)port - offsetof(struct Process, pr_MsgPort));
    for (i = 0; i < CF_TASKS; i++)
        if (cf_task[i] == t)
            cf_task[i] = NULL;
}

ULONG createproc_pre(const char *name)
{
    if (o_cacheflush && active && name && strstr(name, cf_name)) {
        struct Task *t = SysBase->ThisTask;
        int i;

        cf_result = CF_NOTFLUSHED;
        for (i = 0; i < CF_TASKS; i++)
            if (cf_task[i] == t)
                cf_result = CF_FLUSHED;
    }
    if (!o_createprocfail || !ours())
        return 0;
    cpf_done++;
    return 1;
}

void openlib_post(ULONG base, const char *name)
{
    int i;

    if (!ours() || !ol_depth || --ol_depth || !base || !name)
        return;
    for (i = 0; i < noc; i++)
        if (ends(name, oc_name[i])) {
            oc_base[i] = base;
            oc_count[i]++;
        }
}

void closelib_pre(ULONG base)
{
    int i;

    if (!ours() || !base)
        return;
    for (i = 0; i < noc; i++)
        if (base == oc_base[i])
            oc_count[i]--;
}

/* ------------------------------------------------- current directory */

static int o_cd;
static char cd_path[108];
static BPTR cd_lock;                    /* COMMAND's current dir at its start */
static volatile int cd_unlocked;
static int cd_end_start;                /* still the current dir at the end */

/* != 0: not done (ownedunlock) */
ULONG unlock_pre(ULONG lock)
{
    int i;

    if (!ours() || !lock)
        return 0;
    if (cd_lock && lock == (ULONG)cd_lock)
        cd_unlocked = 1;
    if (o_ownedunlock)
        for (i = 0; i < NAMED; i++)
            if (owned_lock[i] == lock) {
                owned_lock[i] = 0;      /* once */
                ou_done++;
                return 1;
            }
    return 0;
}

#define MAXINUSE 4
static char libs_path[120];                     /* libs=PATH */
static const char *inuse[MAXINUSE];
static int ninuse;

/* --------------------------------------------- input: the driver */

#define MAXCLICK 8
static struct {
    char title[40], text[40], found[40];  /* found: the title of a "*" window */
    int result;
    int undo;                           /* undobuf: UB_... */
} click[MAXCLICK];
static int nclick, o_doslocked, o_undobuf;
enum { UB_NOTCHECKED, UB_KEPT, UB_CHANGED };

static struct Window *findwin(const char *title);

/* undobuf: the UndoBuffer pointers of the string gadgets of a window */
#define MAXSTR 8
static APTR undo_before[MAXSTR];

static int undobufs(const char *title, APTR *u)
{
    struct Window *w;
    struct Gadget *g;
    ULONG ib = LockIBase(0);
    int n = 0;

    w = findwin(title);
    if (w)
        for (g = w->FirstGadget; g && n < MAXSTR; g = g->NextGadget)
            if ((g->GadgetType & GTYP_GTYPEMASK) == GTYP_STRGADGET && g->SpecialInfo)
                u[n++] = ((struct StringInfo *)g->SpecialInfo)->UndoBuffer;
    UnlockIBase(ib);
    return w ? n : -1;
}
enum { CL_NOTSENT, CL_ANSWERED, CL_LATE, CL_NOANSWER, CL_NOGADGET, CL_NOWINDOW };
static const char *const cl_text[] = {
    "not sent", "answered", "answered after the DOS list was unlocked",
    "not answered", "no gadget", "no window"
};

#define MAXKEYS 8
static char k_title[40];
static UWORD k_code[MAXKEYS];
static ULONG k_secs[MAXKEYS];
static int nkeys;
static struct InputEvent k_ev[MAXKEYS];
static volatile ULONG k_clock = 1000;
static volatile int k_fire, k_sent;
enum { KS_NOTSENT, KS_SENT, KS_NOWINDOW };
static int k_result;

static volatile int cmd_done, drv_done;
static BPTR h_cis, h_cos;              /* handles: at the start */
static ULONG nn_old;                    /* nullnode: the long word at 0 */
static int h_kept;

/* the input handler (input.device's task) */
struct InputEvent *keys_handler(struct InputEvent *ev)
{
    struct InputEvent *e, *head = ev;
    int i;

    if (k_fire) {
        for (i = 0; i < nkeys; i++) {
            k_ev[i].ie_NextEvent = i + 1 < nkeys ? &k_ev[i + 1] : ev;
            k_ev[i].ie_Class = IECLASS_RAWKEY;
            k_ev[i].ie_Code = k_code[i];
            k_ev[i].ie_TimeStamp.tv_secs = k_clock + k_secs[i];
            k_ev[i].ie_TimeStamp.tv_micro = 0;
        }
        k_clock += k_secs[nkeys - 1];
        head = k_ev;
        k_fire = 0;
        k_sent = 1;
    }
    for (e = ev; e; e = e->ie_NextEvent) {
        e->ie_TimeStamp.tv_secs = k_clock;
        e->ie_TimeStamp.tv_micro = 0;
    }
    return head;
}

/* window title t = want; a '_' in want also matches a blank (the
   arguments cannot carry blanks: no quotes in the argument parsing) */
static int sametitle(const char *t, const char *want)
{
    for (; *t && *want; t++, want++)
        if (*t != *want && !(*want == '_' && *t == ' '))
            return 0;
    return *t == *want;
}

/* the gadget of the window with the text (IBase locked) */
static struct Gadget *findgadget(struct Window *w, const char *text)
{
    struct Gadget *g;

    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (g->GadgetText && g->GadgetText->IText
            && sametitle((const char *)g->GadgetText->IText, text))
            return g;
    return NULL;
}

/* the text of the gadget a title "*" window must have (set by the caller) */
static const char *star_text;

/* the window with that title (IBase locked); the title "*": any window
   (also one without a title) that has the gadget star_text */
static struct Window *findwin(const char *title)
{
    struct Screen *s;
    struct Window *w;

    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen)
        for (w = s->FirstWindow; w; w = w->NextWindow)
            if (title[0] == '*' && !title[1] ? star_text && findgadget(w, star_text)
                : w->Title && sametitle((const char *)w->Title, title))
                return w;
    return NULL;
}

/* wait up to 20 s (or the end of COMMAND) for the window: 0 = none */
static int waitwin(const char *title)
{
    int t;

    for (t = 0; t < 500 && !cmd_done; t++) {
        ULONG ib = LockIBase(0);
        struct Window *w = findwin(title);

        UnlockIBase(ib);
        if (w)
            return 1;
        Delay(2);
    }
    return 0;
}

/* GADGETUP on the gadget: CL_ANSWERED when sent (the reply is waited for
   by the caller), else CL_NOWINDOW / CL_NOGADGET */
static int sendclick(int n, struct IntuiMessage *m, struct MsgPort *reply)
{
    struct Window *w;
    struct Gadget *g = NULL;
    struct MsgPort *port = NULL;
    ULONG ib;

    Forbid();
    ib = LockIBase(0);
    star_text = click[n].text;
    w = findwin(click[n].title);
    if (w) {
        port = w->UserPort;
        g = findgadget(w, click[n].text);
        if (click[n].title[0] == '*' && !click[n].title[1])
            strncpy(click[n].found, w->Title ? (const char *)w->Title : "", sizeof click[n].found - 1);
    }
    UnlockIBase(ib);
    if (!w || !port || !g) {
        Permit();
        return w && port ? CL_NOGADGET : CL_NOWINDOW;
    }
    memset(m, 0, sizeof *m);
    m->ExecMessage.mn_Node.ln_Type = NT_MESSAGE;
    m->ExecMessage.mn_ReplyPort = reply;
    m->ExecMessage.mn_Length = sizeof *m;
    m->Class = IDCMP_GADGETUP;
    m->IAddress = g;
    m->IDCMPWindow = w;
    PutMsg(port, &m->ExecMessage);
    Permit();
    return CL_ANSWERED;
}

static void driver_clicks(void)
{
    static struct IntuiMessage m;
    struct MsgPort *reply = CreateMsgPort();
    int n, t, locked = 0;

    if (!reply)
        return;
    for (n = 0; n < nclick; n++) {
        star_text = click[n].text;
        if (!waitwin(click[n].title)) {
            click[n].result = CL_NOWINDOW;
            break;
        }
        Delay(n ? 10 : 25);
        if (o_undobuf) {
            static APTR now[MAXSTR];
            int nbufs = undobufs(click[n].title, now);

            if (n && nbufs >= 0)
                click[n - 1].undo = memcmp(now, undo_before, sizeof now) ? UB_CHANGED : UB_KEPT;
            memcpy(undo_before, now, sizeof now);
        }
        if (o_doslocked && n == 0) {
            LockDosList(LDF_ALL | LDF_WRITE);
            locked = 1;
        }
        click[n].result = sendclick(n, &m, reply);
        if (click[n].result != CL_ANSWERED)
            break;
        for (t = 0; !GetMsg(reply); t++) {
            if (locked && t == 50) {
                UnLockDosList(LDF_ALL | LDF_WRITE);
                locked = 0;
                click[n].result = CL_LATE;
            }
            if (cmd_done && t >= 100) {         /* COMMAND ended: none */
                click[n].result = CL_NOANSWER;
                break;
            }
            Delay(1);
        }
        if (click[n].result == CL_NOANSWER)
            break;
    }
    if (locked)
        UnLockDosList(LDF_ALL | LDF_WRITE);
    if (n == nclick || click[n].result != CL_NOANSWER)
        DeleteMsgPort(reply);           /* (else a reply may still come) */
}

static void driver_keys(void)
{
    int t;

    if (!waitwin(k_title)) {
        k_result = KS_NOWINDOW;
        return;
    }
    Delay(25);
    k_fire = 1;
    for (t = 0; t < 250 && !k_sent; t++)
        Delay(1);
    k_result = k_sent ? KS_SENT : KS_NOTSENT;
}

static void driver(void)
{
    if (nclick)
        driver_clicks();
    if (nkeys)
        driver_keys();
    Forbid();
    drv_done = 1;
}

/* ------------------------------------------------------------ main */

static int number(const char **s, ULONG *v)
{
    const char *p = *s;

    *v = 0;
    if (*p < '0' || *p > '9')
        return 0;
    while (*p >= '0' && *p <= '9')
        *v = *v * 10 + (ULONG)(*p++ - '0');
    *s = p;
    return 1;
}

/* 1 = an option, 0 = the command, -1 = a bad option */
static int option(const char *a)
{
    const char *s;

    if (!strcmp(a, "signals"))
        return o_signals = 1;
    if (!strcmp(a, "track"))
        return o_track = 1;
    if (!strcmp(a, "pad"))
        return o_pad = 1;
    if (!strcmp(a, "guard"))
        return o_pad = o_guard = 1;
    if (!strcmp(a, "guardseg"))
        return o_pad = o_guard = o_guardseg = 1;
    if (!strncmp(a, "pad=", 4) || !strncmp(a, "guard=", 6)) {
        int isguard = a[0] == 'g';

        s = a + (isguard ? 6 : 4);
        if (strlen(s) > 7 || !number(&s, &pad_bytes) || *s || !pad_bytes || pad_bytes > PADMAX)
            return -1;
        o_guard |= isguard;
        return o_pad = 1;
    }
    if (!strcmp(a, "racehold") || !strcmp(a, "racehold=nowait")) {
        o_racenowait = a[8] != 0;
        return o_racehold = 1;
    }
    if (!strcmp(a, "createprocfail"))
        return o_createprocfail = 1;
    if (!strncmp(a, "fill=", 5) || !strncmp(a, "freefill=", 9)) {
        int n, d, isfree = a[0] == 'f' && a[1] == 'r';
        UBYTE b = 0;

        for (n = 0, s = a + (isfree ? 9 : 5); n < 2; n++, s++) {
            d = *s >= '0' && *s <= '9' ? *s - '0'
                : lower(*s) >= 'a' && lower(*s) <= 'f' ? lower(*s) - 'a' + 10 : -1;
            if (d < 0)
                return -1;
            b = (UBYTE)(b * 16 + d);
        }
        if (*s)
            return -1;
        if (isfree) {
            freefill_byte = b;
            return o_freefill = 1;
        }
        fill_byte = b;
        return o_fill = 1;
    }
    if (!strncmp(a, "allocfail=", 10)) {
        s = a + 10;
        if (!number(&s, &af_min) || *s++ != '-' || !number(&s, &af_max) || af_min > af_max)
            return -1;
        if (!strncmp(s, "/chip", 5)) {
            af_chip = 1;
            s += 5;
        } else if (!strncmp(s, "/f=", 3)) {
            int d, n = 0;

            for (s += 3, af_flags = 0; (d = *s >= '0' && *s <= '9' ? *s - '0'
                                          : *s >= 'a' && *s <= 'f' ? *s - 'a' + 10
                                          : *s >= 'A' && *s <= 'F' ? *s - 'A' + 10 : -1) >= 0
                                       && n < 8; s++, n++)
                af_flags = af_flags * 16 + (ULONG)d;
            if (!n)
                return -1;
            af_flags_set = 1;
        }
        if (*s == '/' && (s++, !number(&s, &af_count) || !af_count))
            return -1;
        if (*s == '+' && (s++, !number(&s, &af_skip)))
            return -1;
        return *s ? -1 : (o_allocfail = 1);
    }
    if (!strncmp(a, "readfail=", 9)) {
        const char *slash = strrchr(a, '/');

        if (!slash || slash == a + 9 || (ULONG)(slash - a - 9) >= sizeof rf_name)
            return -1;
        s = slash + 1;
        if (!number(&s, &rf_n) || !rf_n)
            return -1;
        if (*s == '+' && (s++, !number(&s, &rf_skip)))
            return -1;
        if (*s)
            return -1;
        memcpy(rf_name, a + 9, (ULONG)(slash - a - 9));
        return 1;
    }
    if (!strncmp(a, "writefail=", 10)) {
        const char *slash = strrchr(a, '/');

        if (!slash || slash == a + 10 || (ULONG)(slash - a - 10) >= sizeof wf_name)
            return -1;
        s = slash + 1;
        if (!number(&s, &wf_n) || *s || !wf_n)
            return -1;
        memcpy(wf_name, a + 10, (ULONG)(slash - a - 10));
        return 1;
    }
    if (!strcmp(a, "alerts"))
        return o_alerts = 1;
    if (!strcmp(a, "alertlog"))
        return o_alertlog = 1;
    if (!strcmp(a, "ctxwrite"))
        return o_ctxwrite = 1;
    if (!strcmp(a, "ownedunlock"))
        return o_ownedunlock = 1;
    if (!strcmp(a, "wbfrontfail"))
        return o_wbfrontfail = 1;
    if (!strncmp(a, "openwindowfail=", 15)) {
        s = a + 15;
        if (!number(&s, &ow_n) || !ow_n)
            return -1;
        if (*s == '/' && (s++, !number(&s, &ow_count) || !ow_count))
            return -1;
        return *s ? -1 : (o_openwindowfail = 1);
    }
    if (!strncmp(a, "datestamp=", 10)) {
        static const unsigned char mdays[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
        ULONG y, m, d, md, i;

        s = a + 10;
        if (!number(&s, &y) || s - a != 14 || *s++ != '-' || !number(&s, &m) || s - a != 17
            || *s++ != '-' || !number(&s, &d) || s - a != 20 || *s || y < 1978 || m < 1 || m > 12)
            return -1;
        md = mdays[m - 1] + (m == 2 && !(y % 4) && ((y % 100) || !(y % 400)));
        if (d < 1 || d > md)
            return -1;
        /* days since 1978-01-01: the years before, the months before, the day */
        for (ds_days = 0, i = 1978; i < y; i++)
            ds_days += 365 + (!(i % 4) && ((i % 100) || !(i % 400)));
        for (i = 1; i < m; i++)
            ds_days += mdays[i - 1] + (i == 2 && !(y % 4) && ((y % 100) || !(y % 400)));
        ds_days += d - 1;
        return o_datestamp = 1;
    }
    if (!strncmp(a, "nullnode=", 9)) {
        const char *slash = strchr(a + 9, '/');

        s = a + 9;
        if (!slash || slash == s || !slash[1] || strlen(slash + 1) >= sizeof nn_name)
            return -1;
        for (nn_num = 0; s < slash; s++) {
            int d = *s >= '0' && *s <= '9' ? *s - '0' : *s >= 'a' && *s <= 'f' ? *s - 'a' + 10
                    : *s >= 'A' && *s <= 'F' ? *s - 'A' + 10 : -1;

            if (d < 0 || nn_num > 0xfff)
                return -1;
            nn_num = nn_num * 16 + d;
        }
        strcpy(nn_name, slash + 1);
        return 1;
    }
    if (!strcmp(a, "doslist"))
        return o_doslist = 1;
    if (!strcmp(a, "handles"))
        return o_handles = 1;
    if (!strncmp(a, "opendevfail=", 12)) {
        if (!a[12] || strlen(a + 12) >= sizeof odf_name)
            return -1;
        strcpy(odf_name, a + 12);
        return 1;
    }
    if (!strncmp(a, "examinefail=", 12)) {
        if (!a[12] || strlen(a + 12) >= sizeof ef_name)
            return -1;
        strcpy(ef_name, a + 12);
        return 1;
    }
    if (!strncmp(a, "openlibfail=", 12)) {
        if (!a[12] || strlen(a + 12) >= sizeof olf_name)
            return -1;
        strcpy(olf_name, a + 12);
        return 1;
    }
    if (!strncmp(a, "opencount=", 10)) {
        if (!a[10] || strlen(a + 10) >= sizeof oc_name[0] || noc >= MAXOC)
            return -1;
        strcpy(oc_name[noc++], a + 10);
        return 1;
    }
    if (!strcmp(a, "freesignal"))
        return o_freesignal = 1;
    if (!strcmp(a, "closedevice"))
        return o_closedevice = 1;
    if (!strcmp(a, "cd"))
        return o_cd = 1;
    if (!strncmp(a, "cd=", 3)) {
        if (!a[3] || strlen(a + 3) >= sizeof cd_path)
            return -1;
        strcpy(cd_path, a + 3);
        return o_cd = 1;
    }
    if (!strncmp(a, "libs=", 5)) {
        if (!a[5] || strlen(a + 5) >= sizeof libs_path)
            return -1;
        strcpy(libs_path, a + 5);
        return 1;
    }
    if (!strncmp(a, "inuse=", 6)) {
        if (!a[6] || strlen(a + 6) > 100 || ninuse >= MAXINUSE)
            return -1;
        inuse[ninuse++] = a + 6;
        return 1;
    }
    if (!strcmp(a, "doslocked"))
        return o_doslocked = 1;
    if (!strcmp(a, "undobuf"))
        return o_undobuf = 1;
    if (!strncmp(a, "cacheflush=", 11)) {
        if (!a[11] || strlen(a + 11) >= sizeof cf_name)
            return -1;
        strcpy(cf_name, a + 11);
        return o_cacheflush = 1;
    }
    if (!strncmp(a, "click=", 6)) {
        const char *slash = strchr(a + 6, '/');

        if (!slash || slash == a + 6 || !slash[1] || nclick >= MAXCLICK
            || (ULONG)(slash - a - 6) >= sizeof click[0].title
            || strlen(slash + 1) >= sizeof click[0].text)
            return -1;
        memcpy(click[nclick].title, a + 6, (ULONG)(slash - a - 6));
        strcpy(click[nclick++].text, slash + 1);
        return 1;
    }
    if (!strncmp(a, "keys=", 5)) {
        const char *slash = strchr(a + 5, '/');

        if (nkeys || !slash || slash == a + 5 || (ULONG)(slash - a - 5) >= sizeof k_title)
            return -1;
        memcpy(k_title, a + 5, (ULONG)(slash - a - 5));
        s = slash;
        do {
            ULONG code = 0;
            int digits = 0;

            for (s++; ; s++, digits++)
                if (*s >= '0' && *s <= '9')
                    code = code * 16 + (ULONG)(*s - '0');
                else if (lower(*s) >= 'a' && lower(*s) <= 'f')
                    code = code * 16 + (ULONG)(lower(*s) - 'a' + 10);
                else
                    break;
            if (!digits || code > 0xffff || *s++ != '@' || nkeys >= MAXKEYS
                || !number(&s, &k_secs[nkeys]))
                return -1;
            k_code[nkeys++] = (UWORD)code;
        } while (*s == ',');
        return *s ? -1 : 1;
    }
    return 0;
}

/* The patches run from a block of memory that is never freed (patchblock.h,
   PB_THRU): the block counts the calls inside the stubs of this program,
   the removal restores the vectors and then waits until no task is inside
   any more (a task of another process may be inside AllocMem, FreeMem or
   OpenLibrary, which are patched system-wide, when COMMAND ends and the
   program's code is freed).  After the removal the block passes every call
   on to the old function without touching the program. */
#define MAXPB 24
static struct pbhead *pb_blk[MAXPB];
static struct Library *pb_lib[MAXPB];
static WORD pb_lvo[MAXPB];
static int pb_n;
static int pb_failed;

/* patch vector lvo of lib with stub; the old function (0 if there is no
   memory for the block: that patch is then missing, reported at the end) */
static APTR pset(struct Library *lib, WORD lvo, APTR stub)
{
    struct pbhead *b;

    if (pb_n >= MAXPB || !(b = PB_INSTALL(lib, lvo, thru, 16, stub))) {
        pb_failed = 1;
        return NULL;
    }
    pb_blk[pb_n] = b;
    pb_lib[pb_n] = lib;
    pb_lvo[pb_n++] = lvo;
    return b->old;
}

/* remove all patches (newest first) and wait for the calls inside: up to
   10 s; wait = 0 only for the self test racehold=nowait.  Returns the
   number of calls still inside. */
static LONG punset(int wait)
{
    LONG left;
    int i, n;

    Forbid();
    for (i = pb_n - 1; i >= 0; i--)
        PB_REMOVE(pb_blk[i], pb_lib[i], pb_lvo[i], thru, 0);
    CacheClearU();
    Permit();
    for (n = 0;; n++) {
        for (left = 0, i = 0; i < pb_n; i++)
            left += pb_blk[i]->count;
        if (!left || !wait || n >= 500)
            break;
        Delay(1);
    }
    pb_n = 0;
    return left;
}

static void patch(int on)
{
    struct Library *dos = (struct Library *)DOSBase, *ex = (struct Library *)SysBase;

    if (!on)
        return;
    Forbid();
    old_allocmem = pset(ex, LVO_ALLOCMEM, (APTR)allocmem_patch);
    old_freemem = pset(ex, LVO_FREEMEM, (APTR)freemem_patch);
    old_open = pset(dos, LVO_OPEN, (APTR)open_patch);
    old_read = pset(dos, LVO_READ, (APTR)read_patch);
    old_lock = pset(dos, LVO_LOCK, (APTR)lock_patch);
    old_examine = pset(dos, LVO_EXAMINE, (APTR)examine_patch);
    old_oldopenlib = pset(ex, LVO_OLDOPENLIBRARY, (APTR)oldopenlib_patch);
    old_openlib = pset(ex, LVO_OPENLIBRARY, (APTR)openlib_patch);
    old_createproc = pset(dos, LVO_CREATEPROC, (APTR)createproc_patch);
    old_closelib = pset(ex, LVO_CLOSELIBRARY, (APTR)closelib_patch);
    old_unlock = pset(dos, LVO_UNLOCK, (APTR)unlock_patch);
    old_cacheclearu = pset(ex, LVO_CACHECLEARU, (APTR)cacheclearu_patch);
    old_cachecleare = pset(ex, LVO_CACHECLEARE, (APTR)cachecleare_patch);
    old_write = pset(dos, LVO_WRITE, (APTR)write_patch);
    old_opendev = pset(ex, LVO_OPENDEVICE, (APTR)opendev_patch);
    old_openfromlock = pset(dos, LVO_OPENFROMLOCK, (APTR)openfromlock_patch);
    if (o_freesignal)
        old_freesignal = pset(ex, LVO_FREESIGNAL, (APTR)freesignal_patch);
    if (o_closedevice)
        old_closedevice = pset(ex, LVO_CLOSEDEVICE, (APTR)closedevice_patch);
    if (o_alerts)
        old_alert = pset((struct Library *)IntuitionBase, LVO_DISPLAYALERT, (APTR)alert_patch);
    if (o_alertlog)
        old_execalert = pset(ex, LVO_ALERT, (APTR)execalert_patch);
    if (o_wbfrontfail)
        old_wbfront = pset((struct Library *)IntuitionBase, LVO_WBENCHTOFRONT,
                           (APTR)wbfront_patch);
    if (o_openwindowfail) {
        old_openwindow = pset((struct Library *)IntuitionBase, LVO_OPENWINDOW,
                              (APTR)openwindow_patch);
        if (IntuitionBase->LibNode.lib_Version >= 36)
            old_openwindowtl = pset((struct Library *)IntuitionBase, LVO_OPENWINDOWTAGLIST,
                                    (APTR)openwindowtl_patch);
    }
    if (o_datestamp)
        old_datestamp = pset(dos, LVO_DATESTAMP, (APTR)datestamp_patch);
    CacheClearU();
    Permit();
}

/* guardseg: only AllocMem and FreeMem patched and recorded, around
   COMMAND's LoadSeg and UnLoadSeg (no fault is injected there) */
static void patchmem(int on)
{
    struct Library *ex = (struct Library *)SysBase;

    if (!on) {
        in_seg = active = 0;
        punset(1);
        return;
    }
    Forbid();
    old_allocmem = pset(ex, LVO_ALLOCMEM, (APTR)allocmem_patch);
    old_freemem = pset(ex, LVO_FREEMEM, (APTR)freemem_patch);
    in_seg = active = on;
    CacheClearU();
    Permit();
}

/* doslist: can the DOS list be locked for writing after COMMAND?  If not,
   the read locks COMMAND left are released (each UnLockDosList also
   Permits; LockDosList Forbids too: the nest count ends at -1, not
   forbidden, as inject runs), so the session goes on */
#define LDF_DOSLIST (LDF_DEVICES | LDF_VOLUMES | LDF_ASSIGNS)

static int doslist_free(void)
{
    struct DosList *dl = AttemptLockDosList(LDF_DOSLIST | LDF_WRITE);

    /* before V40 a failed attempt could return 1 instead of NULL */
    if ((ULONG)dl <= 1)
        return 0;
    UnLockDosList(LDF_DOSLIST | LDF_WRITE);
    return 1;
}

static void report_doslist(void)
{
    static char line[100];
    int n = 0;

    if (doslist_free()) {
        put("inject: doslist: free\n");
        return;
    }
    while (n < 8 && !doslist_free()) {
        UnLockDosList(LDF_DOSLIST | LDF_READ);
        n++;
    }
    while (SysBase->TDNestCnt < -1)
        Forbid();
    while (SysBase->TDNestCnt > -1)
        Permit();
    sprintf(line, "inject: doslist: locked (%d read locks released)\n", n);
    put(line);
}

/* what is left with track, sorted by size and flags */
static void report_track(void)
{
    static ULONG sz[64], fl[64];
    static char line[100];
    ULONG bytes = 0, n = 0, i, j, t;

    for (i = 0; i < SLOTS; i++)
        if (slot[i].addr > TOMB) {
            bytes += slot[i].size;
            if (n < 64) {
                sz[n] = slot[i].size;
                fl[n++] = slot[i].flags;
            }
        }
    for (i = 1; i < n; i++)
        for (j = i; j > 0 && (sz[j - 1] > sz[j] || (sz[j - 1] == sz[j] && fl[j - 1] > fl[j])); j--) {
            t = sz[j], sz[j] = sz[j - 1], sz[j - 1] = t;
            t = fl[j], fl[j] = fl[j - 1], fl[j - 1] = t;
        }
    sprintf(line, "inject: track: %lu allocations left, %lu bytes%s\n", nalloc, bytes,
            tbl_full ? " (table full: more not recorded)" : "");
    put(line);
    for (i = 0; i < n; i++) {
        sprintf(line, "inject:   %lu bytes, flags $%lx\n", sz[i], fl[i]);
        put(line);
    }
    if (nother) {
        sprintf(line, "inject: track: %lu allocations freed by another task\n", nother);
        put(line);
    }
    for (i = 0; i < nwrong; i++) {
        sprintf(line, "inject: track: FreeMem of %lu bytes for an allocation of %lu bytes\n",
                wrong_free[i], wrong_alloc[i]);
        put(line);
    }
}

/* racehold: a helper process (priority 1: it runs at once) calls Read and
   is held inside the patch (read_pre) while COMMAND's patches are removed */
static void race_helper(void)
{
    BPTR f;
    UBYTE c;

    race_task = FindTask(NULL);         /* before its first call of a patch */
    f = Open("NIL:", MODE_OLDFILE);
    if (f) {
        Read(f, &c, 1);
        Close(f);
    }
    race_done = 1;
}

static const char usage[] =
    "usage: inject [OPTION...] COMMAND [ARGS]\n"
    "  run COMMAND in this process with faults injected (bug-orig tests)\n"
    "  options: signals allocfail=MIN-MAX[/chip|/f=FLAGS][/COUNT][+SKIP] readfail=NAME/N[+SKIP]\n"
    "    writefail=NAME/N alerts alertlog ctxwrite wbfrontfail openwindowfail=N[/COUNT] examinefail=NAME ownedunlock\n"
    "    openlibfail=NAME opendevfail=NAME createprocfail handles nullnode=NUM/NAME\n"
    "    track pad[=SIZE] guard[=SIZE] guardseg fill=XX freefill=XX datestamp=YYYY-MM-DD\n"
    "    opencount=NAME cd[=PATH] libs=PATH inuse=PATH click=TITLE/TEXT doslocked\n"
    "    undobuf cacheflush=NAME freesignal closedevice doslist racehold[=nowait]\n"
    "    keys=TITLE/CODE@SECS[,CODE@SECS]...  (described in inject.c)\n";

int main(int argc, char **argv)
{
    static char args[512], line[200];
    static struct Interrupt kint;
    struct CommandLineInterface *cli = Cli();
    ULONG stack = cli ? cli->cli_DefaultStack * 4 : 4096, sigs = 0;
    struct MsgPort *iport = NULL;
    struct IOStdReq *io = NULL;
    BPTR seg, old_cd = 0;
    LONG rc, left = 0;
    struct Process *racep = NULL;
    int i, k, r = 0;

    if (argc == 2 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))) {
        Write(Output(), (APTR)usage, sizeof usage - 1);
        return 0;
    }
    out = Output();
    me = FindTask(NULL);
    for (i = 1; i < argc && (r = option(argv[i])) != 0; i++)
        if (r < 0) {
            put("inject: bad option ");
            put(argv[i]);
            put("\n");
            return 20;
        }
    if (i >= argc) {
        put("usage: inject [signals] [allocfail=MIN-MAX[/chip|/f=FLAGS][/COUNT][+SKIP]]\n"
            "              [readfail=NAME/N[+SKIP]] [writefail=NAME/N] [alerts] [alertlog] [ctxwrite]\n"
            "              [wbfrontfail] [openwindowfail=N[/COUNT]] [handles] [nullnode=NUM/NAME]\n"
            "              [examinefail=NAME] [ownedunlock] [openlibfail=NAME] [opendevfail=NAME]\n"
            "              [createprocfail] [track] [pad[=SIZE]] [guard[=SIZE]] [guardseg] [fill=XX]\n"
            "              [freefill=XX]\n"
            "              [datestamp=YYYY-MM-DD]\n"
            "              [opencount=NAME]... [cd[=PATH]] [libs=PATH] [inuse=PATH]...\n"
            "              [freesignal] [closedevice] [doslist] [racehold[=nowait]]\n"
            "              [click=TITLE/TEXT]... [doslocked] [undobuf] [cacheflush=NAME]\n"
            "              [keys=TITLE/CODE@SECS[,CODE@SECS]...] COMMAND [ARGS]\n");
        return 20;
    }
    for (k = i + 1; k < argc; k++) {
        if (strlen(args) + strlen(argv[k]) + 3 >= sizeof args)
            return 20;
        if (k > i + 1)
            strcat(args, " ");
        strcat(args, argv[k]);
    }
    strcat(args, "\n");
    if (o_guardseg)
        patchmem(1);
    seg = LoadSeg(argv[i]);
    if (o_guardseg)
        patchmem(0);
    if (!seg) {
        put("inject: cannot load ");
        put(argv[i]);
        put("\n");
        return 20;
    }
    if (nclick || nkeys || o_alerts || o_wbfrontfail || o_openwindowfail) {
        IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 36);
        if (!IntuitionBase)
            return 20;
    }
    if (nkeys) {
        if (!(iport = CreateMsgPort())
            || !(io = (struct IOStdReq *)CreateIORequest(iport, sizeof *io))
            || OpenDevice("input.device", 0, (struct IORequest *)io, 0)) {
            put("inject: cannot open input.device\n");
            return 20;
        }
        kint.is_Node.ln_Type = NT_INTERRUPT;
        kint.is_Node.ln_Pri = 100;
        kint.is_Node.ln_Name = "inject";
        kint.is_Code = keys_stub;
        io->io_Command = IND_ADDHANDLER;
        io->io_Data = &kint;
        DoIO((struct IORequest *)io);
    }
    if ((nclick || nkeys)
        && !CreateNewProcTags(NP_Entry, (ULONG)driver, NP_Name, (ULONG)"inject driver",
                              NP_StackSize, 4096, NP_CurrentDir, 0,
                              NP_Input, 0, NP_CloseInput, FALSE,
                              NP_Output, 0, NP_CloseOutput, FALSE, TAG_DONE)) {
        put("inject: cannot start the driver\n");
        return 20;
    }
    /* ctxwrite: the alert handlers write through the writer process
       (ctxwrite.h); else the task that raises the alert writes */
    if ((o_alerts || o_alertlog) && !cw_start(out, o_ctxwrite)) {
        put("inject: cannot start the writer\n");
        return 20;
    }
    if (o_cd) {
        cd_lock = cd_path[0] ? Lock(cd_path, SHARED_LOCK)
            : DupLock(((struct Process *)me)->pr_CurrentDir);
        if (!cd_lock) {
            put("inject: cannot lock the current directory for COMMAND\n");
            return 20;
        }
        old_cd = CurrentDir(cd_lock);
    }
    if (libs_path[0]) {
        BPTR l = Lock(libs_path, SHARED_LOCK);

        if (!l || !AssignAdd("LIBS", l)) {
            if (l)
                UnLock(l);
            put("inject: cannot add the directory to LIBS:\n");
            return 20;
        }
    }
    if (o_signals)
        for (;;) {
            BYTE s = AllocSignal(-1);

            if (s < 0)
                break;
            sigs |= 1UL << s;
        }
    {
        struct Process *pr = (struct Process *)me;

        h_cis = pr->pr_CIS;
        h_cos = pr->pr_COS;
    }
    if (nn_name[0]) {
        /* the node: next (long), number (word), name; address 0 points to it */
        static UBYTE node[48] __attribute__((aligned(4)));

        memset(node, 0, sizeof node);
        node[4] = (UBYTE)(nn_num >> 8);
        node[5] = (UBYTE)nn_num;
        strcpy((char *)node + 6, nn_name);
        __asm__ volatile("move.l 0.w,%0" : "=d"(nn_old));
        __asm__ volatile("move.l %0,0.w" : : "d"((ULONG)node) : "memory");
    }
    patch(1);
    active = 1;
    rc = RunCommand(seg, stack, args, strlen(args));
    active = 0;
    if (o_racehold) {
        racep = CreateNewProcTags(NP_Entry, (ULONG)race_helper, NP_Name,
                                  (ULONG)"inject race helper", NP_Priority, 1,
                                  NP_StackSize, 4096, TAG_DONE);
        for (k = 0; racep && !race_in && k < 100; k++)
            Delay(1);
    }
    left = punset(!o_racenowait);
    if (left && !o_racehold) {
        sprintf(line, "inject: %ld calls still inside a patch after 10 s\n", (long)left);
        put(line);
    }
    if (nn_name[0])
        __asm__ volatile("move.l %0,0.w" : : "d"(nn_old) : "memory");
    {
        struct Process *pr = (struct Process *)me;

        h_kept = pr->pr_CIS == h_cis && pr->pr_COS == h_cos;
    }
    cmd_done = 1;
    for (k = 0; k < 32; k++)
        if (sigs & (1UL << k))
            FreeSignal(k);
    if (o_guardseg)
        patchmem(1);
    UnLoadSeg(seg);
    if (o_guardseg)
        patchmem(0);
    if (nclick || nkeys)
        while (!drv_done)
            Delay(2);
    if (nkeys) {
        io->io_Command = IND_REMHANDLER;
        io->io_Data = &kint;
        DoIO((struct IORequest *)io);
        CloseDevice((struct IORequest *)io);
        DeleteIORequest((struct IORequest *)io);
        DeleteMsgPort(iport);
    }
    if (libs_path[0]) {
        BPTR l = Lock(libs_path, SHARED_LOCK);

        if (l) {
            RemAssignList("LIBS", l);
            UnLock(l);
        }
    }
    if (o_cd) {
        BPTR now = CurrentDir(old_cd);

        cd_end_start = now == cd_lock && !cd_unlocked;
        if (!cd_unlocked)
            UnLock(cd_lock);
    }
    if (o_allocfail) {
        sprintf(line, "inject: allocfail: %lu allocations failed\n", af_done);
        put(line);
    }
    if (rf_name[0]) {
        sprintf(line, "inject: readfail: %lu reads failed\n", rf_done);
        put(line);
    }
    if (wf_name[0]) {
        sprintf(line, "inject: writefail: %lu writes failed\n", wf_done);
        put(line);
    }
    if (o_ownedunlock) {
        sprintf(line, "inject: ownedunlock: %lu UnLocks of a lock a file owns\n", ou_done);
        put(line);
    }
    if (o_alerts) {
        sprintf(line, "inject: alerts: %lu alerts answered\n", alerts_done);
        put(line);
    }
    if (o_alertlog) {
        sprintf(line, "inject: alertlog: %lu alerts\n", al_count);
        put(line);
        for (k = 0; k < (int)al_count && k < MAXALERT; k++) {
            sprintf(line, "inject: alert %08lx\n", al_num[k]);
            put(line);
        }
    }
    if (o_wbfrontfail) {
        sprintf(line, "inject: wbfrontfail: %lu calls failed\n", wbf_done);
        put(line);
    }
    if (o_openwindowfail) {
        sprintf(line, "inject: openwindowfail: %lu windows asked for, %lu failed\n", ow_seen,
                ow_done);
        put(line);
    }
    if (o_datestamp) {
        sprintf(line, "inject: datestamp: %lu calls answered\n", ds_done);
        put(line);
    }
    if (ef_name[0]) {
        sprintf(line, "inject: examinefail: %lu examines failed\n", ef_done);
        put(line);
    }
    if (olf_name[0]) {
        sprintf(line, "inject: openlibfail: %lu opens failed\n", olf_done);
        put(line);
    }
    if (odf_name[0]) {
        sprintf(line, "inject: opendevfail: %lu opens failed\n", odf_done);
        put(line);
    }
    if (o_createprocfail) {
        sprintf(line, "inject: createprocfail: %lu processes not created\n", cpf_done);
        put(line);
    }
    cw_stop();
    if (cw_skipped) {
        sprintf(line, "inject: %lu alerts not recorded (a task already inside one)\n",
                (unsigned long)cw_skipped);
        put(line);
    }
    sprintf(line, "inject: rc=%ld\n", rc);
    put(line);
    if (o_racehold) {
        for (k = 0; racep && !race_done && k < 500; k++)
            Delay(1);
        put(race_in ? "inject: racehold: a task was inside a patch\n"
            : "inject: racehold: no task inside a patch\n");
        sprintf(line, "inject: racehold: %ld calls inside after the removal\n", (long)left);
        put(line);
        put(race_done ? "inject: racehold: the task returned\n"
            : "inject: racehold: the task did not return\n");
    }
    if (pb_failed)
        put("inject: no memory for a patch\n");
    if (o_handles)
        put(h_kept ? "inject: handles: kept\n" : "inject: handles: changed\n");
    if (o_track)
        report_track();
    if (bad_free)
        put("inject: pad: FreeMem inside an allocation (not done)\n");
    for (k = 0; k < (int)npadw; k++) {
        sprintf(line, "inject: pad: written behind an allocation of %lu bytes\n", padw_size[k]);
        put(line);
    }
    if (o_guard) {
        ULONG g, j, t;

        for (g = 0; g < SLOTS; g++)
            if (slot[g].addr > TOMB)
                guard_check(slot[g].addr, slot[g].size, slot[g].pad);
        for (g = 1; g < nguard; g++)
            for (j = g; j > 0 && guard_size[j - 1] > guard_size[j]; j--)
                t = guard_size[j], guard_size[j] = guard_size[j - 1], guard_size[j - 1] = t;
        for (g = 0; g < nguard; g++) {
            sprintf(line, "inject: guard: written behind an allocation of %lu bytes\n",
                    guard_size[g]);
            put(line);
        }
    }
    for (k = 0; k < noc; k++) {
        sprintf(line, "inject: opencount: %s %+ld\n", oc_name[k], (long)oc_count[k]);
        put(line);
    }
    if (o_freesignal) {
        sprintf(line, "inject: freesignal: %lu calls on a signal not allocated\n", fs_done);
        put(line);
        for (k = 0; k < (int)fs_done && k < MAXFS; k++) {
            sprintf(line, "inject: freesignal %lu\n", fs_num[k]);
            put(line);
        }
    }
    if (o_closedevice) {
        sprintf(line, "inject: closedevice: %lu calls on a request without a device\n",
                cd_done);
        put(line);
    }
    if (o_cd) {
        put(cd_end_start ? "inject: current dir at end: start\n"
            : "inject: current dir at end: other\n");
        if (cd_unlocked)
            put("inject: current dir: the start lock was unlocked\n");
    }
    for (k = 0; k < ninuse; k++) {
        BPTR l = Lock(inuse[k], EXCLUSIVE_LOCK);

        if (l) {
            UnLock(l);
            sprintf(line, "inject: not in use: %.100s\n", inuse[k]);
        } else
            sprintf(line, IoErr() == ERROR_OBJECT_IN_USE ? "inject: in use: %.100s\n"
                    : "inject: missing: %.100s\n", inuse[k]);
        put(line);
    }
    if (o_doslist)
        report_doslist();
    for (k = 0; k < nclick; k++) {
        sprintf(line, "inject: click %.39s/%.39s: %s\n", click[k].title, click[k].text,
                cl_text[click[k].result]);
        put(line);
        if (click[k].found[0] || (click[k].title[0] == '*' && !click[k].title[1]
                                  && click[k].result == CL_ANSWERED)) {
            sprintf(line, "inject: click window: \"%.39s\"\n", click[k].found);
            put(line);
        }
        if (click[k].undo != UB_NOTCHECKED) {
            sprintf(line, "inject: click %.39s/%.39s: UndoBuffer of the string gadgets %s\n",
                    click[k].title, click[k].text,
                    click[k].undo == UB_KEPT ? "kept" : "changed");
            put(line);
        }
    }
    if (o_cacheflush) {
        static const char *const cf_text[] = {
            "not called", "caches flushed before", "caches not flushed before"
        };

        sprintf(line, "inject: CreateProc %.39s: %s\n", cf_name, cf_text[cf_result]);
        put(line);
    }
    if (nkeys)
        put(k_result == KS_SENT ? "inject: keys: sent\n"
            : k_result == KS_NOWINDOW ? "inject: keys: no window\n" : "inject: keys: not sent\n");
    if (IntuitionBase)
        CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
