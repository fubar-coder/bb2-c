# Tasks

Work in a worktree branch; no test in the main checkout. Every group ends
with `ctest --preset host` and the tests it names, in the foreground, logs
in the scratchpad. Results (rule 3): only new files under
`variants/ab3-3.14/`; `prev_results` passes without `PREV_INTENDED`
(configure with `-DBLITZ2_PREV=ON`).

## 1. Spike: the entry-order mechanism

- [ ] 1.1 Build the smallest form of D1 (a), and of (b) or (c) only if (a) fails a criterion, for sortlib 110 (one hole) and iconlib 235 (two left-out entries) in a scratch variant; record per candidate: default variant byte-identical (`prev_results`), no per-entry edit of `libs/acidlibs/*.c`, a renamed entry and a moved entry (D4) possible, the check in the same build step. Verify: the measurement and the pick are written into design.md D1 ("Spike result") with the commands used.
- [ ] 1.2 If the pick needs a change of `libs/include/blitzlib.h`, `libs/blitzlib.ld` or `cmake/BlitzLibrary.cmake`, make it for all variants without a change of their results. Verify: clean rebuild without warnings, `prev_results` passes, `ctest --preset host`.

## 2. The order list and its tool

- [ ] 2.1 `blitzlib order make|check|compare` (D3): logic in `tools/lib/`, the subcommand in `tools/blitzlib/`, README section and help test (`tooling/host-tools`). Verify: snitch tests in `tools/tests/` for make on two small synthetic BigLibs, check on a list with a duplicated position, an unknown port entry, an AmiBlitz3-only name and a broken line (each fails naming it), compare naming the first difference; also with `-DHOST_SANITIZE=ON`.
- [ ] 2.2 Generate `libs/variants/ab3-3.14/order.txt` from the fetched v3.14.0 BigLibs and the default variant's built libraries; add the `omit` lines of D6 and the kind-D lines of 188. Verify: `blitzlib order check` passes on it; the counts match the plan (1571 shared names, 40 port names left out or renamed).
- [ ] 2.3 Test `ab3_variant_order` (label `originals`, skipped 77 without the fetched files): `compare` of the committed list with `make`'s output. Verify: passes; a copy with one position changed fails (`ab3_variant_order_broken`).
- [ ] 2.4 Compare `GTGimmeCludge` (port 141/32) with AmiBlitz3's `GTGZZPosition`: declarations (`blitzlib decls`) and what AmiBlitz3's docs and source say it does. Same routine: a `renamed` line; otherwise an `omit` line (U1 (a)). Verify: the finding with its source in the variant's docs section.

## 3. The variant

- [ ] 3.1 `libs/variants/ab3-3.14/libnums.h`: bb2-2.10's numbers with kind A renumbered (stringfunclib 6, editlib 79, gameiolib 39, mathtranslib 44, utillib 107), environlib 188, the left-out libraries and literallib (Q3) undefined; the variant leaves literallib out like `ACIDLIBS_WITHOUT_LITERAL`. Verify: the variant's `acidlibs` builds and passes `blitzlib check`/`numbers`; `prev_results` passes.
- [ ] 3.2 Apply the order list to acidlibs with the mechanism of group 1, including the placeholders (kind B), the dropped entries (kind C) and library 188 (D4). Verify: `bbsrc tokens` of the variant's `acidlibs` gives AmiBlitz3's token word for every placed name (task 3.5's test), library 44 entry 0 is the nameless power entry.
- [ ] 3.3 strings2lib 65135 of the variant (D5): range `$C700-$C704`, entry 3 an RTS, entries 2 and 4 placeholders; confirm from AmiBlitz3's source or disassembly that blitz2-ab3 calls neither 2 nor 4 (`grep` of `programs/blitz2` for the AB3 system calls). Verify: `blitzlib decls` of the variant shows five entries; the default variant's strings2lib byte-identical.
- [ ] 3.4 deflibs of the variant in AmiBlitz3's split and order (the generator reads the OS lines of the list; `EraseRect_`, `ExtendFont_` into 254). Verify: the variant's `deflibs` builds, passes `blitzlib check`/`numbers` with its acidlibs; the default `deflibs` byte-identical.
- [ ] 3.5 Test `ab3_variant_tokens` (label `originals`, skipped 77 without the fetched files): every command name of the variant's acidlibs and deflibs has AmiBlitz3 v3.14.0's token word; no name is AmiBlitz3-only. Verify: passes; a variant list with one entry swapped fails it (`ab3_variant_tokens_broken`).
- [ ] 3.6 Host test `ab3_variant_decls`: the declarations of every entry of the variant equal those of the default variant with library numbers and positions masked (U2 (c): the port's forms). Verify: passes; with one changed form it fails.

## 4. Docs and the change's records

- [ ] 4.1 `docs/libs/variants.md`, section "The AB3 variant": what it holds, the left-out and renamed entries, library 44, setfpumode, the order list and its checks, how to update it for a new AmiBlitz3 release; `docs/structure.md` (`libs/variants/` line); `docs/development.md` "Checks in the build" (the order-list check with its broken-input tests); `tests/README.md` (the new tests and their labels); `docs/token-table.md` if it lists the variants. Verify: every new test name and check is named in the docs; the docs say what is not in the variant yet (Q1, Q2 answers).
- [ ] 4.2 The `libs/literal-library` delta matches what was built (Q3); if the user keeps literallib, remove the delta and the `omit` line. Verify: `openspec validate ab3-libs-variant --strict`.
- [ ] 4.3 Final check: clean rebuild without warnings (also none of `blitzlib check`), `ctest --preset host`, the tests of groups 2 and 3, `prev_results` against the commit before the change without `PREV_INTENDED`; the commit messages name the new files as the only changed results. Verify: the log summaries in the report.

## Workflow follow-up

- The coordinator creates the parent issue and the sub-issue of AmiBlitz3's
  extended forms (texts: decisions repository,
  `tasks/ab3-libs-variant-issues.md`) and links them from this change.
- Change 2 (`ab3-library-sets`) starts after `ab3-mode-g5` with the
  measurement spike, using the interface of design.md.
