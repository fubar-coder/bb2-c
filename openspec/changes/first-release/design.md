# Design

## Context

Motivation and the user's decisions: proposal.md, "Why". The decisions
repository's round file `rounds/first-release/decisions.md` (entry
"2026-12-05 Scope, content, packages, platforms, BUG(orig) markers") is
the basis; its rules (1) to (5) are quoted there and only referred to
here by number.

What the build makes today (`build/amiga/blitz2/`, main `2a6dc25bb`):

| File | Size | In the release | Built from this repository alone |
|---|---:|---|---|
| `blitz2` | 196648 | yes | yes |
| `ted` | 79784 | yes | yes (embeds `archive/sources/ted-1.1` data, in git) |
| `acidlibs` | 282652 | yes | yes (checks against the CD are skipped without it) |
| `deflibs` | 55824 | yes | yes |
| `blitz2-ab3` | 235784 | no (rule (1)) | yes |
| `ab3cli` | 63068 | no (rule (1)) | yes |
| `variants/rwe-1999*/` (acidlibs, deflibs, 51 RWE userlibs, about 630 KB) | | open (Q5) | yes (C sources in `libs/userlibs/rwe/`, the FNS font in git) |
| `variants/bb2-2.10/userlibs/literal/literallib.obj`, `.../testlib/testlib.obj` | | no (below) | yes |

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
(built); `defaultdbug` (buildable from `bblibsrc/dhandler.bb2`, which is
fetched; Q1). Not replaceable from this repository: `help`/`help.dat`
(Q2), the icons (Q3; the icon images in `archive/sources/` are in git),
the examples (Q4), the residents of the extras disk, NewDebugger,
NewTeditor (SuperTED), the manual (the website replaces it), and the
Workbench system files (Commodore's; never shipped).

The names the port's programs use (grep of `programs/blitz2/src`,
`programs/ted/src`):

| Name | Where | Needed |
|---|---|---|
| `blitz2:ted`, `blitz2:acidlibs`, `blitz2:deflibs`, `blitz2:userlibs/` | `main.c` (`segname`, `acidname`, `defname`, `libsdir`) | yes |
| `blitz2:defaultdbug` | `main.c` `debugname` (LoadSeg at start; missing: blitz2 runs, a run from the editor with runtime errors on ends silently at its first error) | optional (Q1) |
| `Blitz2:` | `main.c` `dpath` (the default drawer of LOAD DEBUG MODULE) | with the assign |
| `blitz2:help NNNN` | `programs/ted/src/mouse.c` `helpex` (Right Amiga + HELP) | optional (Q2) |
| `L:blitzeditor.opts` | `programs/ted/src/core/state.c` (TED's options, written by the user's SAVE) | no file shipped; TED writes it to the system's `L:` |
| `NEWCON:` | `programs/ted/src/mouse.c` (the CLI window; `CON:` when there is no NEWCON) | no |
| `Blitzlibs:` | not used by the programs; only by sources that name it (`INCLUDE`, residents) | no (Q7) |
| `PROGDIR:`, `Blitz3:` | `ab3cli`, AB3 mode only | out of scope |

Tools available: `tools/lib/hdf` reads and changes OFS/FFS images
(`hdf_write`, `hdf_copy`, `hdf_check`) and formats a raw partition
(`hdf_format`, "for tests"); it cannot make a directory yet. The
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

- Two packages (ADF, LHA) with the same files, built by one target from
  this repository alone, checked on the host and in the emulator.
- A procedure for the release commit that the next coordinator can follow
  (`docs/release.md`).

**Non-Goals:**

- The BUG(orig) marker task (rule (5) of the round): a task of its own,
  started by the coordinator; the release procedure only requires it to
  be done.
- Anything of AB3 (rule (1)); the release layout under `blitz2:ab3libs/`
  that `ab3-libs-variant` leaves open.
- A new help viewer, a C translation of the debugger, new examples.
- A second emulator backend in `tools/lib/amiga_emulation` (Q9).
- Building in GitHub Actions (Q10).

## Decisions

Each choice below is the planning agent's own (D-011 (b)); the
coordinator records them. Ratings in the notation of `catalog.md`.

**D1. ADF written by `hdftool` (C, `tools/lib/hdf`).** Rule 6 of
CLAUDE.md puts binary formats into a C tool in `tools/`; the library
already holds the OFS writer and the checker, so the image needs only
directory creation, a host-file source for `--write`, and a `create`
subcommand that formats the 1760-block raw image and fills it from a
list. Alternatives: a new tool `adftool` (a second copy of the file
system code); an external ADF program (none ships with the toolchain,
and a new build dependency for 200 lines of C).
`Point: hdftool create instead of a new tool — L1 Unlikely / I2 Medium / E3 Proven (tools/lib/hdf/hdf.h: hdf_format, hdf_write) → Monitor`

**D2. OFS (`DOS\0`), not bootable, volume `BB2C`.** Kickstart 1.3 reads
only OFS floppies without a mounted handler; the original targeted every
1 MB Amiga from the A500. A bootable disk needs Workbench files the
release cannot contain; the boot block of a data disk holds no code.
Alternative FFS (`DOS\1`): 10 % more room, unreadable on 1.3 without
mounting.
`Point: OFS data disk named BB2C — L2 Possible / I2 Medium / E2 Reasoned → Plan`

**D3. LHA by the toolchain's `lha`.** Settled by the user on 2026-12-05
(the coordinator's message: the toolchain ships it; "Plan the LHA package
with that program, found like the other toolchain programs"); the
coordinator records the answer. Found as `${AMIGA_TOOLCHAIN_PREFIX}/bin/lha`
in `cmake/m68k-amigaos.cmake`, next to `VASM`. Rule 6: CMake calls an
external program as it calls `vasmm68k_mot`, Amiberry or volamos;
nothing of it is a script, and nothing of it is in the repository or in
the packages. Method `-lh5-` (`o5`), header level 1 (option `1`): Amiga LhA reads levels 0 to 2; level 1 is the one the
Aminet archives of the time use. The task checks the archive with the
Amiga's own reading only if an LhA is at hand in the emulator (not on
the Workbench hardfiles); the host test reads it back.
`Point: header level 1 is read by every Amiga LhA — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

**D4. Not byte-reproducible LHA.** `lha` stores the files' modification
times, which are build times. The release publishes the SHA-256 of the
packages it uploads; the host test compares the contents, not the archive
bytes. The ADF is reproducible (D2, the hdf library has no clock).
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

**D6. The emulator check drives the real TED from the ADF**, on the A500
machine (Kickstart 1.3, 68000) and the A1200 machine (3.1), with
`teddrive` as `tests/ted-ab/` does; the ADF in `DF0:` through a
configuration line of the session (`floppy0=`), the assign in the job,
nothing written to the floppy or `SYS:`. A third session on the A500
configuration with only the 1 MB of chip memory (`bogomem_size=0`)
measures whether the original's "any 1Mb amiga" holds for the port
(its programs are about 230 KB larger than the original's); the ReadMe
states what was measured.
`Point: the 1 MB A500 does not run the port — L2 Possible / I3 Observable / E2 Reasoned (sizes above) → Decide if it fails`
The measurement is a task; if it fails, the result goes to the user
before the ReadMe is written (it is a named limitation of the release).

**D7. Contents decided now.** `blitz2`, `ted`, `acidlibs`, `deflibs` of
the default variant (rule (2): built here, needed for parity);
`LICENSE` and `RUNTIME-LIBRARY-EXCEPTION` (GPL-3.0 §4 and §6: the
licence text goes with the object code; the Corresponding Source is
offered by the link to the tagged commit in the ReadMe, §6 (d)); an
empty `userlibs` drawer (blitz2 reads `blitz2:userlibs/`; the manual's
step 3); a `ReadMe` in English (CLAUDE.md, "All texts in the repository
... are English"). The test library `testlib` is test infrastructure
(`docs/libs/variants.md`: "no part of `acidlibs` or `deflibs`") and stays
out; the userlib `literallib.obj` is for the original blitz2 (its library
is already in the port's `acidlibs`) and stays out.
`Point: literallib.obj left out — L1 Unlikely / I2 Medium / E3 Proven (docs/libs/variants.md) → Monitor`

**D8. Release notes and procedure in the repository.**
`docs/releases/VERSION.md` (what the release contains, the fixed bugs as
a link to the site's overview, the named limitations), `docs/release.md`
(the steps). The GitHub release text is taken from the notes file.
`Point: notes in docs/releases — L1 Unlikely / I1 Low / E2 Reasoned → Monitor`

**D9. The licences of the toolchain code in the programs.** `blitz2` and
`ted` link code of the toolchain (libnix, libgcc, NDK stubs). A task
lists what is linked (the map files of the link) and the licence of
each part before the release; anything not GPL-3-compatible stops the
release and goes to the user.
`Point: linked toolchain code under an incompatible licence — L1 Unlikely / I5 Critical / E1 Assumption → Decide`
To raise the evidence: read the link map of `blitz2` and `ted` (short;
task 1.4). The matrix gives Decide: the user is asked whether the
release waits for that check (recommended: yes, it is a task of this
change).

## Risks / Trade-offs

- [The A500 with 1 MB does not start the port] → measured in D6; the
  ReadMe names the real requirement.
- [The ADF does not fit once Q1 or Q3 add files] → the target fails with
  the missing blocks (spec); about 615 KB of 880 KB are used by the four
  files, so `defaultdbug` (about 32 KB) and icons fit; the RWE userlibs
  (about 630 KB) do not (Q5).
- [Amiberry does not mount an ADF through the job's configuration
  lines] → the task first checks `floppy0=` with an empty ADF; else the
  ADF is attached as a raw hardfile (`hardfile2=...,11,2,2,512` geometry
  of a DD floppy), which tests the same file system.
- [The site's pages assume `blitz2-ab3` for command-line compiles
  (`introduction/first-program`)] → the Download page says the release
  has no command-line compiler and compiles from the editor.

## Migration Plan

None: the release target is new and outside the default build. Rollback
is removing the target, the tests and the page.

## Open Questions

Each with its options, the recommendation, and the rating of the
recommended option (`catalog.md`). All are "Decide": step 2 of
`process.md` or the matrix.

**Q1. The debugger module `defaultdbug`.** Without it a program run
from the editor with runtime error checking ends silently at its first
runtime error (TODO.md, "`defaultdbug` built by the port"); the original
had it on the program disk. Its source `bblibsrc/dhandler.bb2` (3912
bytes, with `dhandler.bb2.xtra`) is in the fetched Aminet archive
`amibl2src.lha`. Contradiction (named, not resolved): the user decision
of 2026-11-06 in TODO.md ("so release builds can contain it") and rule
(2) of the round ("only what this repository builds without a fetch").
- (a) Leave it out; a named limitation in the ReadMe and on the
  Download page, with the site's instructions to build it. No test.
- (b) Put `dhandler.bb2` and its `.xtra` into git as
  `archive/sources/dhandler-2.10/` (same origin and licence statement as
  `bb2src.zip`: `amibl2src.readme`, "The Source is under GNU"; a new row
  of `archive/README.md`, checked by `fetch-originals.cmake` like
  `ted-1.1`), and build `defaultdbug` in the release target with the
  port's `blitz2` under volamos (no emulator; the compile path of change
  `volamos-compile-only`) or in the emulator. Tests: the release
  emulator check runs a program with a runtime error from the editor
  and sees the debugger window.
- (c) Translate the debugger to C (TODO.md: "a project of its own, after
  the port").
Recommendation: (b), with volamos as the build path and the emulator as
the fallback.
`Point: (b) adds a source to archive/ and a build path through volamos — L2 Possible / I3 Observable / E2 Reasoned → Decide`

**Q2. The online help (`blitz2:help`, `help.dat`).** Acid's program and
data, only on the CD, no licence statement: not shippable. TED's HELP
key still shows the syntax in the title bar; Right Amiga + HELP runs
`blitz2:help NNNN`, which then fails without a message.
- (a) A named limitation; the ReadMe points to the site's Libraries
  chapter.
- (b) A new help viewer in C with data from `site/data` (a project of
  its own, later).
- (c) Ship the CD's files: **I5** (material with an unclear licence).
Recommendation: (a).
`Point: Right Amiga + HELP does nothing in the release — L2 Possible / I3 Observable / E3 Proven (programs/ted/src/mouse.c helpex) → Decide`

**Q3. Icons.** Without `.info` files Workbench 1.3 shows nothing of the
floppy; a Workbench user cannot double-click blitz2. The CD's icons have
no licence statement. In git (GNU release of the sources):
`archive/sources/blitz2-1.95/obj.info` (383 bytes, a tool icon,
`do_Type` 3: the icon blitz2 writes for compiled programs),
`archive/sources/ted-1.1/src.info` and `README.info` (project icons).
- (a) No icons: start from the Shell only (as the ReadMe says).
- (b) `blitz2.info` = `obj.info` (unchanged bytes, copied by the
  staging), `ReadMe.info` = `README.info` with its default tool checked
  (it must name a viewer present on 1.3, e.g. `SYS:Utilities/More`;
  if it does not, no read-me icon), no disk icon (Workbench shows a
  default one). The staging copies them; nothing derived is stored.
- (c) New icons drawn for the port (a C tool that writes `.info` from a
  description; more work).
Recommendation: (b).
`Point: the release's blitz2 icon is the icon of compiled programs — L2 Possible / I3 Observable / E2 Reasoned → Decide`

**Q4. Examples.** The original's examples disk is CD material (not
shippable). The site's examples (`tests/site-examples/`, every Blitz
block of the site, extracted by `siteexamples`) are this repository's
and are compiled by the tests; many are fragments (mode `compile`).
Rule (1) ("everything") and rule (2) ("only ... 2.10 parity") give
different readings for content the original had but the port has only
in another form.
- (a) No examples; the site links them.
- (b) The examples of mode `run` as text sources in a drawer `Examples`
  (size measured; ADF and LHA).
Recommendation: (a) for the first release.
`Point: no examples in the release — L2 Possible / I2 Medium / E2 Reasoned → Decide (step 2: reading of rules (1) and (2))`

**Q5. The RWE userlibs and their variants.** Built here without a fetch
(rule (2) holds), not part of 2.10 (the BSS of 1996 and RWE's 1999
release). Contradiction of readings (named): rule (1) everything except the AB3
mode and its variants takes them in; the reason in rule (2) (only parity with the
original BB2 2.10) leaves them out. They need their own
`acidlibs`/`deflibs` (`rwe-1999`, `-eval`, `-ahi`) and do not fit the
ADF next to the 2.10 set.
- (a) Leave them out of the first release.
- (b) In the LHA only, as `Blitz2/Extras/rwe-1999/` (and `-eval`,
  `-ahi`), with the site's how-to "Install the RWE userlibs" as the
  instructions; the ADF stays the 2.10 set.
- (c) (b) plus a second ADF `BB2C-RWE` with `rwe-1999`.
Recommendation: (b).
`Point: the RWE userlibs only in the LHA — L2 Possible / I2 Medium / E2 Reasoned → Decide (step 2: reading of rules (1) and (2))`

**Q6. Installation (the Installer).**
What can be said: Commodore's Installer was given to developers to ship
with their products; the original's CD did so (`INSTALLER`,
`INSTALLBLITZ2`); its terms came with Commodore's developer material and
are not in this repository or on the CD; who holds the rights today
(after Commodore, ESCOM, Amiga Technologies and the later owners of
AmigaOS 3.1) and whether a new product may ship it is unclear (E1).
The local Workbench hardfiles: 1.3 and 2.1 have no Installer, 3.1 (from
Amiga Forever) has `Utilities/Installer` 44.10; AmigaOS 3.2 ships one.
The 2.10 manual installed by hand (copy, two drawers, two assigns);
floppy users booted the program disk.
- (a) A drawer to copy plus the ReadMe's steps (the manual's way): copy
  the drawer, add `Assign Blitz2: <drawer>` to `S:User-Startup` (2.0
  and later) or `S:Startup-Sequence` (1.3), or use the floppy with
  `Assign Blitz2: BB2C:`.
- (b) (a) plus an AmigaDOS script `Install` (`.key DEST/A`; `MakeDir`,
  `Copy`, `Search` for an existing `Assign Blitz2:` line, `Echo >>
  S:User-Startup` on 2.0 and later, on 1.3 only the line printed for
  the user). It is a file of the product run on the Amiga, not project
  infrastructure; my reading is that rule 6 (D-002: "build, tests and
  tools") does not cover it (if the user reads it otherwise, it is
  (a)). Test: the release emulator check runs it on both machines into
  `TEST:` with `S:` assigned to a copy in `TEST:`.
- (c) (b) plus an Installer script for users who have an Installer (no
  binary shipped). Tested only on 3.1.
- (d) Ship Commodore's Installer binary: **I5** (code with an unclear
  licence).
Recommendation: (b). To raise the evidence on (d) if the user wants it:
read the readme of Installer 43.3 on Aminet (`util/misc`) and Hyperion's
current terms (a short web read; not done here).
`Point: an AmigaDOS install script instead of the Installer — L2 Possible / I3 Observable / E2 Reasoned → Decide`

**Q7. Assigns.** The port's programs need only `Blitz2:` (table above).
The original's manual and installer also made `Blitzlibs:` (for the
residents and libraries of the extras disk, which the port does not
ship).
- (a) `Blitz2:` only; the ReadMe says that sources which name
  `Blitzlibs:` need that assign to the user's own copy of those files.
- (b) `Blitz2:` and `Blitzlibs:` with an empty drawer `Blitz2:BlitzLibs`,
  as the manual did.
- (c) No assign: blitz2 assigns `Blitz2:` to its own drawer when the
  name is missing (an extension of the program; on 1.3 there is no
  `AssignLock`, so the DOS list is changed by hand; observable).
Recommendation: (a).
`Point: Blitz2: only — L2 Possible / I3 Observable / E3 Proven (grep of programs/: no Blitzlibs: path) → Decide`

**Q8. The version.**
- (a) A version of the port, `1.0.0` (SemVer), in `project(VERSION)`,
  the tag `v1.0.0`, the package names `bb2c-1.0.0.adf`/`.lha`; the
  programs unchanged (the version requester keeps "2.10").
- (b) (a) plus `$VER:` strings in `blitz2` and `ted`
  (`$VER: blitz2 2.10 (bb2-c 1.0.0)`), so AmigaDOS `Version` names the
  release: the programs change (rule 3 allows it, named), their output
  files do not.
- (c) A version tied to the original, e.g. `2.10-c1`.
Recommendation: (b).
`Point: $VER strings in the programs — L2 Possible / I3 Observable / E2 Reasoned → Decide`

**Q9. A second emulator for a cross-check.** Amiberry is a port of
WinUAE's emulation core (its CPU cores, chipset and filesystem code
follow WinUAE releases; the host layer, the JIT on ARM and the GUI are
Amiberry's); FS-UAE and PUAE (libretro) are also WinUAE derivatives. A
check with WinUAE (under Wine on Linux) would catch differences of the
host layer and of the version, hardly of the emulated CPU and chipset.
More independent (E1 for their current state; not checked here):
vAmiga (own 68000 core "Moira" and chipset, OCS/ECS, A500/A1000/A2000;
native for macOS, in a browser as vAmigaWeb), Denise (own cores,
Amiga OCS/ECS, Linux/Windows/macOS), MAME's Amiga drivers (Musashi
core, less complete). volamos (an AmigaOS runtime on the host, no
hardware) already compiles under a second runtime. What a cross-check
can catch: reliance on UAE's behaviour (uninitialised memory, timing,
undefined 68000 behaviour, the floppy and trackdisk path of the ADF,
Kickstart 1.3 details). The project's emulation library is
Amiberry-specific (control socket, headless driver, `.uae` templates);
a second backend is a change of its own (large).
- (a) Amiberry only.
- (b) A manual smoke check before the release, listed in
  `docs/release.md`: the ADF on vAmigaWeb (or vAmiga / Denise) with
  the user's Kickstart 1.3 on an A500 configuration: start blitz2,
  compile and run one program from the editor. Optional: the same in
  WinUAE under Wine.
- (c) A second backend of `tools/lib/amiga_emulation` for automated
  runs (a change of its own).
Recommendation: (b), vAmigaWeb first (the most independent core that
runs on the user's Linux machine).
`Point: a manual check on vAmigaWeb — L2 Possible / I2 Medium / E1 Assumption → Decide`
E1: a short check whether vAmigaWeb accepts a user's Kickstart 1.3 ROM
and an ADF (its documentation) raises the evidence; not done here.

**Q10. GitHub release and Download page.**
- (a) The packages built locally (the release procedure), the user
  creates the GitHub release (`gh release create vVERSION` with the
  packages, their `.sha256` and the notes file) when pushing the tag;
  the site's page "Download" links to `releases/latest` and names the
  version in its text.
- (b) A GitHub Actions workflow that builds the packages on the tag (a
  toolchain image; no emulator checks there). Whether a workflow that
  runs the build is "project infrastructure" in the sense of rule 6 is
  the user's reading (D-002 exempts only the site and hooks).
Recommendation: (a).
`Point: local build and manual GitHub release — L1 Unlikely / I2 Medium / E2 Reasoned → Decide (step 2: publishing is the user's, CLAUDE.md "Git")`
