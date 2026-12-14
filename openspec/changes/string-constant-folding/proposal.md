# Proposal

## Why

blitz2 evaluates every string function at run time, also when its argument is a constant: `Asc("a")` copies the literal into the string work area and calls `Asc` (about 800 cycles, `bstr.asc`), `Chr$(13)` writes its character into the work area at run time, and `"Load "+Chr$(187)` builds its text on every pass. In the 724 BASIC sources of the CD (counted statically) `Asc("literal")` occurs 72 times, 39 of them in conditions (`If c>=Asc("a") AND c<=Asc("z")`), `Chr$(constant)` 336 times (39 in comparisons such as `If k$=Chr$(13)`), and chains of literals and `Chr$(constant)` 158 times. Folding them at compile time removes the cost entirely, and it opens the fast paths of `string-direct-paths` for these forms: `If k$=Chr$(13)` becomes a comparison of a variable with a literal, `a$="Load "+Chr$(187)` an assignment of a literal. `Len("literal")` and `"A"+"B"` do not occur in the CD's sources, but come with the same folding at no extra cost (macros and constants can produce them).

The decisions are the user's, in the round `strings` (`~/.local/share/bb2-c-work/decisions/rounds/strings/decisions.md`, entry "Change 2: constant folding of strings", 2026-12-14). TODO.md, "String functions folded on the expression tree", names the same idea.

## What Changes

In blitz2, BB2 and AB3 mode (D-058):

- `Asc("literal")` is the constant code of its first character; `Asc("")` is -1, the library's value.
- `Len("literal")` is the constant length.
- `Chr$(constant)` (a numeric constant expression, including `#` constants) is a one-character string literal with the library's character (the low byte of the value).
- A concatenation whose parts are all string literals or folded parts (`Chr$(34)+"literal"+Chr$(34)`, `"A"+"B"`) is one string literal.
- `Asc` and `Len` of such a folded string are folded too (`Len("a"+Chr$(9))` is 2).
- A folded string is an ordinary literal from then on: an assignment, a comparison or a `Case` with it takes the paths of `string-direct-paths` where they apply.
- Every program's executable that uses one of these forms changes (an intended change, `-DPREV_INTENDED`); what it prints and writes stays the same.

## Not in scope

- `Mki$`, `Mkl$`, `Str$`, `String$` of constants (the user: "können wir ja später noch nachschieben").
- `Len` of a concatenation with variables (`Len(a$+b$)` as `Len(a$)+Len(b$)`, the second point of the TODO entry).
- Folding in constant expressions of the `#` kind (a string `#` constant): the language has none.

## Capabilities

### New Capabilities

- `compiler/string-folding`: which string functions and concatenations of constant arguments blitz2 computes at compile time, and the values they give (those of the library at run time).

### Modified Capabilities

- `compiler/intrinsics`: `Len` and `Asc` of a string literal are no longer "compiled as before" (they are folded); the requirement that lists the cases kept on the library call changes.

## Impact

- Code: `programs/blitz2/src/` (the expression tree: a call node of `Asc`, `Len` or `Chr$` with a constant argument, and a `+` of two literal nodes, replaced by a literal or constant node before code is written; `exprtree.c`, `eval.c`, the intrinsics).
- Results (rule 3): the executables of every program with one of these forms; a library that is then no longer used by a program (for example stringfunclib when `Chr$` was its only use) is no longer linked into it. Named with `-DPREV_INTENDED`.
- Tests: `tests/blitz2` and `tests/ab3/cli` for each form, with the edge values (`Asc("")`, `Chr$(0)`, `Chr$(255)`, `Chr$(256)`, `Chr$(-1)`, a `#` constant, bytes from `$80`, an AB3 escape inside a folded chain); a host model of the folded values against the library's; bench loops in `tests/perf/bench/bstr.bas` for `Asc("a")` and `If k$=Chr$(13)`.
- Depends on `string-direct-paths` for the gain of folded strings in assignments and comparisons; the folding itself does not need it.
- Not an original bug: no bug-orig test, no `fixed`/`fixed-orig` key.
