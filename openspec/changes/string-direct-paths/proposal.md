# Proposal

## Why

The string functions of the libraries are at or below the original's cycles in `tests/perf/budgets.txt`. What is left is the protocol by which blitz2 compiles every string expression: each string is first copied into the string work area at a3 (`copstring`), and an assignment copies it again into the variable (`lastring`/`astring`). A comparison copies both strings before `strcomp` compares them. The simplest forms pay this twice although they need no work area at all: `r$=a$` costs 1227 cycles (`bstr.asg_s`), `If a$=b$` 2158 (`bstr.strcmp`), and `Len(s$(3))` 724 while `Len(a$)` costs 65 (`bstr.lenel` against `bstr.len`). In the 724 BASIC sources of the CD, assignments of a literal or a variable are 39 % of all string assignments (517 of 1326, counted statically), and 233 of 315 string comparisons in `If`/`While`/`Until` compare a variable with a literal. D-056 (the A500 is the target) makes these hot forms worth a fast path.

The decisions are the user's, in the round `strings` (`~/.local/share/bb2-c-work/decisions/rounds/strings/decisions.md`, 2026-12-14).

## What Changes

Fast paths in blitz2 for strings whose operands are read without a call (a "simple operand": a literal, a variable, a field, also through a pointer, an array element, a List element); an operand with a call or an expression keeps the present code. In comparisons each operand counts on its own (the user, 2026-12-28):

- **Assignment with one copy:** `r$=a$` and `r$="literal"` copy the source directly into the target, without the work area.
- **Concatenation of two simple operands (concat2):** `r$=a$+b$`, `r$="literal"+a$`, `r$=a$+"literal"` copy both parts directly into the target. The target is not an operand (`a$=a$+b$` keeps the present code).
- **Comparisons with fewer copies:** in `=`, `<>`, `<`, `<=`, `>`, `>=` in `If`, `While`, `Until` and wherever a comparison is a value, a simple operand is compared in its own memory, whatever the other one is: a variable, a literal, an array element (`a$(i)`), a field of a NewType variable (`v\s$`), through a pointer (`*p\s$`), of an element of a NewType array (`v(i)\s$`) or of the current element of a List (`ll()\s$`). The other operand is evaluated into the work area as today if it is not simple. An operand in front of one that calls a Function of the program is still copied (design, decision 2a).
- **`Select` with a string:** the Select string is copied once, as today; a `Case` with a simple operand of the same kinds compares directly with it.
- **`Len` and `Asc` of a string field, an array element and a List element** (`v\s$`, `*p\s$`, `a$(i)`, `v(i)\s$`, `ll()\s$`): read the length or the first character from its memory, as the intrinsics do today for a plain variable.
- Targets of the new paths: a plain string variable (global, local, Shared), a string field of a NewType variable (`rr\name`, nested fields too), a string field through a pointer (`*p\name`). A concatenation with a pointer in the path of the target or of an operand keeps the present code, because the target can be an operand at run time. Not now: array elements with an index, the current list element (`ll()\name`).
- The new routines live in compilerlib (library 64030).
- Every program's executable that uses one of these forms changes (an intended change, `-DPREV_INTENDED`); compilerlib grows by the new routines, a program only by those it calls (`compiler/routine-linking`). What a program prints and writes stays the same.

## Not in scope

- Appending in place (`a$=a$+b$`), repeating (`a$=a$+a$`), a string builder for longer chains, a string allocator, moving a buffer into the variable (decisions of the round; the builder may come after a measurement).
- Function or procedure operands themselves: their result is in the work area as today. `If a$=f{}` and `Case f{}` keep the present code; in `If f{}=a$` only `a$` is read directly. `r$="x"+Str$(n)` keeps the present code.
- `Instr` without copies: a later change (the notes for it are at the end of the design).
- Sorting: assignments to array elements and a command that swaps two strings (left out for now, the user, 2026-12-28).
- Constant folding of strings: the change `string-constant-folding`.
- String v2 (a new kind of string parameter for libraries, ByVal/ByRef): later.

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/fast-paths`: new requirements for the string fast paths (assignment with one copy, concat2, direct comparisons, `Select`/`Case` with strings, the targets and the aliasing rule), under its existing rules (same value as the general path, a host model, a bench loop per fast path).
- `compiler/intrinsics`: `Len` and `Asc` of a string field, an array element and a List element read from its memory; the requirement that keeps fields and array elements on the library call changes.

## Impact

- Code: `programs/blitz2/src/` (the string assignment in `tokens2.c`, the comparison operators and the string leaf in `eval.c`/`exprtree.c`, `Select`/`Case` in `tokens1.c`, the intrinsics), `libs/compilerlib/` (the new routines), their host models and tests in `tools/tests/` or `programs/blitz2/tests/`.
- Results (rule 3): the executables of every program with one of these forms (corpus, CD passes, `tests/blitz2`, bug-orig sources, site examples), and compilerlib; named with `-DPREV_INTENDED` and in the commit messages.
- Tests: `tests/blitz2/expr-strings.test.bas` for every form and target, with edge cases (empty strings, a target without memory yet, a target that grows, equal prefixes of different lengths, bytes from `$80`); bench loops in `tests/perf/bench/bstr.bas` for each fast path (`r$="literal"`, `r$="literal"+a$`, `If a$="literal"`, `Select`/`Case`, `Len`/`Asc` of a pointer field) besides the existing `asg_s`, `concat`, `strcmp`, `lenfld`, `ascfld`.
- Documentation: `docs/blitz2/expression-tree.md` (the string protocol, step 3e), `docs/blitz2/deviations.md` for the work area overflow the direct paths no longer reproduce.
- Not an original bug: no bug-orig test, no `fixed`/`fixed-orig` key.
