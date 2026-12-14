# site/fix-overview Specification

## Purpose
Defines the overview page "Important Fixes & Breaking Changes" of the website: one sortable and filterable table of the fixed original bugs that a program or its author can notice, with level, topic, component and fix, so that a reader with a Blitz Basic 2 program can see which fixes can change that program without reading all the pages of fixed bugs. The site build checks the table against those pages.

## Requirements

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

### Requirement: Links keep the base path
Links of the page to other pages of the site SHALL be written as site
paths (`/docs/...`), to which the site build adds the base, so that they
work under the `/bb2-c/` base; the issue links point to GitHub.

#### Scenario: Built for GitHub Pages
- **WHEN** the site is built with the base URL `https://fubar-coder.github.io/bb2-c/`
- **THEN** every detail link starts with `/bb2-c/docs/compared-with-original/`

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

### Requirement: The overview is checked against the detail pages
The site build SHALL fail, with a message that names the row or issue, when the levels are not the five levels 1 to 5 with name and text; a row lacks a required field (`short` among them); a row's page or anchor does not exist; a severity or topic is invalid or a `highlight` is not a boolean; an issue appears twice; or an issue linked on a page of fixed bugs has no row and is not on the `notRows` list with a reason.

#### Scenario: Missing anchor
- **WHEN** a row names the anchor `#no-such-section`
- **THEN** the build fails and names the row's issue

#### Scenario: Entry without row
- **WHEN** a page of fixed bugs links issue 999 in an entry and the data file has no row or exception for 999
- **THEN** the build fails and names issue 999

#### Scenario: Row without short
- **WHEN** a row has no `short`
- **THEN** the build fails and names the row's issue and the field

#### Scenario: Wrong levels list
- **WHEN** the data file lists only the levels 1 to 4
- **THEN** the build fails and names the levels it found

#### Scenario: Highlight not a boolean
- **WHEN** a row has `highlight: "yes"`
- **THEN** the build fails and names the row's issue and the value

#### Scenario: Deliberately broken input
- **WHEN** the check's test builds a site with a broken data file (missing anchor, wrong levels list, unknown severity, unknown topic, highlight not a boolean, duplicate issue, entry without row, row without `short`)
- **THEN** each case fails with its own message (the tests `site_fixoverview_*`, among them `site_fixoverview_no_short`) and the unbroken data build passes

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

### Requirement: Sorting and filtering of the table
The columns SHALL be Level, Topic, Component, Fix and Issue. With JavaScript (an own small script), the reader SHALL be able to sort by every column and filter by level and topic. Sorting SHALL be operated by keyboard-operable buttons in the headers, which carry `aria-sort`; the table SHALL use `th` with `scope`, and the filters SHALL have labels. A filter SHALL show how many rows are visible, and `?level=` and `?topic=` in the URL SHALL preselect the filters.

#### Scenario: Filter by level
- **WHEN** the reader selects level 1
- **THEN** only the level 1 rows stay visible and the count says so

#### Scenario: Sort by component
- **WHEN** the reader activates the "Component" header button twice
- **THEN** the rows are sorted by component descending and the header has `aria-sort="descending"`

#### Scenario: A filter in the URL
- **WHEN** the page is opened with `?level=3,4`
- **THEN** only the rows of levels 3 and 4 are visible and the count says so

### Requirement: The warning box lists the highlights
A row MAY have the field `highlight`, a boolean. The page SHALL show a
warning box above the levels that lists only the rows with
`highlight: true`, of any level, each with its sentence linking to its
detail section and the link to its issue, in the table's initial order.
The box SHALL end with one sentence that points to the table for all
fixes of levels 1 and 2 and gives their count.

#### Scenario: The highlights
- **WHEN** the data file has 110 rows of levels 1 and 2, eight of them with `highlight: true`
- **THEN** the warning box lists those eight rows and no other, and its last sentence names 110 fixes and links to the table

#### Scenario: A highlighted row of level 2
- **WHEN** a row of level 2 has `highlight: true`
- **THEN** it is in the warning box like a highlighted row of level 1

#### Scenario: A row of level 1 without highlight
- **WHEN** a row of level 1 has no `highlight`
- **THEN** the warning box does not list it, and its last sentence counts it with the other rows of levels 1 and 2

### Requirement: The old URLs still work
A page of fixed bugs that moved, and the removed sections `fixed-bugs/` and `new-errors/`, SHALL keep their old URLs as `aliases` in the front matter of the page that now holds their content. The site build SHALL write a page at such a URL that forwards to the page and keeps the anchor of the link.

#### Scenario: An old link with an anchor
- **WHEN** a reader opens `/docs/compared-with-original/fixed-bugs/compiler/#arrays-256`
- **THEN** the page at that URL forwards to `/docs/compared-with-original/language/#arrays-256`

#### Scenario: Without JavaScript
- **WHEN** a reader opens an old URL with JavaScript off
- **THEN** the page forwards to the page that holds the content (without the anchor) and links it

### Requirement: Fixes of levels 3 and 4 are entries with a program
A fix of level 3 or 4 SHALL be described on its page of fixed bugs as an
entry with its own heading (one level below the group's heading): a
program with comments for the original's and the port's results, the
reason, and "What to change". A form that only the port accepts, as a side
of such a fix, SHALL be under "Forms the original refused" on the page
"Extensions". The page "Important Fixes & Breaking Changes" SHALL link to
the table filtered to levels 3 and 4 (`?level=3,4`).

#### Scenario: A new compile error
- **WHEN** the port refuses a source the original compiled with a wrong result
- **THEN** its page of fixed bugs has an entry with the source, both results and what to change, and the row of level 4 links to it

### Requirement: Library pages and the command reference are cross-linked from the data
The links between the pages of fixed library bugs and the command
reference SHALL be made from the data file, not written by hand: the head
of a library page SHALL count its fixes by level (the rows whose `page` is
that page) and link the library in the command reference, and the end SHALL
list the rows of other pages whose `library` names this library.

#### Scenario: A fix on another page
- **WHEN** a row on page A names library B in `library`
- **THEN** the end of B's page lists that row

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
