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
- **THEN** `build/amiga/release/` holds the ADF and the LHA archive of the version, each with a `.sha256` file next to it

### Requirement: Only what this repository builds without a fetch
The packages SHALL contain only files built or held by this repository without `cmake/fetch-originals.cmake`: no file under a fetched directory of `archive/`, no file built from fetched material, and no file of the CD "Ultimate Blitz Basic 2.1". The release target SHALL fail when an input file of the staging lies under a fetched directory.

#### Scenario: A clean clone
- **WHEN** the release target runs in a fresh clone in which `cmake/fetch-originals.cmake` never ran
- **THEN** it builds both packages, and they are byte-identical in contents (the files, not the archive headers) to the packages of a checkout with the fetched material

#### Scenario: A fetched input
- **WHEN** a staging rule names a file under `archive/cd/` or another fetched directory
- **THEN** the target fails with a message that names the file

### Requirement: The contents of the packages
The packages SHALL hold one set of files, the directory that `Blitz2:` is assigned to: in the LHA archive below a top-level drawer `Blitz2/`, on the ADF in the root of the volume. The set SHALL be `blitz2`, `ted`, `acidlibs` and `deflibs` of the default variant as the build wrote them, an empty drawer `userlibs`, `LICENSE`, `RUNTIME-LIBRARY-EXCEPTION` and `ReadMe`. It SHALL not contain `blitz2-ab3`, `ab3cli`, another library variant or a test library.

#### Scenario: The ADF and the LHA agree
- **WHEN** both packages are unpacked on the host
- **THEN** they hold the same list of files (relative to `Blitz2/` and to the root of the volume), each byte-identical to the staged file, and `blitz2`, `ted`, `acidlibs`, `deflibs` are byte-identical to `build/amiga/blitz2/`

#### Scenario: Nothing of AB3
- **WHEN** the list of files of a package is read
- **THEN** it has no `blitz2-ab3`, `ab3cli` and no drawer of a library variant

#### Scenario: The read-me
- **WHEN** `ReadMe` of a package is read
- **THEN** it is English and names the version, the `Blitz2:` assign, the requirements as the release checks measured them, the address of the sources of this version and of the documentation, and what the release does not contain

### Requirement: The ADF is an OFS floppy for Kickstart 1.3
The ADF SHALL be a raw image of 901120 bytes (1760 blocks of 512 bytes) with the Original File System (`DOS\0`), readable by Kickstart 1.3 without a mounted handler. Its volume name SHALL be fixed (`BB2C`), its dates SHALL come from the release, not from the host clock, and the same staged files SHALL give the same image. The ADF SHALL not be bootable (its boot block holds no code): booting needs a Workbench disk, whose files the release cannot contain.

#### Scenario: Reproducible image
- **WHEN** the release target runs twice on the same commit
- **THEN** the two ADFs are byte-identical

#### Scenario: The file system checks
- **WHEN** `hdftool check` reads the ADF
- **THEN** it reports no error, and `hdftool info` names `raw`, `DOS\0`, 1760 blocks and the volume `BB2C`

#### Scenario: Too much for the floppy
- **WHEN** the staged files do not fit into 1760 blocks
- **THEN** the release target fails and names the number of blocks missing; no partial ADF is left

### Requirement: The LHA archive is readable by Amiga LhA
The LHA archive SHALL be written by the `lha` program of the toolchain (`${AMIGA_TOOLCHAIN_PREFIX}/bin/lha`), with the `-lh5-` method and a header level that the Amiga's LhA reads, its paths below the drawer `Blitz2/`. The release target SHALL fail with a message naming the expected path when that program is missing.

#### Scenario: No lha
- **WHEN** the toolchain directory has no `lha`
- **THEN** configuring succeeds, and the release target fails with a message that names `${AMIGA_TOOLCHAIN_PREFIX}/bin/lha`
