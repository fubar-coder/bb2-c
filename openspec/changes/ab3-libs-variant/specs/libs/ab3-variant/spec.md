## Purpose

Defines the AB3 variant `ab3-3.14` of this repository's libraries: the
command libraries and OS call declarations with AmiBlitz3 v3.14.0's library
numbers and entry order, so that a token of AmiBlitz3 names the same command
in the variant, and the committed order list that sets that order and its
checks.

## ADDED Requirements

### Requirement: The variant is built with AmiBlitz3's numbering
The build SHALL build the variant `ab3-3.14` (`libs/variants/ab3-3.14/`) to
`variants/ab3-3.14/acidlibs` and `variants/ab3-3.14/deflibs` of the build
directory from this repository's library sources. Every entry it contains
SHALL have the token word (`$8000 + library*128 + entry+1`) that the
command of the same name (compared without case) has in AmiBlitz3
v3.14.0's BigLibs.

#### Scenario: A renumbered library
- **WHEN** the variant's `acidlibs` is listed
- **THEN** `Mid$` (stringfunclib) has library 6 and `ACos` (mathtranslib) library 44, as in AmiBlitz3

#### Scenario: Entries AmiBlitz3 moved
- **WHEN** the variant's tokens are compared with AmiBlitz3 v3.14.0's
- **THEN** `NTSC`, `DispHeight` and `VPos` are in library 188 with environlib's entries, at AmiBlitz3's positions, and `True`, `False`, `QAngle` of vallib 120 at AmiBlitz3's positions

#### Scenario: Token comparison with the fetched BigLibs
- **WHEN** the test of the variant's tokens runs with AmiBlitz3 v3.14.0's BigLibs fetched
- **THEN** every command name of the variant has AmiBlitz3's token word, and the test fails naming each one that does not

#### Scenario: BigLibs not fetched
- **WHEN** that test runs without the fetched files
- **THEN** it reports skipped (77), and the normal build of the variant needs no download

### Requirement: The variant passes the library checks
The variant's files SHALL pass `blitzlib check` and `blitzlib numbers`; a
failed check SHALL leave them unbuilt.

#### Scenario: Check in the build step
- **WHEN** the variant is built
- **THEN** `blitzlib check` and `numbers` run in the step that joins its `acidlibs` and `deflibs`, and a failure leaves no file

### Requirement: Positions the port lacks are placeholders
A position that AmiBlitz3 has inside a library and the port does not fill
SHALL be a nameless entry (as the port's own nameless entries), so that the
entries behind it keep AmiBlitz3's token words. No entry of the variant
SHALL carry a command name that only AmiBlitz3 has.

#### Scenario: A hole in sortlib
- **WHEN** the variant's library 110 is listed
- **THEN** AmiBlitz3's entry the port lacks is a nameless entry and the port's entries behind it have AmiBlitz3's positions

#### Scenario: Placeholder in the token list
- **WHEN** `bbsrc tokens` lists the variant's tokens
- **THEN** a placeholder's token word has no name

### Requirement: Port libraries and entries AmiBlitz3 lacks are left out
A port library or entry that AmiBlitz3 v3.14.0 does not have SHALL not be
in the variant (task decision 2026-12-02, U1 (a)). An entry that AmiBlitz3
has under another name for the same routine SHALL be in the variant under
AmiBlitz3's name. The variant's documentation SHALL list what is left out
and what is renamed.

#### Scenario: A library AmiBlitz3 numbers otherwise
- **WHEN** the variant's `acidlibs` is listed
- **THEN** it has no polylib, crmlib, colorwheellib, xprzmodemlib and no literallib

#### Scenario: A private OS entry
- **WHEN** the variant's `deflibs` is listed
- **THEN** iconlib has no `GetIcon_` and `PutIcon_`, and the entries behind them have AmiBlitz3's positions

#### Scenario: A renamed entry
- **WHEN** the variant's library 141 is listed and `GTGimmeCludge` is the routine AmiBlitz3 calls `GTGZZPosition`
- **THEN** position 32 is named `GTGZZPosition` and has the port's code of `GTGimmeCludge`

### Requirement: The variant keeps the port's parameter forms
Every entry of the variant SHALL have the kind (statement, function), the
parameter forms and the help text of the same entry of the default variant;
only its position and library number SHALL differ. AmiBlitz3's extended
forms SHALL not be in the variant.

#### Scenario: A form AmiBlitz3 extended
- **WHEN** the declaration of `MouseX` in the variant is listed
- **THEN** it has only the port's form without a parameter, not AmiBlitz3's form `[(Port)]`

#### Scenario: Same declarations
- **WHEN** the declarations of the variant's entries are compared with those of the default variant (library numbers and positions masked)
- **THEN** they are equal for every entry

### Requirement: Library 44 is the port's mathtranslib
Library 44 of the variant SHALL be the port's mathtranslib with its
nameless power entry 0, so that the compiler's float power in AB3 mode
(`ext_mathq` = 44) calls the port's power.

#### Scenario: Power entry
- **WHEN** library 44 of the variant is listed
- **THEN** entry 0 is the nameless power entry and entries 1 to 13 are `ACos` to `HTan`

### Requirement: setfpumode does nothing
The system library 65135 (strings2lib) of the variant SHALL have
AmiBlitz3's token range `$C700` to `$C704`; its entry 3 (`$C703`,
`setfpumode`) SHALL return without changing a register the caller keeps
or the FPU state; entries 0 and 1 SHALL be the port's, entries 2 and 4
placeholders.

#### Scenario: Call of setfpumode
- **WHEN** generated code calls `$C703` of the variant
- **THEN** it returns at once and the program goes on unchanged

### Requirement: The order list sets the variant's order
The variant's entry order SHALL come from one committed list
(`libs/variants/ab3-3.14/order.txt`) that names each position of each
library as a port entry, a placeholder or a port entry under AmiBlitz3's
name, and lists the port libraries and entries left out. It SHALL hold no
AmiBlitz3-only command name.

#### Scenario: List content
- **WHEN** the committed list is read
- **THEN** every position of every library of the variant has one line, and no line names a command only AmiBlitz3 has

### Requirement: The order list is generated and checked by a C tool
A host tool written in C SHALL generate the list from AmiBlitz3's BigLibs
and the port's built libraries. The build step of the variant SHALL fail,
naming the entry, when a port library or entry is neither placed nor left
out, when the list names an entry the port lacks, or when its form is
broken. A test with the fetched BigLibs SHALL fail when the list differs
from what the tool generates from them.

#### Scenario: A new port entry
- **WHEN** a commit adds an entry to a port library and the list does not name it
- **THEN** the build step of the variant fails naming the library and the entry, and the default variant is still built

#### Scenario: Stale list
- **WHEN** the committed list differs from the list the tool generates from the fetched BigLibs
- **THEN** the test fails naming the first library and position that differ

#### Scenario: Broken input
- **WHEN** the checks run on a list with a duplicated position, on one with an unknown entry and on one with an AmiBlitz3-only name
- **THEN** each fails (tests with deliberately broken input)

### Requirement: The other variants stay byte-identical
Adding the variant SHALL change no other result: `blitz2/acidlibs`,
`blitz2/deflibs`, every library file of the other variants and of the test
variants, every executable the compilers write and every file TED writes
SHALL stay byte-identical to the `prev` build.

#### Scenario: prev comparison
- **WHEN** `prev_results` runs against the commit before the change
- **THEN** it passes without `PREV_INTENDED`, the variant's files counting as added
