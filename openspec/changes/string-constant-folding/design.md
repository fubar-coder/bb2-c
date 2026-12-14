# Design

## Context

Since the expression tree (#1180, `docs/blitz2/expression-tree.md`) blitz2 builds a whole expression before writing its code. A string literal is a leaf (`ELK_STRING`) whose text is written to the literal area when it is read (`pokedata1`: length long, bytes, pad to even); a library function is a call node (`CLK_LIB`) whose library is used (`calluse`, linked into the program) right after its lookup; `Len` and `Asc` are intrinsics on that node (`compiler/intrinsics`). `Chr$` is an inline routine of stringfunclib (`MOVE.b d0,(a3)+:MOVEQ #1,d0`, `libs/acidlibs/stringfunclib.c`): its character is the low byte of the value. `Asc` gives the first character (0 to 255) or -1 for an empty string. In AB3 mode the same functions come from AmiBlitz3's binary stringfunclib.

The decisions are the user's (round `strings`, entry "Change 2: constant folding of strings"); D-058 for both modes.

## Goals / Non-Goals

**Goals:** fold the forms of the proposal on the tree, before any code of the expression is written, with the library's values; a folded string behaves as a literal for every later step.

**Non-Goals:** folding numeric functions; `Mki$`/`Mkl$`/`Str$`/`String$`; `Len` of concatenations with variables (proposal, "Not in scope").

## Decisions

### 1. Fold on the tree, after the build, before emit

The fold is a pass over the built tree (with the typing pass, `exprtyping.c`): a call node of `Asc`, `Len` or `Chr$` whose argument is constant becomes a constant or a literal node, and a `+` node whose two operands are literal nodes becomes one literal node; the pass works bottom-up, so `Chr$(34)+"x"+Chr$(34)` folds completely. Alternative: fold while reading (in `litstring`/`libfunction`), rejected because a chain is only known after its last operand and the reading already wrote the first literal.

### 2. What happens to a literal that was already written

A literal's text goes to the literal area when it is read. A literal that a fold replaces stays there unused (a few bytes per fold), and the folded literal is written as a new one. Alternative: remove the written text; rejected because the literal area is written in source order and other code may have followed it. The cost is checked on the corpus; a later cleanup is possible without changing the specs.

### 3. The library stays linked when it was used

The call node used its library at the lookup (`calluse`). A fold removes the call's code but, as with the dropped conversion of #1177 (`expr-tree-4a-emit-after-build`, its decision 4), the library stays linked when the lookup already used it. Whether the use can be withdrawn when the fold removes the program's only use of the library is decided in the tasks with a measurement of the linked size; it does not change the values.

### 4. Values as the library gives them

- `Chr$(v)`: the low byte of the value (`v & $FF`), for every constant, negative ones included. `Chr$(0)` is a one-byte string with the byte 0.
- `Asc("")` is -1; `Asc` of a byte from `$80` is 128 to 255 (unsigned).
- A Quick or Float constant as the argument of `Chr$` is converted as the library call converts it today (the same conversion code path the compiler would emit), so the folded value is the run-time value.
- In AB3 mode the values are the port's (D-058); a difference to AmiBlitz3's stringfunclib, if the host model finds one, is named in `docs/ab3/variant.md`.

### 5. Escapes and literal characters

AmiBlitz3's escapes (`ext_strescape`) and the literal characters (`$90 cc`, `editor/literal-characters`) are resolved when the literal is read; the fold works on the bytes, so a folded chain holds the same bytes the run-time concatenation would have built.

## Risks / Trade-offs

- [A folded value differs from the library's for some argument] → a host model compares every fold with the library's routine for the edge values and a large sample (`compiler/fast-paths`, the host test rule), and a test program prints the folded and the run-time value side by side in both modes.
- [Unused literal text in the literal area grows the executable slightly] → measured on the corpus; acceptable for a few bytes per fold (decision 2).
- [The order of compile errors: a fold must not hide or reorder an error the reading already reported] → the fold runs after the build, when all errors of the expression are known; it adds none.

## Migration Plan

None: the compiler emits the folded code on the next build.
