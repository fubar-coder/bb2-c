# riamosfunclib (userlib 75): AMOS functions

`libs/userlibs/rwe/riamosfunclib.c`, the port of
`rwelibsrc/AMOSFunclib/func-library7.bb` (1996-09-18; as TED shows it:
`build/amiga/rwelibsrc/AMOSFunclib/func-library7.bb`) to C, in the state
of the reference chosen in [README](../README.md) 3.2: AmiBlitz3's SVN
binary `archive/amiblitz3/svn-r279/BlitzLibs/UserLibs/userlibs/RIAmosFuncLib.obj`.
The declarations equal the reference (ctest `rwe_declarations_riamosfunclib`);
the code is C, not byte-identical. Test: `libs/tests/rwe/riamosfunclib.c`
(snitch case "rwe riamosfunclib").

## What it does

AMOS-like helpers by RI for Ott of The Farm:

* **Banks:** two tables of `maxbanks` longs (default 50) in one memlib
  `globalloc` block (`MEMF_CLEAR`): the length and the address (exec
  `AllocMem`) of each bank. `Reserve(length)` (the first free bank,
  `MEMF_PUBLIC`; its number or -1), `Reserve(bank,length[,requirements])`
  (-1 / 0; a bank in use is erased first), `Start(bank)`, `Length(bank)`,
  `Erase bank`, `EraseAll`, `NextBank [startbank]` (-1 if none),
  `SwapBank(a,b)`, `BankLimit [numbanks]` (finit + init with the new
  number). A number from 0 to `maxbanks` − 1 is a bank, anything else
  an address (FillMem, BLoad, BSave).
* **Files:** `FileSize(name$)` (Examine with an AllocMem'd
  FileInfoBlock, for OS 1.3), `BLoad(name$[,address/bank[,length[,offset[,memtype]]]])`
  (form 0: into a new bank, its number), `BSave(name$,address/bank[,length])`,
  `MakeDir(dir$)`, `Rename(old$,new$)`, `ChangeDir dir$`,
  `SaveExec name$,list()` (an executable from a Blitz list of NEWTYPE
  `.hunk`: code hunks with RELOC32), `FindVolume(name)` (-1 if a
  device, volume or assign of that name is there, else 0),
  `DeviceName$(volumename$)` (the handler task's name with ":"); both
  lock the DOS list from dos.library V36 on and walk it under `Forbid`
  below.
* **Memory:** `CopyByte`/`CopyWord`/`CopyLong src,dest,n`,
  `FillMem address,length[,value]`, `MemFree` (AvailMem MEMF_PUBLIC).
* **System / hardware:** `CachesOn`/`CachesOff bitmask` (CacheControl,
  the old bits; 0 below exec V36), `Reboot` (ColdReboot; below exec V36
  Commodore's reset routine), `Lisa` (DENISEID into the low word
  of d0), `Timer` (CIA-A TOD), `KeyCode` (CIA-A SDR), `BlitterDone`,
  `WaitBlitter`, `Min`/`Max(a,b)` (signed), `GTTagValue([tag])`
  (`$80080000` + tag, inline).

init opens dos.library (version 0) and allocates the tables; finit
makes the directory the first ChangeDir replaced current again, unlocks
ChangeDir's lock, frees every bank and the tables and closes
dos.library.

## From RWE's source to the reference

The analysis (`.cache/rwelibs-analysis/versions/AMOSFunc.md`) was checked
against the disassembly of both binaries (`tail -c +33 FILE`,
`m68k-amigaos-objdump -D -b binary -m m68k:68000`):

* **BSS2 = func-library7 + the UnLock in MakeDir**
  (`BEQ oops:JSR _UnLock(a6):MOVEQ #-1,d0` after CreateDir), which
  func-library4–6 and the older OL/BUM binary have and func-library7 lost.
  Without it the source returns the directory's lock and never frees it;
  with it MakeDir returns -1 / 0 (as the BSS2 guide says). Taken over.
* **AB3 = BSS2 + three changes** of the AmiBlitz3 team (the code compared
  instruction by instruction, only these differ):
  * `ChangeDir`: `MOVE oldlock,d1` (a word: the high word of the old lock
    tested and passed to UnLock – func-library4–7 and BSS2) became
    `MOVE.L oldlock,d1`. Taken over: the previous ChangeDir lock is
    unlocked.
  * `DeviceName$` rewritten: the registers d1–d3/d7/a0/a4/a6 kept
    (MOVEM), dos base PC-relative, the task through `dol_Task` →
    `mp_SigTask` (the source: `dol_Task - 92`, assuming the port is a
    process's `pr_MsgPort`), `UnLockDosList` with the flags of
    `LockDosList` (13; the source unlocked with 12), FindDosEntry on the
    string at a3 (the source: d0, the same string), and a terminating 0
    behind the ":" (the source wrote none). Taken over.
  * the help text `(volumename$)` (source and BSS2: `volumename$`).

## C and assembler

The short per-call commands are assembler entries without a thunk
(speed: programs call them in their inner loops, `tests/perf` `blist`,
#1408): `Start`, `Length`, `BankLimit` without an argument, `FillMem`
(both forms), `Min`, `Max`, `CopyByte`/`CopyWord`/`CopyLong`, `KeyCode`,
`Timer`, `Lisa`, `BlitterDone` and `WaitBlitter`. They are in the
original's form and change only d0 and a0 (Start, Length), d0, d1 and a0
(FillMem), d0, d2, a0 and a1 (the copies) or d0 (the rest; WaitBlitter
nothing), as the original does or less; the bank tables and `maxbanks`
are read pc-relative. Two differ from the original's loop: the copies
count with DBF (the count's upper word in an outer loop) instead of
SUBQ.l/BNE, and FillMem stores an odd first byte alone, then longs of
four copies of the value, then the last 0 to 3 bytes, instead of byte by
byte – the same bytes in memory.

The other routines are C behind `BLITZ_THUNK`s that keep d1/a0/a1 – the
original changes most registers (d0–d7, a0–a2, a6 in places), the C build
keeps d1–d7/a0–a6 (statements d0 too). The
original's ALibJsr calls into its own routines (BLoad form 0: FileSize,
Reserve form 0, Start, BLoad form 1; Reserve form 0: NextBank, Reserve
form 1) are plain C calls. The string length of DeviceName$ is read below
a2 without changing it (DIFF as in all C ports,
`docs/libs/cmdlibs-port.md` "General"). The unused `_xorlong` of the
source (no table entry) is not ported.

Further assembler: the two inline forms of `GTTagValue`
(`BLITZ_INLINE`, copied by the compiler: `MOVE.l #$80080000,d0` /
`ADDI.l #$80080000,d0`).

The error check of BLoad (`bloadchk`) is a C function that does nothing:
the original starts with an RTS; the Lock test behind it and its runtime
error "Unable to load file!" are never reached and not ported. Not a
defect (#485): the check is switched off on purpose, BLoad reports a
missing file with its result (the manual: "-1 for success, or 0 for
failure (not enough RAM, file does not exist)"); with the check a program
that tests the result would stop under the debugger.

## Fixed

Intended deviations from the original (`docs/libs/deviations.md`,
kind F):

* `EraseAll` (also finit and `BankLimit`) counts the whole long from
  maxbanks − 1 down to 0; the original counted with DBRA on the low word
  while the bank number is the whole long: with more than 65536 banks it
  freed only those down to the next multiple of 65536, and `BankLimit 0`
  ran through 65536 negative banks (#495).
* `CopyByte`/`CopyWord`/`CopyLong` and `FillMem` copy or fill nothing
  for a count of 0 (`FillMem` also for a negative length, as the copies
  do for a negative count); the original tested the count only after
  the first unit and copied or filled 2^32 units (#492).
* `Reserve(length)` returns -1 when every bank is in use; the original
  tested the sign of the length, not NextBank's result, and reserved
  "bank -1" (the entry before the start table is the last length, the
  one before the length table memlib's block header) (#498).
* `Reserve(length)` returns -1 for a negative length, as for its other
  failures (the manual: "the number of the bank ... or -1 for
  failure"); the original returned 0, the number of the first bank
  (#500).
* `NextBank` without an argument searches from bank 0 (the manual:
  "the first available bank"); the original used the routine of the form
  with an argument for both forms and started at whatever d0 held
  (#497). ripacklib's `LoadIFF`, which relied on that (form 0 with
  d0 = 51), calls the form with an argument.
* A bank number is 0 to maxbanks − 1, compared unsigned: `Start`,
  `Length`, `Erase` and `SwapBank` treat a negative number as a free
  bank, `Reserve(bank,…)` returns 0 for a bank outside (one compare
  before AllocMem), `NextBank` returns -1 for a start outside, and
  `FillMem`, `BLoad` and `BSave` take a negative number as an address
  (the manual's "bank/address"). The original compared signed, so a
  negative number indexed before the tables (`Start(-1)` gave the last
  bank's length, `Erase -1` freed it with memlib's header long as the
  size), and `Reserve(bank,…)` did not compare at all: a bank ≥ maxbanks
  wrote behind the start table and over another bank's start (#484).
* `ChangeDir` does not test CurrentDir's result, the previous current
  directory, which may be 0 (the boot volume's root): the new lock is
  remembered and the result is -1. The original returned 0 when the
  previous directory was 0, with the new lock already current but not
  remembered (never unlocked) (#490).
* `ChangeDir` keeps the current directory its first call replaces (the
  program's own, also 0); finit makes it current again, unless the
  program changed the directory itself since, then unlocks the last
  ChangeDir lock and clears it; `BankLimit` does not touch the
  directory (as #157 of freqlib: the start directory is restored at the
  end). The original kept no copy: finit and BankLimit unlocked the last
  ChangeDir lock while it was still the current directory, without
  clearing it (a second finit or BankLimit, or the next ChangeDir,
  unlocked it again); the Shell the program was started from was left
  with a freed lock (#491).
* `BLoad` opens the file before it touches a bank: a file that cannot be
  opened leaves the bank as it was. The original erased the bank and
  reserved it anew first, and left it so (a bank in use lost its
  contents and got the new length, a free bank stayed reserved) (#487).
* `BLoad` reports a failed read (Read's -1) with 0; the original tested
  Read's result for 0 only and returned -1 (success). A short read stays
  a success: a length beyond the file's end is a valid call (#488).
* `BLoad(name$)` returns -1 for every failure, as the manual says ("the
  number of the bank ... or -1 for failure"): an empty or missing file,
  no bank (Reserve fails: no memory or no free bank), and a failed load
  (the bank is erased again). The original returned 0, the number of the
  first bank, when Reserve failed, and the bank, left reserved with
  undefined contents, when the load failed (#486).
* `BSave(name$,bank,length)` writes at most the bank's length, as the
  manual says ("If length > bank length, then the length of the bank is
  saved instead"); the original wrote `length` bytes from the bank's
  start, whatever the bank's size (#489).
* `MakeDir` unlocks the lock CreateDir returns. The original unlocked
  whatever CreateDir left in d1: the dos.library of OS 3.2 (the
  emulator's) has the lock there too, other versions a scratch value -
  the directory's exclusive lock leaked (it could not be deleted or
  renamed) or garbage was unlocked (#496).
* `DeviceName$` cuts a ":" at the end of its argument only when the
  argument is not empty. The original tested the byte before the
  argument's 0 also for an empty argument: that byte belongs to the part
  of the string expression in front, and a ":" there was cleared
  (`"X:"+DeviceName$("")` gave "X" and a 0) (#493).
* `DeviceName$` returns "" for a DosList entry without a handler
  (`dol_Task` 0, or no task or task name behind it); the original read
  through `dol_Task` without a check: the long at address 16 as the task,
  and whatever string its name pointer led to (#494).
* `SaveExec` returns 0 when the file cannot be created, and 0 without
  creating a file for an empty list. The original returned the file
  name's address for both; for a real empty `Dim List` (its head is the
  list's tail node) it wrote the tail node as a hunk (a header for one
  hunk), for a first pointer of 0 it left the file open with only the
  header (#501).
* `SaveExec` counts only the code hunks it writes: the header's table
  size and the hunk number of each RELOC32 block (the hunk's own index
  among the code hunks). The original counted every item, also the
  symbol and other items it skips: a code hunk behind a symbol item named
  hunk 1 in its RELOC32 block, and LoadSeg refused the file (#502).
* `SaveExec` writes a loadable executable for any number of code hunks:
  the header with first 0, last n − 1 and one size per hunk, and a
  HUNK_END behind every hunk; a list with exactly one code item gives
  the same bytes as before. A list without code items writes no file
  (0). The original wrote one size slot (the sum of all sizes, last hunk
  0) and one HUNK_END behind all hunks: with two or more code hunks
  LoadSeg refused the file (#503).
* `BankLimit n` returns the new number of banks, as `BankLimit` without
  an argument does (the manual's syntax:
  `[numbanks=]BankLimit[(maxbanks)]`); the original returned the address
  of the new start table, init's d0 (#483).
* `FindVolume` returns -1 when FindDosEntry finds the device, volume or
  assign and 0 otherwise, as the manual documents ("returns 0 if it is
  not, or -1 if it is"). The original returned the DosList entry that
  FindDosEntry found, taken after UnLockDosList (an entry of a list the
  program no longer holds): as a truth value it worked, a comparison
  with -1 never found the volume. AmiBlitz3's RIAmosFuncLib still
  returns the address (#1082).
* `FindVolume`, `DeviceName$`, `CachesOn`, `CachesOff` and `Reboot` work
  on Kickstart 1.x; from V36 on they stay as they were. The original
  called functions of Kickstart 2.0 without a version check (`LockDosList`,
  `FindDosEntry`, `UnLockDosList` of dos.library V36; `CacheControl` and
  `ColdReboot` of exec V36), and the library opens dos.library in any
  version: on Kickstart 1.x a crash at any of the five commands (#1145).
  Below dos.library V36 `FindVolume` and `DeviceName$` walk the DOS
  device list of `DosInfo` under `Forbid`, as programs did before
  `LockDosList` existed (names compared without case, as `FindDosEntry`;
  `DeviceName$` copies the handler's name before `Permit`; the helper
  `bl_finddosentry_v34` of `libs/include/blitzdos.h`, shared with
  rilesdebuglib). Below exec V36 `CachesOn` and `CachesOff` return 0 and
  switch nothing (a 68000 or 68010 has no caches; the caches of a 68020
  or 68030 under Kickstart 1.x are not managed by exec there), and
  `Reboot` runs Commodore's reset routine for Kickstarts before 2.0 (the
  one of the `ColdReboot` autodoc: in supervisor mode `RESET` and a jump
  to the ROM's second `RESET`, the two in one longword). Tests:
  `riamosfunclib-v36-doslist` (a500, a500-204, a1200) and
  `riamosfunclib-v36-caches` (a500, a500-204); `Reboot` has no automatic
  test (a reboot ends the session): checked once by hand on the a500
  (the emulator's log shows the reset at the routine's `RESET` in RAM,
  then Workbench 1.3.5 boots again).

## Original behaviour that is not a defect


* `SaveExec` stops at the node whose next is 0. The list is Exec-style:
  that node is the list header's tail (`lh_Tail`), not an item, so every
  item is written (an empty list, whose head is the tail, is tested
  first, #501).
* init and BankLimit do not check globalloc's result: memlib raises
  "Out of Memory" itself.
* `DeviceName$` takes the name from the string space (a3), not from d0:
  the compiler builds every string argument at a3, so in compiled code d0
  always is that string (#493).
* `Reserve(bank,…)` and `BLoad` into a bank erase a bank in use before
  the new allocation, also when that fails: documented ("If the bank
  does exist, Blitz will erase the bank from memory, and allocate a new
  one", node BLoad of the manual); the other order would need the memory
  of both banks at once, and a re-reservation that works now could fail
  when memory is short (#499). BLoad opens the file before it touches the
  bank (#487, fixed).
* BLoad's error check is switched off (#485, above).

## Test

One set per run (sysload), with its own memlib, banks and files
(`RAM:rwamos0`); observed as cases and compared with the expected data
`libs/tests/expected/rwe_riamosfunclib.txt` (recorded from the
original): d0, a3 and
the string area of DeviceName$, the banks' lengths and contents (where
the memory is defined), the memory of copies, fills and loads, the files
of BSave and SaveExec, the current directory after ChangeDir, and every
register the original keeps.

Covered: Min/Max (signed edges), both GTTagValue inlines (copied with an
RTS), the copy functions (counts 1..100, negative), KeyCode, Timer
(range, runs), Lisa (AGA: $F8, high word kept), BlitterDone, WaitBlitter,
MemFree, CachesOff/CachesOn (masks 0, EnableI, ClearI; the state restored
before every call); the banks in all forms (free, used, above the limit,
an erased bank in use, chip memory with MEMF_CLEAR, a failing
allocation – AllocMem replaced by a failing stub, also for a bank in use –,
a negative length, NextBank from used/free/limit/-1, FillMem
on banks, addresses and a free bank, SwapBank used/free, Erase used/free,
BankLimit get/60/50); MakeDir (new, existing, missing parent, the lock
given back, also with a CreateDir that leaves 0 in d1 - #496), FileSize (file, directory, missing), BSave (bank, address
with/without length, free bank, bad path), BLoad in all five forms (new
bank, address, bank, bank in use, length, offset, chip memory; empty and
missing files, the bank left by a failed open), its error check, Rename,
ChangeDir (absolute, relative, missing), FindVolume, DeviceName$ (with and
without ":", volumes, devices, unknown, empty, d0 elsewhere), SaveExec (two
code hunks – relocations, memory flags, a length not a multiple of 4 –
and a symbol hunk; no list; no file; an empty list), EraseAll, finit.

Not covered: Reboot (below V36: checked by hand once, see "Fixed");
the walk of the device list below dos V36 (the library test does not
run on Kickstart 1.x; the bug-orig test `riamosfunclib-v36-doslist`
covers it on the a500); counts of 0 (the original writes over all memory;
the bug-orig test `riamosfunclib-count-zero`) and bank numbers outside
the tables (the original writes outside the test's memory; the bug-orig
test `riamosfunclib-bank-range`); BankLimit 0 or above 65536 (the
bug-orig test `riamosfunclib-eraseall-dbra`); a
BankLimit after a ChangeDir; CurrentDir returning 0 (the bug-orig test
`riamosfunclib-changedir-currentdir-0`).

**Loader pitfall:** sysload resolves an ALibJsr placeholder to the table
address with bit 0 (Amiga mode only) set; the compiler instead makes a
stub (`tokecode`/`cutejsr`). The original's ALibJsr calls of FileSize and
BLoad then jump to an odd address. `libs/tests/rwe/amosfunc.h`
(`amosfunc_fixjsrs`) clears that bit in every resolved `JSR abs.l` after
`load_set` – needed by every test that loads this library (also the
rigfxlib and ripacklib tests: their BSave/BLoad calls).

**Failing allocations:** a Reserve of a huge length (AllocMem fails for
real) runs exec's low-memory handlers; their expunges crashed the
emulated system a little later (a black screen, depending on timing).
The test lets AllocMem fail with a stub instead (SetFunction under
Forbid, as in the other RWE tests).
