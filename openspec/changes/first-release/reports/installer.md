# Install-Installer with the Installer of Workbench 3.1 (task 4.5)

2026-12-13, the A1200 machine (Kickstart and Workbench 3.1,
`SYS:Utilities/Installer`, `$VER: installer 44.10 (1.10.99)`), the
packages of the release target in `DF0:` (work disk) and `DF1:` (Extras
disk) as read-only images, `S:` assigned to `TEST:s` with copies of
`SYS:S/#?`, `T:` and `ENV:` in `RAM:`. One-off sessions with `amiga_run`,
not committed.

## The options

The template of the Installer 44.10 (from the binary, read with
`hdftool cat`): `SCRIPT`, `APPNAME`, `MINUSER`, `DEFUSER`, `LOGFILE`,
`LANGUAGE`, `NOPRETEND`, `NOLOG`, `NOPRINT`. Started as

```
Cd BB2C:
Run >NIL: SYS:Utilities/Installer SCRIPT BB2C:Install-Installer APPNAME Blitz2 MINUSER NOVICE DEFUSER NOVICE NOPRETEND NOLOG
```

it opens its first window ("Welcome to the Blitz2 installation utility
... Set Installation Mode", the buttons Proceed With Install, Abort
Install, About..., Help...) and waits there: no option skips this window,
so **the Installer cannot be run unattended**. NOVICE ("the installer
proceeds entirely automatically ... You may still be requested to insert
disks or perform other actions", its help text) applies only after it.

## Driven further (memdrv)

With synthetic GADGETUP messages of `memdrv` (`tests/memory/memdrv.c`,
step `gadget`; the gadget IDs read with its step `windows`: 1 About, 100
Help, 91 Abort, 90 Proceed With Install):

1. Proceed (90): the Installer copies the drawer it was started from into
   `TEST:Blitz2` (`@default-dest` was `TEST:`, the volume with the most
   room): `acidlibs`, `blitz2`, `blitz2.info`, `defaultdbug`, `deflibs`,
   `Install`, `Install-Installer`, `LICENSE`, `ReadMe`, `ReadMe.info`,
   `RUNTIME-LIBRARY-EXCEPTION`, `ted` and the drawer `userlibs`; `askbool`
   takes its default (yes) and `askdisk` finds `BB2C-Extras` in `DF1:`;
   `blitz2-compiler` is copied from it into `TEST:Blitz2`.
2. Then a system request "Volume Workbench3.1 is write protected" (Retry,
   Cancel) stops it. The Workbench hardfile of the emulator tests is
   read-only by design; which file the Installer wanted to write there
   was not found (not `S:`, which was in `TEST:`; `T:` and `ENV:` were in
   `RAM:`). Cancel leads to "Are you sure you want to abort?"; the step
   `startup` (the `Assign Blitz2:` entry in `S:User-Startup`) was not
   reached: `TEST:s/User-Startup` stayed unchanged.

## Result

* Not unattended: the Installer needs its first window answered.
* What ran (driven): the copy of the work disk and of `blitz2-compiler`
  from the Extras disk, with the paths the script computes.
* Not checked in the emulator: the `startup` entry and the end of the
  script (`exit`).

So the ReadMe names `Install-Installer` as not tested in the emulator
(`cmake/release/ReadMe.in`, "Installation on a hard disk", item 3), and
the coordinator is told (task 4.5). The AmigaDOS script `Install` is
tested on both machines (`release_install_a500`, `release_install_a1200`);
on 1.3 its printed line was also checked once by the screenshot of a
session that ended in its time limit: "AmigaOS 1.3: add this line to
S:Startup-Sequence (before LoadWB):" and "  Assign Blitz2: TEST:Blitz2".
