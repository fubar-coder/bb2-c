# The record of release 2.10-c1: contents, measurements, checks

The published release notes are `docs/releases/2.10-c1.md`.

The first release of the C port of Blitz Basic 2: the compiler `blitz2`
2.10 and the editor TED 1.1 of Acid Software, translated from the
original assembler sources into C, with the same language, the same
editor and the same libraries, and with many bugs of the original fixed.
GPL-3.0-or-later with a runtime library exception (`LICENSE`,
`RUNTIME-LIBRARY-EXCEPTION`). Website:
<https://fubar-coder.github.io/bb2-c/>. The Corresponding Source of this
release is the tag `v2.10-c1`.

## Contents

Three packages, each with a `.sha256` file:

| File | What |
|---|---|
| `bb2c-2.10-c1.adf` | the work disk, volume `BB2C`: everything the editor needs |
| `bb2c-2.10-c1-extras.adf` | the Extras disk, volume `BB2C-Extras`: `blitz2-compiler`, the command-line compiler |
| `bb2c-2.10-c1.lha` | for a hard disk: the drawer `Blitz2` with the files of the work disk and `blitz2-compiler`, and the drawer `Blitz2/Extras` with the RWE user libraries in three sets (`rwe-1999`, `rwe-1999-eval`, `rwe-1999-ahi`) |

The work disk holds `blitz2` (the launcher), `ted` (the editor with the
compiler), `acidlibs`, `deflibs`, `defaultdbug` (the debugger module), the
drawers `userlibs` (empty) and `Examples` (16 example programs written for
this port), `ReadMe`, the installation scripts `Install` (for Commodore's
Installer) and `Install-Shell` (AmigaDOS), the licence files and the
icons. The `ReadMe` on both disks and in the archive is the user's guide
to the installation. The disks do not boot: start AmigaOS first.

Working from the floppy, a double-click on `blitz2` is enough: the
launcher assigns `Blitz2:` to its own drawer when it is missing (#1376).
`blitz2-compiler` needs `Assign Blitz2: BB2C:`.

## Requirements

* An Amiga with Kickstart 1.3 or later and 1 MB of memory; the release
  runs from the floppy on an A500 with 512 KB chip and 512 KB slow memory
  and with 1 MB chip only (measured in the emulator,
  `openspec/changes/first-release/reports/memory.md`: about 150 KB free
  at the lowest point with small programs). Large sources with many user
  libraries, such as the RWE set, want 1.5 MB, as with the original.
* A second floppy drive or a hard disk is recommended: `acidlibs` is read
  again at every compile and at every Help press on a library command, so
  with one drive AmigaOS asks for the work disk each time. Loading BB2,
  swapping the disk and programming from the other disk does not work.

## What is not included

* The online help (`help`, `help.dat`): its licence is unclear. The
  website's chapter "Libraries" describes every command.
* The original examples and the other files of the original disks and of
  the CD "Ultimate Blitz Basic 2.1". The drawer `Examples` holds 16
  examples written for this port on the themes of the original ones; they
  may be used, copied and changed without restriction. The website links
  the original material.
* The assign `Blitzlibs:` and its files: the programs do not use it;
  sources that name it need it assigned to the user's own copy.
* Workbench files: the disks are not bootable.

## Differences from the original that you will meet

* The debugger module `defaultdbug` is the port's own C module, not the
  original's: the title is "Blitz Debugger", OVR (step over) is new, the
  gadgets the original source `dhandler.bb2` left without a function work,
  and the source file name and a line number are not shown yet
  (`docs/defaultdbug/README.md`, "Differences" and "Limits"). The page
  <https://fubar-coder.github.io/bb2-c/docs/editor/debugger/> describes it.
* The fixed bugs a program or its author can notice are listed on
  <https://fubar-coder.github.io/bb2-c/docs/compared-with-original/important-fixes/>,
  sorted by what they can change in an existing program (levels 1 to 5,
  the last "Now works"; fixes in TED and fixes without a visible effect
  have no row).
* Extensions of the port beyond the original, among them: the launcher's
  assign (#1376); Return breaks the line at the cursor, Del behind the end
  of a line and Backspace at column 0 join lines (#1377); the mouse wheel
  scrolls the text (#1378; Home, End, PgUp and PgDn are not mapped);
  `blitz2-compiler` for the command line; `$VER:` strings (`Version
  blitz2` prints `2.10-c1`); the functions `LMulBB2` and `QMulBB2`, the
  original's overflowing Long and Quick products (#1036). The page
  <https://fubar-coder.github.io/bb2-c/docs/compared-with-original/extensions/>
  lists them.

## Fixes of the last days before this release

Of the work since 2026-12-13 (`git log` of `main`; each commit names its
issue and its test):

* TED: a click with a marked block only moves the cursor; the block stays
  until a drag starts (#1380, `793736aed`).
* TED: a short move of the vertical scrollbar, GOTO and Find scroll the
  text with one blit and draw only the rows that come in, instead of
  redrawing the page (#1386, `ce47a7147`).
* TED: page draw and load are faster: a full redraw of the text area in
  runs of cells (`815b69f8f`; `showall` about 50 ms against 130 ms before
  and 70 ms in TED 1.1, `refresh` about 90 ms against 320 ms and 165 ms,
  cycle-exact A1200 without fast RAM, as the commit measured) and a token
  name table without collisions (`735c93dfc`: a page step 18 to 23 % and a
  load of 1000 lines 48 to 55 % faster).
* Libraries: a text gadget with several parts ("a|b") no longer keeps the
  tail of a longer part (#1381); a menu item with a shortcut gets room for
  the Amiga key and the key (#1382); a window on Kickstart 3.x gets
  new-look menus when its pens are the screen's bar pens (#1383).
* Libraries: `Window` and `WindowTags` with the pens `-1,-1` give the
  Workbench's look on Kickstart 1.3, 2.x and 3.x, and menus without
  `MenuColour` keep their texts visible there; the examples use `-1,-1`
  (#1389).
* Libraries: `LMulBB2` and `QMulBB2` in the new library `bb2mullib`
  return the original's overflowing Long and Quick products; the
  operator `*` and every other library are unchanged (#1036,
  `ec750e2fd`).
* Libraries: `PopOutput` after `Str$` or `UStr$` goes back to the channel
  the program set (#1412, fix level 3). In the original and before this
  fix, every `Str$` left two entries on the output stack, so a `PopOutput`
  after it made `Str$`'s internal handler the output and everything
  printed afterwards was lost. With runtime error checking, a
  `PopOutput` for which the program pushed no channel of its own now
  stops with "No Output channel to pop!". What a program should change:
  nothing if it pairs every `WindowOutput`, `FileOutput` or
  `DefaultOutput` with one `PopOutput`; a `PopOutput` that only worked
  because a `Str$` had pushed an entry must go (`3bbfe961a`).
* Debugger: on Kickstart 1.3 the window of `defaultdbug` no longer grows
  past the bottom of the screen with TRC, and grows once, inside the
  screen, on 2.x and 3.x (#1387, `5daff5437`).
* TED: its requesters (version, About, compiler options, Defaults, Print,
  "Compiling", "Executing") use the pens 0,1 below Kickstart 2.0, the
  Workbench 1.3 look (#1390, `27d6f833e`).
* TED: the screen has an interleaved bitmap of TED's own and scrolling,
  filling and clearing the text area make one blit over both bitplanes,
  so the dark shadows seen while the text scrolls are gone (`c45589fb4`).
* The built-in buffer defaults are the original's: Libs Buffer 32768 and
  Object Buffer 16384. Larger defaults were tried and taken back
  (`7d230acb9`) because they cost 80 KB of free memory at the start. A
  program whose libraries do not fit still gets the original's
  requester "Not Enough Object Memory"; raise the buffers in the
  compiler options. The size of the port's libraries is tracked in #1388.

## Library speed

Every hot-path loop of the library benchmark (`tests/perf`) is now at
least as fast as in BB2 2.10, and most of the libraries are smaller than
before (#1391 to #1409, among them the earlier #1400, #1401, #1406, #1407
and #1409; the loops and their ratios are in
`openspec/changes/archive/2026-12-15-perf-hot-path-coverage/reports/summary.md`). Examples,
cycles per call against the original's:

* `QAngle`: 5.8 times the original's cycles before, 0.98 now (#1401,
  `eb3a9f4d4`; `vallib.obj` 148 bytes smaller).
* `FillMem`: 0.22 of the original's cycles (#1408, `57ec181ca`).
* `Str$` of a Quick 0.96, `Str$` of a Float under `Format` 0.95 (#1403,
  `26d8e06d8`); `printlib.obj` 752 bytes smaller (4276 to 3524 bytes),
  and 68 bytes smaller again with #1412 above (3456).

Every executable that links a smaller library is smaller by the same
amount; outputs are unchanged.

## Memory

The memory criterion of the release (`memory_a500`, a 1 MB A500: the
port leaves at least as much free memory as the original) is strict after
the start with a source loaded and tolerates 0.5 KB less after CREATE
EXECUTABLE (`dc4dce411`).

## Compile and start times

The port is slower than BB2 2.10 on the same machine; measured in the
emulator (A500, 68000, Kickstart 1.3, cycle-exact, real speed):

| Step | BB2 2.10 | Port |
|---|---|---|
| CREATE EXECUTABLE of an 884-line source, hard disk | 29.5 s | 61.5 s (`97b2ac32f`) |
| start to the idle editor, hard disk | 10.0 s | 16.4 s |
| start to the idle editor, floppy | | 71.1 s |
| Help on a library command, floppy | 0.44 s | 2.0 s |

The compile is slower because the expression evaluation was rebuilt (the
code that carries the fixes of the expression bugs); the Help press and
the start read `acidlibs` from the disk instead of holding it in memory
(`openspec/changes/archive/2026-12-13-acidlibs-on-demand/reports/timing.md`).
The start figures are those of 2026-12-13, before the TED work above; the
floppy compile (105.9 s there) was measured before the compile-speed work
and is not repeated here.

## Smoke check

* Installation (the user, 2026-12-14, interactive in Amiberry): "Installation
  funktioniert"; both `Install` and `Install-Shell`, on the A1200 with
  AmigaOS 3.1 only ("Beide, nur A1200 AmigaOS 3.1").
* Editor and libraries (the user, 2026-12-14, Amiberry, A1200): menus, the
  cycle gadget, the mouse wheel, Backspace and Del, the debugger, the page
  draw and #1386: "Sieht gut aus" (the packages of ce47a7147, byte-equal
  to those of 3492abe83).
* Kickstart 1.3 on a second emulator (design Q9; the user, vAmigaWeb): A500,
  Kickstart 1.3, 512 KB chip + 512 KB slow memory, Workbench 1.3.4 boot
  floppy plus the work disk; `blitz2` started, programs compiled and run:
  "fast alles gut". The findings were the debugger window (fixed, #1387),
  the window and menu colours (#1389, #1390), "Not Enough Object Memory"
  (the defaults stay the original's; #1388 tracks the library size) and
  the scroll shadows (fixed).
* The checks of the repository (`docs/release.md`, steps 3 and 5) on
  2026-12-15:
  - on `43b6ff2d0` (the tag): `release` 28 of 28, and the 16 memory and
    debugger tests.
  - on `1cd967a96`, the commit before it, which differs only in the test
    driver `memdrv`: a clean rebuild without warnings, `all` 3337 of 3338, `originals` 1953 of 1957, `site`
    24 of 24; in `bug-orig` 19 of 26 fail on purpose (open bugs of the
    original and behaviour by design).
  - The one failure of `all` is a single crash of the test
    `bb-blitlib-blocktoshape-too-large`, which passed 25 of 25 runs alone
    afterwards; its cause is open (#1415). The four of `originals` are
    runs with the original libraries of the CD (#1337, #1287, #1416, and
    one that passed when repeated).

## SHA-256

```
7f1ecd3b2bf1536a3ba1366b644bb104656d59da0d779554a07cbb631d5c76be  bb2c-2.10-c1.adf
cf88188f4cfc2fc421b31322e570f01fb0748f0f56ea08345570a19c017f5787  bb2c-2.10-c1-extras.adf
1dc10d14fd7a01ab79901a819d88ef67839cde5e0e980207c16e8f661eaef89f  bb2c-2.10-c1.lha
```
