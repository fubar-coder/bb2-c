# Spec Delta

## MODIFIED Requirements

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

## REMOVED Requirements

### Requirement: The compiler uses the call only when the editor announces it
**Reason**: The `comdata` interface is removed from the port (decisions repository, `rounds/first-release/decisions.md`, entry "2026-12-06 Architecture: compiler as a static library, three programs, comdata removed"); the compiler is linked into its editor, so the progress service is always there and nothing is announced.
**Migration**: None; the compiler calls the progress service of the program it is linked into (TED-C, or the test program `tedstub-c`).

### Requirement: TED-C keeps the original interface for the original compiler
**Reason**: TED-C no longer runs under the original compiler; the pairing C5 is removed without replacement (entry "2026-12-06 Architecture: plan first; the ted_ab cross tests go").
**Migration**: None; the original compiler's racing stripe is seen with the original TED (R5).
