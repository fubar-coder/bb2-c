# Spec Delta

## MODIFIED Requirements

### Requirement: The overview lists the fixed original bugs
The page "Important Fixes & Breaking Changes" under `compared-with-original/` SHALL show one table row per fixed original bug that a program or its author can notice in the language, the compiler's results or a library, and only those.

#### Scenario: A row
- **WHEN** the data file has an entry for #421 with severity 1, library `polylib`, the commands `RenderToBitmap, RenderPoly` and a `short`
- **THEN** the table has a row with level 1, the topic, the component `polylib`, the two commands and the `short` sentence linking to its section, and the link to issue 421

#### Scenario: A kept bug
- **WHEN** an issue is a bug not fixed yet or a deviation of kind D
- **THEN** it has no row

#### Scenario: A fix in TED
- **WHEN** an issue is a fix of the editor, or a fix without a visible effect
- **THEN** it has no row, no entry on a page of fixed bugs and no `notRows` entry

### Requirement: The detail pages stay
The pages of fixed original bugs SHALL be pages directly under
`compared-with-original/`: `language`, `expressions` (with its sub-pages
`type-system` and `type-system-changes`), `compiled-programs` and
`libraries` (with its groups `commands/`, `userlibs/` and `amigaos`). There
SHALL be no `editor` page, no `running-blitz2` page, no `fixed-bugs/` and no
`new-errors/` section.

#### Scenario: Detail link
- **WHEN** a row has the page `libraries/commands/datelib` and the anchor `date-after-leap-year`
- **THEN** that heading id exists on the page `compared-with-original/libraries/commands/datelib`

#### Scenario: The old editor URL
- **WHEN** a reader opens `/docs/compared-with-original/editor/`
- **THEN** the page forwards to `extensions`, which holds the editor's extensions

#### Scenario: The old page Running blitz2
- **WHEN** a reader opens `/docs/compared-with-original/running-blitz2/`
- **THEN** the page forwards to `language`, which holds its one remaining fix, and its anchor of the debugger module forwards to `extensions`

### Requirement: Five severity levels
Every row SHALL have exactly one of five severities. Levels 1 to 4 answer
whether a program that ran correctly with the original can behave
differently with the port, and how hard that is to notice beforehand: 1,
changes results; 2, noticeable change; 3, new runtime error; 4, new
compile-time error. Level 5 is "Now works".

#### Scenario: Level 1
- **WHEN** a correct program produces a different result that matters with the fix (computed values, file contents, control flow, what it draws or prints, or a stop)
- **THEN** the row has severity 1

#### Scenario: Level 2
- **WHEN** a correct program still does its job with the fix, but something a user may notice differs (sound, timing, display details, the order or form of output)
- **THEN** the row has severity 2

#### Scenario: Levels 3 to 5
- **WHEN** a fix only turns a program that went wrong into a runtime error, a source the original compiled wrongly into a compile error, or makes something work that failed with the original and cannot affect a program that never met the bug
- **THEN** the row has severity 3, 4 or 5 respectively, and level 5 is named "Now works"

#### Scenario: Order without JavaScript
- **WHEN** the page is shown with JavaScript off
- **THEN** the rows are in the initial order and nothing is hidden

#### Scenario: The warning box
- **WHEN** the data file has rows of levels 1 and 2 without `highlight`
- **THEN** the warning box does not list them, and its last sentence counts them with the other rows of levels 1 and 2

#### Scenario: A fix without a visible effect
- **WHEN** a fix only closes a leak, frees with the right size or matters only under out of memory
- **THEN** it has no row and no level

### Requirement: A moved entry is found by its anchor
An entry that went to another page than the alias names SHALL be listed in the front matter `anchorMoves` of the alias's page, by its anchor, and a link to that anchor SHALL go to that page. An `anchorMoves` that names a page that does not exist SHALL fail the build.

#### Scenario: A moved entry
- **WHEN** the page `language` has `anchorMoves` with an anchor that names `compiled-programs` and a reader opens its alias with that anchor
- **THEN** the reader is forwarded to the page `compiled-programs` with that anchor

### Requirement: Component and fix of a row
The component of a row SHALL be derived from its `library`: `blitz2` for the compiler, the library's name for a command library or an RWE userlib, the AmigaOS library it opens (such as `exec.library`) for a library of the AmigaOS calls. The fix SHALL be the row's commands, if any, and its `short` sentence, which links to the detail section of the fix.

#### Scenario: A library of the AmigaOS calls
- **WHEN** a row's page is `libraries/amigaos` and its `library` is a deflibs library that opens `exec.library`
- **THEN** its component is `exec.library`

#### Scenario: Compiler and editor
- **WHEN** a row's `library` is `Compiler`
- **THEN** its component is `blitz2` (a row of the editor no longer exists)

## ADDED Requirements

### Requirement: What gets no row
The overview SHALL have no row for a `DIFF` case, a port bug, an item decided as designed or won't fix, a fix in TED, or a fix without a visible effect (a leak, a wrong free size, a case only under out of memory or a read error, a lock until reboot, a fix of blitz2 as a program or of the debugger). An issue without a row SHALL have no entry on the pages of fixed bugs and no `notRows` entry.

#### Scenario: An issue without a row
- **WHEN** an issue has no row
- **THEN** it has no entry on the pages of fixed bugs and no `notRows` entry

### Requirement: A row's fields and source
A row SHALL have a level, a topic, a component, a fix and a link to the issue. The rows SHALL come from one data file with one entry per row, each with the required field `short`; the page SHALL contain no row text of its own.

#### Scenario: A row's source
- **WHEN** the page is built
- **THEN** every row comes from an entry of the data file, whose `short` is required

### Requirement: Detail pages and row links
The detail pages SHALL stay the detail articles and SHALL link to the overview; a row's link SHALL lead to the section or list section of its fix, named by the row's `page` (relative to `compared-with-original/`) and `anchor`.

#### Scenario: A detail page
- **WHEN** a page of fixed original bugs is built
- **THEN** it links to the overview

### Requirement: Level 5 is "Now works"
Level 5, "Now works", says: "Something that failed with
the original, such as a crash, a hang or a wrong result, now works. A
program that never met the bug behaves as before." Level 5 SHALL never be
able to affect a program negatively.

#### Scenario: A program that never met the bug
- **WHEN** a row has level 5
- **THEN** a program that never met the bug behaves as before

### Requirement: The page explains the levels
The page SHALL explain the levels above the table. The initial order SHALL be by severity, then by issue number.

#### Scenario: The levels and the order
- **WHEN** the page is shown
- **THEN** the levels are explained above the table and the rows are ordered by severity, then by issue number
