# Proposal

## Why

The fix overview (`site/data/fixoverview.yaml`) and the pages of fixed
bugs (`site/src/content/docs/docs/compared-with-original/`) list every
fixed original bug, so the overview doubles the issue list. The user
decided on 2026-12-14 (decisions repository, `rounds/first-release/
decisions.md`, "#1380 level, showall analysis proposals", follow-ups, and
"Fix overview clean-up: borderline rows and wording") what the list is
for: "Die Liste in der Dokumentation soll folgenden Zweck haben:
Änderungen an der Programmimersprache und den Libraries dokumentieren und
entsprechend einsortieren, weil das Effekte sind, die bestehende
Anwendungen negativ beeinflussen können." Of level 5 only what now works
and did not before stays: "Alles andere, was keinen sichtbaren Effekt hat
oder "nur" ein Fix in TED ist, kann raus aus der Liste. Bor dem Release."
Entries leave the pages too: "Einträge auch von den Seiten entfernen".

## What Changes

- `site/data/fixoverview.yaml`: 146 rows leave (the 116 rows marked out
  in `reports/classification.md` and the 30 borderline level-5 rows: locks
  until reboot, out-of-memory crashes, blitz2 as a program, the debugger
  rows, #177, #34, #174). Levels 1-4 stay (except #1018's Editor
  placement, see below) and 682 level-5 rows stay. No removed issue goes to `notRows`; the highlights
  and the group "Type System Changes" stay.
- The pages of fixed bugs lose the entries (sections, table rows, list
  points) of every removed issue.
- #1018 stays (the user: "Das sollte unter Stufe 5 bleiben, da das
  wichtig ist."), as a level-5 row. Its row is now level 4 under Editor;
  it leaves the Editor topic and its entry goes to `language.md` or
  wherever its compiler part belongs. Whether its severity number changes
  is an open point (design, "Open points").
- Level 5 is renamed "Now works", text: "Something that failed with the
  original, such as a crash, a hang or a wrong result, now works. A
  program that never met the bug behaves as before."
- The editor page `editor/index.md` loses its fix section; its two
  extension sections (#1377, #1378) go to `extensions.md`, the page is
  dissolved with an alias for its URL, `"editor"` leaves `FIXPAGES` in
  `site/src/lib/fix-overview.mjs`, #1377 and #1378 leave `notRows`. The
  same for `running-blitz2.md` if one entry or none is left.
- The Editor topic and the component `ted` have no row left; the topic
  list and the component rule follow.
- New page of its own that documents the debugger (the C module
  `defaultdbug`, an extension of the port), possibly with screenshots; see
  `docs/defaultdbug/README.md` and the change `debugger-c-port`.
- New wording of the rule for agents (CLAUDE.md rule 4) and of step 3 of
  "Fixing an original bug" (`docs/development.md`), approved by the user.
- The intro of `important-fixes.mdx` (including its "In the editor" list),
  the header comment of `fixoverview.yaml`, `index.mdx`'s editor card and
  `site/README.md` (the level text) are reworded to the new purpose.
- The `fixed-in-port` labels stay on the issues; only the site changes.

**BREAKING** for readers' links only: old URLs of removed sections are not
kept (their issues are gone from the site); the editor page keeps its URL
as an alias.

## Capabilities

### New Capabilities
- `site/debugger-page`: the page that documents the debugger.

### Modified Capabilities
- `site/fix-overview`: what the overview lists, the five levels, the
  detail pages, the component of a row, the moved entry.
- `testing/bug-fix-workflow`: which fixes get a website entry and a row.

## Impact

`site/` (data, pages, `fix-overview.mjs`, README, new page), `CLAUDE.md`,
`docs/development.md`, two main specs. No Amiga result changes (rule 3
untouched). Tests: `ctest --preset site` and `ctest --preset host`.
