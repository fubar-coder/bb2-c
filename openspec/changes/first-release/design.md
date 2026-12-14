# Design

## Context

Motivation and the user's decisions: proposal.md, "Why". The decisions
repository's round file `rounds/first-release/decisions.md` (entry
"2026-12-05 Scope, content, packages, platforms, BUG(orig) markers") is
the basis; its rules (1) to (5) are quoted there and only referred to
here by number.

What the build makes today (`build/amiga/blitz2/` and
`build/amiga/variants/`, main `3d04aa69f`; the code state of `a95616a94`,
after the library rounds #1369-#1371 and `acidlibs-on-demand`). OFS
blocks: 488 data bytes per block, one header block per file, one
extension block per further 72 data blocks; an empty DD floppy has 1,756
free blocks.

| File | Size | OFS blocks | In the release | Built from this repository alone |
|---|---:|---:|---|---|
| `blitz2` (the launcher: runs `Blitz2:ted`, or `Blitz2:blitz2-compiler` when the first argument begins with `-`) | 724 | 3 | work disk | yes |
| `ted` (the editor with the compiler linked in) | 265716 | 553 | work disk | yes (embeds `archive/sources/ted-1.1` data, in git) |
| `acidlibs` | 273284 | 569 | work disk | yes (checks against the CD are skipped without it) |
| `deflibs` | 55824 | 117 | work disk | yes |
| `blitz2-compiler` (command-line compiler) | 232516 | 484 | Extras disk; LHA | yes |
| `tedstub-c` (test program) | 203760 | | no | yes |
| `blitz2-ab3`, `ab3cli` | | | no (rule (1)); not built (`BLITZ2_AB3` OFF) | |
| `build/amiga/variants/rwe-1999/` (acidlibs, deflibs, 51 RWE userlibs, 523,980 bytes, 1,162 blocks), `rwe-1999-eval/`, `rwe-1999-ahi/` (acidlibs, deflibs, one userlib each) | | | LHA only, as `Extras` (Q5) | yes (C sources in `libs/userlibs/rwe/`, the FNS font in git) |
| `build/amiga/variants/bb2-2.10/userlibs/literal/literallib.obj`, `.../testlib/` | | | no (D7) | yes |

The sizes change with later work (`compilerlib-routine-linking` embeds a
unit table in the compiler); the target checks the fit at build time
(spec "Too much for the floppy").

The floppy layout (design D2a). Work disk, measured sizes where built,
estimates marked:

| File | Size | Blocks |
|---|---:|---:|
| `blitz2`, `ted`, `acidlibs`, `deflibs` | 595548 | 1242 |
| `defaultdbug` (the C module of `debugger-c-port`, measured 2026-12-14 in `build/amiga/programs/defaultdbug/defaultdbug`) | 12164 | 26 |
| `LICENSE`, `RUNTIME-LIBRARY-EXCEPTION` | 36954 | 80 |
| `blitz2.info`, `ReadMe.info` | 779 | 4 |
| `ReadMe`, `Install`, `Install-Shell` (estimates) | ~13500 | ~33 |
| `userlibs` (drawer) | | 1 |
| total | | about 1,427-1,444 of 1,756 (about 150 KB free) |

Extras disk: `blitz2-compiler` (484), `LICENSE` and
`RUNTIME-LIBRARY-EXCEPTION` (80), `ReadMe` (about 10): about 574 blocks,
about 560 KB free. All files of one disk (1,803 blocks with
`blitz2-compiler` and the CD's `defaultdbug`,
`acidlibs-on-demand/reports/timing.md`) do not fit.

What the original 2.10 had (the CD "Ultimate Blitz Basic 2.1",
`archive/cd/ultimate-blitz-basic-2.1/`, fetched, not shipped):

* The program disk (`BLITZ2/`): `blitz2` (86216), `ted` (59556),
  `acidlibs` (219020), `deflibs` (55592), `defaultdbug` (32032, the
  debugger module), `help` and `help.dat` (the online help that TED starts
  with Right Amiga + HELP as `blitz2:help NNNN`), icons (`BLITZ2.INFO`,
  `TED.INFO`, `USERLIBS.INFO`, `DISK.INFO`, the read-me icons),
  `IMPORTANT`, `RELEASENOTES`, an empty `USERLIBS` drawer, and the
  Workbench 1.3 system files that made the disk bootable (`C/`, `DEVS/`,
  `L/`, `LIBS/`, `S/Startup-Sequence`: `loadwb`, `endcli`). Its
  `IMPORTANT`: "configured to work with any 1Mb amiga from an A500 to an
  A4000".
* The extras disk (`EXTRAS/`): BigDeflibs, Blitzlibs (residents
  `AMIGALIBS.RES`, `BLITZOFFS.RES`, ...), LibsDev, NewDebugger,
  NewTeditor (archives).
* The examples disk (`EXAMPLES/`): demos of Acid and users.
* The manual (`BLITZ2_MANUAL`, plain text) and `BLITZ2.GUIDE`.
* Installation (manual, "INSTALLING BLITZ"): floppy users boot the
  program disk; hard disk users copy `acidlibs`, `Blitz2`, `Blitz2.info`,
  `deflibs`, `help`, `help.dat`, `Ted`, `Ted.info` into a drawer, make
  the drawers `Blitzlibs` and `Userlibs`, and add `Assign Blitz2: ...`
  and `Assign Blitzlibs: .../Blitzlibs` to the startup sequence. The
  CD's `INSTALLBLITZ2` (1997) is a Commodore Installer script that does
  the same through `RAM:` and adds both assigns with `(startup ...)`;
  its "Installing defaultdbug" step copies `Ram:Blitz2` instead, so it
  never installs `defaultdbug`. The CD's `INSTALLER` binary is packed;
  its version is not readable without unpacking.

What the port can replace: `blitz2`, `ted`, `acidlibs`, `deflibs`
(built); `defaultdbug` (the C module of `debugger-c-port`; Q1). The port adds `blitz2-compiler`, a command-line compiler the
original did not have. Not replaceable from this repository: `help`/`help.dat`
(Q2), the icons (Q3; the icon images in `archive/sources/` are in git),
the examples (Q4), the residents of the extras disk, NewDebugger,
NewTeditor (SuperTED), the manual (the website replaces it), and the
Workbench system files (Commodore's; never shipped).

The names the port's programs use (grep of `programs/blitz2/src`,
`programs/blitz2/launcher`, `programs/ted/src`):

| Name | Where | Needed |
|---|---|---|
| `Blitz2:ted`, `Blitz2:blitz2-compiler` | `launcher.c` (`tedname`, `compname`) | `ted` yes; `blitz2-compiler` for `blitz2 -...` only |
| `blitz2:acidlibs`, `blitz2:deflibs`, `blitz2:userlibs/` | `main.c` (`acidname`, `b2defname`, `libsdir`) | yes; `acidlibs` is read again at every compile and at Help on a library token (`acidlibs-on-demand`) |
| `blitz2:defaultdbug` | `main.c` `debugname` (loaded at the first compile that needs it; missing: the compile goes on without the debugger, silently, and the next one tries again; spec `compiler/library-loading`) | optional (Q1) |
| `Blitz2:` | `main.c` `dpath` (the default drawer of LOAD DEBUG MODULE) | with the assign |
| `blitz2:help NNNN` | `programs/ted/src/mouse.c` `helpex` (Right Amiga + HELP) | optional (Q2) |
| `L:blitzeditor.opts` | `programs/ted/src/core/state.c` (TED's options, written by the user's SAVE) | no file shipped; TED writes it to the system's `L:` |
| `NEWCON:` | `programs/ted/src/mouse.c` (the CLI window; `CON:` when there is no NEWCON) | no |
| `Blitzlibs:` | not used by the programs; only by sources that name it (`INCLUDE`, residents) | no (Q7) |
| `PROGDIR:`, `Blitz3:` | AB3 mode only | out of scope |

So every file a compile from the editor reads (`acidlibs`, `deflibs`,
`userlibs/`, `defaultdbug`) and `ted` must be on the disk `Blitz2:` is
assigned to; `blitz2-compiler` is needed only for compiles from the CLI.
A one-drive machine is asked for that disk at every compile (Q4 of
`acidlibs-on-demand`, accepted); the user's remark: "Durch das Nachladen
der Libraries braucht man zwingend entweder ein zweites
Diskettenlaufwerk oder eine Festplatte" (round `issues-2026-12`,
"2026-12-12 acidlibs-on-demand: levers against the memory gap", L3).

Tools available: `tools/lib/hdf` reads and changes OFS/FFS images
(`hdf_write`, `hdf_copy`, `hdf_check`) and formats a raw partition
(`hdf_format`, "for tests": root in the middle, bitmap after it, which
is the layout of a DD floppy at 1,760 blocks); it cannot make a
directory yet. `hdftool` (C++, CLI11) has `info`, `list`, `cat`, `check`
and `edit IN OUT OP...` (`--write PATH TEXT`, `--write-hex`, `--replace`,
`--copy`); no operation takes a host file. The
toolchain ships `lha` (LHa for UNIX 1.14i-ac20260723) in
`${AMIGA_TOOLCHAIN_PREFIX}/bin/`; it has no ADF tool. The emulation
library (`tools/lib/amiga_emulation`) is Amiberry-specific (headless
driver, the control socket `amiberry.sock`, the `.uae` templates
`a500.uae` with 1 MB chip and 1 MB slow memory, Kickstart 1.3, and
`default.uae` for the A1200 with 3.1); its templates have empty
`floppy0=` lines. `teddrive` drives the real TED (`tests/ted-ab/`,
`wait req "OKEE DOKEE"`).

## Goals / Non-Goals

**Goals:**

- Three packages (the work disk and the Extras disk as ADFs, one LHA
  with the files of both disks plus the drawer `Extras`), built by one
  target from this repository alone, checked on the host and in the
  emulator.
- A procedure for the release commit that the next coordinator can follow
  (`docs/release.md`).

**Non-Goals:**

- The BUG(orig) marker task (rule (5) of the round), #1280 and
  `coverage-ted-libs`: work of their own that the user placed before the
  release; the release procedure only requires them to be done.
- Anything of AB3 (rule (1)); the release layout under `blitz2:ab3libs/`
  that `ab3-libs-variant` leaves open.
- The compiler as a `.library` (noted on #1277; the user, 2026-12-12:
  "the compiler as a .library later"), which would let `blitz2-compiler`
  shrink to a small program on the work disk.
- A faster compile or start from floppy (the timing of
  `acidlibs-on-demand` is taken as it is; answer C (design, "Answers to the open questions A-E")).
- A new help viewer, new examples. (The C translation of the debugger is
  the change `debugger-c-port`, before task 6.1: design Q1 below.)
- A second emulator backend in `tools/lib/amiga_emulation` (Q9).
- Building in GitHub Actions (Q10).

## Decisions

D1 to D8 are the planning agent's own choices (D-043), recorded by
the coordinator in `rounds/first-release/coordinator-decisions.md`; D9
and the questions Q1 to Q10 were put to the user and are answered below,
"Decisions of the user". D2a, D10 and D11 are the choices of the revision
of 2026-12-13 (planning agent; for the coordinator-decisions file).
Ratings in the notation of `catalog.md`.

**D1. ADFs written by `hdftool` (C/C++, `tools/lib/hdf`).** Rule 6 of
CLAUDE.md puts binary formats into a C tool in `tools/`; the library
already holds the OFS writer, the checker and `hdf_format` (whose layout
at 1,760 blocks is that of a DD floppy: root block 880, bitmap 881; task
1.1 checks it against an AmigaDOS-formatted ADF), so the images need only
directory creation, writing from a host file, and a `create` subcommand
that formats a 1,760-block raw image and fills it from a list, with the
operations of `edit`. Alternatives: a new tool `adftool` (a second copy
of the file system code); an external ADF program (none ships with the
toolchain, and a new build dependency for 200 lines of C).
`Point: hdftool create instead of a new tool — L1 Unlikely / I2 Medium / E3 Proven (tools/lib/hdf/hdf.h: hdf_format, hdf_write; tools/hdftool/cmd_hdf.cpp: edit) → Monitor`

**D2. OFS (`DOS\0`), not bootable, volumes `BB2C` and `BB2C-Extras`.**
Kickstart 1.3 reads only OFS floppies without a mounted handler; the
original targeted every 1 MB Amiga from the A500. A bootable disk needs
Workbench files the release cannot contain; the boot block of a data
disk holds no code. Alternative FFS (`DOS\1`): 10 % more room,
unreadable on 1.3 without mounting. The assign for the floppy is
`Assign Blitz2: BB2C:` (a volume, so that AmigaDOS asks for the disk
when it is not in a drive; with `DF0:` a compile after a disk change
would read the wrong disk).
`Point: OFS data disks named BB2C and BB2C-Extras — L2 Possible / I2 Medium / E2 Reasoned → Plan`

**D2a. The floppy layout (revision 2026-12-13).** The user agreed to
`blitz2-compiler` on a second "Extras" disk so that `defaultdbug` fits
(round `issues-2026-12`, "2026-12-12 acidlibs-on-demand: speed and crash
analyses"). The work disk holds everything a session with the editor
reads (Context, "The names"): `blitz2`, `ted`, `acidlibs`, `deflibs`,
`defaultdbug`, `userlibs/`, the icons, the licence files, `ReadMe`,
`Install` (the Installer script) and `Install-Shell` (the AmigaDOS
script). The Extras disk holds
`blitz2-compiler`, `LICENSE`, `RUNTIME-LIBRARY-EXCEPTION` (GPL-3.0 §6:
the licence goes with each copy of the object code), the same `ReadMe`
(one template) and the icons `Disk.info` and `ReadMe.info`. In
the LHA `blitz2-compiler` is in `Blitz2/` beside `blitz2`, because the
launcher runs `Blitz2:blitz2-compiler` (`launcher.c`); the LHA's drawer
`Extras` keeps the RWE userlibs of Q5 (a drawer of that name, not the
Extras disk; the ReadMe says which is which). The RWE userlibs stay off
the Extras disk by Q5 (LHA only): `rwe-1999` alone (1,162 blocks) would
just fit beside `blitz2-compiler` (about 1,182 free), the three variants
would not. Package names: `bb2c-VERSION.adf`, `bb2c-VERSION-extras.adf`,
`bb2c-VERSION.lha`.
`Point: blitz2-compiler in Blitz2/ of the LHA and the Extras disk named BB2C-Extras — L1 Unlikely / I2 Medium / E3 Proven (programs/blitz2/launcher/launcher.c: compname) → Monitor`

**D3. LHA by the toolchain's `lha`.** Settled by the user on 2026-12-05
(round `first-release`, "2026-12-05 LhA: the toolchain's lha"). Found as
`${AMIGA_TOOLCHAIN_PREFIX}/bin/lha` in `cmake/m68k-amigaos.cmake`, next
to `VASM`. Rule 6: CMake calls an external program as it calls
`vasmm68k_mot`, Amiberry or volamos; nothing of it is a script, and
nothing of it is in the repository or in the packages. Method `-lh5-`
(`o5`), header level 1 (option `1`): Amiga LhA reads levels 0 to 2;
level 1 is the one the Aminet archives of the time use. The task checks
the archive with the Amiga's own reading only if an LhA is at hand in the
emulator (not on the Workbench hardfiles); the host test reads it back.
`Point: header level 1 is read by every Amiga LhA — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

**D4. Not byte-reproducible LHA.** `lha` stores the files' modification
times, which are build times. The release publishes the SHA-256 of the
packages it uploads; the host test compares the contents, not the archive
bytes. The ADFs are reproducible (D2, the hdf library has no clock).
`Point: the LHA differs between two builds of one commit — L4 Certain / I1 Low / E3 Proven (lha stores mtime) → Plan`
Plan: accept it and say so in `docs/release.md` (the published SHA-256
is that of the uploaded file). Setting fixed file times before packing
needs a C helper (CMake cannot set a given time); not worth it for the
first release.

**D5. A target and a preset of their own.** `release-packages` is not in
`ALL` (the default build stays as it is and needs no `lha`); the checks
carry the label `release` and run in a preset `release` (host and
emulator tests of the packages), outside `host`, `emulator` and `all`.
`Point: release checks outside all — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

**D6. The emulator check drives the real TED from the work disk**, on
the A500 machine (Kickstart 1.3, 68000) and the A1200 machine (3.1),
with `memdrv` of the memory test (`teddrive`, which `tests/ted-ab/` uses, needs Kickstart 2.0; see "The driver of the emulator tests"); the work disk in `DF0:` and the
Extras disk in `DF1:` through configuration lines of the session
(`floppy0=`, `floppy1=`, `floppy1type=0`, `nr_floppies=2`; the templates
have one drive), the assign in the job, nothing written to a floppy or
`SYS:`. The same session runs `blitz2-compiler` from `DF1:` on a
three-line source in `TEST:` (the two-drive setup the user named). The
memory the release needs: `memory_a500` (spec
`testing/memory-measurement`; 512 KB chip + 512 KB slow, the
criterion "at least as much free memory as BB2 2.10") passes since
`acidlibs-on-demand` (after CREATE EXECUTABLE 172.9 KB free against
170.4 KB); task 4.3 runs the release start script on that configuration
and on 1 MB chip only (`bogomem_size=0`) from the floppy. The result
goes to the user before the ReadMe's requirement line is written (Open
Question B: the recorded "1.5 MiB for now" and #1282).
`Point: the 1 MB A500 does not run the release from floppy — L1 Unlikely / I3 Observable / E3 Proven (memory_a500 passes, acidlibs-on-demand design "Findings") → Decide if it fails`

**D7. Contents.** `blitz2`, `ted`, `acidlibs`, `deflibs` of the default
variant (rule (2): built here, needed for parity) and, by Q1,
`defaultdbug` built with the port's `blitz2-compiler`; `blitz2-compiler`
on the Extras disk and in the LHA (D2a); the icons of Q3 and of the
user's Amiberry test ("Later decisions"); `LICENSE` and
`RUNTIME-LIBRARY-EXCEPTION` (GPL-3.0 §4 and §6: the licence text goes
with the object code; the Corresponding Source is offered by the link to
the tagged commit in the ReadMe, §6 (d)); an empty `userlibs` drawer
(blitz2 reads `blitz2:userlibs/`; the manual's step 3); the scripts
`Install` (Installer) and `Install-Shell` (AmigaDOS) (Q6); a `ReadMe` in English (CLAUDE.md,
"All texts in the repository ... are English"). The LHA additionally
holds the drawer `Extras` (Q5). The test library `testlib` and the test
program `tedstub-c` are test infrastructure (`docs/libs/variants.md`:
"no part of `acidlibs` or `deflibs`") and stay out; the userlib
`literallib.obj` is for the original blitz2 (its library is already in
the port's `acidlibs`) and stays out.
`Point: literallib.obj and tedstub-c left out — L1 Unlikely / I2 Medium / E3 Proven (docs/libs/variants.md) → Monitor`

**D8. Release notes and procedure in the repository.**
`docs/releases/VERSION.md` (what the release contains, the fixed bugs as
a link to the site's overview, the named limitations), `docs/release.md`
(the steps). The GitHub release text is taken from the notes file.
`Point: notes in docs/releases — L1 Unlikely / I1 Low / E2 Reasoned → Monitor`

**D9. The licences of the toolchain code in the programs.** `blitz2`,
`ted` and `blitz2-compiler` link code of the toolchain (libnix, libgcc,
NDK stubs). A task lists what is linked (the map files of the link) and
the licence of each part before the release; anything not
GPL-3-compatible stops the release and goes to the user.
`Point: linked toolchain code under an incompatible licence — L1 Unlikely / I5 Critical / E1 Assumption → Decide`
To raise the evidence: read the link maps of the three programs (short;
task 1.4). The matrix gave Decide; the user answered "D9 yes" (below):
the release waits for the check.

**D10. Time limits of the floppy tests (revision 2026-12-13).** From
`acidlibs-on-demand/reports/timing.md`, "Time limits for
`first-release`'s floppy tests" (the port's floppy figures after task
6.8, factor 2; A500 at real speed, floppy at real drive speed, no warp):
start to the idle editor 145 s (measured 71.1 s); one Help press on a
library token 5 s (2.0 s); CREATE EXECUTABLE of a program 30 s + 1 s per
`acidlibs` library it uses that is not `LIBF_CONSTOK` + twice its compile
time from the hard disk (the memory test's source: 215 s, measured
105.9 s); a session with boot, start and one such compile 400 s; a test
that only starts the editor and compiles a small program fits in 200 s.
The release tests run on the machines' templates (`cpu_speed=max`, not
cycle-exact) with the floppy at the template's `floppy_speed=100`, so
the limits are upper bounds there; they are written as these figures
(no new measurement), each test's timeout from the table, the A1200 the
same (its floppy part is the same). Where a file lies on the disk moves
the floppy figures by seconds to tens of seconds (timing.md, "The ADF");
the new layout without `blitz2-compiler` on the work disk is one more
such change.
`Point: a release test times out on the floppy — L2 Possible / I2 Medium / E3 Proven (reports/timing.md) → Plan`

**D11. `Install-Shell` and the Extras disk (revision 2026-12-13).** `Install-Shell`
copies the drawer it is started from (the work disk, or the LHA's
`Blitz2/` with `blitz2-compiler` and `Extras/`); started from the work
disk it then copies `BB2C-Extras:blitz2-compiler` into DEST (AmigaDOS
asks for the disk; when the user cancels, the script says that
`blitz2-compiler` was not copied and goes on). `Install` (the Installer
script) the same.
`Point: Install-Shell copies blitz2-compiler from the Extras disk — L2 Possible / I2 Medium / E2 Reasoned → Plan`

**D12. Examples written for the port (revision 2026-12-13; replaces Q4
(a)).** The user's Amiberry test found no examples in the release; the
research (`decisions/tasks/release-examples-research.md`) proposed own
examples. The user: "Wir liefern eigene Beispiele - wie vom Analyst
vorgeschlagen - aus. [...] Gerne auch eine Auswahl thematisch angelehnt
an den Original-Beispielen." and, for the list of 14 plus a palette
effect and the notice, "Liste ja, Palettenzyklus dazu, Lizenz frei,
umsetzen" (`rounds/first-release/decisions.md`, "Own examples instead of
the originals; the sound example"). So the release ships 16 programs
written for the port, on the themes of the original Examples disk (BB2
2.10 Disk 3: amigamode, blitzmode, demos); the originals are neither
shipped nor copied. Amiga mode: `hello`, `strings`, `newtype`,
`windows`, `gadgets`, `menus`, `textview`, `mydir`, `errhandler`; Blitz
mode, everything drawn by the program: `display`, `blits`,
`doublebuffer`, `scrolling`, `sprites`, `colorcycle`; and `wavegen`, a
wave generator as an Amiga-mode application. For `wavegen` the user
asked for "einen Wellen-Generator als Anwendung bei dem die ideale Länge
für ein Loop erkannt wird. Es sollte schon umfangreich genug sein um
z.B. auch einen Gitarren-Riff zu produzieren. Zusätzlich mit
veränderlicher Abspielgeschwindigkeit." and, on the details, "Beides
als getrennte Regler, 8SVX speichern ja": pitch and riff tempo are two
controls, the sound is saved as IFF 8SVX. Each example starts with a
comment naming what it shows and the notice "This example may be used,
copied and changed without restriction." ("Lizenz frei"); it needs no
data file and runs on an A500 with 1 MB and Kickstart 1.3 (the classic
gadgets, menus and file requester of the Blitz libraries, no GadTools or
ASL). The sources are text in `examples/`, tokenised by the build as
TED saves them (`tedsrc tok`). Their place in the packages was named
in the coordinator's plan that the user approved with "Liste ja,
Palettenzyklus dazu, Lizenz frei, umsetzen": "Sie liegen als
tokenisierte `.bb2` mit Icon in einer Schublade `Examples` auf der
Arbeitsdisk ... Im LHA kommen sie ebenso mit." So the delta spec
`tooling/release-packages` has the drawer `Examples` on the work disk (and
with it in the LHA's `Blitz2/`), and "no examples" of Q4 (a) became "not
the original examples". Each example gets a project icon made by
`tools/wbicon` with the image of `archive/sources/ted-1.1/src.info` and
the default tool `blitz2:blitz2`, so that a double click opens it in the
editor after `Blitz2:` is assigned; the drawer icon `Examples.info` is a
drawer drawn for the port (task 7.4; "The icons drawn for the port").
`Point: an example fails on the A500 with Kickstart 1.3 — L2 Possible / I2 Medium / E2 Reasoned → Plan`

## Risks / Trade-offs

- [The 1 MB A500 does not start the release from floppy] → measured in
  task 4.3 (D6); the ReadMe names the real requirement after the user's
  answer (answer B (design, "Answers to the open questions A-E")).
- [A disk does not fit once `defaultdbug` and later work grow the files]
  → the target fails with the missing blocks (spec); the work disk has
  about 150 KB left with the measured `defaultdbug` (Context).
- [`defaultdbug` does not build with the port's `blitz2-compiler`, or not
  under volamos] → the emulator is the build path of the target (Q1); if
  neither works, the coordinator takes it to the user (the answer to Q1
  assumes it builds).
- [Amiberry does not mount an ADF through the job's configuration
  lines, or no second drive on the A500 template] → task 1.3 first checks
  `floppy0=`/`floppy1=` with an empty ADF; else the ADFs are attached as
  raw hardfiles (`hardfile2=...,11,2,2,512`, the geometry of a DD floppy),
  which tests the same file system.
- [The release tests time out on the floppy] → D10.
- [`compilerlib-routine-linking` changes `ted` and `blitz2-compiler`
  while this change is built] → the sizes above are a snapshot; the fit
  is checked by the target on every build, and the release is built from
  the release commit (Overlaps).

## Overlaps with open changes

Files that another open change also edits:

- `programs/blitz2/CMakeLists.txt`: `compilerlib-routine-linking` (being
  implemented: the embed of `compilerlib.lunits` and its match check);
  here only the version define of the `$VER:` string (task 2.6), another
  part of the file. No order needed; the later merge takes the other's
  lines.
- `programs/ted/CMakeLists.txt`: `coverage-ted-libs` (coverage
  configuration only, directly before the release by the user's answer);
  here the version define. No order needed.
- `tests/README.md`: `ab3-libs-variant`, `ab3-mode-g5`, `blitz-coverage`,
  `coverage-ted-libs`, `perf-hot-path-coverage`,
  `compilerlib-routine-linking` (if it adds a test there); each a section
  of its own.
- The top-level `CMakeLists.txt`: `ab3-libs-variant`,
  `buffer-access-annotations`, `coverage-ted-libs`,
  `perf-hot-path-coverage` (one `include()` line here).
- `README.md`: `ab3-libs-variant`, `ab3-mode-g5` (other sections).
- `docs/structure.md`: `compilerlib-routine-linking` (perhaps),
  `ab3-libs-variant` (other lines).
- `tools/tests/` (`CMakeLists.txt` registration): `compilerlib-routine-
  linking` adds tests of its tool there; this change extends
  `test_hdf.cpp` (other lines).

Beyond files: `compilerlib-routine-linking` changes the sizes of `ted`
and `blitz2-compiler` (a unit table embedded) and every executable that
uses compilerlib; nothing of this change depends on those bytes (the
host test compares the packages with the build, not with fixed sizes).
`Point: merge conflicts in the shared files — L2 Possible / I1 Low / E2 Reasoned → Monitor`

## Migration Plan

None: the release target is new and outside the default build. Rollback
is removing the target, the tests and the page.

## Decisions of the user

The questions of the planning agent with the user's answers
(`rounds/first-release/decisions.md`, entries "2026-12-05 first-release:
the open questions Q1-Q10, D9", "2026-12-05 $VER with the version
2.10-c1" and "2026-12-05 LhA: the toolchain's lha"). The user's words:
"Q8: (c)", "Q6: (b)+(c)", "Rest: Wie empfohlen" (the options and the
recommendations were shown with the questions); for `$VER`: "Ja, $VER mit
2.10-c1 (Recommended)"; for the LHA: "Die Frage wegen lha stellt sich
nicht. Es wird von m68k-amigaos-gcc mitgeliefert." The consequences below
are the planner's reading of those entries; the options are in the round
file.

**Q1 (b): `defaultdbug`.** `dhandler.bb2` and `dhandler.bb2.xtra` (from
`amibl2src.lha`, `bblibsrc/`) go into git as `archive/sources/dhandler-2.10/`
(origin and the GNU statement of `amibl2src.readme` in a new row of
`archive/README.md`; checked by `cmake/fetch-originals.cmake` like
`ted-1.1`). The release target builds `defaultdbug` with the port's
`blitz2-compiler` under volamos (the compile path of change `volamos-compile-only`),
else in the emulator, and stages it. The release emulator check runs a
program with a runtime error from the editor and sees the debugger
(since `acidlibs-on-demand` loaded at the first compile that needs it,
from the work disk). This
resolves the contradiction between the decision of 2026-11-06 (TODO.md)
and rule (2): the source is then in git, not fetched.
Revised by the change `debugger-c-port` (its design D9, D10; the user,
2026-12-13: "Dann sollten wir vor dem Release einen C-Port des dhandler
machen und die fraglichen Funktionen mit Leben füllen."): the release
target stages the C module `programs/defaultdbug` instead; `dhandler.bb2`
stays in git and is compiled by the test `dhandler_bb2_compile`; the
release check sees the window's line at the runtime error and closes the
window with its close gadget.

**Q2 (a): no online help.** `help` and `help.dat` are not shipped
(unclear licence); a named limitation; the ReadMe and the Download page
point to the site's Libraries chapter.

**Q3 (b): icons.** `blitz2.info` is `archive/sources/blitz2-1.95/obj.info`
and `ReadMe.info` is `archive/sources/ted-1.1/README.info`, both copied
unchanged by the staging; the default tool of `ReadMe.info` is checked
on 1.3 (if it names no viewer present there, no read-me icon). No disk
icon.

**Q4 (a): no examples.** The site links them.

**Q5 (b): the RWE userlibs.** In the LHA only, as `Blitz2/Extras/rwe-1999/`
(and `-eval`, `-ahi`), built from `build/amiga/variants/rwe-1999*/`;
the site's how-to "Install the RWE userlibs" is their instruction. The
work disk is the 2.10 set; the LHA holds the files of both disks plus
the drawer `Extras` (D2a).

**Q6 (b)+(c): installation.** A drawer to copy and the ReadMe's steps,
plus an AmigaDOS script `Install-Shell` (`.key DEST`; `MakeDir`, `Copy`,
`Search` for an existing `Assign Blitz2:` line, `Echo >> S:User-Startup`
on 2.0 and later, on 1.3 the line is printed for the user) and an
Installer script `Install` for users who have Commodore's
Installer. No Installer binary is shipped. The planner read rule 6 (D-051, then D-002:
"build, tests and tools") as not covering the scripts, which are files of
the product that run on the Amiga; the user chose (b) and (c) on that
basis. `Install-Shell` is tested in the emulator on both machines into `TEST:`
with `S:` assigned to a copy in `TEST:`; `Install` on the A1200
session only, which has the Installer of Workbench 3.1 (`Utilities/Installer`
44.10), and only as far as that Installer can be run unattended; where it
cannot, the coordinator is told and the script is named untested in the
ReadMe. The `Install-Shell` script copies the drawer including `Extras`, and
`blitz2-compiler` from the Extras disk when started from the work disk
(D11).

**Q7 (a): `Blitz2:` only.** The ReadMe says that sources which name
`Blitzlibs:` need that assign to the user's own copy of those files.

**Q8 (c): the version `2.10-c1`.** The release version is `2.10-c1`
(a version tied to the original); package names `bb2c-2.10-c1.adf`,
`bb2c-2.10-c1-extras.adf` and `bb2c-2.10-c1.lha`, tag `v2.10-c1`. `project(VERSION)` takes only numeric
components, so the release string is a CMake variable of its own that
`cmake/release.cmake`, the ReadMe and the programs use. With the
follow-up "$VER mit 2.10-c1": `blitz2` and `ted` get a `$VER:` string
with that version (the form `$VER: blitz2 2.10-c1`; the planner's
reading: no build-date field, as `__DATE__` would make the build
irreproducible), so AmigaDOS `Version` names the release. The programs
change on purpose; every file they write, `acidlibs` and `deflibs` stay
byte-identical. (Revision 2026-12-13: the round file's rule line says
"(PREV_INTENDED)"; the prev comparison does not compare the programs
(`tests/README.md`, "The prev build": `prev_results` compares `acidlibs`,
`deflibs` and the library files; `PREV_INTENDED` lists files of that
comparison), and CLAUDE.md rule 3 lets the programs change with the rework
named; so `PREV_INTENDED` names nothing here and the commit message names
the rework. The user's quote does not name the mechanism.) Since
`compiler-static-library`, `blitz2` is the launcher and the compiler is
in `ted` and `blitz2-compiler`; whether `blitz2-compiler` gets the
string too: yes (answer A). The
version requester keeps "2.10". The strings are a program change, not
documentation: this change plans it; the implementer does it (group 2).

**Q9 (b): a manual smoke check.** Listed in `docs/release.md` as a release
step: the work disk on vAmigaWeb (or vAmiga / Denise) with the user's Kickstart
1.3 on an A500 configuration: start blitz2, compile and run one program
from the editor. Whether vAmigaWeb accepts a user's Kickstart 1.3 ROM and
an ADF was not checked (E1); the first run of the step finds out, and a
failure of the emulator itself is reported, not counted against the
release.

**Q10 (a): local build, manual release.** The packages are built locally;
the user runs `gh release create v2.10-c1` with the packages, their
`.sha256` and the notes file when pushing the tag. No workflow file. The
site's Download page links `releases/latest` and names the version.

**D9: yes.** The release waits for the licence inventory of the linked
toolchain code (task 1.4); anything not GPL-3-compatible or unclear goes
to the user before the release.

**LHA.** The packages are made with the toolchain's `lha` (D3); no own
encoder.

**No acceptance runs for comment changes.** "BTW: Für die
Kommentar-Änderungen brauchen wir keine Abnahmeläufe" (decisions entry
"2026-12-05 No acceptance runs for the comment changes"; proposed for
other comment-only batches, not a general rule, D-001). Here: the
BUG(orig) marker commits need only the agent's targeted checks; the
release commit itself still gets the full acceptance (group 6).

## Later decisions of the user that bear on this change

Recorded after the plan of 2026-12-05 (decisions repository; quoted, not
reworded; the consequences are the planner's reading):

- `rounds/first-release/decisions.md`, "2026-12-06 compiler-static-library:
  Q1, Q3, Q5, Q7": "(a) Vor 2.10-c1 (Recommended)" (the static library
  before the release, then `acidlibs-on-demand`, then this packaging);
  Q5 "(a) Nur im LHA (Recommended)": `blitz2-compiler` in the LHA only,
  not on the ADF. For the floppy, replaced by the next entry (a later
  answer for the same case); the LHA keeps it.
- `rounds/issues-2026-12/decisions.md`, "2026-12-12 acidlibs-on-demand:
  speed and crash analyses", follow-up: `blitz2-compiler` not on the work
  disk but on a second "Extras" disk so that `defaultdbug` fits, the
  compiler as a `.library` later (#1277, #1278): "Ja, das ist sinnvoll".
  D2a.
- `rounds/first-release/decisions.md`, "2026-12-05 acidlibs-on-demand:
  Q1-Q4", Q4 "(a) Akzeptieren (Recommended)": a one-drive A500 asking for
  the Blitz2 disk at every compile and at Help on a library token is
  accepted and named in the release notes. Task 5.2.
- `rounds/issues-2026-12/decisions.md`, "2026-12-12 acidlibs-on-demand:
  levers against the memory gap", L3 (a remark in a counter-question):
  "Durch das Nachladen der Libraries braucht man zwingend entweder ein
  zweites Diskettenlaufwerk oder eine Festplatte. Ein Laden von BB2, Disk
  wechseln und dort Programmieren ist dann nicht mehr möglich." Said for
  L3; how the ReadMe words the requirement is answer B (design, "Answers to the open questions A-E").
- `rounds/first-release/decisions.md`, "2026-12-06 Memory: 1.5 MiB
  documented, 1 MB A500 the target; two findings as issues": "Wir
  dokumentieren erstmal das Minimum von 1,5MiB, aber das Ziel sollte die
  1MB A500-Kompatibilität sein". The site says "At least 1 MB" since
  `acidlibs-on-demand` (`site/.../introduction/index.mdx`); #1282 ("Run
  on a 1 MB Amiga 500") is open. answer B (design, "Answers to the open questions A-E").
- `rounds/first-release/decisions.md`, "2026-12-10 Bundle of 26 questions
  (part 1)", 26: "Erst direkt vor dem Release" (`coverage-ted-libs`
  directly before the release); `rounds/issues-2026-12/decisions.md`,
  "2026-12-13 Before/after the release: #1367, #1280; first-release in
  parallel": "#1367 nach dem Release / #1280 vor dem Release /
  first-release kann parallel gestartet werden"; "2026-12-13 #1309, #1335,
  #1315: after the release": "Die drei Issues werden erst nach dem Release
  angegangen". Task 5.1 (the preconditions of the release commit).
- `rounds/first-release/decisions.md`, "2026-12-06 AB3 out of build and
  tests until it is taken up again": `blitz2-ab3` and `ab3cli` are not
  built; rule (1) of the round keeps them out of the release anyway.
- `rounds/first-release/decisions.md`, "2026-12-13 The user's Amiberry
  test: icons, names, the installer, examples, DRIVES": "Zu 2: Option
  (b)": the Installer script is named `Install`, the AmigaDOS script
  `Install-Shell`; "Beide Disketten sollen Disk.info bekommen"; agreed in
  the same test: `ReadMe.info` with `SYS:Utilities/More` (its original
  default tool `blitz2:blitz2` asks for the volume `blitz2` before the
  installation), icons for the install scripts, `cd` in the ReadMe, the
  drawer icon (`makedir` with `(infos)`) and `makeassign`; "Zu 3: Wenn
  das üblich so ist, dann würde ich das so lassen wie es ist": the Novice
  level keeps the Installer's destination. This replaces Q3's "No disk
  icon" and its unchanged `ReadMe.info` (a later answer for the same
  case); `blitz2.info` stays unchanged. Findings: "The icons and the
  install scripts after the Amiberry test".
- `rounds/first-release/decisions.md`, "2026-12-13 Release icons: text
  and drawer icons drawn for the port, disks with the BB2 icon": "Für die
  Disks würde ich das BB2-Icon verwenden. Ok, Schublade eigene Icons,
  machen wir das so." (after the user's "Für das ReadMe wäre ein Symbol
  gut, das wie eine Text-Datei aussieht. Für einen Ordner wäre das
  Standard-Ordner-Symbol angemessen" and the coordinator's note that
  Commodore's icons are not shipped without an explicit decision); for
  the disk icon refined the same day (the coordinator's message, the
  user's words): "Disk: Vielleicht eine Kombination aus Disk und dem
  BB2-Icon? Um es vom Original BB2-Icon zu unterscheiden." So `ReadMe.info`
  is a text-file icon and `Examples.info` a drawer icon with an open image,
  both drawn for the port; `Disk.info` of both disks a floppy drawn for the
  port with the BB2 icon's image on its label; no image of Commodore's
  icons is shipped; the installed drawer on the hard disk keeps the
  system's default drawer icon (the Installer's `(infos)`). After the user's install test of
  2026-12-14 ("Das Install-Shell-Script legt kein Icon für das Zielverzeichnis an.")
  Install-Shell gives the drawer an icon too: the drawn drawer icon,
  shipped as `DrawerIcon`, copied as `DEST.info` (reports/icons.md, "The
  drawer icon of Install-Shell"). Task 2.10,
  findings "The icons drawn for the port".

## Answers to the open questions A-E (2026-12-13)

Recorded in the decisions repository, `rounds/first-release/decisions.md`
(entries "first-release revision: A, D, E", "#1282 re-measured; the
compile-time analysis; compilerlib trial judged").

**A. `$VER:` in `blitz2-compiler`:** "Zu A: (a)" — `$VER: blitz2-compiler
2.10-c1` too; task 2.6 sets three strings and its host test checks three
programs.

**B. The memory requirement in the ReadMe:** "B, Speicheranforderung im
ReadMe: Option (a)" — the ReadMe states 1 MB if task 4.3 passes from the
floppy on 512 + 512 KB, with a second floppy drive or a hard disk
recommended (with one drive AmigaOS asks for the disk at every compile)
and a note that large sources with many user libraries, such as the RWE
set, want 1.5 MB, as with the original. #1282 is closed with the
re-measurement of 2026-12-13 (decisions repository,
`tasks/1282-remeasure.md`); `memory_a500` has ZOMBIES as a second source.

**C. The compile time against the original:** analysed before the
release (`tasks/compile-time-analysis.md`); five causes fixed (CREATE
EXECUTABLE of memsrc 88 s -> 62 s, main 97b2ac32f). "Release-Notes: die
verbleibende Zeit: Ja, nennen" — the release notes name the remaining
compile time against BB2 2.10. -O2 for the compiler is being measured
again (floppy and RAM, `tasks/o2-measurement.md`); the sizes in this
design follow the build in any case (the release target checks the fit).

**D. `$VER:` and `PREV_INTENDED`:** "Ja, `$VER:` braucht kein
PREV_INTENDED" — as Q8 says.

**E. compilerlib-routine-linking:** "Zu E: Nach dem Release" — not part
of the first release.

## Findings of the implementation

**`hdf_format` against AmigaDOS's Format (task 1.1, 2026-12-13).** An
empty 901,120-byte file as `floppy0` of the `a500` machine (Kickstart
1.3, Workbench 1.3.5), formatted in a session with
`SYS:System/Format <RAM:cr DRIVE DF0: NAME BB2C NOICONS`, read on the host
block by block: boot block `DOS\0` without code; root block 880 (type 2,
hash table size 72, secondary type 1, the date in the root's three date
fields except the disk date at 472, which is 0); bitmap block 881, named
in the root at 316, no bitmap extension; in the bitmap the root and the
bitmap allocated, every existing block from 2 to 1759 free, and the 30
bits after block 1759 (blocks 1760 and 1761 of the last long used, the
longs after it 0) allocated. `hdf_format` at 1760 blocks gives the same
layout. Two fields differ, both in the state Format leaves before the
first write: Format writes the bitmap flag (312) as 1 and the disk date
as 0; a second session that made a directory and copied two files set
them to -1 and the date (as on the Workbench 1.3 disks), and `hdf_format`
writes that state (`hdf_open` refuses a bitmap flag other than -1).
Format also fills the unused blocks with the pattern `DOS\0`; their
contents are not part of the file system. So `hdf_format` is unchanged.
The directory block of AmigaDOS's `MakeDir` (the same session: block
882, type 2, its own number, hash table size 0, secondary type 2, the
root as parent, the date of the moment) is what `hdf_mkdir` writes,
except that the date is the parent's (no clock). `hdftool check` passes
on the disk AmigaDOS wrote. `test_hdf` ("hdf: floppy layout",
"hdf: directories") checks these fields.

**The driver of the emulator tests (tasks 4.1, 4.2, 2026-12-13).**
`teddrive` (`tests/ted-ab/amiga`) is linked with libnix20 and uses
`keymap.library` 37 and the V36 calls of `reqclose.h`; it does not start
on Kickstart 1.3 (`tools/lib/amiga_emulation/README.md`, "Machine a500").
The release tests drive TED with `memdrv` of the memory test instead
(libnix13, checked by `checklink-ks13`), extended by the steps `type`
(RAWKEY + qualifier of the US keymap), `window`, `gadget`, `press`,
`file`, `windows` and `@FILE` (the steps from a file: 1.3's command line
takes at most 255 characters); its requester search ignores windows of
another task (the debugger module's window on TED's screen). The steps
are in `tests/release/emulator.cmake`, not in a `.drv` file. The spec
(`testing/release-checks`, "blitz2 and TED start from the work disk")
now names `memdrv`: the user (2026-12-13) agreed to "Die
Release-Prüfungen im Emulator steuern TED mit `memdrv`, weil `teddrive`
Kickstart 2.0 braucht. Die übrigen Emulator-Tests verwenden weiterhin
`teddrive`." with "OK, so ändern"; one driver serves both machines.

**Findings of the emulator runs.** With runtime error checking on (the
default), blitz2 loads `defaultdbug` at the first COMPILE AND RUN and the
module shows "End of Program" in its window "Blitz Debugger" when a
program ends normally; TED waits until END is pressed. A program run from
the editor prints into TED's CLI window, which a test cannot read, so the
typed program writes its line to a file. AmigaDOS 1.3: `Copy ALL` makes
no empty drawer, `Run >FILE` redirects only Run's own line, and `Quit` in
a script run by `Execute` ends the calling script on 3.1 as well; `Install`
was changed accordingly (commit "Install of the release works on AmigaDOS
1.3 and in a Shell script"). `Version N` names a file on 2.0 and later;
`Version exec.library 36` is the test of the system. The Installer: see
`reports/installer.md`; the memory: `reports/memory.md`.

**The icons and the install scripts after the Amiberry test
(2026-12-13).** The icons are made in the build by the host tool
`tools/wbicon` (logic `tools/lib/wbicon`, rule 6): the install scripts'
with the image of the original ReadMe icon
`archive/sources/ted-1.1/README.info`, the others drawn for the port
("The icons drawn for the port"; `reports/icons.md` lists each icon). Workbench 1.3 and 3.1 both have the
default tools `SYS:Utilities/More`, `SYS:System/DiskCopy` (also the
default tool of their own disk icons) and `C:IconX`; 3.1 has
`SYS:Utilities/Installer` (read on the hardfiles with `hdftool`, checked
again by the emulator test). IconX on both systems runs a project's
script with the icon's drawer as the current directory, passes a second
selected icon's path as the argument and closes its window after
`DELAY` ticks (1/50 s; about 2.5 s without the tool type): so
`Install-Shell` takes `.key DEST` (not `/A`) and, started without DEST
(its icon alone), says how to start it from a Shell; its icon has
`DELAY=750` (15 s) to keep that text readable. Both scripts leave the
installation files (`Disk.info`, `Install`, `Install-Shell` and their
icons) out of the installed drawer (copied, then deleted there). `memdrv`
got the steps `icon`, `wbrun` and `wbdone` to read icons through
`icon.library` and to start a project's default tool as Workbench does.
The Installer of 3.1 writes the `startup` entry into the boot volume's
`S:User-Startup` also when `S:` is assigned elsewhere (seen in a one-off
session with a writable copy of the Workbench hardfile, not committed:
the whole Novice run went through and appended `;BEGIN Blitz2`,
`Assign Blitz2: "TEST:Blitz2"`, `;END Blitz2`); the committed test on the
read-only Workbench cancels that write (`reports/installer.md`).

**The icons drawn for the port (task 2.10, 2026-12-13).** `ReadMe.info`,
`Examples.info` and the two `Disk.info` are drawn as text: a pixel grid
in `cmake/release/icons/` (one character per pixel: `.` and the pens
`1`-`3`), which `wbicon draw` turns into the icon's image in the build.
The pens of a 2-plane icon change colour between Workbench 1.3 (blue,
white, black, orange) and 2.0 on (grey, black, white, blue): pens 1 and
2 swap white and black. The drawn icons follow the original BB2 icons:
outlines in pen 1, surfaces in pen 2, details in pen 3, so on 1.3 they
show light lines on dark surfaces and on 3.1 black lines on white
surfaces, the way `blitz2.info` itself changes; each part stands out on
both backgrounds. The disk icon's label holds the BB2 icon's image
unchanged (its rows 2-20, columns 1-44); the host check compares it with
`blitz2.info`. The Extras disk's floppy has a plus beside the shutter.
`Install.info` and `Install-Shell.info` keep the image of the original
ReadMe icon (a computer): the scripts set the program up, and their icons
stay apart from the ReadMe's text icon. Seen in the emulator on the A500
with Workbench 1.3 and the A1200 with Workbench 3.1 (`reports/icons.md`).

**The launcher assigns `Blitz2:` (#1376, 2026-12-13).** After the user's
install test the launcher `blitz2` assigns `Blitz2:` to the directory it
was started from when `Blitz2:` is missing (round `first-release`,
"Auto-assign in the launcher; three editing keys in TED"), so the work
disk starts with a double-click. The directory: the WBStartup message's
lock, `GetProgramDir()` from 2.0, on 1.3 the `ParentDir()` of the
command name; `AssignLock()` from 2.0, on 1.3 `C:Assign` through
`Execute()` with the path built by `Examine()`/`ParentDir()` (1.3's
`Execute()` from a Workbench process works with `NIL:` as its output).
On 1.3 a `blitz2` found through the command path has no directory: the
launcher prints the old message and a hint and does not try the load (no
"insert volume Blitz2" request). The launcher grew from 744 to 1,500
bytes; `LAUNCHER_LIMIT` is 1,536. The ReadMe names the double-click and
keeps `Assign Blitz2: BB2C:` (the spec's requirement; `blitz2-compiler`
needs it). Tests: `release_autoassign_*` (`tests/release/autoassign.cmake`).

**The examples and their test (tasks 7.1-7.3, 2026-12-13).** All 16
examples compile with the port without a warning of `blitz2-compiler`
and run on the A1200 and on the A500 with Kickstart 1.3, OCS and 512 KB
chip plus 512 KB slow memory (`examples_a1200`, `examples_a500`); none
needs Kickstart 2.0 (classic gadgets, menus and `FileRequest$`, no
GadTools or ASL). The interactive ones take the number of seconds after
which they end by themselves as their argument, which the test passes;
`wavegen` with a second argument saves its guitar sound, and the test
reads the file back. Two things found on the way: the corpus runner had
no way to give one program its own arguments or input, so it got the
pass keys `args=` and `input=`; and a `<` in a job script on Kickstart
1.3 keeps the whole job from starting (Execute takes it for a
parameter), so `input=` is refused there and `hello`, whose answers come
from a file, runs on the A1200 only. `wavegen`'s loop finder gives, at
8287 samples a second, 226 samples (6 periods, 0.1 cent) for the 220 Hz
waveforms and 298 samples (4 periods of 74.5) from sample 1042 for the
plucked string; its sound takes at most 2 KB of chip memory.
