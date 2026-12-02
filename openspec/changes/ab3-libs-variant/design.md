# Design

## Context

Motivation and scope: proposal.md. The measurements this design rests on
are in the decisions repository, `tasks/ab3-library-variant-plan.md`
(section 1: 1571 port names shared with AmiBlitz3 v3.14.0, 1386 of them at
the same token, 185 elsewhere in four kinds A-D, 40 port names AmiBlitz3
lacks).

Today's variant mechanism (`docs/libs/variants.md`): a variant is
`libs/variants/NAME/libnums.h`; it changes library numbers only. The entry
order of a library is the definition order of its `BLITZ_*` head objects in
the C file (`libs/include/blitzlib.h`, section `.blitzlib.head`,
`libs/blitzlib.ld`); a nameless entry is a head without a name. deflibs are
generated, one C file per OS library (`libs/deflibs/CMakeLists.txt`,
`DEFLIBS_ORDER`). Library numbers 32/33 are reserved for literal characters
(`libs/literal-library`); the RWE variants leave literallib out
(`ACIDLIBS_WITHOUT_LITERAL`).

AmiBlitz3's side, read with `blitzlib decls` of the fetched BigLibs
(`archive/amiblitz3/github-58a11658/BlitzLibs/`, label `originals`, not in
git): no library 32 or 33; library 44 has mathtranslib's layout;
strings2lib 65135 has five entries (`$C700-$C704`), entry 3 without a
library reference. The normal build cannot read these files (no download).

## Goals / Non-Goals

**Goals:**
- One committed order list from which the variant's order follows, with no
  hand edit of library sources per entry.
- The checks run in the build step of the variant (CLAUDE.md, "Checks in
  the build"); a list that does not cover the port fails there.
- The default variant and every other variant byte-identical.

**Non-Goals:**
- Any compiler change, the `-libs` option, the default library set, the
  release layout, residents, AmiBlitz3's own library files (proposal.md,
  "Not in scope", and the open questions Q1, Q2).
- Running programs with the variant (change 2's spike, D7).

## Decisions

### D1 Entry-order mechanism: spike first

Three candidates; task 1.1 builds the smallest working form of each that
is needed to decide, on one library with a hole (sortlib 110) and one of
kind C (iconlib 235), and picks by the criteria below.

- (a) **Link-time order.** Each head object goes into a section named by
  library and entry (`.blitzlib.head.<lib>.<entry>`); for the default
  variant the linker script keeps today's order (input order), for
  `ab3-3.14` a linker script fragment generated from the order list
  places the sections and adds the placeholders (a generated object of
  nameless heads). Renaming: the name lives in the head, so a renamed
  entry needs a generated head that points at the port's code.
- (b) **Post-link rewrite.** A C tool permutes the token table of the
  linked library file by the list, inserts nameless entries and renames;
  binary format logic in `tools/lib/` (rule 6). Touches no compile step,
  but works on the format the checks read.
- (c) **Generated per-variant sources.** The tool writes, per library of
  the variant, a C file that includes the port's source with the head
  macros switched to an order index taken from a generated header.

Criteria: the default variant's objects byte-identical (prev); no edit
per entry in `libs/acidlibs/*.c`; kind D (D4) and the renamed entry
possible; the check of the list in the same build step. Recommendation
before the spike: (a), because order and placeholders stay in the
linker's hands and the code is not touched after the link; (b) is the
fallback if section names change the default variant's bytes.

### D2 The order list

`libs/variants/ab3-3.14/order.txt`, text, one line per position:
`LIB ENTRY KIND NAME` with KIND `port` (port entry NAME), `hole`
(placeholder, no name), `renamed` (port entry NAME under AmiBlitz3's name,
a second field), and lines `omit LIB [NAME]` for a port library or entry
left out (U1 (a)). Port names only, except the AmiBlitz3 name of a renamed
entry: U1 (a) ("an entry AmiBlitz3 only renamed goes in under AmiBlitz3's
name") needs it; this adjusts the planning choice "the list holds only
port names" (coordinator-decisions, 2026-12-02) to the user's later answer.
deflibs read the same list for the OS libraries.

### D3 The tool: a `blitzlib` subcommand

`blitzlib order` with the forms `make` (from AmiBlitz3's BigLibs and the
port's built libraries: writes the list), `check` (form and coverage
against the port's built libraries: the build step) and `compare` (the
committed list against `make`'s output from the fetched BigLibs: the
`originals` test). Logic in `tools/lib/blitzlib/` (or a new
`tools/lib/ab3order/` if it grows), tests in `tools/tests/`, README and
help test by `tooling/host-tools`. `make` uses the BigLibs only for
positions and names; it writes no AmiBlitz3-only name.

### D4 Kind D: library 188

AmiBlitz3's 188 holds seven of environlib's eight entries in another order
and vallib's `NTSC`, `DispHeight`, `VPos`; `cr_vbr` is left out (U1 (a)).
In the variant one library object 188 is built from environlib's source
and those three vallib entries (the mechanism of D1 decides how: a
variant-only C file that compiles both sets of entries, or sections of
both objects placed into one library); vallib 120 then has `True`,
`False`, `QAngle` moved up. The two graphics entries (`EraseRect_`,
`ExtendFont_`) that move from 250 into 254 are the same case for deflibs.

### D5 strings2lib and setfpumode

The variant's strings2lib gets AmiBlitz3's range `$C700-$C704` (five
entries): 0 and 1 the port's, 3 an RTS (`setfpumode`), 2 and 4 nameless
placeholders. Task 3.3 reads AmiBlitz3's `strings2Lib.ab3` (or the
disassembly of entries 2 and 4) only to confirm that blitz2-ab3 calls
neither; if it calls one, that entry is added with the port's behaviour
and named in the report.

### D6 What the variant leaves out

Left out by U1 (a): xprzmodemlib 2, polylib 121, crmlib 200,
colorwheellib 219, `SetTextGadget` (140/34), `cr_vbr`, the 13 private OS
entries of kind C, and (working assumption, Q3) literallib 33; the
`libs/literal-library` delta names the AB3 variant like the RWE ones.
`GTGimmeCludge` goes in as `GTGZZPosition` only if task 2.4 shows the same
routine (declarations and behaviour as documented by AmiBlitz3); else it
is left out.

### D7 Tests in this change are static

The variant's tokens against AmiBlitz3's (`originals`), its declarations
against the default variant's with numbers and positions masked (host),
the order list (host: `check` and broken inputs; `originals`: `compare`),
`blitzlib check`/`numbers` in the build, `prev_results`. Running Blitz
programs with the variant needs blitz2-ab3 to load it, which is change 2;
change 2's first task (the measurement spike) is the first run.

### Interface for ab3-library-sets (change 2)

- The files `variants/ab3-3.14/acidlibs` and `variants/ab3-3.14/deflibs`
  of the build directory (targets `ab3-3.14-acidlibs`,
  `ab3-3.14-deflibs`), BigLib files as blitz2-ab3 reads AmiBlitz3's.
- Token words equal to AmiBlitz3 v3.14.0's for every command the variant
  has (spec `libs/ab3-variant`), so the compiler needs no token map;
  `ext_mathq` = 44 and `$C703` resolve in the variant.
- The list of the libraries the variant provides, by AmiBlitz3 number
  (`blitzlib order check --libraries`, or read from `order.txt`): what
  `amiblitz3libs` and its file of origin need to know which of
  AmiBlitz3's libraries are replaced.
- The left-out and renamed entries (`docs/libs/variants.md`), for the AB3
  test sources that use them.
- Not provided here: installation under `blitz2:ab3libs/`, `-libs`, the
  `libs` axis of the tests.

### Overlaps with open changes

Files this change and an open change both edit:

| File | Open change |
|---|---|
| `cmake/BlitzLibrary.cmake`, `libs/blitzlib.ld` (if D1 picks (a)) | `coverage-ted-libs` |
| `libs/variants/*/libnums.h` (the new variant includes bb2-2.10's), `libs/acidlibs/` (a new library 166 must be classified in the order list) | `original-products-commands` |
| `libs/acidlibs/printlib.c`, `editlib.c`, `inputoutputlib.c` (only if their entries change; the order list then follows) | `console-break-option` |
| `docs/development.md` | `buffer-access-annotations`, `console-break-option` |
| `tests/README.md` | `ab3-mode-g5`, `blitz-coverage`, `coverage-ted-libs`, `modlib-word-min-mod` |
| `TODO.md` | `ab3-mode-g5`, `blitz-coverage`, `buffer-access-annotations`, `coverage-ted-libs` |

No order is set between them (choice below): the coverage check of D2/D3
fails the variant's build step when a merged change adds a port library or
entry the list does not name, so the change merged second updates the list
and the docs line; the text files are ordinary merges.

### Choices of the planning agent (D-011 (b); for coordinator-decisions)

- New capability `libs/ab3-variant`; `ab3-compat/*` untouched (F is
  change 2). `Point: requirements land in the wrong spec — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`.
- The tool is a `blitzlib` subcommand (D3). `Point: subcommand vs own program — L1 Unlikely / I1 Low / E2 Reasoned → Monitor`.
- Tests of this change are static; runtime in change 2's spike (D7).
  `Point: change 2 finds a fault in the variant that needs a correcting commit here — L2 Possible / I2 Medium / E2 Reasoned → Plan`.
- No order with the overlapping open changes; the order-list check makes
  the later merge update the list. `Point: a merge conflict or a red build step after another change lands — L2 Possible / I2 Medium / E2 Reasoned → Plan`.
- The variant's documentation is a section of `docs/libs/variants.md`,
  not a new page. `Point — L1 Unlikely / I1 Low / E2 Reasoned → Monitor`.
- D1 recommendation (a) before the spike, decided by the spike's criteria.
  `Point: the spike shows none of (a)-(c) meets the criteria — L2 Possible / I2 Medium / E1 Assumption → Plan` (the spike is the measurement that raises the evidence).

## Risks / Trade-offs

- [Section names or a changed head macro alter the default variant's
  bytes] → criterion of D1; `prev_results` in task 1.1 already.
- [AmiBlitz3 renumbers again (2026-04, -05, -10)] → the list is versioned
  with the variant name (`ab3-3.14`); a new AmiBlitz3 release is a new
  variant or an update with `compare` red until then.
- [The variant is built in every build] → a few more library links;
  acceptable like the RWE variants.
- [The `basictest` macro check covers every variant] → the variant's
  names are a subset of AmiBlitz3's, which the check already covers.

## Open Questions

The user's questions Q1-Q3 are in proposal.md; each changes the scope, not
this design's approach. Q3's working assumption is in the specs
(`libs/literal-library` delta); an answer "keep literallib" removes that
delta and one line of D6.
