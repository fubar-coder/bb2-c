# Install with the Installer of Workbench 3.1 (task 4.5)

2026-12-13, the A1200 machine (Kickstart and Workbench 3.1,
`SYS:Utilities/Installer`, `$VER: installer 44.10 (1.10.99)`), the
packages of the release target in `DF0:` (work disk) and `DF1:` (Extras
disk) as read-only images.

## The options

The template of the Installer 44.10 (from the binary, read with
`hdftool cat`): `SCRIPT`, `APPNAME`, `MINUSER`, `DEFUSER`, `LOGFILE`,
`LANGUAGE`, `NOPRETEND`, `NOLOG`, `NOPRINT`. Started from the Shell
(`SYS:Utilities/Installer SCRIPT BB2C:Install APPNAME Blitz2 MINUSER
NOVICE DEFUSER NOVICE NOPRETEND NOLOG`) or from the icon `Install.info`
(default tool `SYS:Utilities/Installer`, tool type `APPNAME=Blitz Basic
2`), it opens its first window (title `Install`: "Welcome to the ...
installation utility ... Set Installation Mode", the gadgets 90 Proceed
With Install, 91 Abort Install, 1 About..., 100 Help...) and waits
there: no option skips this window, so **the Installer cannot be run
unattended**. NOVICE ("the installer proceeds entirely automatically ...
You may still be requested to insert disks or perform other actions",
its help text) applies only after it.

## Driven (memdrv): release_installer_a1200

`memdrv` starts `Install` from its icon as Workbench does (step `wbrun`:
the default tool loaded, a process, a `WBStartup` message with the tool
and `BB2C:Install`) and presses Proceed (gadget 90). In Novice the
Installer then runs without questions:

1. `askdir` takes `@default-dest`, here `TEST:` (the volume with the most
   room); `makedir` with `(infos)` makes `TEST:Blitz2` and its drawer icon
   `TEST:Blitz2.info` (a drawer icon of 3.1's icon.library, 628 bytes).
2. `copyfiles (all)` copies the work disk into `TEST:Blitz2`; the script
   deletes the installation files there again (`Disk.info`, `Install`,
   `Install.info`, `Install-Shell`, `Install-Shell.info`), so the drawer
   holds `acidlibs`, `blitz2`, `blitz2.info`, `defaultdbug`, `deflibs`,
   `LICENSE`, `ReadMe`, `ReadMe.info`, `RUNTIME-LIBRARY-EXCEPTION`, `ted`
   and `userlibs`.
3. `askbool` takes its default (yes), `askdisk` finds `BB2C-Extras` in
   `DF1:`, `blitz2-compiler` is copied into `TEST:Blitz2`.
4. `makeassign` assigns `Blitz2:` to `TEST:Blitz2` at once.
5. `startup` writes the entry into the boot volume's `S:User-Startup`,
   also with `S:` assigned to a drawer in `TEST:` and with `SYS:` a
   multi-assign whose first directory is in `TEST:` (both tried): the
   read-only Workbench hardfile gives the request "... is write
   protected" (Retry, Cancel) in a window titled "Install - Press 'Esc'
   to Abort". `memdrv` presses Cancel; the Installer then shows its last
   window (title `Install`, gadget 90), which `memdrv` closes, and ends.

`release_installer_a1200` checks steps 1 to 4 (the drawer and its icon,
the files against the staged ones, `blitz2-compiler`, the assign) in
about a minute; `release_installer_broken` (an `Install` without
`makeassign`) fails with no assign.

## The startup entry (one-off session, not committed)

With a writable copy of `workbench-311.hdf` in the session's work
directory instead of the shared read-only hardfile, the same run went
through to the Installer's end without a further question and appended
to `SYS:S/User-Startup`:

```
;BEGIN Blitz2
Assign Blitz2: "TEST:Blitz2"
;END Blitz2
```

The committed test does not do this: the emulator tests write only to
`TEST:` and `RAM:` (CLAUDE.md). So the `startup` entry and the exit
message are checked only by the user's interactive test (task 5.4), and
the ReadMe names `Install` as not tested to its end in the emulator
(`cmake/release/ReadMe.in`, "Installation on a hard disk", item 1). The
AmigaDOS script `Install-Shell` is tested on both machines, in a CLI and
from its icon (`release_install_a500`, `release_install_a1200`).
