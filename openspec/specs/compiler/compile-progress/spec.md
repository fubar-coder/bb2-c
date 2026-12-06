# compiler/compile-progress Specification

## Purpose
Says how the progress of a compile started from the editor is shown:
the compiler reports how far it is, the editor draws the progress bar
on its own screen, and neither side relies on a feature the other side
may not have (the original TED, the original compiler, the headless
editor stub of the tests).

## Requirements

### Requirement: The compiler reports progress and never draws into the editor's bitmap
While compiling from the editor, blitz2-c SHALL report its progress
through the editor's progress service: the position of the main bar at
every line where it advances, and for each include nesting level from 1
to 3 the position of its bar at every line read from an include.
blitz2-c SHALL NOT write into the editor's bitmap at any time.

#### Scenario: Compile from TED-C
- **WHEN** a program is compiled from TED-C
- **THEN** the compiler reports the main bar and the include bars through the progress service, and no byte of the screen's bitmap is written by the compiler

#### Scenario: Wide screen
- **WHEN** blitz2-c compiles from an editor whose screen has 3641 or more bytes per bitplane row
- **THEN** no memory before or after the editor's bitmap is written by the compiler

### Requirement: The editor draws the progress bar only on its open, shown screen
TED-C SHALL draw the progress bar in response to the progress call,
through its screen's RastPort, and only while its screen is open and
shown; a report that arrives while the screen is closed or not shown
SHALL be ignored without error. The bar SHALL look as the original
compiler's racing stripe does on the same screen: the main bar along the
top and bottom line of the title area, the include bars on the lines
inside it, in steps of 8 pixels, up to the same right end.

#### Scenario: Same look as the original
- **WHEN** the same program is compiled once from the original TED with the original compiler (R5) and once from TED-C (Cc)
- **THEN** the screen after the compile is the same in both runs

#### Scenario: Screen closed
- **WHEN** the compiler reports progress while TED-C's screen is closed
- **THEN** nothing is drawn, nothing outside TED's data is written, and the compile goes on

### Requirement: The progress display changes no result
The way progress is shown SHALL NOT change the executables the compiler
writes, the files TED writes or any library file.

#### Scenario: Executables unchanged
- **WHEN** the corpus and the CD are compiled with blitz2-c before and after this change
- **THEN** every executable is byte-identical
