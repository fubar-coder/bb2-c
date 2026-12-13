# wbicon

Makes and shows Workbench icons (`.info` files, the `DiskObject` that
`icon.library` reads, AmigaOS 1.3 on). The release's icons are made with
it (`cmake/release/pack.cmake`): the image of an original icon in
`archive/sources/` with another type, default tool and tool types
(`make`), or an image drawn as text, a pixel grid in
`cmake/release/icons/` (`draw`). The logic is `tools/lib/wbicon` (`wbicon.h`, which also describes
the file format), tested by `tools/tests/test_wbicon.cpp`.

## Usage

```
Usage: wbicon [OPTIONS] SUBCOMMAND

Workbench icons (.info files): make one with the image of another or with an
image drawn as text, show one.

OPTIONS:
  -h,     --help              Print this help message and exit

SUBCOMMANDS:
  make                        an icon of a type with the image of another icon
  draw                        an icon of a type with an image drawn as text
  show                        the parts of an icon, one per line
```

### make

```
Usage: wbicon make [OPTIONS] SOURCE OUT

an icon of a type with the image of another icon

POSITIONALS:
  SOURCE TEXT REQUIRED        the icon whose gadget and images are taken
  OUT TEXT REQUIRED           the icon to write

OPTIONS:
  -h,     --help              Print this help message and exit
          --type TEXT:{disk,drawer,tool,project,garbage,device,kick,appicon} REQUIRED 
                              disk, drawer, tool, project, garbage, device, kick, appicon
          --tool TEXT         the default tool (none if not given)
          --tooltype TEXT ... a tool type, in the order given (none if not given)
          --position X Y Excludes: --no-position 
                              the position X Y in the drawer window (else SOURCE's)
          --no-position Excludes: --position 
                              Workbench places the icon itself
          --stack UINT        the stack size (else SOURCE's)

OUT holds SOURCE's gadget and images and no tool window. A disk or drawer icon
gets a drawer window (50,30, 400 x 120) unless SOURCE has one; other types lose
it. Exit status 0 written, 1 SOURCE cannot be read or is no icon, OUT cannot be
written (OUT does not exist afterwards), 2 usage error.
```

`OUT` gets `SOURCE`'s gadget (size, highlighting) and images, unchanged;
the type, the default tool and the tool types are the ones given, nothing
of `SOURCE`'s. The position and the stack size are `SOURCE`'s unless given.
A disk or drawer icon needs a drawer window (Workbench opens it); when
`SOURCE` has none, `make` writes one at 50,30, 400 x 120 pixels on the
Workbench screen. An icon is written in the format of AmigaOS 1.3 (the
gadget's UserData 0), which every later Workbench reads.

### draw

```
Usage: wbicon draw [OPTIONS] IMAGE OUT

an icon of a type with an image drawn as text

POSITIONALS:
  IMAGE TEXT REQUIRED         the image: a pixel grid (below)
  OUT TEXT REQUIRED           the icon to write

OPTIONS:
  -h,     --help              Print this help message and exit
          --selected TEXT     the image of the selected icon, a grid of IMAGE's size (else
                              IMAGE complemented)
          --type TEXT:{disk,drawer,tool,project,garbage,device,kick,appicon} REQUIRED 
                              disk, drawer, tool, project, garbage, device, kick, appicon
          --tool TEXT         the default tool (none if not given)
          --tooltype TEXT ... a tool type, in the order given (none if not given)
          --position X Y Excludes: --no-position 
                              the position X Y in the drawer window (else Workbench places it)
          --no-position Excludes: --position 
                              Workbench places the icon itself
          --stack UINT        the stack size (else 0)

A grid has one character per pixel and one line per row, every row as wide as
the first: . pen 0 (the background: blue on Workbench 1.3, grey on 3.1), 1 pen 1
(white; 3.1 black), 2 pen 2 (black; 3.1 white), 3 pen 3 (orange; 3.1 blue); a
line starting with ; is a comment. The icon has 2 planes and a gadget of the
image's size. A disk or drawer icon gets a drawer window (50,30, 400 x 120).
Exit status 0 written, 1 a grid cannot be read or is none (the message names the
line and the column), OUT cannot be written (OUT does not exist afterwards), 2
usage error.
```

A grid is the image as text, for example (a 6 x 3 image):

```
; a comment
.1111.
122221
.1331.
```

The pens are the Workbench's: their colours differ between Workbench 1.3
and 2.0 on (pens 1 and 2 swap white and black), so an image drawn for both
keeps pen 0 for the background and gives each part a pen that stands out
on blue and on grey. `OUT` gets a gadget of the image's size (its height
one more, as the original icons have it), highlighted with the selected
image or, without one, by complementing the image; position and stack
are those given (else Workbench places the icon, stack 0).

### show

```
Usage: wbicon show [OPTIONS] ICON

the parts of an icon, one per line

POSITIONALS:
  ICON TEXT REQUIRED          the icon file

OPTIONS:
  -h,     --help              Print this help message and exit

Lines: type NAME; tool TEXT (if any); tooltype TEXT (each); position X Y or
position none; stack N; image N WIDTHxHEIGHTxDEPTH (each); drawer LEFT TOP WIDTH
HEIGHT (a drawer window). Exit status 0, 1 ICON cannot be read or is no icon
(the message names the part and its offset), 2 usage error.
```

## Exit codes

* 0 written (`make`, `draw`) or shown (`show`);
* 1 a file cannot be read or is no icon: the message names the part
  (the drawer data, an image, the default tool, a tool type) and its offset;
  a grid is none: the message names the line and the column; or `OUT`
  cannot be written (`OUT` does not exist afterwards);
* 2 usage error.

Icons with parts behind the ones above (NewIcons, the colour icons of
AmigaOS 3.5) are refused: `wbicon` reads the icons of AmigaOS 1.3 to 3.1.

## Callers

* `cmake/release/pack.cmake`: the icons of the release packages
  (`Disk.info`, `ReadMe.info` and `Examples.info` drawn, `Install.info`,
  `Install-Shell.info` and the examples' icons made).
* Tests: `help_wbicon`, `readme_wbicon`, `wbicon_tool` (the tool on files,
  with broken icons and grids) and the snitch program `wbicon`
  (`tools/tests/test_wbicon.cpp`): host tests, registered only in
  `build/amiga/host`; run one with `ctest --test-dir build/amiga/host -R NAME`.

## Example

```
$ build/amiga/host/tools/wbicon/wbicon make archive/sources/ted-1.1/README.info ReadMe.info --type project --tool SYS:Utilities/More
$ build/amiga/host/tools/wbicon/wbicon show ReadMe.info
type project
tool SYS:Utilities/More
position 92 14
stack 0
image 1 46x23x2

$ build/amiga/host/tools/wbicon/wbicon draw cmake/release/icons/drawer.txt Examples.info --type drawer --selected cmake/release/icons/drawer-open.txt
$ build/amiga/host/tools/wbicon/wbicon show Examples.info
type drawer
position none
stack 0
image 1 50x21x2
image 2 50x21x2
drawer 50 30 400 120
```
