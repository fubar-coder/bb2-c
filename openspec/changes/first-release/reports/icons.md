# The icons of the packages (task 2.7, Q3, the user's Amiberry test)

2026-12-13. `blitz2.info` is the original tool icon, copied unchanged; the
other icons are made in the build by `tools/wbicon` (`wbicon make`,
`cmake/release/pack.cmake`, the list "the icons") with the gadget and
the image (46 x 23, 2 planes) of the original ReadMe icon
`archive/sources/ted-1.1/README.info`. The archive has no disk icon and
no icon for a script of its own, so every new icon shows that image.
The user's Amiberry test found that the original `ReadMe.info` (default
tool `blitz2:blitz2`) cannot open the ReadMe before the installation
("Please insert volume blitz2"), that the install scripts and the Extras
disk showed no icons on the Workbench, and asked for `Disk.info` on both
disks (design, "Later decisions").

| Icon | Where | Type | Default tool | Tool types | Position | Size |
|---|---|---|---|---|---|---:|
| `blitz2.info` | work disk, LHA | 3 tool (unchanged `archive/sources/blitz2-1.95/obj.info`) | none | none | 18,14 | 383 |
| `ReadMe.info` | both disks, LHA | 4 project | `SYS:Utilities/More` | none | 92,14 (the original's) | 397 |
| `Install.info` | work disk, LHA | 4 project | `SYS:Utilities/Installer` | `APPNAME=Blitz Basic 2` | 166,14 | 432 |
| `Install-Shell.info` | work disk, LHA | 4 project | `C:IconX` | `DELAY=750` | 250,14 | 404 |
| `Disk.info` | both disks (not the LHA: a disk icon in a drawer means nothing) | 1 disk, with a drawer window 50,30, 400 x 120 | `SYS:System/DiskCopy` | none | Workbench places it | 454 |

The icons are in the format of AmigaOS 1.3 (gadget UserData 0), which
every later Workbench reads; stack 0 (the tool's default) except
`Install.info` (16384 for the Installer).

## The default tools on the Workbench

Read on the emulator's hardfiles with `hdftool list`, and checked again
by `release_install_a500` and `release_install_a1200` (`If EXISTS` in the
session):

| Tool | Workbench 1.3 (`workbench-135.hdf`) | Workbench 3.1 (`workbench-311.hdf`) |
|---|---|---|
| `SYS:Utilities/More` | yes | yes |
| `SYS:System/DiskCopy` | yes (also the default tool of its own `Disk.info`) | yes (the same) |
| `C:IconX` | yes | yes |
| `SYS:Utilities/Installer` | no (the Installer comes with 2.1) | yes (44.10) |

## Read by icon.library

`memdrv`'s step `icon` (`GetDiskObject`) reads every icon of both disks
on Kickstart/Workbench 1.3 and 3.1 with the type and default tool of the
table (`release_install_*`, the file `icons.log` of the session).
`release_install_icon_broken` (the original `ReadMe.info` on the work
disk) fails with its default tool `blitz2:blitz2`.

## Started as Workbench starts them

`memdrv`'s step `wbrun` starts an icon's default tool as Workbench does
(the tool loaded, a process with the icon's stack, a `WBStartup` message
with the tool and the project). IconX on 1.3 and 3.1 runs `Install-Shell`
with the icon's drawer (`BB2C:`) as the current directory and passes the
path of a second icon as the argument (`release_install_*` install into
`TEST:Blitz2` that way); without a second icon the argument is empty, and
the window closes `DELAY` ticks (1/50 s) after the script, about 2.5 s
without the tool type. The Installer of 3.1 runs `Install` from its icon
(`release_installer_a1200`; `reports/installer.md`). `More` and
`DiskCopy` are not started by a test.
