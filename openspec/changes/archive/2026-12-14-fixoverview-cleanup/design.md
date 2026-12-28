# Design

## Context

The user's decisions (`rounds/first-release/decisions.md` of the
decisions repository, 2026-12-14):

- Purpose: the list in the documentation documents the changes to the
  programming language and the libraries and sorts them accordingly, as
  these are effects that can affect existing applications negatively.
- Level 5: extensions show up here, that is things that now work and did
  not before. Everything else that has no visible effect or is "only" a
  fix in TED can leave the list, before the release.
- Pages: the entries leave the pages too.
- Borderline rows (answers 2, 3, 6): groups a) to e) can go, but the
  debugger is to get a page of its own that documents it, possibly with
  screenshots; on answer 3, that row stays under level 5, as it is
  important; on answer 6, yes and no: that holds only for levels 1-4, and
  level 5 shall never be able to affect anything negatively. Answers 1, 4
  and 5 agreed (classification, the level-5 name and text, the new wording
  of CLAUDE.md and `docs/development.md`). Answer 7: commit only on the
  user's request (decisions repository).
- The purpose is not put into `decisions.md` (the user's answer 6).

Working data: `reports/classification.md` (the classification, one line
per row, with the borderline rows marked `out`, #1018 `keep`).

## Decisions

- **Rows out: 146.** The 116 `out` rows and the 30 borderline rows. The
  highlights 9, 324, 391, 421, 951, 1046 and the group "Type System
  Changes" stay (D-053). No `notRows` entry for a removed issue.
- **Purpose.** Levels 1-4 document changes that can affect existing
  programs negatively. Level 5 must never be able to affect a program
  negatively; it lists what now works. Reader-facing wording is the level
  text only (the purpose sentence is the spec's).
- **Editor page.** After the removal only #1377 and #1378 are left, both
  extensions. Their two sections move to `extensions.md`; `editor/index.md`
  is deleted with its URL as an `aliases` entry of `extensions.md`;
  `"editor"` leaves `FIXPAGES` (the check fails for a listed page that
  does not exist); both issues leave `notRows` (`extensions.md` is no page
  of fixed bugs). Choice taken by the coordinator as a Monitor point (L2
  Possible / I1 Low / E2 Reasoned); undone by moving two sections back.
  The TED fixes stay documented in `docs/ted/deviations.md` (kind F) and
  in their issues.
- **`running-blitz2.md`.** With the 19 blitz2 rows (10 out and 9
  borderline) gone only #1190 is left. One entry or none: the page is
  dissolved the same way (entry to `language.md` or
  `compiled-programs.md`, alias, `FIXPAGES`, spec list). Done: only #1190
  remained; its entry went to `language.md` ("The compiler's memory"), the
  page's section on the debugger module, which describes an extension of
  the port, to `extensions.md`, and the page's URLs are aliases of
  `language.md`, whose `anchorMoves` send `the-debugger-module` to
  `extensions`.
- **#1018.** Stays as a row. It leaves the Editor topic; its entry moves
  from `editor/#latin1-in-strings` to the page of its compiler part
  (`language.md`), and the `anchorMoves` of the alias page that names
  `editor` for `latin1-outside-string` changes with it.
- **Topic and component.** With no Editor row left the topic "Editor" is
  dropped from `topics`; the component `ted` and `TED` as a `library`
  value are no longer produced.
- **Empty library pages.** `debuglib.md` (3 of 3), `dhandlerlib.md` (1 of
  1) and `memlib.md` (1 of 1) become empty once the borderline rows go: the
  pages are deleted (their sidebar, the libraries index and the command
  reference follow from the rows; checked in the build). The libraries
  index loses the point for #305.
- **Debugger page.** The rows and entries of the debugger leave the
  fixed-bug pages (#126, #127, #409, #1266, #1270, #1273). The debugger
  module `defaultdbug` is an extension of the port (change
  `debugger-c-port`, `docs/defaultdbug/README.md`); a page of its own
  documents it for readers, with screenshots if they can be made
  reproducibly (the debugger tests of `tests/debugger/` take screenshots in
  the emulator). Its place in the site tree and its title are not settled by
  the sources; the site-writer proposes them in task 7.1 and the
  coordinator decides (the page structure of the site was the user's in
  rounds/tree, 2026-11-26).
- **Order of work.** Every group leaves the site building: data and pages
  change together, the check (`fix-overview.mjs`) fails otherwise.

## Open points

- #1018's severity: decided by the user on 2026-12-14:
  the row keeps its level 4 and loses only its Editor topic.
- Topic for #1018 after Editor: Strings, taken by the site-writer (its
  entry is in the group "Strings in the source" of `language.md`); its
  `library` is "Compiler, literallib".
- Whether the new purpose (levels 1-4) belongs in `decisions.md`: the user
  said not to record it as general.
- The `Purpose` section of `site/fix-overview` cannot be changed by a
  delta (deltas change requirements); task 8.3 edits it when the specs
  are synced.

## Risks

- Dangling links: other pages link to removed entries. The site check
  catches a missing anchor on a row, not a body link; the site tests'
  link check (`ctest --preset site`) is the guard.
- 146 removed issues lose their documentation on the site; `docs/*/
  deviations.md` and the issues keep them.
