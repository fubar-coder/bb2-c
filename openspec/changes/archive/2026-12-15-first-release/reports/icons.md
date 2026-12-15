# The icons of the packages (tasks 2.7 and 2.10, Q3, the user's Amiberry test)

2026-12-13. `blitz2.info` is the original tool icon, copied unchanged.
The other icons are made in the build by `tools/wbicon`
(`cmake/release/pack.cmake`, the list "the icons"): `ReadMe.info`,
`Examples.info` and the two `Disk.info` drawn for the port (`wbicon draw`
from the pixel grids of `cmake/release/icons/`; the user's decision,
design "Later decisions"), `Install.info`, `Install-Shell.info` and the
examples' icons with the gadget and the image (46 x 23, 2 planes) of an
original icon (`wbicon make`: the ReadMe icon
`archive/sources/ted-1.1/README.info` for the scripts, the source icon
`src.info` for the examples; both show a computer). The user's Amiberry
test found that the original `ReadMe.info` (default tool `blitz2:blitz2`)
cannot open the ReadMe before the installation ("Please insert volume
blitz2"), that the install scripts and the Extras disk showed no icons on
the Workbench, and asked for `Disk.info` on both disks.

| Icon | Where | Type | Image | Default tool | Tool types | Position | Size |
|---|---|---|---|---|---|---|---:|
| `blitz2.info` | work disk, LHA | 3 tool (unchanged `archive/sources/blitz2-1.95/obj.info`) | the BB2 icon, 46 x 23 | none | none | 18,14 | 383 |
| `ReadMe.info` | both disks, LHA | 4 project | `text.txt`, 25 x 20; selected: complemented | `SYS:Utilities/More` | none | 92,17 | 281 |
| `Install.info` | work disk, LHA | 4 project | the original ReadMe icon's, 46 x 23 | `SYS:Utilities/Installer` | `APPNAME=Blitz Basic 2` | 166,14 | 432 |
| `Install-Shell.info` | work disk, LHA | 4 project | the original ReadMe icon's, 46 x 23 | `C:IconX` | `DELAY=750` | 250,14 | 404 |
| `Examples.info` | work disk, LHA | 2 drawer, with a drawer window 50,30, 400 x 120 | `drawer.txt`, 50 x 21; selected: `drawer-open.txt` | none | none | 334,16 | 846 |
| `Disk.info` | work disk | 1 disk, with a drawer window 50,30, 400 x 120 | `disk.txt`, 56 x 30; selected: complemented | `SYS:System/DiskCopy` | none | Workbench places it | 658 |
| `Disk.info` | Extras disk | the same | `disk-extras.txt`, 56 x 30 | the same | none | the same | 658 |

No `Disk.info` in the LHA (a disk icon in a drawer means nothing). The
positions put the icons in one row whose names stand on one line: an icon
lower than 23 rows is placed lower by the difference. The drawer
`Blitz2` that the Installer makes on the hard disk keeps the system's
default drawer icon (`(infos)`).

## The icons drawn for the port

Each drawn image is a text file in `cmake/release/icons/`, one character
per pixel (`.` pen 0, the background; `1`, `2`, `3` the pens), comments
after `;`. `wbicon draw` (`wbicon_grid_image` in `tools/lib/wbicon`)
refuses a grid with a row of another width or an unknown character and
names the line and column; the icon gets a gadget of the image's size
(the height one more, as in the original icons), highlighted by the
second image or by complementing. Nothing in them comes from Commodore's
icons; the disk label is the BB2 icon's own image.

The 4 pens are the Workbench's: on 1.3 blue (0), white (1), black (2),
orange (3); on 3.1 grey (0), black (1), white (2), blue (3). Pens 1 and
2 swap, so no 2-plane icon looks the same on both. The drawn icons follow
the original BB2 icons (outlines pen 1, surfaces pen 2, details pen 3),
so they change with `blitz2.info` and each part stands out on blue and on
grey:

* **`ReadMe.info`** (25 x 20): a sheet with seven lines of text and a
  folded top right corner. On 1.3 a black sheet with a white outline,
  white lines of text and an orange fold; on 3.1 a white sheet with a
  black outline and black lines and a blue fold, the usual look of a
  text icon. Selected (complemented): on 1.3 a white sheet with black
  text on orange, on 3.1 a black sheet on blue.
* **`Examples.info`** (50 x 21): a filing cabinet seen from the front
  left, its top lit, a drawer front with a handle. Selected, the second
  image: the drawer pulled out towards the viewer, with cards standing in
  it, the cabinet in the same place. On 1.3 black faces with white edges
  and an orange top and handle; on 3.1 white faces with black edges and
  a blue top and handle.
* **`Disk.info`** (56 x 30): a 3.5" floppy (cut corner, shutter with its
  window) whose label shows the BB2 icon's image unchanged (the running
  figure with the speed lines; `blitz2.info` rows 2 to 20, columns 1 to
  44, at 5,9; `release_packages` compares the pixels), so it is a disk
  and not the program icon. On 1.3 a black disk with a white edge, an
  orange shutter and the figure on blue; on 3.1 a white disk with a black
  edge, a blue shutter and the figure on grey, as `blitz2.info` shows it.
  The Extras disk's floppy has an orange (1.3) / blue (3.1) plus left of
  the shutter.

`Install.info` and `Install-Shell.info` keep the original ReadMe icon's
image (a computer) rather than the text icon: the scripts set the program
up, and the icons keep them apart from the ReadMe.

Seen in the emulator (2026-12-13, one-off sessions with `amiga_run`: the
release ADFs in `DF0:` and `DF1:`, `LoadWB`, a throw-away program that
draws each icon's image and its selected image with `DrawImage` in a
window on the Workbench screen): on the A500 with Workbench 1.3 and on
the A1200 with Workbench 3.1 every icon reads clearly; on 3.1 the
Workbench showed the work disk's icon `BB2C` itself on its window. The
disk icon is larger than the others (the BB2 image needs 19 rows on its
label).

The icons are in the format of AmigaOS 1.3 (gadget UserData 0), which
every later Workbench reads; stack 0 (the tool's default) except
`Install.info` (16384 for the Installer). The disks: the work disk 143,
the Extras disk 1167 of 1756 blocks free.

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

## The drawer icon of Install-Shell (2026-12-14)

User's install test: "Das Install-Shell-Script legt kein Icon für das
Zielverzeichnis an." An AmigaDOS script cannot ask `icon.library` for the
default drawer icon, so the work disk (and the LHA's `Blitz2/`) holds the
file `DrawerIcon`, a drawer icon drawn like `Examples.info` (`drawer.txt`,
selected `drawer-open.txt`, its own drawer window 50,30, 400 x 120, no
position), and `Install-Shell` copies it as `DEST.info` (beside the drawer,
not inside it) unless that icon exists, then deletes the copy in `DEST`
(`Install` deletes it too). The name has no `.info`, so Workbench shows no
stray icon on the disk. `release_install_*` check that `TEST:Blitz2.info`
is a drawer icon; the host check of the packages lists `DrawerIcon`.
