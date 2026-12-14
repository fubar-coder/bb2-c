# Tasks

Every group leaves `ctest --preset site` passing. Every group runs
`ctest --preset site` and `ctest --preset host` at its end. No Amiga
result changes; there is no prev comparison to make.

## 1. Preparation

- [x] 1.1 Read `reports/classification.md` (the row lines, section `out` and `keep`, with the borderline rows marked) and take the list of issues to remove: the lines marked `out`. Write the list as numbers to the scratchpad. Verify: 146 issues (116 + 30).
- [x] 1.2 Ask the coordinator the open points of design.md ("Open points"): #1018's severity and its topic. Verify: answers recorded in the report. Answered 2026-12-14: severity, the user: "Stufe 4 belassen" (the row keeps level 4); topic Strings, chosen by the site-writer (coordinator: Compiler or Strings).

## 2. Rows and entries out (site stays building)

- [x] 2.1 Per page of fixed bugs, remove the entry (section, table row or list point) of each removed issue, together with its row in `site/data/fixoverview.yaml`, in steps of one page group per commit-sized step: `language.md`, `compiled-programs.md`, `expressions/`, then the library pages and `libraries/index.md` (its #305 point). Remove no row that a page still links. Verify: after each page group `ctest --preset site` passes; no removed issue is linked on any page (`grep -rn` for each number under `site/src/content`).
- [x] 2.2 Library pages that become empty (`debuglib.md`, `dhandlerlib.md`, `memlib.md`): delete the page; check the sidebar, the libraries index and the command reference follow from the rows. Verify: the site builds; no link to a deleted page.
- [x] 2.3 `running-blitz2.md`: remove its out entries; with one or none left, move the entry (#1190) to `language.md` or `compiled-programs.md`, delete the page with an alias for its URL, drop `"running-blitz2"` from `FIXPAGES` in `site/src/lib/fix-overview.mjs` and fix its links (`extensions.md` text, `index.mdx`, the sidebar). With two or more left the page stays. Verify: `ctest --preset site`.
- [x] 2.4 `site/data/fixoverview.yaml`: no removed issue in `rows`; the highlights 9, 324, 391, 421, 951, 1046 and the group "Type System Changes" still there; no `notRows` entry for a removed issue. Verify: row count = before - 146 (before: count issues at the start, noted in the report); `ctest --preset site`.

## 3. The editor page and #1018

- [x] 3.1 #1018: move its entry from `editor/index.md#latin1-in-strings` to `language.md` (or the page of its compiler part), set its row's page/anchor/topic (severity per the answer of 1.2), change the `anchorMoves` of the alias page that names `editor` for `latin1-outside-string`. Verify: `ctest --preset site`.
- [x] 3.2 Move the two extension sections of `editor/index.md` (#1377, #1378) to `extensions.md`, delete `editor/index.md`, add its URL (`/docs/compared-with-original/editor/`) to the `aliases` of `extensions.md`, remove `"editor"` from `FIXPAGES` in `site/src/lib/fix-overview.mjs`, remove the #1377 and #1378 `notRows` entries (the reasons stay as text of the sections), drop the Editor topic from `topics`, and fix the links to the editor page in other pages (including the sidebar and the compared-with-original `index.mdx` cards). Verify: `ctest --preset site`; the old URL forwards.
- [x] 3.3 Remove the component `ted` and the `TED` library value from the overview's code and the site tests where only the editor used them (`site/src/lib/fix-overview.mjs`, `site/tests/fixoverview/`, `site/README.md`); keep every check that the tests exercise. Verify: `ctest --preset site` including the site_fixoverview tests (a case for a page leaving `FIXPAGES` if needed).

## 4. The level text and the page texts

- [x] 4.1 `site/data/fixoverview.yaml`: level 5 `name: Now works`, `text` exactly "Something that failed with the original, such as a crash, a hang or a wrong result, now works. A program that never met the bug behaves as before."; the file's header comment reworded to the new purpose (the fixes a program or its author can notice in the language, the compiler's results and the libraries). Verify: `ctest --preset site`.
- [x] 4.2 `important-fixes.mdx`: the intro ("This page lists every fixed bug in one table") reworded to the new purpose, "The five levels" with the new level 5 text and the sentence that level 5 can never affect a program negatively; the list "In the editor" and the sentence on the component `ted` go; the counts the page states are checked against the data. `compared-with-original/index.mdx`: the editor's LinkCard and the sentence pointing to the editor page reworded or removed. `site/README.md` (the level text near the fix-overview section and the page list around line 214): the same. Verify: `ctest --preset site`.

## 5. The rules

- [x] 5.1 `CLAUDE.md`, rule 4, the sentence on agents' proposals, exactly: "Agents propose whether the fix gets a website entry and an overview row (only a fix of the language, the compiler's results or a library that a program or its author can notice, not a fix in TED and not one without a visible effect) and, if it does, the severity (by the level texts in `site/data/fixoverview.yaml`) and the topic; the website entry and the overview row where there is one, the label `fixed-in-port` and the check after the push are the coordinator's." Verify: `git diff` shows only that sentence.
- [x] 5.2 `docs/development.md`, "Fixing an original bug", step 3, its beginning: "for a fix that a program or its author can notice in the language, the compiler's results or a library (not a fix in TED, not a fix without a visible effect such as a leak, a wrong free size, or a case only under out of memory or a read error; those keep their kind-F entry and their issue only): the entry on the website page of fixed original bugs ..."; the page list there loses `editor/` (and `running-blitz2.md` if it went in 2.3). Verify: `git diff` shows only that; no other text of the file mentions `editor/` as a page of fixed bugs.

## 6. Specs

- [x] 6.1 Check the deltas of this change against the site as built (`site/fix-overview`: the page list in "The detail pages stay" matches 2.3 and 3.2; `testing/bug-fix-workflow`; `site/debugger-page` matches task 7); adjust the deltas with `openspec-update-change` where the build differs. Verify: `openspec validate fixoverview-cleanup --strict` passes.

## 7. The debugger page

- [x] 7.1 Propose place, title and outline of the page (site-writer, with `docs/defaultdbug/README.md`, the spec `editor/debugger` of the change `debugger-c-port` and the report `openspec/changes/debugger-c-port/reports/original-module.md`) and send them to the coordinator. Verify: the coordinator's answer is in the report.
- [x] 7.2 Write the page: when the window opens, the gadgets and what each does, history and levels, EVL/EXC, errors, the close and Esc, the differences to the original's debugger that a user notices, the limits. Screenshots from the emulator (the debugger tests' screenshot facility, `tests/debugger/`) where they are reproducible and add to the page's understanding; checked against `docs/defaultdbug/README.md` and the tests. Verify: `ctest --preset site`; each statement has its source in the README or a test.
- [x] 7.3 Link the page from the pages that mention the debugger (the compared-with-original `index.mdx`, `extensions.md`, `how-blitz2-works/editor-and-compiler.md` "Runtime error checking and the debugger") and from the sidebar. Verify: `ctest --preset site`.

## 8. Close

- [x] 8.1 `ctest --preset site` and `ctest --preset host` once more on the finished state, with the site built clean (no warnings). Verify: results in the report.
- [x] 8.2 The `fixed-in-port` labels are not touched; the issues of the removed rows keep their `docs/*/deviations.md` entries. Verify: `git diff --stat main` names only `site/`, `CLAUDE.md`, `docs/development.md` and `openspec/`.
- [x] 8.3 Sync the deltas to the main specs and edit the Purpose of `site/fix-overview` (deltas do not change it) to: the table of the fixed original bugs that a program or its author can notice, with level, topic, component and fix, so that a reader with a Blitz Basic 2 program can see which fixes can change that program. Verify: `openspec validate --specs`.
