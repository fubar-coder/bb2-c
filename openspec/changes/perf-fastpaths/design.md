# Design

## Context

The causes, the counted cycles and the proposed sequences are in the two analyses of the archived change; this design refers to them by section and does not repeat them:

- G1: `openspec/changes/archive/2026-12-01-type-system-rework/reports/perf-group1-optimisation.md` (sections 0 to 4).
- G2: `openspec/changes/archive/2026-12-01-type-system-rework/reports/perf-group2-causes.md`.

Their cycle figures are counted from 68000 instruction timings, not measured (G1 calibrated its method on three measured loops; G2 measured the loops, not the fixes). Every step therefore measures before and after (spec `compiler/fast-paths`, "Each fast path is measured").

State of the code (main cc2ed4d94):

- compilerlib (system library 64030, `libs/compilerlib/compilerlib.c`) covers `$D600`-`$D616`; `qqmult` `$D601`, `q16mod` `$D60F`, `qmx` `$D615`, `qmw` `$D616`. The compiler takes the routines by number (`programs/blitz2/src/main.h:136`, `eval.c:5558-5567`); no resident and no token table names them. compilerlib is embedded in blitz2 and linked whole into a program that uses it.
- The register saves: qmx `movem.l d2-d4` (68 cycles), qmw `d2-d3` (52), qqmult's `.Lqq64` `d2-d5` (84), q16mod `d2-d5` (84) (G1 section 0).
- `domylib` (`eval.c:2857`) saves d0 at `regat` >= 1 and d1 at `regat` >= 2 and moves the operands to d0/d1; `p5scratch` (`eval.c:6967`) already takes D(r+2)..d5 as scratch without saving.
- The old evaluator (`eval.c:1879`, `2462`) and libtest call `qqmult`/`mixmult` by the existing tokens.
- Mod: `domodb`/`domodw`/`domodl`/`domodq` (`eval.c:2896-2925`), the P5 paths `p5qmod` (`eval.c:7582`), q16mod calls at `eval.c:7661`, `8004-8012`; `p5fastmark` has the power-of-two detection for `/` and `*` (`eval.c:7234`, `7275`), not for Mod.
- Conditions: `doif2` (`tokens1.c:1118`) evaluates the condition with `evalcond` (#1216), then writes `tst.b/w/l d0` (or SPTst for a Float, `tst.l (a7)+` for a string) and `beq.w`/`bne.w` (`thetst1`..`negbr`, `tokens1.c:50-58`); a comparison ends in `cpoke` (`eval.c:2567`: `Scc Dn : ext.w Dn`), the exact Long/Quick comparison in `cmplq` (`eval.c:2595`), the P5 comparison at `eval.c:7873`. `dountil`, Else/EndIf and Wend patch the branch's displacement word at `brapc - 2`.

## Goals / Non-Goals

**Goals:** the loops of G1 and G2 at or below the original where the analyses show a way, with every value unchanged; the user's go/no-go for group 3 on a measured basis.

**Non-Goals:** see the proposal, "Not in scope". No change of a spec requirement of `compiler/expression-types`; no new deviation in `docs/*/deviations.md` (no behaviour changes), except one: with the no-save entries a statement may change d2-d5, documented in `docs/libs/deviations.md` by task 2.1 (decision "2026-12-01 perf-fastpaths 1.1/4.1", Q2); not a fix of an original bug (no issue, no bug-orig test, no `fixed`/`fixed-orig`/`extension` key).

## Decisions by precedent

Each from the entry "2026-12-01 Perf loops slower than the original: new change, archive type-system-rework" of `tasks/decisions.md` (an active recorded answer, within its scope "the new change of these fast paths"), its rule lines quoted:

1. "A: the register save is avoided by second entries without the save (new compilerlib tokens), the existing tokens keep their contract." The alternative of G1 section 0 (the routine drops its `movem`, the compiler saves for r >= 3) is not taken.
2. "B: qmx/qmw get the whole-operand paths (+12 to +24 on the fractional case accepted), only together with A." The whole-operand step comes after the no-save step and is not merged without it.
3. "C/F: all fast paths of group 1 (no-save entries, whole-operand paths, Mod by 2^k as AND, qqmult's core, the non-negative inline Mod lane, q16mod's early out/normalisation) and group 2 go into one new OpenSpec change".
4. "D: the exact Long/Quick comparisons (#1177) stay as they are; the branch on the condition codes instead of Scc/ext/tst/beq for If and While goes into the new change \"if possible\" (instead of only a TODO entry)." Group 3 is last, with a go/no-go after its analysis (planning choice 4).
5. "E: modlib wmod reorder, the copstring short path, Cvi fix A (fix B only after the string terminator is verified for every argument form), strings2lib's early exit for an empty assignment." The early exit's cost on a non-empty assignment (+8 cycles, G2 "binput.inkey") was in the analysis the user chose from, so it is accepted with E.
6. "Every change of results is named with PREV_INTENDED, budgets tightened in the same commit."

Further rules applied as prescribed (step 1 of D-011):

- D-027 ("Eine Änderung an der compilerlib ist immer OK"): the new entries and every executable that grows because compilerlib is linked whole need no question; still named in PREV_INTENDED and the commit message.
- Spec `compiler/expression-types`, "Mod takes the sign of the divisor": "In AB3 mode a `Mod` of two whole operands calls AmiBlitz3's modlib and SHALL keep its value". So Mod by 2^k as an AND applies in AB3 mode only to a Quick Mod; a Word, Byte or Long Mod in AB3 mode keeps its modlib call.
- Spec `compiler/expression-types`, "A division or Mod by a run-time 0 gives the originals' values": "The compiled code SHALL NOT test the divisor before the routines"; the removed `tst.l Db / beq` of the whole lane leaves the `divu` to trap by itself, as required for a Quick Mod by 0. The runtime error checks' "Division by Zero" stays where it is.
- Spec `libs/performance`, "C first, assembler where C stays behind": Cvi fix A is an assembler entry because the C version (`cvistring_c`) measures 36 cycles behind the original (G2); "A speed change is measured": every library step names its cycles before and after and is dropped if it does not improve.
- Spec `libs/register-contract`, "Internal tokens keep their contracts": copstring keeps its d0-d1 save, astring/lastring their d1 save (the short path and the early exit are inside the existing thunk).
- CLAUDE.md, "Git": one topic per commit: one commit per step below.

## Decisions

### Group 1

1. **The no-save entries** (G1 section 0). One new token per routine, from `$D617` in the order qmx, qmw, qqmult, q16mod (`$D617`-`$D61A`); the header range grows to `$D61A`. Each is the body of the existing routine without its `movem`; the existing entry becomes `movem ; bsr body ; movem ; rts` or keeps its own copy, whichever measures equal on the existing token's loops (the existing token's cost may not rise). Contract of a new entry (spec): d0 to d5 may change, a0-a7, d6, d7 kept. The compiler takes the new token where `regat` <= 2 and nothing else holds a value in d2-d5; task 1.1 verifies that condition first (G1's "Not verified" item: nothing outside the evaluator holds d2-d5 across an operator at r <= 2, and AB3 mode's use of these routines). The old evaluator's calls (`eval.c:1879`, `2462`) keep the existing tokens unless 1.1 shows the same condition holds there.
2. **qmx/qmw whole-operand paths** (G1 section 1, options 2 and 3): both factors whole (one `muls.w` of the high words, the range check, `swap`/`clr.w`), one factor whole (two `muls`, commit only when ah*m fits a signed word and the add does not set V, else fall into the four-MULU core). The tests of b first (+12 when only b is tested and taken) as G1 orders them. In the new and the existing entries alike (the value is the same; the existing tokens' callers at r >= 3 get the same gains and the same +12 to +24 on the fractional case).
3. **Mod by a constant 2^k** (G1 section 3, option 1): Quick `andi.l #(m<<16)-1` (k 0..14, and 2^-k down to 2^-16), Word/Byte `andi.w #m-1`, Long `andi.l #m-1`; a negative divisor `neg / and / neg`. Detected where `p5fastmark` detects the power of two for `/` and `*`, and in the old evaluator's `domodb`/`domodw`/`domodl` paths where a constant divisor reaches them. The AND is applied in the type the Mod is computed in today (after the widening of "A whole-number operation is one step wider than its operands"), so `Peek.b(x) Mod 256` keeps its value. AB3 mode: Quick only (precedent above). Folding of two constants is unchanged.
4. **qqmult's new core** (G1 section 2): option 3 (qmx's core with a third exit for bits 32..63) if it measures at or below option 1; otherwise option 1's sequence. The existing whole-operand paths of qqmult stay in front.
5. **The non-negative lane of `p5qmod`** (G1 section 3, options 2 and 3): `move.l Da,Dt / bmi`, `tst.l Db / bmi`, then `swap Db / divu Db,Dt` and the fraction straight from a; the lane's `tst.l Db / beq` goes. Negative operands keep today's code (+24 cycles there, accepted by C/F).
6. **q16mod's early out and normalisation** (G1 section 3, options 5 and 6): last, each its own measured step, kept by planning choice 3.

### Group 2

7. **modlib `domodword`** (`libs/acidlibs/modlib.c:104-114`): G2's sequence (`swap d0 : eor.w d0,d1 : bpl.s 1f : eor.w d0,d1 : tst.w d0 : beq.s 1f : add.w d1,d0`); d1 is free by the operator contract.
8. **strings1lib `copstring`** (`strings1lib.c:60-65`): the short path for a length below 8 inside the thunk, the C routine from 8 bytes on (G2 "bstr.cvi" 1).
9. **stringfunclib Cvi fix A** (`stringfunclib.c:1193-1237`): an assembler entry with `moveq #2,d1 : cmp.l -4(a2),d1 : bhi.s short`. Cvl and Cvq share `cvbytes`; they get the same form only if their own loops show a gain (each a measured step of its own, in the same task).
10. **Cvi fix B, verification only** (G2 "bstr.cvi" 2): the task lists every form of string argument the compiler can pass to Cvi (a variable, a literal, a function result, a concatenation, a field, an array element, a string of length 0 and 1, in both compiler modes and with runtime error checking on and off) and shows from the code (`eval.c`/the string code) and from compiled executables whether the byte after the string is 0 in each. The report goes to `reports/cvi-terminator.md`; the decision to apply B is the user's (rule E), returned with the report.
11. **strings2lib early exit** (`strings2lib.c:90-123`): `beq.s` to `clr.b (a0)` after `move.l d0,-4(a0)` (G2 "binput.inkey").

### Group 3: condition branches

12. **Analysis first** (task 4.1), report `reports/condition-branches.md`. It answers:
    - where blitz2 writes the chain: `cpoke`, `cmplq`, the P5 comparison, the Float comparison (a routine and `Scc`), the string comparison (strcomp and `Scc`), `doif2`'s tests; the original's `blitz2.s` places (by grep and line ranges only: `cpoke` 9322, `doif2` 13275, `thetst1` 12962);
    - which conditions qualify: a lone comparison as the whole condition of `If`, `While`, `Until` (`Repeat`/`Until`), `While`/`Wend`, the one-line `If ... Then`, in both modes; which keep `Scc`: `And`/`Or` chains, `Not`, a comparison used as a value, a comparison as an operand of a comparison, `Select`/`Case`;
    - how the branch is formed: the inverse condition for `posbr` (beq) and the condition itself for `negbr`; `cmplq`'s `eq`/`ne` form (`bne.s` to the `Scc`) needs its own target; `subx.l` leaves Z only cleared, so only the conditions `cmplq` already reads (N^V for lt/ge) may branch; the displacement word must stay at `brapc - 2` for the patches of Else, EndIf, Wend and Until;
    - the condition codes after a Float compare (mathffp `SPCmp`) and after strcomp are valid for a branch;
    - interplay with `evalcond` (#1216), the runtime error checks, the debugger's line steps and AB3 mode (does `ab3`'s oracle or any test compare bytes of blitz2-ab3 executables with AmiBlitz3?);
    - the saving per condition (counted, and measured on `bcmp.*` and a new `If` loop) and the size (-6 bytes per condition);
    - how many executables change (corpus, CD sources, tests/blitz2, bug-orig, site examples), so that the PREV_INTENDED form (a list or `ON`) is chosen.
13. **Go/no-go** (task 4.2): the coordinator returns the report to the user. Only after a go: the requirement "A lone comparison as a condition branches on the condition codes" is added to `specs/compiler/fast-paths/spec.md` with `openspec-update-change`, then the tests and the code (tasks 4.3-4.6). After a no-go the group's tasks are marked not done with the reason, and an open item goes to `TODO.md` only if the user asks for one.
14. **Findings of tasks 4.3-4.6** (2026-12-01; the user's go and answers Q3-Q6 of 2026-12-01). The requirement reads "the condition's last operation is a comparison" (Q5), split into the branch and the conditions that keep their code (the validator's length limit). The code is the report's: `condcmpmark` records the comparison's end (`pc` after `Scc d0 : ext.w d0` and the `Scc`) in `cpoke` at `regat` 0 and in the 48.16 comparison; `doif2` writes the inverse `Bcc.w` when the record equals `pc`. The record is cleared where an evaluation sets `pc` back: the fold (eval.c, `pc = at` after the folded code and the divisor's two), the typing pass's restore (`emitback`) and, beyond the report's list, the constant evaluation of `libcall.c` (its code runs in the constant buffer, the record would point there). The saving is the counted one, 12 to 15 cycles per condition (bcmp, budgets.txt); `bcmp.until` ends below the empty loop (-7.5 per pass) and gets the budget 0. AmiBlitz3's cells of the AB3 twin `tests/ab3/model/cond-branch` differ in three checks by the row `compiler-quick-compare` (#1177), as before the change.

### Tests (every step)

- **Host first:** a new `TEST_CASE` in `programs/blitz2/tests/host/test_exprarith.cpp` models the sequence word by word (16-bit halves with X, as the existing "qmx and qmw equal the 48.16 product (P3, P2)") and compares it with the general model (`exprarith`): edge values, every Byte/Word value for the Mod by 2^k, and a sample as G1's (products: 1.5 million pairs incl. saturating ones; Mod: 600,000 pairs; power-of-two Mod: 300,000). It is committed with the step and must pass before the 68000 code exists.
- **Emulator:** compilerlib's `libs/tests/libtest_q48.c` gets the new tokens with the vectors of the existing ones and a KEEPS case each (the existing tokens' KEEPS unchanged); group 2's values in `systest_mathstr.c`/`systest_cmdlibs.c` stay as their expected data (`libs/tests/expected/`), with new cases where a path had none (copstring lengths 0..8, Cvi lengths 0..2, an empty and a non-empty assignment into existing memory). A new test of the BASIC test model for Mod by 2^k (`tests/blitz2/expr-modpow2.test.bas` with `.test.toml`, no key: the port's behaviour, values equal to the variable-divisor form in the same program) with an AB3-mode twin. The existing `expr-tsr-qmul`, `expr-constmod-*`, the `mod-*` matrix cells and `libtest_q48` keep their values.
- **Perf:** the loops named in tasks.md, added in task 1.2 before any code so every step has its before value; budgets per `tests/perf/budgets.txt`'s header; TARGET of a new loop from the CD's blitz2 2.10 with the CD's libraries (the pass of type-system-rework task 5.1), "-" where the original's value is another value (e.g. its Quick Mod).
- **Prev:** each step's `-DPREV_INTENDED` list is written to `prev-intended/STEP.txt` (one file per step, e.g. `prev-intended/2.1-nosave.txt`) from the run's `prev differs in:` line, and quoted in the commit message (D-028).

### Planning choices (mine)

1. `Point: a spec delta as the new capability compiler/fast-paths, not a modification of compiler/expression-types — the user or a later change may want the fast paths inside expression-types — L2 Possible / I2 Medium / E2 Reasoned → Plan`. Reason: the values are already specified ("Optimizations keep the value"); what is new is the routine contract of the no-save entries, the AB3 boundary of Mod by 2^k and the measurement rule, which `expression-types` does not cover and no other spec does (compilerlib is in no spec today; `libs/register-contract` is about the acidlibs).
2. `Point: no order with the open changes that share files (tests/perf/budgets.txt and tests/perf/bench/bmath.bas with original-products-commands task 4.2, budgets.txt with console-break-option task 4.3, programs/blitz2/src/eval.c with compiler-function-optimizer's afunction) — the change merged second rebases, re-measures the budget lines it touches and regenerates its PREV_INTENDED list — L2 Possible / I2 Medium / E2 Reasoned → Plan`. A loop added to bmath.bas can move other loops of the same program by a few cycles (the layout effect seen in bstr/bproc); the second change re-measures all bmath lines, not only its own.
3. `Point: "only if measured worthwhile" for q16mod's early out and normalisation is read as: a step is kept only where no existing loop of q16mod (bmath.qmod, bq48.xqmodc, xqmodh, xqmodch) gets slower by more than the run noise (+-1.5 cycles) and at least one loop (including a new wrap-around loop) gets faster; a trade-off (one loop faster, another slower) is returned to the user with the numbers — the user may have meant a looser criterion — L2 Possible / I2 Medium / E2 Reasoned → Plan`.
4. `Point: group 3 stops after its analysis for the user's go — the user's "Falls möglich" could be read as "do it if the analysis finds no obstacle" — L2 Possible / I2 Medium / E2 Reasoned → Plan`. Reason: the brief asks for an explicit go/no-go; the change touches nearly every executable and the code paths of every condition, so the user sees the analysis first.
5. `Point: the reports of this change (task 1.1 liveness, 3.5 Cvi terminator, 4.1 conditions) in openspec/changes/perf-fastpaths/reports/ — L1 Unlikely / I1 Low / E3 Proven (D-028) → Monitor`.
6. `Point: new loop names (bmath.qmulw, bmath.qmulc, bmath.qmod16, bmath.wmod16, bmath.bmod16, bmath.lmod16, bq48.xqmodwrap, bcmp.ifwlt and the group 3 loops) — an implementer may need other names where a name exists — L1 Unlikely / I1 Low / E2 Reasoned → Monitor`.

## Risks / Trade-offs

- [The liveness of d2-d5 at r <= 2 is not verified (G1 section 5)] → task 1.1 before any no-save call; the BASIC tests of deep nesting and of commands with four and more parameters around a product (the spec's scenario "A product deep in an expression") are run with the new code.
- [The counted savings may not materialise (bus/DMA alignment, G2 whilelq +1 to +2.5 above the count)] → each step measures; a step without gain is not kept (spec).
- [Option 3 of qmx (one factor whole) has an edge where ah*m is just outside a word but the sum fits] → "commit or fall through"; the host test includes these edges.
- [The whole-operand paths cost +12 to +24 on the fractional general case] → accepted by rule B; only with the no-save entries, so bmath.qmul stays below today's value.
- [Tests that pin inline code (expr-constmod-*, the mod-* matrix cells) change their executables] → named in PREV_INTENDED; their values stay.
- [The strings2lib early exit adds 8 cycles to every non-empty assignment into existing memory] → accepted with rule E; bstr.asg_s (1229 budget, original 1367.5) stays below the original. If a budget line must rise, the commit names it (budgets.txt header: "a budget that goes up is a decision named in the commit").
- [Group 3 changes nearly every executable] → a single step with `PREV_INTENDED`; the full acceptance (`all`, `bug-orig`, `originals`) by the coordinator before the push (D-026).

## Findings of group 1

- **2.1 (no-save entries).** The existing entries keep their own copy of the body: `movem ; bsr body ; movem ; rts` would add `bsr`/`rts` (34 cycles) to the existing tokens. The bodies are written once, as assembler text macros in `libs/compilerlib/compilerlib_bodies.h`, and expanded twice (with the restore and `rts`, or `rts` alone); the existing entries' code is byte-identical to before (compilerlib.obj compared after the macro step alone). qqmult's entry without the save also drops the save of d2 on its path with one whole factor (mixmult's `.Lfrac`, the same macro). The header's last token field is one past the last token, as before: `$d61b` for the entries up to `$D61A`. The choice is made in `domylibns` (eval.c) from the `regat` where the code is written; the prep pass's `tokuse` of the existing token suffices (reports/nosave-liveness.md section 6, now read): `tokuse` and `tokejsr` both mark the token's library used (`findtoke`, asmlibs.c), which is compilerlib for both entries, and `tokuse` collects besides only a routine's other libraries and error checks, of which both entries have none (`BLITZ_NULLSUB(.., 0, 0)`). 2462 (`mixedop`) takes the new qqmult entry in both evaluators, as reports/nosave-liveness.md section 9 found possible.
- **2.2 (whole-operand paths).** The paths for a whole factor stand in front of the entry label (`CL_QMX_ENTRY`, `CL_QMW_ENTRY`), so the four tests branch short backwards and the general case falls through into the save and the four MULU: +24 cycles there as counted (bmath.qmul 396.5 -> 418.1). Both whole needs no register beyond d0/d1 (no save in the existing entries either); one whole factor saves d2-d4 (qmx: L, H' and the word test) or d2 alone (qmw, mixmult's `.Lwhole`) in the existing entries. qmx's one-whole product is H' * 65536 + L with H' = ah * m plus m when al >= $8000 (MULS takes al signed); it commits only when H' fits a signed word and the add sets no V, else d1 is made [m:0] again and the four MULU run (the edge 32767.5 * 1: H' = 32768, the core gives 32767.5). qmw's one-whole product is taken modulo 2^32 and needs no test.

- **2.3 (Mod by 2^k).** A Quick Mod is written by `p5bin` (the exact Mod's branch, where `p5modconst` takes a whole constant divisor; not `p5fastmark`, which marks only 48.16 operations): `p5modpow2const` takes 2^0..2^14, 2^-1..2^-16 and their negatives, before `p5modconst` and before the q16mod call of a constant with a fraction (whose prep `tokuse` it skips). A Mod of whole numbers is not written by the typing pass but by the build (`operate`, the handler's `domodb`/`domodw`/`domodl`), which sees no constant divisor by itself: `binopbuild` notes in the Mod's node (`off`) that its right operand is one integer constant +-2^k, found as `cmpconst` finds a constant (EXF_INTCONST, its leaf, the minus signs after it), when the operation is not folded and the handler's type takes it (`modpow2right`); the prep then names no modlib routine, and `operate` writes the AND. Two attempts showed why it must be so: the divisor read from the code's fold notes (`foldregs`) made the decision differ between blitz2 and blitz2-ab3 for the same source (ab3_bb2_equivalence: EXE DIFFERS), and with modlib still named in the prep while the code called no modlib routine, a later modlong call of the same program crashed (expr-modpow2, case long: "Line 1111 Emulator"; not analysed further: a library named while an expression is built and not called is the suspect). A Word Mod by -1 keeps modlib: domodword's DIVS.W overflows at -32768 and leaves -1, not the floor Mod's 0 (the open original bug of `modlib-word-min-mod` is kept as it is). The constant's load into D(r+1) stays (dead, 4 to 6 bytes). AB3 mode: `ext_modpow2` (ab3libs.c) keeps modlib for a whole Mod; the Quick Mod is the AND in both modes.
- **2.4 (qqmult's core).** Both variants modelled in test_exprarith and measured on the entry without the save: option 1 (G1 section 2, two scratch registers) bmath.qqmul 392.6, option 3 (qmx's core with a third exit, d2-d4) 402.5; option 1 is kept. The existing entry saves d2-d3 now instead of d2-d5 (the core needs no more), so the existing token at regat >= 3 gains as well.
- **2.5 (the non-negative lane).** With the test of a whole 0 gone (`tst.l Db / beq .call`), the `.call` path is reached only with a fraction in the divisor, so its own 0 test (`tst.l Db / bne / divs.w Db,Db`) went with it: a run-time divisor with a fraction calling q16mod is 14 cycles faster (bmath.qmod, bq48.xqmodh, xqmodwrap). A whole 0 traps in the DIVU of the lane (a >= 0) or of the signed code (a < 0), as the spec requires. The signed code pays the lane's two tests: counted +14 cycles for a < 0 (move.l, bmi taken) and for a >= 0 with b < 0 (move.l, bmi, tst.l, bmi taken, less the removed tst.l/beq); no loop of the benchmark has negative operands.

- **2.6 (q16mod, measured and not kept).** Both steps were measured on top of 2.5 (libtest compilerlib: 0 differences for both); neither passes planning choice 3, and the user chose to keep neither (2026-12-01). The q16mod loops after 2.5: bmath.qmod 568.8, bq48.xqmodc 506.8, xqmodh 525.2, xqmodch 506.8, xqmodwrap 612.8. The early out (|a| < |b|): 586.5 (+18), 526.5 (+20), 542.5 (+17), 526.0 (+19), 200.5 (-412): the wrap-around case gains, every other q16mod call pays the test. The counted-loop normalisation: 571.0 (+2), 529.0 (+22), 525.0, 506.5, 596.5 (-16): with no register free, |b| is restored from d1, which takes most of the estimated gain.

## Cost

68000 cycles per call on the A500 (`tests/perf`), every loop this change touched or added. Before: main cc2ed4d94, the values the step commits and the budget header recorded, the source in brackets:

- (a) task 2.1's commit (two runs of the step before, on its base 904eea788, whose code of these loops is main cc2ed4d94's)
- (b) task 1.2's commit and the budget header (two runs on main 9b6516466, the code of cc2ed4d94; the larger value)
- (c) task 3.1's commit (one run on b3575363f, the code of cc2ed4d94)
- (d) task 3.2's commit (one run on 3.1's build; 3.1 does not touch the string libraries)
- (e) task 3.4's commit (one run on 3.3's build; 3.2 and 3.3 did not move these loops: the pass (m) gives 654.6 and 394.6)
- (f) task 4.5's commit (two runs on 8b12fb4cc, the code of cc2ed4d94 for these loops)
- (m) measured for this table where no value was recorded: the prev build of a1f97aae8 (the code of cc2ed4d94: no code change between them) with its libraries, the bench sources of now, a pass of its own (a configuration `before`), two runs, the larger value. It confirms the recorded values within 2.5 cycles (bmath.qmul 464.7, qmod 668.7, wmod 260.7, bstr.cvi 535.6, binput.inkey 654.6, bq48.xqmodc 593.0, bcmp.ltq 109.2, ifstr 1091.7)

After: 8c19046ae (main 9911ed686 with the docs of task 5.1 and the reshaped `bcmp.until`), the larger value of two runs of `ctest --preset perf`. Original: the TARGET column of `tests/perf/budgets.txt`, the CD's blitz2 2.10 with the CD's libraries (bq48 has none: its loops are other operations in the original, and the CD's compiler's program stops in a Software error).

| Path | Loop | Before | After | Original | Note |
|---|---|---|---|---|---|
| `q3=q1*q2` | bmath.qmul | 466.1 (a) | 420.2 | 434.0 | no-save entry (2.1, -70); the two tests of a whole factor in front of the four MULU (2.2, +22, rule B) |
| `q3=q1*q7`, q7=3 | bmath.qmulw | 462.6 (b) | 294.6 | 430.8 | no-save entry, one whole factor (2.1, 2.2) |
| `q3=q7*q7` | bmath.qmulc | 460.6 (b) | 196.7 | 428.8 | no-save entry, both whole (2.1, 2.2) |
| `c=q1*q2` under a Long | bmath.qqmul | 504.1 (a) | 390.7 | - | no-save entry, qqmult's core without negating (2.1, 2.4) |
| `c=q1*q7` under a Long | bmath.qqmulw | 280.6 (a) | 246.7 | - | no-save entry (2.1) |
| `c=q7*q7` under a Long | bmath.qqmulc | 164.6 (a) | 166.7 | - | unchanged: two whole factors need no save |
| `q3=q1 MOD q2` | bmath.qmod | 670.1 (a) | 566.7 | 276.5 | no-save q16mod (2.1), the dead 0 test gone (2.5); **above**: q16mod's exact floor Mod with the fractions (the original's Quick Mod gives another value) |
| `q3=q1 MOD 16` | bmath.qmod16 | 238.7 (b) | 61.2 | 276.8 | `andi.l` (2.3) |
| `w3=w1 MOD 16` | bmath.wmod16 | 254.7 (b) | 42.7 | 240.8 | `andi.w` (2.3; 3.1 before it) |
| `by3=by1 MOD 16` | bmath.bmod16 | 260.6 (b) | 44.7 | 248.2 | `andi.w` (2.3; 3.1 before it) |
| `c=a MOD 16` | bmath.lmod16 | 528.1 (b) | 62.7 | 3256.8 | `andi.l` (2.3) |
| `w3=w1 MOD w2` | bmath.wmod | 260.1 (c) | 248.7 | 248.5 | domodword's sign pair first (3.1); **0.2 above**: within the 2 to 4 cycles of layout noise (3.1 measured 247.1) |
| `r=q*p+l` | bq48.qmulpaddl | 524.5 (a) | 410.6 | - | no-save qqmult, its core (2.1, 2.4) |
| `x=q Mod 1.5` | bq48.xqmodc | 593.0 (a) | 507.1 | - | no-save q16mod (2.1) |
| `x=q Mod 0.75` | bq48.xqmodch | 592.0 (a) | 506.6 | - | no-save q16mod (2.1) |
| `x=q Mod h`, h=0.75 | bq48.xqmodh | 626.5 (a) | 525.1 | - | no-save q16mod (2.1), the dead 0 test (2.5) |
| `x=qs Mod hb`, 1.25 Mod 4.5 | bq48.xqmodwrap | 714.0 (a) | 613.1 | - | no-save q16mod (2.1), the dead 0 test (2.5) |
| `x=q Mod qw`, qw=4 | bq48.xqmodqw | 312.6 (m) | 268.1 | - | p5qmod's lane without signs (2.5) |
| `If l+q>p` | bq48.ifladdq | 218.7 (m) | 204.1 | - | the branch on the comparison (4.5) |
| `If l*q>p` | bq48.iflmulq | 464.6 (m) | 450.6 | - | the branch on the comparison (4.5) |
| `If lx*q>p` | bq48.iflxmulq | 590.6 (m) | 576.6 | - | the branch on the comparison (4.5) |
| `If q<l` | bq48.ifqltl | 103.2 (m) | 88.6 | - | the branch on the comparison (4.5) |
| `c=Cvi(m$)` | bstr.cvi | 537.5 (d) | 486.6 | 469.1 | copstring's short path (3.2), Cvi in assembler (3.3); **above**: the length test of fix A (a string of 0 or 1 character, #288), fix B not taken (the user's answer Q1 of 2026-12-01 on task 3.5) |
| `c=Val(n$)` | bstr.val | 1655.5 (d) | 1615.1 | 1927.0 | copstring (3.2) |
| `r$=String$("a",20)` | bstr.string | 3388.5 (d) | 3357.1 | 4376.0 | copstring (3.2); +8 of 3.4 |
| `c=Instr(a$,"Blitz")` | bstr.instr | 2281.0 (d) | 2241.6 | 3513.0 | copstring (3.2) |
| `c=Instr(a$,f$)` | bstr.instrv | 2337.5 (d) | 2299.1 | 3571.1 | copstring (3.2) |
| `pgrow{a$}` | bproc.pgrow | 11087.5 (d) | 11055.5 | 13322.6 | copstring (3.2) |
| `Locate 0,0 : Print "SCORE"` | bgfx.print5 | 11717.9 (d) | 11685.9 | 13097.9 | copstring (3.2); a B~T line (11686~17) |
| `r$=Inkey$` | binput.inkey | 655.1 (e) | 596.6 | 601.7 | the empty assignment not copied (3.4) |
| `r$=a$` | bstr.asg_s | 1213.5 (d) | 1223.6 | 1367.5 | +2 of 3.2 (a string of 8 characters or more), +8 of 3.4 (a non-empty assignment) |
| `r$=Chr$(65)` | bstr.chr | 393.2 (e) | 401.6 | 411.0 | +8 of 3.4; its budget raised to the original's 411 there |
| `r$=Left$(a$,5)` | bstr.left | 1238.2 (m) | 1250.1 | 1299.0 | +8 of 3.4 |
| `r$=Right$(a$,5)` | bstr.right | 1407.7 (m) | 1415.6 | 1495.5 | +8 of 3.4 |
| `r$=Mid$(a$,3,5)` | bstr.mid | 1445.7 (m) | 1456.1 | 1553.5 | +8 of 3.4 |
| `r$=Hex$(a)` | bstr.hex | 1060.2 (m) | 1068.1 | 1570.0 | +8 of 3.4 |
| `r$=Bin$(a)` | bstr.bin | 1689.2 (m) | 1698.6 | 2119.0 | +8 of 3.4 |
| `r$=Str$(a)` | bstr.str | 4130.1 (m) | 4139.6 | 4131.5 | **8.1 above** (before: 1.4 below): the +8 of 3.4 on a non-empty assignment into existing memory (accepted with rule E) |
| `r$=UCase$(a$)` | bstr.ucase | 2737.7 (m) | 2750.1 | 3124.0 | +8 of 3.4 |
| `r$=a$+b$` | bstr.concat | 2147.7 (m) | 2161.1 | 2318.5 | +2 per long string of 3.2, +8 of 3.4 |
| `If a$=b$` (bstr) | bstr.strcmp | 2158.7 (m) | 2149.6 | 2943.5 | the branch on the comparison (4.5, -12), +2 per long string of 3.2 |
| `pstr{a$}` | bproc.pstr | 8037.2 (m) | 8041.6 | 10038.3 | +2 per long string of 3.2 |
| `c=fstr{a$}` | bproc.fstr | 8111.6 (m) | 8116.1 | 10783.6 | +2 per long string of 3.2 |
| `If cnt<x` (Long < Quick) | bcmp.ltq | 109.2 (f) | 95.2 | 107.0 | the branch on the comparison (4.5) |
| `If x>cnt` | bcmp.qgtl | 111.2 (f) | 95.7 | 105.0 | the same |
| `If cq=y` | bcmp.leqq | 115.0 (f) | 101.2 | 107.0 | the same |
| `If n/2=Int(n/2)` | bcmp.inteq | 243.2 (f) | 229.0 | 7574.0 | the same; the TARGET corrected (below) |
| `If x>1` | bcmp.qgtconst | 91.2 (f) | 76.7 | 90.5 | the same |
| `If l>1` | bcmp.lgtconst | 93.2 (f) | 76.7 | 91.0 | the same |
| `While cnt<w`, per pass | bcmp.whilelq | 18.7 (f) | 4.7 | 16.5 | the same |
| `If w1<w2` (Words) | bcmp.ifwlt | 84.5 (f) | 71.2 | 84.6 | the same |
| `If w1>=w2` (false) | bcmp.ifwge | 52.5 (f) | 38.7 | 52.6 | the same |
| `If f1<f2` (Floats) | bcmp.iffl | 345.1 (f) | 329.5 | 343.1 | the same |
| `If a$=b$` (bcmp, false) | bcmp.ifstr | 1090.0 (f) | 996.1 | 1118.6 | the same (-12) and copstring's short path for its two 3-character strings (3.2, -83) |
| `Repeat : cnt+1 : Until cnt>=w`, one pass per iteration | bcmp.until | 132.7 (m) | 121.2 | 132.5 | the same; the loop reshaped (below) |
| `If w1<w2 AND l>1` | bcmp.ifand | 134.9 (f) | 133.0 | 133.1 | the kept code (an And) |

`bfns.fnslength` and `fnsprint` (an RWE userlib, no pass of the prev build) pay the +2 per long string of 3.2 as well (+6.2 and +5.1 in its commit; after 3471.2 and 6461.1, originals 3686.2 and 60445.2).

Still above the original: `bmath.qmod` (+290: q16mod's exact floor Mod, the original's value is another one), `bstr.cvi` (+17.5: the length test of fix A, fix B not taken), `bstr.str` (+8.1: the +8 of 3.4's early exit on a non-empty assignment, which the user accepted with rule E) and `bmath.wmod` (+0.2: layout noise). Every other loop with a TARGET is at or below the original: `bmath.qmul` (420.2 against 434.0) and `bstr.chr` (401.6 against 411.0) although the whole-factor tests (2.2) and the early exit (3.4) cost them 22 and 8 cycles.

**bcmp.inteq's TARGET.** The committed 1150.0 (bfdae42b7) was measured with the prev build of main 0be9df8a9: the port's compiler of then, whose code for the comparison was the original's, with the port's libraries, so `Int` and the Quick division ran in the port's libraries. A pass of the CD's blitz2 2.10 with the CD's libraries gives 7574.0 (task 5.2, one run; the same in task 4.4's pass, and 7574.1 in type-system-rework's review 2, `cd210` in its `reports/review2/data/cycles.tsv`): the TARGET is 7574.0, by the header's rule. The other bcmp TARGETs agree with that pass within 1.5 cycles (ltq 107.0, qgtl 105.0, leqq 107.0, qgtconst 91.0, lgtconst 90.5, whilelq 16.5, ifwlt 84.5, ifwge 52.5, iffl 344.5, ifstr 1117.0, ifand 133.0).

**bcmp.until reshaped.** `Repeat : cnt+1 : Until cnt>=w` with 2000 passes ran without a For loop, so the empty loop's 126 cycles per iteration subtracted from it left -7.5 after task 4.5 (budget 0). It now runs one pass of the `Repeat` per iteration of a `For` loop of 2000 (`cnt=w` before it, the condition true at its first test): still an `Until` whose condition ends in a comparison (Long >= Quick), measured with `cnt+1`. Before 132.7 (pass (m)), after 120.7 in two runs of the bcmp pass and 121.2, 121.0 in the two runs of the table, the original 132.5 (the CD's blitz2 2.10 with the CD's libraries, one run): budget 125 (121.2 + 1 %, rounded up, + 3), TARGET 132.5; 12 cycles saved by 4.5, as for the other conditions.

**Budgets tightened by task 5.2.** Task 4.5 made the conditions of bq48 and `bstr.strcmp` faster without tightening them, and 3.2 made `bcmp.ifstr` faster (a loop added after 3.2's base): bq48.ifladdq 222 -> 210, iflmulq 472 -> 459, iflxmulq 602 -> 586, ifqltl 108 -> 93, bstr.strcmp 2184 -> 2175, bcmp.ifstr 1092 -> 1010 (by the header's rule, from the larger of the two runs of the table).

## Migration Plan

Each step is one commit and can be reverted alone; the no-save entries stay in compilerlib even if a later step is reverted (their tokens are fixed once used). Groups 2 and 3 do not depend on group 1.

## Open Questions

- Cvi fix B: answered by the user after task 3.5.
- Group 3: go or no-go, answered by the user after task 4.1.
