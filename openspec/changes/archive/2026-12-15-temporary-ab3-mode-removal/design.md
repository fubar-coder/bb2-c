# Design: remove AB3 mode for a later new start

## Context

AB3 mode is suspended since the archived change `2026-12-06-ab3-switch-off`
(`openspec/changes/archive/2026-12-06-ab3-switch-off/`): `blitz2-ab3`,
`tedstub-ab3` and the AB3 tests are configured only with `-DBLITZ2_AB3=ON`;
`programs/blitz2/src/ext.h` compiles the 61 AB3-specific extension points
and 2 data objects as `static inline` BB2 bodies from `ext_bb2.h`; 7 points
stay out of line because TED and `blitz2-compiler` implement them
differently. Its report (`reports/switch-off.md`, "The split of the
extension points") is the inventory this design starts from; the call
sites below are those of main `f39b55b95`.

The user's decisions (round `temporary-ab3-mode-removal`, decisions file
`~/.local/share/bb2-c-work/decisions/rounds/temporary-ab3-mode-removal/decisions.md`;
quoted, not reworded):

- "2026-12-15 Remove AB3 mode and start again from zero": "Ich würde am
  liebsten **alles**, was mit dem AB3-Modus zu tun hat komplett aus dem
  Repository entfernen und wieder bei 0 beginnen." and, why not by a spec
  change alone: "[...] dass dann auch alle Tests, die auch gegen den
  AB3-Modus prüfen, ebenfalls überarbeitet werden müssen. Für nix."
- "2026-12-15 Scope of the removal": "D-058 für späteren Neuanfang stehen
  lassen, ext.h entfernen AB3-Issues schließen mit entsprechendem
  Kommentar, dass der AB3-Modus später wiederkommt, Rundenname ist
  temporary-ab3-mode-removal. AB3-Tests alle entfernen, den gesamten Code
  entfernen, der **nur** AB3-spezifisch ist."
- "2026-12-15 Specs with AB3 mentions are revised too": "Die Specs, die
  AB3-Hinweise enthalten müssen natürlich auch überarbeitet werden"
  (with the coordinator's addition: mentions of AmiBlitz3 as a historical
  source or reference, not as a mode of the port, can stay; those kept
  are listed with a reason).
- "2026-12-15 The questions Q1-Q6 of the change: as recommended": "Q1,
  Q2, Q3a, Q3b, Q4, Q5, Q6: Wie empfohlen" (section "Decided questions").
- "2026-12-15 No AB3 mode in the test matrix": "In der Test-Matrix darf
  der AB3-Modus auch nicht auftauchen.", narrowed by "2026-12-15 Only AB3
  mode leaves the matrix": "Ok, ich meinte nur den AB3-Modus. Die
  Messungen mit dem AmiBlitz3-Compiler bleiben erhalten."

General entries that bear on it: D-058 ("AB3 mode is a superset of BB2
mode"; stays for the new start), D-042 (no history notes in rule texts;
the wording of rule texts), D-047 (testing in proportion), D-050 (working
data in this change), D-051 (C/C++ and CMake only).

## Goals / Non-Goals

**Goals:**

- Nothing of AB3 mode is left in the tree outside `archive/`,
  `openspec/changes/archive/` and the kept mentions of AmiBlitz3 as a
  source or reference (section "Kept mentions").
- The results of BB2 mode stay byte-identical (rule 3): the prev
  comparison without `PREV_INTENDED`.
- Every commit of the change builds without warnings and passes
  `ctest --preset host`.

**Non-Goals:**

- A new AB3 mode, or preparing one (no hooks kept "for later").
- Re-planning the open changes that rest on `blitz2-ab3` (Q4: a note in
  each, re-planned when their work starts).
- Any change of BB2 behaviour other than `blitz2-compiler`'s message for
  `-mode` (Q1).

## Decisions

### D1 Commits and their order

One worktree branch, nine commits in this order (groups 1-9 of
tasks.md; group 10 is the acceptance, the archive a follow-up); each builds
without warnings and passes `ctest --preset host` (groups 1-3 also the
tests named in tasks.md):

1. `build: remove blitz2-ab3, tedstub-ab3 and the AB3 tests` (group 1):
   the programs, `tests/ab3/`, the option and every `if(BLITZ2_AB3)`
   block, the AB3 registrations of the other tests, the preset `oracle`.
2. `blitz2: remove the AB3 extension points` (group 2): `ext.h`,
   `ext_bb2.h`, `ext_bb2.c`, the call sites (D2), the 7 host points (D3),
   `checkcore` (D4), the AB3-only code of the core and of `shared/` (D5).
3. `tools: remove the AB3 parts of the test tools` (group 3): the test
   model's AB3 compilers, the corpus runner's `cli=`, `shared/tokenizer`,
   `bbsrc ab3`, the AB3 host tests (D6).
4. `refactor: rename the command line and the host points` (group 4,
   sonnet): the mechanical rename of D10 (Q2).
5. `openspec: AB3 mode out of the specs` (group 5): the Purpose lines
   (the deltas are this change's, synced at the archive).
6. `openspec: discard ab3-libs-variant and ab3-mode-g5, AB3 out of the
   open changes` (group 6).
7. `docs: AB3 mode removed` (group 7), with the names of D10.
8. `site: AB3 mode removed` (group 8).
9. `chore: AB3 mode out of CLAUDE.md and the agent definitions` (group
   9; the wording of Q5, approved).

Group 1 before group 2: with the programs gone, `ext.h`'s `#if
BLITZ2_AB3` branch has no user, and group 2 can drop the define. Group 3
is independent of group 2 and may come before it. The rename (group 4)
comes after the removals, so it renames only what stays; the docs
(group 7) come after it and use the new names. The README of a tool
whose subcommand goes changes in the same commit (the `host_readme_test`
checks it).

### D2 The AB3-specific extension points: replaced by their BB2 bodies

`ext.h`, `ext_bb2.h`, `ext_bb2.c` and `tests/checkcore/ext_bb2.c` are
deleted; `blitz2.h:23` and `clirun.c:32` no longer include `ext.h`. Every
call site of an AB3-specific point gets the BB2 body of `ext_bb2.h` written
into it. Since the default build already compiles these bodies `static
inline` into their callers, the compiled code is expected to stay the
same; the prev comparison is the check (group 10).

All paths below are in `programs/blitz2/src/`; "→" is the replacement.

Data:

| Point | Site | Replacement |
|---|---|---|
| `ext_toklist` | `main.h:189` `#define tokens (*ext_toklist)` | `#define tokens (*(struct token *)&tokimg)` (the form before the extension points, commit `13ad617fa`); the comment at `main.h:185-187` without "of the program's mode (ext.h)" |
| `ext_mathq` | `main.h:157` `#define mathq ext_mathq` | `#define mathq (247-55)`; comment `main.h:155-156` without "of the program's mode (ext.h)" |

Libraries, residents, compile, the end of the program:

| Point | Site | Replacement |
|---|---|---|
| `ext_makelibs` | `main.c:1195-1196` | lines removed |
| `ext_loadlibs` | `asmlibs.c:2013` `if (!ext_loadlibs(&tail)) {...}` | the block's body unconditional |
| `ext_loaduserlibs` | `asmlibs.c:2034-2037` | `if` with its body removed |
| `ext_libsmissing` | `asmlibs.c:2294-2299` (comment and `if`) | removed |
| `ext_freelibs` | `asmlibs.c:2589` | removed |
| `ext_resbegin` | `stmts.c:1562` | removed |
| `ext_loadres` | `stmts.c:1572-1576` `if (ext_loadres(res)) {...} else {...}` | the `else` body only |
| `ext_compilestart` | `compile.c:257` | removed |
| `ext_passstart` | `compile.c:864` | removed |
| `ext_passend` | `compile.c:913` | removed |
| `ext_nextline` | `compile.c:379`, `compile.c:399` | removed |
| `ext_savefile` | `parse.c:227-228` | removed |
| `ext_result` | `climain.c:47-48`, `progmain.c:100-101` | removed (and the variable `rc` where it is then unused) |

Includes:

| Point | Site | Replacement |
|---|---|---|
| `ext_incdevice` (TRUE) | `libcall.c:1786` `if (device && dirlen && ext_incdevice())` | `if (device && dirlen)`; comment `libcall.c:1784-1785` and `libcall.h:270` without "AB3 mode keeps it (ext_incdevice)" |
| `ext_incname` (returns `len`) | `tokens1.c:951` `doinc2(ext_incname(makeiname(FALSE)))` | `doinc2(makeiname(FALSE))` |
| `ext_xinclude` | `tokens1.c:889-890` | removed |

Tokens and syntax:

| Point | Site | Replacement |
|---|---|---|
| `ext_newtoken` | `compile.c:1532`, `eval.c:4339` | removed |
| `ext_funcstmt` | `compile.c:1498` `p->rettype >= 0 && !ext_funcstmt(p)` | `p->rettype >= 0` |
| `ext_token` | `compile.c:1518-1519` | removed |
| `ext_newsyntax` | `compile.c:1418` `ref->procnum != l->procnum && !ext_newsyntax()` | `ref->procnum != l->procnum` |
| `ext_macargs` | `compile.c:499-501` `if (ext_macargs(m, &args, &narg)) { srcptr = args; } else if (*args++ == '{') {` | `if (*args++ == '{') {` |
| `ext_namelabel` | `compile.c:1339-1342` | removed |
| `ext_dotlabel` | `compile.c:1383` | removed |
| `ext_stmtprefix` (returns `c`) | `compile.c:1300` | removed |
| `ext_comment` | `parse.c:553-554` | removed |
| `ext_letter` | `eval.c:3040` `... \|\| c == '\\' \|\| ext_letter(c)` | the last operand removed |
| `ext_element` | `eval.c:3050-3051` | removed |
| `ext_cnifstart` (returns `c`), `ext_cnifend` | `tokens1.c:346`, `tokens1.c:349` | removed; `(void)c;` at `tokens1.c:347` stays only if `c` is otherwise unused |
| `ext_asmshortbra` (TRUE) | `asmlibs.c:186` `e->flag == 2 && ext_asmshortbra()` | `e->flag == 2` |
| `ext_modpow2` (TRUE) | `eval.c:1354`, `eval.c:7299`, `eval.c:7319` `... \|\| !ext_modpow2()` | the operand removed; comments `eval.c:1347-1348`, `7216`, `7241`, `7292`, `7314`, `7746` without the AB3 sentences |
| `ext_constant` | `eval.c:3272-3274` `if (ext_constant(...)) { pattern = TRUE; } else { ... }` | the `else` body only; comment `eval.c:3290-3292` without "of the AB3 extension" |
| `ext_shared` | `tokens1.c:849-850` | removed |
| `ext_sharedvar` (NULL) | `parse.c:1514-1516` | removed; the block `parse.c:1429-1433` (`if (flagmask & 1) { if (!(v->flags & 1)) pointerr(); }`) stays, only its comment "reached only in AB3 mode ..." is reworded: C3 |

Command-line run (`clirun.c`):

| Point | Site | Replacement |
|---|---|---|
| `ext_clioptions` (0) | `clirun.c:298-302` | `mode` and the call removed; `if (xb) {...}` becomes the first branch of what follows |
| `ext_clitokfile` | `clirun.c:415-416` | `mem = tedlines(name, len);` |
| `ext_cliload` | `clirun.c:431-432` | removed |
| `ext_clidone` | `clirun.c:506-507` | `freeall();` |

The head comment of `clirun.c` (lines 1-23) and the comments at
`clirun.c:271-273`, `362-367`, `424-426` lose the mode and AB3 wording.

Strings, types, macros:

| Point | Site | Replacement |
|---|---|---|
| `ext_strescape` | `eval.c:4450-4451` `if (c == '\\' && ext_strescape(&len)) continue;` | removed; comment `eval.c:4430` without "AmiBlitz3's escapes with it (ext_strescape)" |
| `ext_dcbescape` | `tokens1.c:633-634` | removed |
| `ext_assignstart`, `ext_assigncheck` | `tokens2.c:1408`, `tokens2.c:1411` | removed (check the braces of the block they stand in) |
| `ext_evalvalue` | `eval.c:3316`, `eval.c:4786`, `eval.c:4904` | removed; `eval.c:4904` `ext_evalvalue(ext_proctype(...), 0)` removed whole; `tokvalact` (`eval.c:2933-2939`) and its `stateact` at `eval.c:2975-2976`: C2 |
| `ext_strpointer` | `eval.c:886`, `eval.c:891`, `eval.c:894` | removed |
| `ext_macrodef` | `tokens1.c:1043`, `tokens1.c:1107` | removed |
| `ext_macrolineend` (0) | `tokens1.c:1051-1055` the `for (endifs = ...)` loop | removed, with `endifs`; comment `tokens1.c:1087-1093` keeps the AmiBlitz3 reference of the fix (#968) and drops "(in AB3 mode a Then of the line is closed with ": End If")" |
| `ext_macrotoken` | `tokens1.c:1095`, `tokens1.c:1102` (and the `else` around 1102 if it becomes empty) | removed |

Procedures:

| Point | Site | Replacement |
|---|---|---|
| `ext_procrettype` | `tokens2.c:280-281` `if (!ext_procrettype(&mode)) mode = sizespec2();` | `mode = sizespec2();` |
| `ext_procfast` | `tokens2.c:306` | removed |
| `ext_procdef` | `tokens2.c:320` | removed |
| `ext_procoptional` (returns `c`) | `tokens2.c:335` | removed |
| `ext_procparam` | `tokens2.c:356` `if (!ext_procparam(...)) {...}` | the body unconditional |
| `ext_procmax` (7) | `tokens2.c:363` `npars >= ext_procmax()` | `npars >= 7` |
| `ext_procentry` | `tokens2.c:377` `if (!ext_procentry(p, st)) {...}` | the body unconditional |
| `ext_procclrloc` (TRUE) | `tokens2.c:400` | `tokejsr2(clrloc);` unconditional |
| `ext_procstatics` | `tokens2.c:432` | removed |
| `ext_procstackbytes` | `tokens2.c:498`, `compile.c:1509`, `eval.c:4859` | `(UWORD)((p->nparams >> 4) << 2)` at each site (or one `static inline` helper in the header of `struct proc`'s users, e.g. `structs.h`, if three copies read worse; implementer's choice, same code) |
| `ext_proctype` | `eval.c:4904` only | goes with that line |
| `ext_procnoargs` | `asmlibs.c:647-648` | removed |
| `ext_procargs` | `asmlibs.c:649`, `asmlibs.c:651` | removed |
| `ext_procdefaults` | `asmlibs.c:633-634` `if (proc && ext_procdefaults(proc, n - cnt)) break;` | removed; a parameter (`proc` of `fetchpees_p`) that only served a point goes too if it is then unused |

Every function of the table above is called only at the sites listed
(`git grep -n '\bext_'` outside `ab3*.c`, `ext.h`, `ext_bb2.*`, 145 lines).
After group 2, `git grep -n '\bext_' -- programs/blitz2/src` shows only
the 7 host points (D3) and `ext_bb2ed.c`.

### D3 The 7 host points: to the headers of their callers

`ext_incopen`, `ext_readinc`, `ext_incline`, `ext_incdone`, `ext_errpos`,
`ext_warnsets`, `ext_warning` stay: `ted` and `tedstub-c` link
`ext_bb2ed.c`, `blitz2-compiler` links `compargs.c` and `cliinc.c`.
Their declarations and doc comments (`ext.h:47-99`) move, unchanged, to the
headers of the chunk files that call them:

- `parse.h`: `ext_errpos` (called `parse.c:637`), `ext_warnsets`
  (`parse.c:679`), `ext_warning` (`parse.c:694`, `697`, `768`, `772`);
- `libcall.h`: `ext_readinc` (`libcall.c:1843`), `ext_incline`
  (`libcall.c:1806`), `ext_incdone` (`libcall.c:1813`, `1880`),
  `ext_incopen` (called `tokens1.c:971`; `tokens1.c` includes
  `blitz2.h`, which includes both headers).

Not `b2host.h`: its services are bound per program differently
(`tedstub-c` takes the headless editor's services but TED's points).
Group 4 renames them (D10). The head comment of
`ext_bb2ed.c` and the comments at `cliinc.c:3-14`, `compargs.c:1-10`,
`parse.h:103-104, 122-130, 150` drop "extension points", `ext.h` and
blitz2-ab3. (Plan choice C1.)

### D4 `checkcore.cmake`: removed

`programs/blitz2/checkcore.cmake` only checks that no file of `src/`
except `ext.h` contains `BLITZ2_AB3`. With the define gone it guards
nothing: removed with its POST_BUILD command
(`programs/blitz2/CMakeLists.txt:195-196`), the variable
`blitz2_checkcore` (`:144-145`), its two broken-input tests
(`blitz2_checkcore_broken`, `blitz2_checkcore_broken_extbb2`, `:351-366`)
and `tests/checkcore/`. `LINK_DEPENDS ${blitz2_src_files}` (`:178`)
stays: `blitz2-compiler`'s POST_BUILD keyword check reads `src/toklist.h`
(`:289-298`). The comment at `:185-191` loses the checkcore sentence;
`docs/development.md` its line on it (group 7). The define
`BLITZ2_AB3=0/1` of `blitz2_compile` (`:50-57`) goes in group 2.

### D5 Keep or remove: the code outside the extension points

The rule of the decision: code that only AB3 mode (blitz2-ab3,
tedstub-ab3, the AB3 tests or specs) uses goes; code a remaining program,
tool or test uses stays. Line numbers of main `f39b55b95`.

**Removed (only AB3):**

| Item | Where | Reason |
|---|---|---|
| The AB3 modules | `programs/blitz2/src/ab3*.c`, `ab3.h`, `ab3date.h` | blitz2-ab3, tedstub-ab3 only |
| `ab3cli.c` | `programs/blitz2/src/ab3cli.c` | blitz2-ab3 only |
| The host test `blitz2_ab3date` | `programs/blitz2/tests/host/CMakeLists.txt:4-21`, `test_ab3date.cpp` | tests `ab3date.c` |
| `TK3`, `TK3LAST`, `M(bb2, ab3)` of the token list | `toklist.h:14-33` (head), `:56`, `:95`, `:230`, `:322`, `:363`, `:364` (`M(...)` becomes its first argument), `:365-374` (the 8 `TK3` nodes and their comment) | the AmiBlitz3 list (`tokimg_ab3`, `ab3tok.c`); `main.c:54-56`, `:77-78` and `tokcode.h` lose their `TK3`/`M` definitions; `tokcode.h:66` `TOK_OPTIMIZE` becomes `TOK_RUNERRSOFF` (the last BB2 token); `tokcode.h:11-24` comment |
| The library group `LIBG_AB3` | `structs.h:444`; comments `structs.h:405`, `asmlibs.h:187` | `ab3libs.c` only |
| `stbuff`'s two extra slots | `data.c:127`, `data.h:131`: `stbuff[10]` → `stbuff[8]` (the asm's size) | AB3 mode's ten parameters; BB2 writes at most 6 pairs of words (`tokens2.c:339`, `:376`, `npars < 7`). C4 |
| `EVF_FILLER` | `exprtree.h:96` | no user (`ext_strfiller` is gone); the values of the other flags stay |
| `cli_incheaderline`, the slot field `hdr`, the `nh` of the job's `tokfile` | `cliinc.c:26-29`, `:63`, `:71-75`, `:79-85`; `clirun.h:80-84`; `clirun.c:406-418` (`tokfile`, `*nh = 0`); `ab3job.h:82-89` | the embedded header of an AB3 text include; only `ab3inc.c` calls `cli_incheaderline` |
| `ab3args_parse`, `ab3args_usage`, the `-mode` branch | `shared/ab3job/ab3args.c:10-31` (`MODE_*`, the usage of blitz2-ab3), `:197-200` (`bb2` flag, `prog`), `:234`, `:246-252` (`-mode`), `:258` (`bb2 && eq(opt, "mode")`), `:272-275`; `ab3job.h:157-158`, `:164-188` | blitz2-ab3's command line; `parse()` keeps only blitz2-compiler's form, `-mode` is an unknown option (Q1) |
| The job's `magic`, `force`, `mode` and `AB3JOB_MAGIC` | `ab3job.h:28-29`, `:72-76`; `ab3args.c:202-210`; `compargs.c:74` (`job.mode = XTRA_MODE_BB2`) | read only by blitz2-ab3 |
| `ab3args_rc` | `ab3args.c:282-293`, `ab3job.h:205-211` | used only by `ab3main.c` and the test |
| `xtra_mode()`, `enum xtra_mode`, `xtra_is_ab3_xtra()` | `shared/xtra/xtra_mode.c` (file), `xtra.h:353-382`, `xtra.c:362-388`; `xtra.h:34-38` comment | the mode of a source in blitz2-ab3; no other caller |
| `shared/tokenizer/` | whole; `shared/tokenizer/CMakeLists.txt`, top `CMakeLists.txt:393`, `tools/lib/tokenizer/`, `tools/lib/CMakeLists.txt:29`, `:133` | AmiBlitz3's tokeniser (design D2 of `ab3-mode-g2`, spec `ab3-compat/tokenizer`); users: blitz2-ab3 and `bbsrc ab3`/`ab3-cmp` |
| `bbsrc ab3`, `bbsrc ab3-cmp` | `tools/bbsrc/cmd_ab3.cpp`, `bbsrc.h:15-16`, `main.cpp` (registration, head comment), `CMakeLists.txt:5-8`, `:20-25` (`ab3tok_tool`), `ab3-tooltest.cmake`, README sections | the AmiBlitz3 loader and its comparison with AmiBlitz3's `-save`; `detok-tooltest.cmake:20-22` takes its tokenised input otherwise (C5) |
| `testlib`'s AB3 list and `basictest_macros_tokens_ab3` | `libs/userlibs/testlib/CMakeLists.txt:27`, `:33-34`, `:44-47`, `:90-99` | blitz2-ab3's list, AmiBlitz3's BigLibs |
| The prev entries `ab3_cli_prev`, `corpus_cd_ab3_prev` | `cmake/prev.cmake:26`, `:33`, `:119`, `:291`, `:315`; `tools/lib/previntended` (comments `previntended.c:11`, `.h:16`, `:23`); `tests/corpus/CMakeLists.txt:1121` | AB3 tests |

**Kept (BB2 mode or a remaining tool uses it):**

| Item | Where | Reason |
|---|---|---|
| The 7 host points | D3 | TED, tedstub-c, blitz2-compiler |
| `shared/ab3job` (`struct ab3job`, `AB3JOB_RC_*`, `ab3job_rc`, `ab3args_parse_bb2`, `ab3args_usage_bb2`, `ab3args_warnings`, `warnlist.h`, the warning lists) | `shared/ab3job/` | blitz2-compiler's command line (`compargs.c`, `clirun.c`, `clijob.c`, `cliinc.c`, `climain.c`), the warnings' names (`parse.h`, `tests/corpus/runner`); renamed in group 4 (D10) |
| `ab3args.c`'s list of AmiBlitz3's other options refused as "not supported" | `ab3args.c:63-66` | blitz2-compiler's command line (spec `compiler/command-line-compiler`); AmiBlitz3's CLI mode as the reference of the option names |
| `cliinc.c`, `clijob.c`, `clirun.c`, `clihooks.c`, `climain.c` | `programs/blitz2/src/` | blitz2-compiler (their AB3 comments reworded) |
| `evaldepth` | `eval.c:138`, `:3878`, `:1838`, `tokens2.c:1268-1280` | used by the intrinsics and the typing; only its comment `eval.h:119-122` loses "for the extension points of ext.h" |
| The AmiBlitz3 file formats of `shared/xtra` (`xtra_ab3.c`, `XTRA_T_AB3`, `struct xtra_ab3`, the `.ab3` header) | `shared/xtra/xtra_ab3.c`, `xtra.c:302-330` (`xtra_detect`), `:475-500` | blitz2-compiler's `xtra_detect` (`clirun.c:293`, `compargs.c:114`) and the host tool `tools/xtra` (`docs/libs/readable-sources.md`); AmiBlitz3's format, not a mode of the port; kept by Q3a; its names stay (C11) |
| `tools/xtra` with `--ab3`, `xtra_ab3_examples`, `test_xtra_ab3*`, `xtra_ab3_full.h` | `tools/xtra/`, `tools/tests/` | as above; the fetch `ab3gh` (`cmake/fetch-originals.cmake:68-83`, `:405-417`) stays for `xtra_ab3_examples` |
| `riamosfunclib`'s AmiBlitz3 SVN binary | `cmake/fetch-originals.cmake:67`, `:390-403`; `libs/userlibs/rwe/CMakeLists.txt:46`, `:63-66` | the RWE libraries' reference (stage B) |
| `ab3c` in `cmake/prev-build.cmake:65-68` | | the repository's former directory name (a path of the snitch link), not AB3 mode |
| `bbsrc tokens --last`, `bbsrc detok --last` | `tools/bbsrc/cmd_tokens.cpp:11-12`, `:102`, `cmd_detok.cpp:12` | a generic option (several lists in one binary); only "(blitz2-ab3)" goes from the help text and README |
| `exprmatrix`'s measured column `ab3` and `EM_AB3` | `tools/lib/exprmatrix/exprmatrix.h:265`, `classify.c`, `tests/corpus/tests-exprmatrix/measured.tsv` | AmiBlitz3 v3.14.0's recorded values, a reference column ("Only AB3 mode leaves the matrix"); new cells are not measured with AmiBlitz3 (Q3b; the delta of `testing/expression-matrix`) |

**Removed from the test tools (group 3):** the parts listed in D6.

### D6 The tests

Deleted whole: `tests/ab3/` (with `CMakeLists.txt`, `cli*`, `model/`,
`tokenise.cmake`, `equivalence-subset.txt`, ...), `tests/corpus/cd-ab3-subset.txt`,
`tests/corpus/runner/bundle-selftest/ab3-one.*`, `ab3-two.*`,
`tools/tests/test_tokenizer.cpp`, `test_xtra_mode.cpp`,
`programs/blitz2/tests/host/test_ab3date.cpp`,
`programs/blitz2/tests/checkcore/`, `tools/bbsrc/ab3-tooltest.cmake`.

Cut to their BB2 side (the AB3 cases, branches and keys go; the BB2 cases
stay as they are, with the same expected data):

- `cmake/basic-test-model.cmake`: the argument `AB3` (`:18`, `:144`,
  `:231-245`), the runner keys `ab3`, `amiblitz3`, `ab3-tree` (`:61-70`,
  `:98-99`), the `_oracle` side and label (`:22-23`), `VARIANTS`
  (`:31-32`, `:198`) if no other caller passes it.
- `tools/lib/testconf` (`testconf.c:20-27`, `:674-677`, `:856`;
  `testconf.h:359-461`, `:528`; `testmatrix.c:500-620`, `:707`, `:739`;
  `testassert.c:692`): the compilers `ab3`, `amiblitz3`, `source-mode`,
  `oracle`, `tc_cell_ab3`, `check_ab3`, the `variant` of a deviation and
  its check, `compile.rc` (only command-line cells had it; spec
  `testing/basic-test-runner`, REMOVED "The return code of a command-line
  compile").
- `tools/lib/testjudge` (`testjudge.c:1135`, `:1309-1327`, `:1450`;
  `testjudge.h:242-278`): the bundles of `compiler=ab3`, the oracle side.
- `tools/lib/testpp` (`testpp.c:789-880`, `testpp.h:47-168`,
  `testpp_int.h:65-69`, `testform.c:488-490`, `testdriver.h:8-9`): the
  source mode, `@@` joining, the header block.
- `tools/lib/testreg` and `tools/testreg` (`testreg.c:304`, `:354`,
  `:662-708`, `:745-758`; `testreg.h:8-23`, `:72`, `:116-126`;
  `main.cpp:239-240`; `tooltest.cmake`, 68 lines with AB3): source modes,
  the oracle side, the AmiBlitz3 retry, `--variants`.
- `tests/corpus/runner` (`caserun.c`, `caserun.h:91-92`, `:379-415`,
  `:565-605`; `corpus.c:688-693`, `:1246-1260`, `:1392-1393`,
  `:1717-1729`, `:2028`, `:2099`; `corpus.h:76-77`, `:314-325`, `:388`,
  `:634`, `:693`; `cd.c:43`; `cmd_case.cpp:54`; `test_caserun.c`,
  `test_corpus.c`, `test_cdcmp.c`): `cli=ab3|amiblitz3`, the Blitz3: tree,
  the console warnings and compile result of a command-line compile,
  `tedstub-ab3`. A function goes only if `git grep` finds no other caller
  (the console parsing may serve `tests/blitz2/compiler-cli`; check before
  deleting).
- `tests/corpus/runner/bundle-selftest.cmake`, `CMakeLists.txt:39-40`
  (the include of `shared/ab3job` stays: `warnlist.h`), `README.md`.
- `tests/corpus/CMakeLists.txt:83`, `:335-336`, `:570-622` (`cd_ab3`,
  `CORPUS_CD_AB3_FULL`), `:1121`, `:1167` (`-DAB3=`); `tests/corpus/amiga/CMakeLists.txt:17`,
  `:33-36`; `tedstub.c` comments.
- `tests/bug-orig/CMakeLists.txt:160`, `:858`, `:880`: the lists for
  the equivalence of blitz2-ab3.
- `tests/blitz2/CMakeLists.txt:335`, `compiler-cli/cases.txt:12` (the
  case `mode`: its expected line becomes the "unknown option" message,
  Q1), `:37`; the source comments of `chr_bb2.bas`, `dcb-backslash`,
  `string-backslash`, `proc-name-fast`, `ptr-word-assign`,
  `debug-off`: the reference to AB3 mode or `ab3-compat` goes, edited in
  place without changing the number of lines (expected line numbers).
  `const-fold`, `expr-tsr-const-point` (`$AAAAAB3F`) are no mentions.
- `tests/bug-orig/compiler/*.test.bas` (4 files): "Correct (AmiBlitz3)"
  names AmiBlitz3 as the reference of the expected behaviour: kept.
- `tools/tests`: `test_ab3args.cpp` (the cases of `ab3args_parse`,
  `-mode`, `force`, `magic`, `ab3args_rc`, `ab3args_usage` go; those of
  `ab3args_parse_bb2` stay), `test_covmap.cpp`, `test_covsel.cpp` (AB3
  names in fixtures: renamed to `blitz2-compiler`/`compiler_prev` only
  where the name is data, not a tested behaviour), `test_testconf`,
  `test_testmatrix`, `test_testjudge`, `test_testpp`, `test_testdriver`,
  `test_testform`, `test_exprmatrix_expect` (the output for
  `tests/ab3/model/exprmatrix`), `test_exprmatrix_classify`,
  `test_previntended`, `test_volamos` (`cli=ab3`), `test_toklist`
  (`TK3`, `M`), `test_xtra_load` (the `xtra_mode` parts only),
  `tools/tests/CMakeLists.txt:225-246`.
- `tools/toklist` and `tools/lib/toklist` (`toklist.c:266-410`,
  `toklist.h:12-34`, README `:50-51`): `TK3`, `TK3LAST`, `M(...)`; the
  committed `site/data/compiler/blitz2.json` must stay byte-identical (it
  has no AB3 token; the POST_BUILD check of `blitz2-compiler` verifies).
- `tools/exprmatrix/cmd_expect.cpp:54` and `tools/lib/exprmatrix/expect.c`
  (`:43-49`): the output to `tests/ab3/model/exprmatrix`;
  `classify.c:453-455`, `:589-590`: the sentence naming
  `docs/ab3/variant.md` (a generated report that a committed file
  contains is regenerated in the same commit).
- `tools/lib/volamos/README.md:46`, `:116`; `tools/lib/outmatch/outmatch.h:3`.
- `cmake/test-cost.cmake:65-73`, `tests/data/test-costs.txt` (226 lines of
  AB3 tests; the cost file of the remaining tests is otherwise
  unchanged), `cmake/test-subset.cmake:8-10`,
  `cmake/emulation-queue.cmake:24`.
- `cmake/fetch-originals.cmake`: the downloads `ab3v314` (`:84-131`,
  `:419-456`) and `ab3dev` (`:132-143`, `:457-475`) go (only the AB3 tests
  and `basic-test-model`'s `amiblitz3` used them); `ab3gh` and the SVN
  binary stay (D5); the `bernd/ab3/...` archive entries stay (`archive/`).
- `tests/release/host/test_release_packages.cpp:506`,
  `test_release_readme.cpp:61`, `cmake/release/ReadMe.in:192`,
  `cmake/release/pack.cmake:24`, `:134`: the release never had AB3 mode;
  the name `blitz2-ab3`/"AmiBlitz3 mode" in the not-included lists goes,
  `archive/amiblitz3` in the pack's list of archive directories stays
  (it exists while `ab3gh` and the SVN binary are fetched).
- `host/CMakeLists.txt:16-18`, top `CMakeLists.txt:64-70`, `:123`,
  `:422-423`, `:454-455`; `CMakePresets.json:88` (`oracle`).

### D7 Specs

The deltas of this change: `ab3-compat/*` and `testing/ab3-tests` REMOVED
whole; 17 specs revised. Where a requirement loses a scenario, OpenSpec
2.4 refuses a MODIFIED block that drops one, so the requirement is
REMOVED and ADDED under a new header with the same text without AB3 mode
(`compiler/expression-types`, `compiler/fast-paths`,
`compiler/intrinsics`, `compiler/literal-characters`,
`testing/basic-test-runner` (3), `testing/previous-commit`). No other spec
or doc names these headers (checked with `git grep`).

The archive leaves the 12 removed specs without requirements; their
directories are deleted at the archive (tasks.md, "Workflow follow-up"). Purpose lines are
not part of a delta: group 5 edits them in the main specs.

The spec files with an AB3 mention, all 29 of `git grep -il ab3
openspec/specs`, and `testing/test-runs`, which names only the preset
`oracle` (`testing/basic-test-runner` names the side `oracle` too):

| Spec | Treatment |
|---|---|
| `ab3-compat/bb2-equivalence`, `command-line`, `directives`, `libraries`, `macros`, `procedures`, `source-mode`, `strings`, `syntax-rules`, `tokenizer`, `type-rules` | REMOVED whole |
| `testing/ab3-tests` | REMOVED whole |
| `compiler/command-line-compiler` | MODIFIED "Usage and argument errors" (Q1) |
| `compiler/debug-constant` | MODIFIED "#__debug tells ..." ("In both modes" goes); Purpose lines 6-7 |
| `compiler/expression-types` | 3 REMOVED (AB3 only), 1 REMOVED + ADDED (library set), 1 REMOVED + ADDED (operand order), 1 MODIFIED (`Mod`) |
| `compiler/fast-paths` | REMOVED "AB3 mode keeps the library division"; REMOVED + ADDED `Mod` by `2^k` |
| `compiler/intrinsics` | REMOVED + ADDED (both); Purpose line 4 |
| `compiler/library-loading` | MODIFIED (both) |
| `compiler/literal-characters` | MODIFIED, REMOVED + ADDED; Purpose line 4 |
| `editor/literal-characters` | MODIFIED |
| `libs/register-contract` | MODIFIED ("an AB3 library" goes) |
| `testing/basic-test-runner` | 11 REMOVED, 3 REMOVED + ADDED, 3 MODIFIED (incl. the two `oracle` ones) |
| `testing/coverage` | MODIFIED (3) |
| `testing/expression-matrix` | MODIFIED "Every cell is measured with the originals and the port" (AmiBlitz3's recorded values a reference column, not needed for a new cell, Q3b); REMOVED "AmiBlitz3 checks the agreement cells"; "AmiBlitz3's index cells without checking" kept (how the recorded values were measured) |
| `testing/host-compile` | MODIFIED (2) |
| `testing/original-comparisons` | MODIFIED (3) |
| `testing/previous-commit` | MODIFIED, REMOVED + ADDED |
| `testing/test-model` | Purpose only (lines 16-19, 21-36, 46-49) |
| `testing/test-selection` | MODIFIED |
| `testing/test-runs` (names `oracle` only) | MODIFIED |

Kept mentions in the revised specs, with the reason (AmiBlitz3 as a source
or reference, not a mode of the port):

- `compiler/debug-constant`, Purpose "AmiBlitz3's name and values" and the
  scenarios "A source's own definition", "A resident's definition": the
  origin of `#__debug` and the example resident `all.res`.
- `testing/expression-matrix`, "Every cell is measured with the originals
  and the port" (the recorded AmiBlitz3 values as a reference column) and
  "AmiBlitz3's index cells without checking" (how they were measured):
  the measurements with AmiBlitz3's compiler stay ("Only AB3 mode leaves
  the matrix").
- `compiler/command-line-compiler`: the option names modelled on
  AmiBlitz3's CLI mode, if the spec names them so.
- `testing/original-comparisons`, "TED oracle": TED's oracle, not
  AmiBlitz3.

### D8 Open changes

- `ab3-libs-variant`, `ab3-mode-g5`: deleted (`git rm -r`), not archived
  (decision "Scope of the removal"; brief).
- AB3 mentions in the others (group 6, edits of their artifacts; none of
  them is re-planned here):
  - `compilerlib-routine-linking`: its delta
    `specs/compiler/library-loading/spec.md` MODIFIES the same requirement
    "The results do not depend on where the code comes from" as this
    change (C6, Q6); `proposal.md:80`, `:127-130`, `design.md:338-339`,
    `:387-388` name AB3 mode and `ab3-libs-variant`.
  - `first-release`: `specs/tooling/release-packages/spec.md:76-80` (the
    package has no `blitz2-ab3`, `ab3cli`, AB3 variant),
    `design.md:26`, `:103`, `:146-147`, `:396-405`, `:582`,
    `reports/linked-licences.md:33` (`shared/ab3job` stays).
  - `string-constant-folding`: `proposal.md:11`, `:41`; `design.md:34`,
    `:38`.
  - `string-direct-paths`: `proposal.md:11`, `:19`, `:28`, `:44-46`;
    `design.md:12`, `:20`, `:26`, `:56`.
  - `compiler-function-optimizer`: `proposal.md:9`, `:37`, `:40-41`;
    `design.md:11`, `:36`, `:42`; `specs/compiler/function-optimizer/spec.md:4`,
    `:34-35` (the scenario "The AB3 header key"); `tasks.md:5`.
  - `buffer-access-annotations`: `tasks.md:10`, `:14`, `:26`;
    `design.md:97`; `proposal.md:49`;
    `specs/tooling/buffer-access-annotations/spec.md:77`
    (`test_tokenizer.cpp`, `xtra_is_ab3_xtra`, `shared/tokenizer` go).
  - `blitz-coverage`: its whole design rests on `blitz2-ab3 -coverage`
    (`proposal.md:7-60`, `specs/compiler/source-coverage/spec.md`): Q4.
  - `console-break-option`: rests on `blitz2-ab3 -ctrlcbreak`,
    `ab3args_parse` and a new extension point (`design.md:9-49`,
    `specs/compiler/console-break/spec.md`): Q4.

### D9 Docs, site, agent definitions

- Deleted: `docs/ab3/` (8 files); `site/src/content/docs/docs/ab3-mode/`,
  `ab3-compared/`, `how-to/ab3-from-the-shell.mdx`; their 10 lines of
  `site/tests/urls/hugo.txt` (`:13-21`, `:295`); the links to them from
  other pages.
- Edited (the AB3-mode mentions go; AmiBlitz3 as a source or reference
  stays, judged per mention): `README.md` (`:101-108`, `:136`),
  `TODO.md` (the item "Source compatibility with AmiBlitz3",
  `:460` ff., and the AB3 mentions of other items; `AB3C:` at
  `:202`, `:216` is the old name of the test drive, not AB3 mode: kept),
  `IDEA.md:294-317`, `AMIGA-EMULATION-SETUP.md:79-82`, `:101`,
  `.github/copilot-instructions.md:31`, `:52`, `.gitignore` (stays:
  `archive/amiblitz3` is still fetched), `tests/README.md` (129 lines),
  `docs/README.md`, `docs/architecture.md`, `docs/structure.md`,
  `docs/development.md` (incl. checkcore, the prev list, the testlib
  sets), `docs/documentation.md`, `docs/formats.md` (AmiBlitz3's formats
  stay as a reference; "blitz2-ab3's loader" and `TOKENIZER_RULES_AB3_LIT`
  go), `docs/token-table.md` (AmiBlitz3's list as a comparison stays,
  `blitz2-ab3` goes), `docs/testing.md`, `docs/testing-old-form.md`,
  `docs/release.md`, `docs/releases/2.10-c1.md`, `docs/v2.10/blitz2.md`,
  `docs/blitz2/` (`deviations.md`: "only blitz2/blitz2-ab3 change" →
  "only blitz2 changes", "BB2 and AB3 mode" goes, AmiBlitz3 commit
  references stay; `expression-tree.md`, `expression-types.md`,
  `extensions.md`, `CONVENTIONS.md`, `bb2-readme.md`), `docs/libs/`
  (`deviations.md:66`, `:285`: AB3 mode's library 44 and "AB3 mode" go;
  `bb2-readme.md`, `cmdlibs-port.md`, `deflibs.md`, `readable-sources.md`,
  `variants.md`), `docs/ted/PHASE3-*.md`, the tool READMEs
  (`tools/README.md`, `tools/bbsrc/README.md`, `tools/xtra/README.md`,
  `tools/exprmatrix/README.md`, `tools/testreg/README.md`,
  `tools/toklist/README.md`, `tools/mktestdata/README.md`,
  `tools/results/README.md`, `tools/blitzres/README.md`,
  `tools/hunkcheck/README.md`, `tools/amiga_run/README.md`,
  `tools/testinfo/rules.txt`, `programs/ted/tools/tedsrc/README.md`),
  the source comments of `libs/` that name AB3 mode (`compilerlib.c:6`
  "AmiBlitz3's" library set, `deflib.h:23`; the AmiBlitz3 provenance of
  fixes stays), `programs/ted/src/core/fileio.c:579`, `shared/edstub`
  comments, `docs/rwelibs/` (AmiBlitz3 as the source of libraries and
  numbers: kept whole).
- Site pages edited: the 33 files of `site/src/content` outside the
  deleted ones (e.g. `docs/index.mdx`, `how-to/index.mdx`,
  `how-to/readable-source.mdx:281-330`,
  `blitz2-internals/compiler-source.md`,
  `compared-with-original/extensions.md`, `introduction/download.mdx`),
  `site/data/fixoverview.yaml` (2 mentions, checked: AB3 mode or
  AmiBlitz3 as a reference).
- The one sentence (decision brief): `README.md` replaces its section
  "AmiBlitz3 sources: AB3 mode, suspended" by one sentence: "An AB3 mode
  (AmiBlitz3 sources) may be planned anew later, as a superset of BB2
  mode (D-058)." — without the D number if the README names no decisions
  elsewhere. `TODO.md`: the AB3 item becomes one open line with the same
  sentence. No other place.
- `CLAUDE.md` and the agent definitions: the wording of Q5, approved by the user (group 9).

### D10 The rename of the kept code (Q2 (b), group 4)

A mechanical rename, no change of logic or text output: every occurrence
in code, CMake, tests and the tool READMEs; the docs follow in group 7.
`git mv` for files and directories.

| Old | New |
|---|---|
| `shared/ab3job/` | `shared/cmdline/` |
| `ab3job.h`, `ab3args.c` (`warnlist.h` keeps its name) | `cmdline.h`, `cmdline.c` |
| include guard `AB3JOB_H` | `CMDLINE_H` |
| `struct ab3job` | `struct cmdline_job` |
| `enum ab3job_rc`, `AB3JOB_RC_OK`/`WARN`/`ERROR`/`FAIL` | `enum cmdline_rc`, `CMDLINE_RC_OK`/`WARN`/`ERROR`/`FAIL` |
| `AB3JOB_PATHLEN` | `CMDLINE_PATHLEN` |
| `enum ab3job_warning`, `AB3JOB_W_ENTRY`, `AB3JOB_W_<id>`, `AB3JOB_W_COUNT`, `AB3JOB_W_ALL` | `enum cmdline_warning`, `CMDLINE_W_ENTRY`, `CMDLINE_W_<id>`, `CMDLINE_W_COUNT`, `CMDLINE_W_ALL` |
| `ab3job_rc()` | `cmdline_rc()` |
| `enum ab3args_result`, `AB3ARGS_EDITOR`/`COMPILE`/`HELP`/`UNSUPPORTED`/`FAIL` | `enum cmdline_result`, `CMDLINE_EDITOR`/`COMPILE`/`HELP`/`UNSUPPORTED`/`FAIL` |
| `ab3args_parse_bb2()` | `cmdline_parse()` |
| `ab3args_usage_bb2` | `cmdline_usage` |
| `ab3args_warnings` | `cmdline_warnings` |
| `tools/lib/ab3job/`, target `lib_ab3job` (output name `ab3job`) | `tools/lib/cmdline/`, `lib_cmdline` (`cmdline`) |
| `tools/tests/test_ab3args.cpp`, ctest `ab3args` | `test_cmdline.cpp`, ctest `cmdline` |
| CMake variables `ab3job_dir`, `AB3JOB_DIR` | `cmdline_dir`, `CMDLINE_DIR` |
| `ext_incopen`, `ext_readinc`, `ext_incline`, `ext_incdone` | `inc_open`, `inc_read`, `inc_line`, `inc_done` |
| `ext_errpos`, `ext_warnsets`, `ext_warning` | `msg_errpos`, `msg_warnsets`, `msg_warning` |
| `programs/blitz2/src/ext_bb2ed.c` | `programs/blitz2/src/incmsg_ed.c` |

None of the new names exists in `programs/`, `shared/`, `tools/`,
`tests/`, `libs/` (checked with `git grep`). The variable `clijob`
(`clirun.h`) and the file `clijob.c` keep their names. `xtra_ab3.c`,
`struct xtra_ab3`, `XTRA_T_AB3`, `test_xtra_ab3*` keep theirs: they name
AmiBlitz3's file format, which stays (Q3a, C11). The check: the build of
group 4 is byte-identical in its results (prev comparison of group 4's
verify task); the programs may differ only by symbol names in the map
files.

## Choices of the planning agent (D-043 (b))

The Plan and Monitor choices C1-C11, each with its reason and rating, are
recorded in `~/.local/share/bb2-c-work/decisions/rounds/temporary-ab3-mode-removal/coordinator-decisions.md`
(entries "2026-12-15 The planning agent's choices C1-C9" and "... C10-C11").
In short: C1 the 7 host points to `parse.h`/`libcall.h`; C2 `tokvalact`
removed (kept if the prev comparison differs); C3 the pointer check of
`fvarfound` kept (blitz2.s:8053-8057); C4 `stbuff[8]`; C5 the input of
`bbdetok_tool` from a fixture or `tedsrc tok`; C6 went to the user (Q6);
C7 `compile.rc` dropped; C8 the fetch `ab3v314`/`ab3dev` dropped; C9 the
commit slicing of D1; C10 the names of D10; C11 the names `xtra_ab3*`
stay.

## Kept mentions

Mentions of AmiBlitz3 that stay, as a source or a reference and not as a
mode of the port: the provenance notes of library fixes (`libs/acidlibs/*.c`,
`docs/libs/deviations.md`, `docs/blitz2/deviations.md` commit references),
the RWE libraries and their numbers (`docs/rwelibs/`, `libs/variants/*/libnums.h`,
`libs/userlibs/rwe/`, `libs/tests/rwe/`), `tests/bug-orig/compiler/*`
("Correct (AmiBlitz3)"), the comments of the core that name AmiBlitz3 as
the model of a fix (`stmts.c:206`, `:1128`, `:1204-1205`, `parse.c:265`,
`eval.c:2374`, `compile.c:1470`, `asmlibs.c:2276`, `tokens1.c:1087-1093`
without its AB3 sentence, `eval.h:323-325`), `.claude/agents/analyst.md`
and `docs.md` (AmiBlitz3's history and commit references),
`cmake/fetch-originals.cmake`'s `bernd/ab3/` and `ab3gh` and the SVN
binary, `.gitignore:15`, `tools/lib/bbdetok/bbdetok.h` (AmiBlitz's token
format), `tools/bbsrc/detok-archive-text.cmake` (AmiBlitz 2.42's tokens),
`tools/lib/amiga_emulation/default.uae:2` (the name of the user's
configuration it was taken from), `tools/blitzlib/decls-data.cmake:9`
(the originals' material), `shared/basictest/check-macros.cmake:14`
only if it names the CD's lists (else the AB3 list goes),
`TODO.md`'s `AB3C:` (the old drive name), `cmake/prev-build.cmake`'s
`ab3c` (the old repository name), the AmiBlitz3 file formats (Q3a),
the recorded AmiBlitz3 column of the expression matrix (`ab3` in
`tests/corpus/tests-exprmatrix/measured.tsv`, `EM_AB3`, `classify.c`;
"Only AB3 mode leaves the matrix"). Every
hex value or hash that happens to contain `ab3` is no mention
(`tests/data/blitz2-cd.tsv`, `tests/data/ted-oracle.sha256`,
`libs/tests/expected/*.txt`, `libs/acidlibs/crunchlib.c:160`).

## Risks / Trade-offs

- [A call site is replaced by something other than its BB2 body] → the
  table in D2 gives each replacement; the prev comparison without
  `PREV_INTENDED` over the corpus, the CD corpus, `tests/blitz2`, the
  bug-orig tests, `ted_ab`, the site examples and the libraries is the
  check. The underlying risk is I5 (an unintended change of results);
  the check turns it into rework before the merge.
- [A test tool loses a function a BB2 test still uses] → D6: delete only
  what `git grep` shows no other caller of; `ctest --preset host` and the
  registration of every BASIC test (the build step) after group 3.
- [A doc or site page still links a deleted page] → `ctest --preset site`
  (link tests) in group 8; `git grep -i 'ab3\|blitz2-ab3\|amiblitz3'`
  over the tree at the end (tasks.md 10.3), each hit kept or removed.
- [Programs change size] → expected: equal or smaller; the sizes of `ted`,
  `blitz2-compiler`, `tedstub-c` before and after go into the report and
  the commit message of group 2 (as in `ab3-switch-off`).

## Contradictions (rule 2)

- **K1 "alles, was mit dem AB3-Modus zu tun hat" against the kept
  AmiBlitz3 file formats.** Resolved by Q3a (keep): AmiBlitz3's format in
  `shared/xtra` and `tools/xtra` stays.
- **K2 Purpose lines in OpenSpec.** Purpose lines are not part of a
  delta; the user's addition asks for them. Group 5 edits the main specs
  directly, which the OpenSpec instructions allow for a Purpose. Named,
  no conflict with a decision.
- **K3 `console-break-option` and `blitz-coverage`** rest on
  `blitz2-ab3`. Resolved by Q4 (a): a note in each proposal, re-planned
  on `blitz2-compiler` when their work starts.
- **K4 Expression matrix.** "No AB3 mode in the test matrix" was first
  read as covering the measured AmiBlitz3 column; "Only AB3 mode leaves
  the matrix" settles it: the column and its measurement requirements
  stay, new cells are not measured with AmiBlitz3 (Q3b), the test model's
  compilers `ab3` and `amiblitz3` go. No result changes: no generated
  test reads the AmiBlitz3 column outside `tests/ab3/model/exprmatrix`
  (`expect.c:1093`, `:1344`, `emit_ab3`), and the committed generated
  files hold no AmiBlitz3 value; `exprmatrix_committed` is the check.

## Migration Plan

One worktree branch, the commits of D1. Rollback: revert the branch's
commits. No data migration: the build directory needs a clean configure
(the option `BLITZ2_AB3` and the preset `oracle` disappear from the cache
and the presets).

## Decided questions

Answered by the user on 2026-12-15 (decisions.md of the round, "2026-12-15 The questions Q1-Q6 of the change: as recommended" ("Q1, Q2, Q3a, Q3b, Q4, Q5, Q6: Wie empfohlen")), all as recommended; the expression matrix further by "2026-12-15 Only AB3 mode leaves the matrix". The texts below are the questions as put to the user, each with its answer.

- **Q1 `-mode` on `blitz2-compiler`.** (a) An unknown option: "unknown
  option -mode", usage, return code 20 (the spec delta and the case `mode` of
  `tests/blitz2/compiler-cli` follow it). (b) Kept refused
  as "not supported" (one entry in the list of AmiBlitz3's options; the
  message unchanged). Recommended (a): `-mode` was an option of
  blitz2-ab3 only. What can go wrong: a user's script that relies on the
  message text; the return code is the same.
  `Point: -mode becomes an unknown option — L2 Possible / I3 Observable / E3 Proven (ab3args.c:234-261, cases.txt:12) → Decide`
  **Decided: (a).**
- **Q2 Rename the BB2 code named after AB3 or the extension points?**
  `shared/ab3job` (directory, `ab3job.h`, `ab3args.c`, `struct ab3job`,
  `AB3JOB_*`, `ab3args_*`, `ab3job_rc`), `xtra_ab3.c` and its names (only
  if K1 keeps it), `ext_bb2ed.c` and the 7 host points `ext_*`. (a) Not in
  this change. (b) A mechanical rename in this change, own
  commit (e.g. `shared/cliargs`, `struct cli_job`, `CLIJOB_*`,
  `cliargs_*`; `host_*` for the points), sonnet. Recommended (b): the
  names would keep pointing agents to AB3 mode, which is the reason of
  this round; the results do not change. Step 2: whether "alles
  entfernen" covers names of kept code is not recorded.
  `Point: rename in this change — L2 Possible / I2 Medium / E2 Reasoned → Decide (step 2)`
  **Decided: (b)**, group 4 with the names of D10 (C10); `xtra_ab3*` keeps its names (C11).
- **Q3 AmiBlitz3 as a reference.** (a) `shared/xtra`'s AmiBlitz3 format,
  `tools/xtra --ab3`, `xtra_ab3_examples` and the fetch `ab3gh`: keep
  or remove (then `blitz2-compiler` treats a `.ab3` name or a
  `; XTRA` header as plain text and looks for its companion `.xtra`: an
  observable change for such sources). (b) The expression matrix: keep
  measuring new cells with AmiBlitz3 v3.14.0 (the two requirements unchanged) or drop it from new measurements and keep the
  recorded column. Recommended: keep (a), drop (b) — (a) is a file
  format a remaining tool reads, (b) is work on AmiBlitz3 the decision of
  2026-12-12 ("An den AB3-Modus werden im Moment keine Ressourcen
  verschwendet") argues against.
  `Point: keep the AmiBlitz3 formats — L2 Possible / I3 Observable / E2 Reasoned → Decide (step 2)`
  **Decided: (a) keep; (b) new cells are not measured with AmiBlitz3, the recorded column stays** ("Only AB3 mode leaves the matrix").
- **Q4 `console-break-option` and `blitz-coverage`.** Their designs need
  `blitz2-ab3` (K3). (a) Left as they are, with a line in each proposal
  "rests on blitz2-ab3, removed by temporary-ab3-mode-removal; to be
  re-planned on blitz2-compiler" (group 6), re-planned when
  their work starts. (b) Re-planned now on `blitz2-compiler`, outside this
  change. Recommended (a).
  `Point: note in the two changes, re-plan later — L2 Possible / I4 High / E3 Proven (their design.md) → Decide`
  **Decided: (a).**
- **Q5 The rule texts in `CLAUDE.md` and the agent definitions**
  (step 2, always the user's). Proposed wording:
  - `CLAUDE.md`, the preset block: the line
    `ctest --preset oracle    # AmiBlitz3's compiler checks tests/ab3; only with -DBLITZ2_AB3=ON (AB3 mode suspended)`
    is deleted.
  - `.claude/agents/implementer.md:43-50` and
    `.vibe/agents/implementer.toml:42-49`: the paragraph "* AB3 mode is
    suspended: ... applies to AB3 mode too." is deleted;
    `.codex/agents/implementer.toml`: the sentence "AB3 mode is suspended
    (...) ...; kept as it was until then: AB3 behavior ..." is deleted.
  - `.claude/agents/tester.md:10`, `.vibe/agents/tester.toml:13-14`,
    `.codex/agents/tester.toml:6`: "`tests/ab3/` (only with
    `-DBLITZ2_AB3=ON`; AB3 mode suspended), " is deleted.
  - `.claude/agents/site-writer.md:32-35`, `.vibe/agents/site-writer.toml:38-41`,
    `.codex/agents/site-writer.toml:7`: "the original "Blitz Basic 2" and
    the AmiBlitz3 support "AB3 mode". AB3 mode is suspended: it is not
    built and not part of the release; pages name it only as suspended."
    becomes "the original "Blitz Basic 2"." (the term list without "AB3
    mode").
  - `archive/amiblitz3` in the lists of archive directories
    (`implementer.md:62`, `tester.md:61`, the `.vibe` copies) and the
    AmiBlitz3 references of `analyst.md`, `docs.md`: unchanged.
  `Point: wording as proposed — L2 Possible / I1 Low / E2 Reasoned → Decide (step 2)`
  **Decided: the wording as proposed is approved.**
- **Q6 Order against `compilerlib-routine-linking`.** Both changes
  MODIFY "The results do not depend on where the code comes from" of
  `compiler/library-loading`. (a) This change archives first; then
  `compilerlib-routine-linking`'s delta drops "and in BB2 mode of
  `blitz2-ab3`" and `ab3_cli` (a task of group 6 edits it now, so both
  deltas carry the same text without AB3). (b) The other order:
  this change's delta is rebased on the other's text. Recommended (a):
  group 6 aligns both deltas now, so either archive order works.
  `Point: align both deltas now — L2 Possible / I4 High / E3 Proven (both delta files) → Decide`
  **Decided: (a).**

## Findings of the implementation

Group 1 (programs, build and AB3 tests):

- Task 3.6 (`exprmatrix` without its output to `tests/ab3/model/exprmatrix`)
  is done in group 1: with `tests/ab3/` deleted, the host test
  `exprmatrix_committed` reports every generated file there as missing, so
  group 1 would not pass `ctest --preset host` without it.
- `tests/bug-orig/CMakeLists.txt`: the tokenised data sources of the
  expression matrix's tests (`exprmatrix-data/`) and the global properties
  `BUG_ORIG_SOURCES`, `EXPRMATRIX_DATA_SOURCES`, `BUG_ORIG_USERLIB` had no
  user but `tests/ab3`; removed with the lists of line 880.
  `tests/corpus/CMakeLists.txt`: the same for `CORPUS_SOURCES`, and
  `cmake/basic-test-model.cmake` for `BASIC_TEST_DRIVERS`.
- The label `oracle` is gone from the exclude filters of the presets, from
  `cmake/emulation-queue.cmake` (the owner of the snapshots) and from its
  test `cmake/emulation-owner-test.cmake`; no test has the label.
- `ctest -N --preset all`: 3338 tests before and after the group, the same
  names; none contains `ab3` or ends in `_oracle` (without
  `-DBLITZ2_AB3=ON` none did before either).
- Task 1.2's check (`BLITZ2_AB3` only in `programs/blitz2/CMakeLists.txt:50-57`)
  holds only after groups 2 and 3: the comments that name the option in
  `programs/blitz2/CMakeLists.txt` are task 2.7's, the one in
  `tests/corpus/runner/bundle-selftest.cmake` task 3.2's.  The task is
  ticked with group 3.
- Task 1.5's check: `github-58a11658` and `github-ff6de060` remain in
  `archive/README.md`, `docs/ab3/usage.md`, `docs/libs/readable-sources.md`
  and `site/.../how-to/readable-source.mdx` (groups 7 and 8, not 6).

Group 2 (the extension points and the AB3-only core code):

- `main.h`: D2's replacement `#define tokens (*(struct token *)&tokimg)`
  does not compile any more: `libhdr.h` (included by `asmlibs.c` after
  `blitz2.h`) has a field `tokens` in `struct libhdr_info`, and the macro
  must stay a declarator there (with `ext_toklist` it was one, `uint16_t
  (*ext_toklist);`).  Kept the form of `ext_bb2.h` instead: `static struct
  token *const tokfirst = (struct token *)&tokimg;` and `#define tokens
  (*tokfirst)` - the code the chunk files had.  The field name in
  `libhdr.h` is left as it is; `asmlibs.c` sees that field with another
  type than `libhdr.c` does (a pointer, not a `uint16_t`), as before the
  change: harmless (the last member, never read in `asmlibs.c`), not
  touched here.
- Task 2.7's check covers `shared`, where `shared/tokenizer` stays until
  group 3 deletes it; ticked with group 3.
- `xtra_is_ab3_xtra()` is kept (D5 removes it): it recognises AmiBlitz3's
  binary `.xtra` format (Q3a keeps the formats), and the kept host test
  `test_xtra_ab3_binary` (D5, "Kept") tests only it.  Only `xtra_mode()`,
  `enum xtra_mode` and `xtra_mode.c` go.
- `loadlibgroup()` (`asmlibs.c`, the translation of blitz2.s:6322) has no
  caller now (its only one was `ab3libs.c`); kept as a function of the
  translation, its comment says so.
- `fetchpees_p()` lost its parameter `proc` (only `ext_procdefaults`
  read it; static).
- `tokvalact` and its `stateact` (C2) are removed; the prev comparison
  showed no difference.
- Task 3.4 (`tools/toklist`, `tools/lib/toklist`, `test_toklist`) is done
  in group 2: `test_toklist` reads the compiler's `toklist.h` and counted
  its 8 `TK3` nodes.  The parts of task 3.5 that the build of group 2
  needs are done here too: `test_ab3args.cpp` cut to
  `ab3args_parse_bb2` (its cases of the shared logic kept on the
  blitz2-compiler form; `-mode` is an unknown option, Q1),
  `test_xtra_mode.cpp` deleted.
- Task 2.3's check (`BLITZ2_AB3`, `checkcore` nowhere outside
  `openspec/changes/archive` and `docs/`) holds for the code after group
  3 (`tests/corpus/runner/bundle-selftest.cmake`); `CLAUDE.md`, the agent
  definitions, `README.md`, `TODO.md`, `tests/README.md`, `site/` and the
  specs are groups 5 to 9.  Ticked with group 3.
- Program sizes (bytes; the prev build of 65190d11e / after group 2):
  blitz2 1500 / 1500, blitz2-compiler 235692 / 235480, ted 270392 /
  270420, tedstub-c 204000 / 204124.  ted and tedstub-c grow (28 and 124
  bytes) against D's expectation "equal or smaller": the LTO partitions
  inline differently once the points are gone; the results of the
  compilers do not change (the prev comparison).

Group 3 (the AB3 parts of the test tools):

- `tests/README.md`, "The warnings of a compile": its example (a test of
  `compiler = "ab3"` with `compile.rc`) is checked by the host test
  `testconf_readme`, so the paragraph and the example are edited in this
  group (the editor path only; the example asserts the entry of a
  `resclash` warning); the rest of `tests/README.md` is group 7's.
- `testreg`: the probe of the matrix before the preprocessor stays (a
  configuration without cells gives the matrix's error alone, as
  before); the check of a side's source mode, `--variants` and
  `treg_variants_load` go.
- `test_covsel`, `test_covmap`: the made-up test `ab3_cli` is
  `blitz2_compiler_cli`, the program `blitz2-ab3` `blitz2-compiler` (data,
  the same order of the names); the oracle test case and the AmiBlitz3
  tests of the matrix go.  `tools/testinfo/rules.txt` (task 7.1) still
  names `tests/ab3` and the `ab3_*` tests; no test reads those rules any
  more.
- `test_volamos`: the case of the command line keeps its arguments
  (a second assign, a current directory, five arguments; `lib/volamos`
  keeps them) with neutral names instead of `cli=ab3`'s.
- `test_corpus`: the direct form of another compiler than `blitz2` is
  checked to be none (`blitz2-other`).
- The bundle self-test (`corpusrun_bundle`) loses its bundle c of
  blitz2-ab3; the argument `AB3` of `bundle-selftest.cmake` goes.
- `bbdetok_tool` takes its tokenised input from `tedsrc tok` (C5): the
  same bytes `bbsrc ab3` wrote for its text.
- The registration: `ctest -N --preset all` lists 3336 tests, the 3338
  of the start without `blitz2_checkcore_broken` and
  `blitz2_checkcore_broken_extbb2` (group 2), every other name the same.
- Task 2.7's check: of the files it covers, only
  `shared/basictest/check-macros.cmake:14` still names AmiBlitz3's lists;
  task 7.1 edits it.
