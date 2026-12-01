# Proposal

## Why

After type-system-rework the port is slower than the original in a few perf loops (`bmath.qmul` 466.6 against 434.0, `bmath.qqmul` 504.6 against 394.6, `bmath.qmod` about 671, `bmath.wmod` 258.8 against 248.5, `bstr.cvi` 535 against 469.1, `binput.inkey` 655 against 601.7) and in the condition code every `If` and `While` writes. The two analyses of the archived change (`openspec/changes/archive/2026-12-01-type-system-rework/reports/perf-group1-optimisation.md`, `perf-group2-causes.md`) found faster sequences with the same values; this change carries them out.

User decision (2026-12-01, `~/.local/share/bb2-c-work/decisions/tasks/decisions.md`, entry "2026-12-01 Perf loops slower than the original: new change, archive type-system-rework"), quoted: "A-F: Wie von dir empfohlen - als neue Spec Change. Falls möglich auch die Optimierung von If und While mit \"Direkt auf die Bedingungscodes zu springen\" (was genau meinst du damit eigentlich). Die aktuelle Spec Change kann dann archiviert werden (inkl. Commit). Push mache ich danach." Its rules A to F are applied as recorded there (design.md, "Decisions by precedent").

## What Changes

Every step keeps the values and outputs of every program; only code and speed change. Each step comes with its perf loops, its budgets tightened in the same commit, its host test of the arithmetic written before the code, and its PREV_INTENDED list in `prev-intended/`.

**Group 1, compiler and compilerlib** (in the analysis's order):

- **No-save entries** (rule A): second compilerlib entries of `qmx`, `qmw`, `qqmult` and `q16mod` without the `movem.l` register save, as new tokens from `$D617`; the compiler calls them where no register from d2 up is live (`regat` <= 2, verified first). The existing tokens `$D601`, `$D60F`, `$D615`, `$D616` keep their contract.
- **Whole-operand paths in qmx/qmw** (rule B): both factors whole at run time, and one factor whole; only together with the no-save entries.
- **Mod by a constant 2^k as an AND** for Quick (also 2^-k), Word, Byte and Long; a negative divisor as `neg / and / neg`. In AB3 mode only where the value is AmiBlitz3's (a Mod of two whole operands keeps AmiBlitz3's modlib, spec `compiler/expression-types`).
- **qqmult's new core** (`.Lqq64`): the unsigned half products with the sign corrected by subtraction (qmx's method).
- **The non-negative lane of the inline whole-divisor Mod** (`p5qmod`) and the redundant `tst.l Db / beq` of its whole lane.
- **q16mod's early out and cheaper normalisation**: last, each kept only if the measurement shows it worthwhile (design.md, planning choice 3).

**Group 2, libraries:**

- modlib `domodword`: the floor fix-up's tests reordered (common path 14 cycles, as the original).
- strings1lib `copstring`: a short path in the assembler entry for strings under 8 bytes.
- stringfunclib `Cvi`: fix A (an assembler entry with the cheaper length test). Fix B (the length test only on the rare path) is not done here: a task first verifies that every form of string argument has the terminator, and the decision to apply B goes back to the user.
- strings2lib `astring`/`lastring`: the original's early exit for an empty assignment.

**Group 3, condition branches ("if possible", the last group):** a lone comparison as the whole condition of `If`, `While`, `Until` (and whatever shares `doif2`) branches on the condition codes (`subx.l d1,d0 : bge.w L` instead of `subx.l d1,d0 : slt d0 : ext.w d0 : tst.w d0 : beq.w L`). An analysis task comes first; after it the user decides go or no-go. Only after a go are the spec requirement, the tests and the code written.

## Not in scope

- The exact Long/Quick comparisons of #1177 (`cmplq`): they stay as they are (rule D).
- Cvi fix B and an inline Cvi (a candidate of compiler-intrinsics).
- The inline product at r = 0 (analysis group 1, section 1 option 5), the MULS core for negative factors (option 4), the q16mod paths without MULU (section 3 option 7) and for a constant divisor with a fraction (option 8): not recommended by the analysis.
- A non-negative lane for a whole constant divisor (`q Mod 360`): about 20 cycles, not worth the code.
- Conditions combined with `And`/`Or`, `Not`, a comparison used as a value, and `Select`/`Case`: they keep `Scc` (group 3 decides only on the lone comparison; the analysis lists them).
- Any change of values, error messages, the runtime error checks or the division-by-0 behaviour.

## Capabilities

### New Capabilities

- `compiler/fast-paths`: the faster code the compiler writes for an operation and the compilerlib routines it calls for it: that a fast path gives the general path's value, the contract of the entries without the register save and when the compiler may call them, Mod by a constant power of two, and that each fast path has its host test and perf loop. Group 3 adds its requirement to this capability only after the user's go.

### Modified Capabilities

(none: `compiler/expression-types` keeps every requirement; its "Optimizations keep the value" is what every step follows. `testing/performance-budgets` already requires the budget to be tightened with a step; `libs/performance` "A speed change is measured" and `libs/register-contract` "Internal tokens keep their contracts" apply to group 2 unchanged.)

## Impact

- Code: `libs/compilerlib/compilerlib.c` (new entries `$D617`..., the header range, qmx/qmw/qqmult/q16mod); `programs/blitz2/src/eval.c` (the token `#define`s, `p5bin`'s call of qmx/qmw, `p5mixfloor`/`p5qqmul`, `p5qmod`, `domylib`'s callers, the Mod fast mark in `p5fastmark` and `domodb`/`domodw`/`domodl`); `programs/blitz2/src/exprarith.[ch]` if a model needs a helper; `libs/acidlibs/modlib.c`, `strings1lib.c`, `stringfunclib.c`, `strings2lib.c`; group 3 after a go: `programs/blitz2/src/tokens1.c` (`doif2`), `eval.c` (`cpoke`, `cmplq`, the P5 comparison at the `scc` site).
- Tests: `programs/blitz2/tests/host/test_exprarith.cpp` (new cases before each code step); `libs/tests/libtest_q48.c` (the new tokens, their KEEPS); `libs/tests/systest_mathstr.c`/`systest_cmdlibs.c` and their expected data (modlib, strings, Cvi; values unchanged); BASIC test-model tests in `tests/blitz2/` for Mod by 2^k (all signs and types, AB3 mode) and, after a go, for the conditions; `tests/perf/bench/bmath.bas`, `bq48.bas`, `bcmp.bas`, `bstr.bas`, `binput.bas` (new loops) and `tests/perf/budgets.txt`.
- Results (rule 3), each named with PREV_INTENDED: `libs/compilerlib/compilerlib.obj` and blitz2/blitz2-ab3 (compilerlib is embedded); every executable that links compilerlib (it is linked whole, D-027) or has a changed inline sequence; the acidlibs files with modlib, strings1lib, stringfunclib, strings2lib and the executables that link them; after a go of group 3 nearly every executable with an `If`, `While` or `Until`. No output, no TED file, no deflibs file changes.
- Docs: compilerlib's head table, `docs/libs/bb2-readme.md` (the compilerlib section), `docs/blitz2/expression-types.md` (the fast paths), `docs/blitz2/deviations.md` rows of the changed functions where the table lists them; `tests/perf/budgets.txt` header.
- Overlaps with open changes: `tests/perf/budgets.txt` and `tests/perf/bench/bmath.bas` with `original-products-commands` (task 4.2) and `budgets.txt` with `console-break-option` (task 4.3); `programs/blitz2/src/eval.c` with `compiler-function-optimizer` (`afunction`, another function). Order: design.md, planning choice 2.
