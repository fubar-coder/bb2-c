# blitzbasic2-c – notes for Claude

C port of Blitz Basic 2 (compiler `blitz2` v2.10, editor `ted` 1.1,
libraries `acidlibs`/`deflibs`) for AmigaOS (68000), built with
m68k-amigaos-gcc. This repository is the reference for the code; the
original sources are in `archive/`, the notes on the translation (reasons
for `BUG(orig)`, `DIFF`, `ted.s:NNN`, `blitz2.s:NNN`) in `docs/`.
Start here: `README.md` (building), `docs/structure.md`,
`docs/development.md` (conventions, the checks in the build, fixing an
original bug), `tests/README.md` (tests and presets). Open items:
`TODO.md` (`- [ ] **Title** …` open, `- [x] **Title** done (date): …`;
no strikethrough). The user's decisions:
`~/.local/share/bb2-c-work/decisions/` (a local git repository; layout in
its `README.md`): `decisions.md` (only what the user made general, D-042
on; the earlier register in `archive/2026-12-06-register/` is not used for
decisions); what the handoff needs is
committed in a repository (D-050): working data of an OpenSpec change
(reports, analyses, PREV_INTENDED lists) in `openspec/changes/NAME/`, of
work without a change in `decisions/tasks/`; only disposable data stays
local; the decision process (D-043):
`process.md` and `catalog.md` there, read whole when a question is open.
Read the files of the user's answers (`decisions.md`, `areas/`, `tasks/`,
`rounds/`, `archive/`) by entry: grep the headings (`grep -rn '^## '`) or,
in a file without them, the issue number or a keyword
(`grep -rn '#1008'`), then read only the entries that bear on the case.

## Building and testing

```
cmake --preset amiga && cmake --build --preset amiga   # result: build/amiga/blitz2/
ctest --preset host       # without emulator (seconds), without the site tests
ctest --preset site       # the website's tests (label site)
ctest --preset all        # host and emulator: the acceptance run (no site tests)
ctest --preset bug-orig   # open original bugs: fail on purpose
ctest --preset originals  # comparisons with the originals; needs the CD
ctest --preset perf       # library benchmark against tests/perf/budgets.txt
ctest --preset release    # the release packages: host checks and emulator runs from the floppies (about 20 minutes)
```

What each preset runs and needs: `tests/README.md`, "Original material
and presets".

* The Bash tool runs zsh (the login shell is fish): put loops, word
  splitting and heredocs in `bash -c '…'`.
* Emulator only via `tools/lib/amiga_emulation` or `amiga_run`; the
  hardfiles are read-only, tests write only to `TEST:` or `RAM:` (a write
  to `SYS:` hangs the run).
* Long outputs stay out of the context: run builds and `ctest` with
  their output in a log in the scratchpad (`… > LOG 2>&1`) and read only
  the summary, the warnings and the failures (`grep -E 'warning:|Failed|
  tests passed' LOG`); read more of the log only for a failure. Read the
  sources in `archive/` (blitz2.s, ted.s) by grep and line ranges, never
  whole.
* Agents: one agent per self-contained task, not per step; a lookup or
  a check of a few tool calls the coordinator does itself. A brief names
  the files and sections to read, not whole documents.
* The implementer runs on its default model (opus); a brief whose work
  is mechanical (a rename, a rework after a finished pattern, a small fix
  whose cause and change the analysis already names) gets `model: sonnet`.

## Rules, in order of weight

1. **The user's statements.** Record every answer of the user with the
   quote, date and case in the decisions file of the round
   (`rounds/NAME/decisions.md` in `~/.local/share/bb2-c-work/decisions/`);
   outside a round, ask first whether the work becomes a named round.
   `decisions.md` holds only what the user explicitly made general, and
   nothing that holds only for a time or a phase (D-042). What you read out
   of a side remark, a counter-question or a guess applies
   only to the case it was said for: ask before using it elsewhere, and
   collect such proposals in `decisions/decision-candidates.md`. Do not
   write a rule into CLAUDE.md, an agent definition or memory without the
   user's OK to the wording. Quote the user instead of rewording, and word
   a recorded rule as narrowly and softly as the quote. Why: rewordings
   dropped the user's qualifications and turned single-case remarks into
   general, too absolute rules (D-042).
   Quotes of the user belong only in the decisions repository; files of this
   repository, commit messages and GitHub texts state the decision without a
   quote. Why: this repository is public.
2. **Conflicts are reported.** If two rules contradict each other, or a
   rule does not fit the case, say so (agents: in the report) instead of
   resolving it silently or adding a workaround next to it. Why: a
   workaround leaves the contradiction in place for the next reader.
3. **Results stay byte-identical** to the previous commit unless a change
   is intended and named: the executables the compilers write, the files
   TED writes, `acidlibs`, `deflibs` and all library files. `ctest
   --preset all` compares them with the `prev` build (`cmake --preset
   amiga -DBLITZ2_PREV=ON`; `tests/README.md`, "The prev build"); an
   intended change is named with `-DPREV_INTENDED` and in the commit
   message. The programs themselves (`blitz2`, `ted`, host tools) and
   toolchain updates may change; check them with the tests and name the
   rework. Why: the byte comparison is the only check that catches an
   unintended change in hundreds of results.
4. **Original bugs are fixed deliberately**; the goal is functional BB2
   compatibility with the bugs fixed (D-044), not identical executables.
   Every fix follows `docs/development.md`, "Fixing an original bug" (spec
   `testing/bug-fix-workflow`): one issue per bug; one fix commit with the
   code change, the test of the expected behaviour (FIXED; in a test of the BASIC test
   model the key `fixed-orig = N` in its `ID.test.toml`, in a test of the
   old form the header `; @fixed-orig #N`)
   — for a library bug that no Blitz program can show (it needs a fake
   library or scripted messages), the `[orig]`/`[fixed #N]` pair in
   `libs_emulator` is that test (D-045) —, `Fixed (#N)`, the kind-F entry in `docs/*/deviations.md`, the changed
   results named and a line `Fixes #N`; fix-scope run by the agent and
   again by the coordinator before the merge. Agents propose whether the
   fix gets a website entry and an overview row (only a fix of the
   language, the compiler's results or a library that a program or its
   author can notice, not a fix in TED and not one without a visible
   effect) and, if it does, the severity (by the level texts in
   `site/data/fixoverview.yaml`) and the topic; the website entry and the
   overview row where there is one, the label `fixed-in-port` and the
   check after the push are the coordinator's. A bug not fixed yet:
   `BUG(orig) (#N)` and a bug-orig test that comes out REPRODUCED; checked
   only in the error check area on purpose, or a behaviour of an extension
   of the port that is no bug: `By design (#N)`, label
   `as-designed`. Where a check belongs and what a fix may cost: D-055,
   D-056 (guidelines, weighed per bug). A fix of a bug that is
   not in the original sets `fixed = N` instead; the test of an extension of
   the port (behaviour the original does not have) sets `extension = N`, its
   declared deviations being what the original does instead.
5. **Testing an agent's work:** test in proportion to the change (D-047).
   Agents run the tests their brief names, the tests of what they touched
   and `ctest --preset host`, in the foreground. After each merge the
   coordinator runs targeted checks (the agent's check, fix-scope again for
   a fix, the affected tests); after a fast-forward to exactly the commit
   the agent tested, a build without warnings is enough. Once per batch,
   before the user pushes: `all`, `bug-orig` and `originals` with a clean
   rebuild; when the batch is confined (for example one library, only
   tests/perf, only the site), the tests that cover it can take its place.
   `ctest --preset host` leaves out the site tests; a change to the site or
   to what it reads (`site/`, `cmake/site-*.cmake`, `tests/site-examples/`,
   `tools/siteexamples/`) also runs `ctest --preset site`. A change of texts
   only (`site/src/content/`) runs `site_starlight`, and the `site_examples`
   tests when an example changed. When something looks wrong, run more and say so. Why: a full run takes 20 to 25
   minutes; once per batch is enough to catch what the targeted tests miss.
6. **Only C/C++ and CMake** in the project infrastructure (build, tests,
   tools): what compiler and linker can do themselves without a tool
   (`#embed` + `static_assert`, `strip`); text and control in CMake;
   binary formats and logic as a C tool in `tools/` (logic in
   `tools/lib/`, tests in `tools/tests/`). Why: a script written once
   tends to become infrastructure without anyone deciding it (D-051).
   A one-off analysis in the scratchpad may use any language. Claude Code
   hooks are exempt (any language), but nothing in the
   project may depend on them. The website (`site/`) and its static
   site generator are exempt: they may use the generator's language,
   e.g. TypeScript (D-051).
7. **`archive/`** holds unchanged originals: never edit; a new state is a
   new directory with a version number, its origin in `archive/README.md`.
   Derived data goes to the build directory or `tests/data/`. Material
   without a clear license (the CD) is loaded by
   `cmake/fetch-originals.cmake`, not checked in.

## Code conventions

* A clean rebuild has no warnings, also none of `blitzlib check`.
* Checks in the build run in the build step of their result (another
  `COMMAND` or `POST_BUILD`); a failed check means the result is not
  built. No temporary or stamp files. Every check has a test with
  deliberately broken input.
* Two compilation worlds: libraries with the Blitz conventions
  (`cmake/BlitzLibrary.cmake`), blitz2 and TED as programs with
  `-fbaserel`; code in `shared/` is compiled by each side with its own
  environment header.
* Host tests live with their component, are snitch programs (C++20),
  one program per test file; also check with `-DHOST_SANITIZE=ON`.

## License

GPL-3.0-or-later with `RUNTIME-LIBRARY-EXCEPTION` (README, "License");
the originals' license situation in `archive/README.md`. New code under
the same license; no code with an unclear or GPL-incompatible license.

## Git

* One topic per commit; never combine separable work. Check `git status`
  first and stage only the topic's files.
* Commit messages follow Conventional Commits: `<type>: <subject>` —
  types as in the history (`blitz2`, `perf`, `site`, `openspec`,
  `docs/…`, `chore` for tooling/config), subject English, lowercase,
  imperative.
* All texts in the repository and on GitHub are English.
* `origin` (GitHub `fubar-coder/bb2-c`): the user pushes; no force push,
  no rewriting of pushed history.
