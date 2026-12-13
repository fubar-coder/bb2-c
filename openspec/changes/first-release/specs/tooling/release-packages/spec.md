# tooling/release-packages

## Purpose

The release packages of the port: what they contain, that they are built
from this repository alone, outside the default build, and the formats
(ADF, LHA) an Amiga user unpacks or mounts.

## ADDED Requirements

### Requirement: The release target is outside the default build
The build SHALL provide a target `release-packages` that is not part of the default target (`ALL`). It SHALL depend on the build results it packs, so that it builds them first. The default build SHALL not need the programs only the release target uses (`lha`).

#### Scenario: Default build without the release
- **WHEN** `cmake --build --preset amiga` runs
- **THEN** no package is written and `lha` is not called

#### Scenario: The release target
- **WHEN** `cmake --build --preset amiga --target release-packages` runs
- **THEN** `build/amiga/release/` holds the work disk ADF, the Extras disk ADF and the LHA archive of the version, each with a `.sha256` file next to it

### Requirement: Only what this repository builds without a fetch
The packages SHALL contain only files built or held by this repository without `cmake/fetch-originals.cmake` (the source of `defaultdbug` is held in git, `archive/sources/dhandler-2.10/`): no file under a fetched directory of `archive/`, no file built from fetched material, and no file of the CD "Ultimate Blitz Basic 2.1". The release target SHALL fail when an input file of the staging lies under a fetched directory.

#### Scenario: A clean clone
- **WHEN** the release target runs in a fresh clone in which `cmake/fetch-originals.cmake` never ran
- **THEN** it builds all three packages, and they are byte-identical in contents (the files, not the archive headers) to the packages of a checkout with the fetched material

#### Scenario: A fetched input
- **WHEN** a staging rule names a file under `archive/cd/` or another fetched directory
- **THEN** the target fails with a message that names the file

### Requirement: The work disk
The work disk SHALL hold, in its root, the files a session with the editor reads and the files of the installation: `blitz2`, `ted`, `acidlibs` and `deflibs` of the default variant, `defaultdbug` built from `archive/sources/dhandler-2.10/`, an empty drawer `userlibs`, `LICENSE`, `RUNTIME-LIBRARY-EXCEPTION`, `ReadMe`, `Install` (the Installer script), `Install-Shell` (the AmigaDOS script) and the icons `Disk.info`, `blitz2.info`, `ReadMe.info`, `Install.info` and `Install-Shell.info`.

#### Scenario: A compile from the editor needs only the work disk
- **WHEN** the list of files of the work disk is read
- **THEN** it holds `ted`, `acidlibs`, `deflibs`, `defaultdbug` and `userlibs`, the files blitz2 and TED read during a session

### Requirement: The examples on the work disk
The work disk SHALL hold a drawer `Examples` with its icon `Examples.info`: the example programs written for the port (`examples/`), each tokenised as TED saves it, with a project icon that opens it in blitz2.

#### Scenario: The examples
- **WHEN** the drawer `Examples` of the work disk is read
- **THEN** it holds each example as `NAME.bb2` with a project icon `NAME.bb2.info` whose default tool is `blitz2:blitz2`, and nothing else

### Requirement: The Extras disk
The Extras disk SHALL hold, in its root, `blitz2-compiler`, `LICENSE`, `RUNTIME-LIBRARY-EXCEPTION`, `ReadMe` and the icons `Disk.info` and `ReadMe.info`.

#### Scenario: The command-line compiler
- **WHEN** the list of files of the Extras disk is read
- **THEN** it holds `blitz2-compiler` and the licence files, and none of `blitz2`, `ted`, `acidlibs`, `deflibs`, `defaultdbug`

### Requirement: The LHA archive holds the files of both disks
The LHA archive SHALL hold the drawer `Blitz2/` with the files of the work disk except `Disk.info` and `blitz2-compiler`, and the drawer `Blitz2/Extras/` (next requirement).

#### Scenario: The packages agree
- **WHEN** the three packages are unpacked on the host
- **THEN** the files of `Blitz2/` in the LHA are the files of the work disk without `Disk.info` plus `blitz2-compiler`, each byte-identical to the file of the same name on the disks and to the staged file, and `blitz2`, `ted`, `blitz2-compiler`, `acidlibs`, `deflibs` are byte-identical to `build/amiga/blitz2/`

### Requirement: The LHA archive also holds the RWE userlibs
The LHA archive SHALL additionally hold the drawer `Blitz2/Extras/` with the RWE userlib variants (`rwe-1999`, `rwe-1999-eval`, `rwe-1999-ahi`) built by this repository; the ADFs SHALL not.

#### Scenario: The ADFs have no Extras drawer
- **WHEN** `hdftool list` reads either ADF
- **THEN** it shows no `Extras` drawer and no RWE file

### Requirement: The read-me names the disks and the assign
`ReadMe` SHALL be English and SHALL name the version, the two disks and what each holds, the `Blitz2:` assign (`Assign Blitz2: BB2C:` for the floppy), that a compile reads `Blitz2:`, how to run `blitz2-compiler`, the requirements as the release checks measured them, where the sources and the documentation are, how to install, the LHA's drawer `Extras`, the drawer `Examples`, and what the release does not contain.

#### Scenario: The read-me
- **WHEN** `ReadMe` of a package is read
- **THEN** it is English and names the version, the two disks and what each holds, the `Blitz2:` assign (the only one the programs need; `Assign Blitz2: BB2C:` for the floppy), that a compile reads `Blitz2:` (with one drive AmigaOS asks for the work disk at every compile), how to run `blitz2-compiler` from the Extras disk or after copying it, the requirements as the release checks measured them, the address of the sources of this version and of the documentation, how to install (the drawer, `Install`, `Install-Shell`), the LHA's drawer `Extras`, the drawer `Examples` with the port's own examples, and what the release does not contain (online help, the original examples, the AB3 mode)

### Requirement: What the packages leave out
The packages SHALL not contain `blitz2-ab3`, `ab3cli`, `tedstub-c`, an AB3 or other library variant outside `Blitz2/Extras/`, a test library, the online help (`help`, `help.dat`), the original examples (of the Blitz Basic 2 disks or the CD; the drawer `Examples` holds only examples written for the port) or a Commodore program (the Installer).

#### Scenario: Nothing of AB3
- **WHEN** the list of files of a package is read
- **THEN** it has no `blitz2-ab3`, `ab3cli` and no AB3 library variant

#### Scenario: Nothing of the CD
- **WHEN** the list of files of a package is read
- **THEN** it holds no file of the CD "Ultimate Blitz Basic 2.1" and no Workbench system file

### Requirement: The Install-Shell script
The `Install-Shell` script SHALL be an AmigaDOS script that copies the drawer it is started from to a destination, started from the work disk also `blitz2-compiler` from the Extras disk (volume `BB2C-Extras`; when the user cancels the request for that disk, it says so and goes on), and adds one `Assign Blitz2:` line to `S:User-Startup` on AmigaOS 2.0 and later unless it is there already; on 1.3 it prints the line instead of editing `S:Startup-Sequence`.

#### Scenario: Install-Shell run twice
- **WHEN** `Install-Shell` runs twice on AmigaOS 2.0 or later
- **THEN** `S:User-Startup` holds exactly one `Assign Blitz2:` line

#### Scenario: Install-Shell from the work disk
- **WHEN** `Install-Shell` runs from the work disk with the Extras disk in a drive
- **THEN** the destination holds the files of the work disk and `blitz2-compiler`

### Requirement: An Installer script without the Installer
`Install` SHALL be a script for Commodore's Installer with the steps of `Install-Shell`. No Installer program SHALL be part of a package.

#### Scenario: No Installer program
- **WHEN** the list of files of a package is read
- **THEN** it holds `Install` and no file named `Installer`

### Requirement: The release version and the version strings
The release version SHALL be one value of the build (`2.10-c1` for the first release) that names the packages (`bb2c-VERSION.adf`, `bb2c-VERSION-extras.adf`, `bb2c-VERSION.lha`), the `ReadMe` and the `$VER:` strings of `blitz2` and `ted` (`$VER: blitz2 2.10-c1`, `$VER: ted 2.10-c1`). The strings SHALL not carry a build date. Adding them changes the programs only; `acidlibs`, `deflibs`, all library files and every file the programs write SHALL stay byte-identical to the previous build.

#### Scenario: The strings
- **WHEN** the built `blitz2` and `ted` are searched for `$VER:`
- **THEN** each holds the string with the release version

### Requirement: The ADFs are OFS floppies for Kickstart 1.3
Each ADF SHALL be a raw image of 901120 bytes (1760 blocks of 512 bytes) with the Original File System (`DOS\0`), readable by Kickstart 1.3 without a mounted handler, and SHALL not be bootable (its boot block holds no code): booting needs a Workbench disk, whose files the release cannot contain.

#### Scenario: The file system checks
- **WHEN** `hdftool check` reads an ADF
- **THEN** it reports no error, and `hdftool info` names `raw`, `DOS\0`, 1760 blocks and the volume of that disk

#### Scenario: Too much for the floppy
- **WHEN** the staged files of a disk do not fit into 1760 blocks
- **THEN** the release target fails and names the disk and the number of blocks missing; no partial ADF is left

### Requirement: The ADFs are reproducible
The volume names SHALL be fixed (`BB2C` for the work disk, `BB2C-Extras` for the Extras disk), the dates SHALL come from the release, not from the host clock, and the same staged files SHALL give the same image.

#### Scenario: Reproducible images
- **WHEN** the release target runs twice on the same commit
- **THEN** the two work disks are byte-identical, and so are the two Extras disks

### Requirement: The LHA archive is readable by Amiga LhA
The LHA archive SHALL be written by the `lha` program of the toolchain (`${AMIGA_TOOLCHAIN_PREFIX}/bin/lha`), with the `-lh5-` method and a header level that the Amiga's LhA reads, its paths below the drawer `Blitz2/`. The release target SHALL fail with a message naming the expected path when that program is missing.

#### Scenario: No lha
- **WHEN** the toolchain directory has no `lha`
- **THEN** configuring succeeds, and the release target fails with a message that names `${AMIGA_TOOLCHAIN_PREFIX}/bin/lha`
