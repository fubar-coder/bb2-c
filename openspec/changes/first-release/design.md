# Design

## Context

Motivation and the user's decisions: proposal.md, "Why". The decisions
repository's round file `rounds/first-release/decisions.md` (entry
"2026-12-05 Scope, content, packages, platforms, BUG(orig) markers") is
the basis; its rules (1) to (5) are quoted there and only referred to
here by number.

What the build makes today (`build/amiga/blitz2/`, main `a1ab6c1ea`):

| File | Size | In the release | Built from this repository alone |
|---|---:|---|---|
| `blitz2` | 196648 | yes | yes |
| `ted` | 79784 | yes | yes (embeds `archive/sources/ted-1.1` data, in git) |
| `acidlibs` | 282652 | yes | yes (checks against the CD are skipped without it) |
| `deflibs` | 55824 | yes | yes |
| `blitz2-ab3` | 235784 | no (rule (1)) | yes |
| `ab3cli` | 63068 | no (rule (1)) | yes |
| `variants/rwe-1999*/` (acidlibs, deflibs, 51 RWE userlibs, about 630 KB) | | LHA only, as Extras (Q5) | yes (C sources in `libs/userlibs/rwe/`, the FNS font in git) |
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

- Two packages (ADF, LHA) with the same files (the LHA also holds the
  drawer `Extras`), built by one target from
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

D1 to D8 are the planning agent's own choices (D-011 (b)), recorded by
the coordinator in `rounds/first-release/coordinator-decisions.md`; D9
and the questions Q1 to Q10 were put to the user and are answered below,
"Decisions of the user". Ratings in the notation of `catalog.md`.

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

**D7. Contents.** `blitz2`, `ted`, `acidlibs`, `deflibs` of the default
variant (rule (2): built here, needed for parity) and, by Q1, `defaultdbug`
built with the port's `blitz2`; the icons of Q3; `LICENSE` and
`RUNTIME-LIBRARY-EXCEPTION` (GPL-3.0 §4 and §6: the licence text goes
with the object code; the Corresponding Source is offered by the link to
the tagged commit in the ReadMe, §6 (d)); an empty `userlibs` drawer
(blitz2 reads `blitz2:userlibs/`; the manual's step 3); the scripts
`Install` and `Install-Installer` (Q6); a `ReadMe` in English (CLAUDE.md,
"All texts in the repository ... are English"). The LHA additionally
holds the drawer `Extras` (Q5). The test library `testlib` is test
infrastructure (`docs/libs/variants.md`: "no part of `acidlibs` or
`deflibs`") and stays out; the userlib `literallib.obj` is for the
original blitz2 (its library is already in the port's `acidlibs`) and
stays out.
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
task 1.4). The matrix gave Decide; the user answered "D9 yes" (below):
the release waits for the check.

## Risks / Trade-offs

- [The A500 with 1 MB does not start the port] → measured in D6; the
  ReadMe names the real requirement.
- [The ADF does not fit once Q1 and Q3 add files] → the target fails with
  the missing blocks (spec); about 615 KB of 880 KB are used by the four
  files, so `defaultdbug` (about 32 KB) and the icons fit; the RWE userlibs
  (about 630 KB) do not and are in the LHA only (Q5).
- [`defaultdbug` does not build with the port's `blitz2`, or not under
  volamos] → the emulator is the build path of the target (Q1); if
  neither works, the coordinator takes it to the user (the answer to Q1
  assumes it builds).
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
`blitz2` under volamos (the compile path of change `volamos-compile-only`),
else in the emulator, and stages it. The release emulator check runs a
program with a runtime error from the editor and sees the debugger. This
resolves the contradiction between the decision of 2026-11-06 (TODO.md)
and rule (2): the source is then in git, not fetched.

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
(and `-eval`, `-ahi`), built from `build/amiga/blitz2/variants/rwe-1999*/`;
the site's how-to "Install the RWE userlibs" is their instruction. The
ADF is the 2.10 set; the ADF and the LHA therefore differ by exactly the
drawer `Extras`.

**Q6 (b)+(c): installation.** A drawer to copy and the ReadMe's steps,
plus an AmigaDOS script `Install` (`.key DEST/A`; `MakeDir`, `Copy`,
`Search` for an existing `Assign Blitz2:` line, `Echo >> S:User-Startup`
on 2.0 and later, on 1.3 the line is printed for the user) and an
Installer script `Install-Installer` for users who have Commodore's
Installer. No Installer binary is shipped. The planner read rule 6 (D-002:
"build, tests and tools") as not covering the scripts, which are files of
the product that run on the Amiga; the user chose (b) and (c) on that
basis. `Install` is tested in the emulator on both machines into `TEST:`
with `S:` assigned to a copy in `TEST:`; `Install-Installer` on the A1200
session only, which has the Installer of Workbench 3.1 (`Utilities/Installer`
44.10), and only as far as that Installer can be run unattended; where it
cannot, the coordinator is told and the script is named untested in the
ReadMe. The `Install` script copies the drawer including `Extras`.

**Q7 (a): `Blitz2:` only.** The ReadMe says that sources which name
`Blitzlibs:` need that assign to the user's own copy of those files.

**Q8 (c): the version `2.10-c1`.** The release version is `2.10-c1`
(a version tied to the original); package names `bb2c-2.10-c1.adf` and
`.lha`, tag `v2.10-c1`. `project(VERSION)` takes only numeric
components, so the release string is a CMake variable of its own that
`cmake/release.cmake`, the ReadMe and the programs use. With the
follow-up "$VER mit 2.10-c1": `blitz2` and `ted` get a `$VER:` string
with that version (the form `$VER: blitz2 2.10-c1`; the planner's
reading: no build-date field, as `__DATE__` would make the build
irreproducible), so AmigaDOS `Version` names the release. The programs
change on purpose (rule 3: `-DPREV_INTENDED`, named in the commit message);
every file they write, `acidlibs` and `deflibs` stay byte-identical. The
version requester keeps "2.10". The strings are a program change, not
documentation: this change plans it; the implementer does it (group 2).

**Q9 (b): a manual smoke check.** Listed in `docs/release.md` as a release
step: the ADF on vAmigaWeb (or vAmiga / Denise) with the user's Kickstart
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
