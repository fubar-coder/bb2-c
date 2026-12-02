# Proposal

## Why

AB3 mode is to run with this repository's libraries (D-030). For that the
libraries need AmiBlitz3's numbering: a tokenised AmiBlitz3 source, its
residents and the compiler's AB3 calls (`ext_mathq` = 44, `setfpumode`
`$C703`) name commands by token word (`$8000 + library*128 + entry+1`), and
14 % of the port's 1611 named entries sit at other tokens in AmiBlitz3
v3.14.0 (tasks/ab3-library-variant-plan.md in the decisions repository,
section 1). The user chose an AB3 variant of this repository's libraries
with AmiBlitz3's numbering and entry order (task decisions of 2026-12-02,
"AB3 mode library sets: an AB3 variant of the C libraries", "AB3 library
variant plan: answers U1, U2, U3, U5, U6"), this change first and in
parallel with `ab3-mode-g5` (U5 (a)).

## What Changes

- **New variant `ab3-3.14`** (`libs/variants/ab3-3.14/`), built like the
  other variants to `build/<preset>/variants/ab3-3.14/acidlibs` and
  `deflibs`: this repository's command libraries and OS call declarations
  with AmiBlitz3 v3.14.0's library numbers and entry order.
- **Per-variant entry order**: today a variant changes only library
  numbers (`NAME/libnums.h`); the entry order is the definition order of
  the `BLITZ_*` objects. A mechanism (chosen by a spike, design.md D1)
  lets a variant set the position of every entry, insert nameless
  placeholders, leave entries out, give an entry another name and move an
  entry into another library object.
- **The order list** (`libs/variants/ab3-3.14/order.txt`, committed):
  per AmiBlitz3 library, position -> port entry, placeholder, or (for an
  entry AmiBlitz3 only renamed) port entry under AmiBlitz3's name; and the
  port libraries and entries left out. A new subcommand of `blitzlib`
  (C, `tools/lib/`, D-002) generates it from AmiBlitz3's BigLibs and the
  port's built libraries, checks its form and coverage in the build step
  of the variant (no download), and checks it against the fetched BigLibs
  in a test (label `originals`).
- **Content by the user's answers** (and, for literallib, the working
  assumption of Q3: the `libs/literal-library` delta names the AB3
  variant as one without the literal library):
  - U1 (a): port libraries and entries AmiBlitz3 lacks are left out
    (xprzmodemlib 2, polylib 121, crmlib 200, colorwheellib 219,
    `SetTextGadget`, environlib's `cr_vbr`, the 13 private OS entries
    AmiBlitz3 dropped); an entry AmiBlitz3 only renamed goes in under
    AmiBlitz3's name (`GTGimmeCludge` -> `GTGZZPosition` if task 2.4
    confirms it is the same routine, else left out).
  - Library 44: mathtranslib with the port's power (192 -> 44).
  - `setfpumode`: strings2lib (65135) with AmiBlitz3's range
    `$C700-$C704`, entry 3 an RTS; entries 2 and 4 placeholders.
  - U2 (c): the variant keeps the port's parameter forms; AmiBlitz3's
    extended forms are a GitHub sub-issue of the variant's issue (texts
    drafted in the decisions repository, tasks/ab3-libs-variant-issues.md).
  - The merge of kind D: environlib (193) and vallib's `NTSC`,
    `DispHeight`, `VPos` into AmiBlitz3's library 188, in AmiBlitz3's
    order.
  - deflibs in AmiBlitz3's split and order of the OS libraries (two
    graphics entries move from 250 to 254).
- **Docs**: a section "The AB3 variant" in `docs/libs/variants.md` (what
  the variant holds, what it leaves out or renames, how the order list is
  made and checked); `docs/structure.md`, `docs/development.md` ("Checks in the build"),
  `tools/blitzlib/README.md`, `tests/README.md`.

## Capabilities

### New Capabilities
- `libs/ab3-variant`: the AB3 variant of this repository's libraries:
  AmiBlitz3's numbering and entry order, placeholders, left-out and
  renamed entries, library 44, `setfpumode`, the port's parameter forms,
  the committed order list and its checks.

### Modified Capabilities
- `libs/literal-library`: the AB3 variant `ab3-3.14` has no literal
  library and no library 32 or 33 (working assumption of Q3).
  `ab3-compat/libraries` (what AB3 mode loads) is rewritten by
  `ab3-library-sets` (F); this change adds no compiler behaviour.

## Impact

- New: `libs/variants/ab3-3.14/` (`libnums.h`, `order.txt`), the
  subcommand in `tools/blitzlib/` with its logic in `tools/lib/blitzlib/`
  and tests in `tools/tests/`.
- Changed: the variant build (`libs/CMakeLists.txt`,
  `libs/acidlibs/CMakeLists.txt`, `libs/deflibs/CMakeLists.txt`,
  `cmake/BlitzLibrary.cmake`, possibly `libs/blitzlib.ld` and
  `libs/include/blitzlib.h`, by the spike), `libs/acidlibs/strings2lib.c`,
  `environlib.c`, `vallib.c` (only under the variant), the deflibs
  generator's order input.
- Results (rule 3): only new files under `build/<preset>/variants/ab3-3.14/`
  (`prev_results` counts them as added). `blitz2/acidlibs`, `deflibs`, every
  library file of bb2-2.10, rwe-1999, rwe-1999-ahi, rwe-1999-eval and the
  test variants, every executable and every TED file stay byte-identical;
  `prev_results` passes without `PREV_INTENDED`.
- No change to `blitz2`, `blitz2-ab3`, `ab3cli`, `ted`.
- Overlapping open changes (files): design.md, "Overlaps".

## Not in scope

- The compiler's `-libs` option, the file list per set (`ab3libs.c`), the
  default of AB3 mode, the rewrite of `ab3-compat/libraries` and the
  wording fixes (F), the `libs` axis of the AB3 tests: change 2,
  `ab3-library-sets`, after `ab3-mode-g5`. The interface it needs:
  design.md, "Interface for ab3-library-sets".
- Running programs against the variant (the `ab3_` model tests with the
  variant staged): the measurement spike that starts change 2.
- AmiBlitz3's extended parameter forms (U2 (c): sub-issue).
- Residents (U3 R1: AmiBlitz3's `all.res` unchanged, installed by the user).
- The extra entries of other system libraries (65335, 65530, 65434 ...)
  that blitz2-ab3 does not call.
- Pending the user's answer (open questions below): the third group
  `amiblitz3libs`, the crc 21 implementation, the licence update of
  `archive/README.md`, the release layout under `blitz2:ab3libs/`, and the
  port's RWE userlibs in the variant.

## Open questions (for the user)

- Q1: do `amiblitz3libs` (AmiBlitz3's class A+B libraries the variant does
  not replace, joined, file of origin, `archive/README.md` licence update)
  and the crc 21 implementation belong in this change, in
  `ab3-library-sets`, or in a change of their own? Worked with: not in
  this change.
- Q2: does the variant include this repository's ports of the RWE
  userlibs (about 30 of them hold AmiBlitz3's commands at AmiBlitz3's
  number, e.g. RIAnimLib 57, RIAppLib 61, RIGTMenuLib 37) and so replace
  AmiBlitz3's RI libraries? Worked with: no (acidlibs and deflibs only, as
  planned and measured).
- Q3: literallib (33) is a port library AmiBlitz3 lacks (no library 32/33
  in AmiBlitz3); is it left out as U1 (a) reads? Worked with: left out
  (as the RWE variants, `ACIDLIBS_WITHOUT_LITERAL`).
