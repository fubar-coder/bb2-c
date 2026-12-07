# The constant evaluations and the fold (task 4.1)

The inventory of what the compiler computes when a program is compiled by
running code it wrote, on main b114a2b29 (before slice 3), and the tests
that pin its values and errors. The tests were all passing on b114a2b29;
the error tests were shown to fail with their errors disabled in scratch
builds (below).

## Where code is written and run

| Routine | Where | What it runs |
|---|---|---|
| `evalconst2` (`libcall.c`; `evalconst` = `bakup` + `evalconst2`, `evalconst3` the same) | the callers below | the expression is a unit of its own (`exprsuspend`, `arreval`: wanted type Long), `cfetchmode = -1`; its code is written into the constant buffer (`constpcat`, 1,024 bytes, `main.c`), `move.l D(regat),d3 ; rts` appended, run by `callregs` (a6 = `MathBase`, d3/d6 the last number fetch's value and `numfloat`); the result is d3 |
| `constfold` (`eval.c`, from `binopact`) | the build's code of an operator of two constants (`BNF_FOLD`) | the fold in C from `foldnote`'s notes (`foldregs`, `foldoperands`, `exprfold_binop`); where they do not cover it (a Float, code not noted, an overflow check, a product of lmullib: `exprfold_libdep`) the operands' and the operator's code is run (`callregs`, a6 = `MathBase`); the code is taken back and `move.l`/`move.w #value` written. #1219's Quick Mod by a divisor below 1 is 0 (`foldmodtrap`) |
| `divzerochk` (`eval.c`, from `operate`, `mixedop`) | before the operator of two constants (`foldnow`) | the divisor from the notes (`exprfold_divzero`), else the operands' code run up to the divisor (`callregs`); 0 is "Division by Zero" (#1044) |
| `divzerobuild` (`eval.c`, from `binopbuild` at 2106) | while the expression is built, when the right operand of a `/` or `Mod` of two constants is read | the operands' actions written behind `pc` and `operate(n, TRUE)` up to `divzerochk`; everything it changed is set back (`emitkeep`, `emitback`) |
| `asmfixer` (`asmlibs.c`) | at the end of a pass, for every operand of the inline assembler (`firstasm`) | `evalconst3` with `constmode = -1`; the typing pass refuses the evaluation (`p5begin`: `bad`), the build's code with `constfold` is written and run |

Where `constfold` is reached on b114a2b29: the build's code of a folded
constant the typing pass keeps (`P5F_KEEP`, `p5constkeep`: the build's
value equals the pass's in the type it is taken in, or the pass cannot
encode the value), the evaluations the pass refuses (`p5end`: deeper than
`P5DEPTH`, `asked > T_FLOAT`, `unk && asked`, a string in the tree;
`p5begin`: outside a unit, `constmode`; more than `P5MARKS` nested), and
the inline assembler's operands. In a constant evaluation (`cfetchmode`)
the pass takes the expression; its code is written without the wanted
type's fold (`kfold` is off there) and run.

## The constant evaluations (callers of `evalconst2`)

| Caller | Statement | Checks on the value | Tests |
|---|---|---|---|
| `handleconst` (`compile.c`) | `#name=expr` | none (`setconstpattern`: the warning quickwrap) | const-eval (whole, with_point, lmullib), libs/lmullib-cross-swap (constant_product), const-eval-errors |
| `docnif` (`tokens1.c`) | `CNIF expr` | none | const-eval (cnif_and_tilde), const-eval-errors (lib-cnif, div0-cnif), concomstack-depth32 |
| `getchar_` (`parse.c`) | `~expr~` (its decimal digits into the line) | `syntaxerr` without the closing `~` | const-eval (cnif_and_tilde), const-eval-errors (lib-tilde, div0-tilde), compiler-cmake-tilde-in-string |
| `expandmax` (`compile.c`) | `` `{expr} `` in a macro's text | negative: "Illegal Constant" | corpus t20_strfunc |
| `typemode` (`tokens2.c`) | the array size of a NewType field `a.w[expr]` | `numfloat`: "Fractions Not allowed in Constants"; "Type too Big" (#1084) | const-eval (sizes), const-eval-errors (lib-size, div0-size, size-point) |
| `dodcb` (`tokens1.c`) | `Dcb.x count,value` | as the size | const-eval (sizes), const-eval-errors (lib-dcb, div0-dcb), asm-short-* |
| `dods` (`tokens1.c`) | `Ds.x size` | none | const-eval (sizes) |
| `gettokeps` (`stmts.c`) | `LibJsr`/`BLibJsr` token and form numbers | above 65535 or `numfloat` | compiler-tokecode-stub-release |
| `dosysjsr` (`stmts.c`) | `SysJsr toke` | above 65535 | ridebuglib tests, bcompilerlib |
| `doclrint`, `setint2` (`stmts.c`) | `ClrInt level`, `SetInt level` | 14 or more | intlib, rundebuglib tests |
| `menu7` (`data.c`) | the editor's calculator | none | none (an editor menu) |
| `dooptimize` (`ab3dir.c`) | AmiBlitz3's `Optimize` | | AB3 mode (suspended) |
| `asmfixer` (`asmlibs.c`) | an operand of the inline assembler | the field's range: "Illegal Displacement" (`chkbyte`, `chkword`), "Illegal Immediate", ... | const-eval (assembler), libs/lmullib-cross-swap (constant_product), const-eval-errors (lib-asm, div0-asm, over-moveq*), asm-short-* |
| `constotype` (`libcall.c`) | no caller | | |

Not an evaluation: `Data` takes one literal (`fetchdata`; `Data.l 2*3`
is "Garbage at End of Line", const-eval-errors data-expr); `SizeOf`,
`#name`, `Pi`, `On`, `Off` and the `$` and `%` numbers are leaves.

## What a constant evaluation may compute

A constant evaluation may use a library only if its header has
`LIBF_CONSTOK` (`uselib3a`): of the built libraries lmullib (64835),
ldivlib (64735) and floatquicklib (64080) (`test_libhdr`, the files'
line "LIBF_CONSTOK"). Every other library is "Illegal Constant
Expression" when the expression is built: mathffp's library (every Float
operation, `#c=1.5*2`, `-1.9`), modlib (a whole `Mod`, `#c=7 Mod 3`),
compilerlib (the 48.16 operations, `#c=2.5+0.25`). So a constant
evaluation computes whole numbers only: + - * / (a product beyond 32 bits
is the product modulo 2^32 with either lmullib: the typing pass writes
it so), the bit operators, the shifts, Not and the comparisons; a lone
literal with a point is its whole value cut towards zero (`#c=1.9` is 1,
`#c=Pi` 3), under an operation of whole numbers the value that
operation's code takes (`1.5 LSL 2` is 6). The values: const-eval.

The inline assembler's operands were the build's code on b114a2b29 (the
pass refuses `constmode`): there a product of two constants beyond 32
bits was `constfold`'s run of lmullib's routine, the library the compiler
loaded (the CD's gives 1603272705 for `196608*30000`). Since task 5.4 it
is the port's rule in C, the product modulo 2^32, with either library
(the user's decision of 2026-12-07; libs/lmullib-cross-swap: the
deviation of the original compiler with the CD's libraries only).

The folds of an expression (not a constant evaluation) whose value the
build's code gives (`P5F_KEEP`, `constfold`): a Float operation of
constants computed by mathffp's routines one after the other, a constant
of Float class under a Quick read by its digits (#1250), a Word product
wrapped, `Not` of a constant: const-fold, with const-consumer and
const-pi (slice 1).

## The errors

| Error | Where it is raised | Tests (const-eval-errors) |
|---|---|---|
| "Illegal Constant Expression" (a library without `LIBF_CONSTOK`; the design and the spec delta call it "Can't use this Library!", the comment of blitz2.s:5846) | `uselib3a` in `cfetchmode`, when the build uses the library (`tokuse`, `convprep`, `opprep`) or the pass decides its code (`p5prep`) | lib-float, lib-mod, lib-quick, lib-cnif, lib-asm, lib-size, lib-tilde, lib-dcb |
| "Illegal Constant Expression" (no constant: a string, a variable) | `element0` (`.noasm`) | type-string, type-variable |
| "Division by Zero" | `divzerochk` (from `divzerobuild` while the expression is built, and again when the code is written) | div0-hash, div0-sub, div0-cnif, div0-dcb, div0-asm, div0-tilde, div0-size, div0-dim, div0-string (a tree the pass refuses: a string comparison), div0-quick |
| "Numeric Over Flow" | the reading of a literal (`fetchhex`, `fetchdec`; #1250's 48.16 literal at `p5end`) | over-literal |
| "Illegal Displacement" | `asmfixer` (`chkbyte`, `chkword`) | over-moveq, over-moveq-point |
| "Illegal Operator for Type" | `opprep`, `p5end` | type-shift |
| "Fractions Not allowed in Constants" | `typemode` (`numfloat` of the last literal) | size-point |
| the first of two errors (spec `compiler/expression-limits`) | in reading order: "Division by Zero" when the divisor is read, a library when it is used, "Constant Not Found" when the name is read; a 48.16 literal at the end of the evaluation | first-div0-float, first-float-div0, first-mod-div0, first-div0-mod, first-div0-name, first-name-div0, first-string-div0, first-div0-string, first-literal-div0 (`#c=99999999999+1/0` is "Division by Zero": the literal is refused at `p5end`), first-div0-func (`a.l=1/(2-2)+nofunc{}`, the spec's scenario), first-div0-float-expr; expr-errors (div0name) |

The error tests with their errors disabled (scratch builds of b114a2b29,
not committed): (A) `uselib3a`'s check, `divzerochk`'s two
`divzeroerr`, `element0`'s `badconerr`, the two `cnferr` of a
`#name`, `fetchhex`'s `overerr`, `chkbyte`'s `illdiserr` and `p5end`'s
`illoperr` off: every lib-, div0- and over- source and type-string,
type-variable compiled ("ok"), div0-string's compile divided by zero in
the compiler (the session ended; the later sources "none"); (B) the same
with `divzeroerr` on: lib-*, over-*, type-string, type-variable,
first-float-div0, first-mod-div0, first-name-div0 (each then "Division
by Zero") and first-string-div0 ("Type Mismatch") failed; (C) only
`divzeroerr` and the `illoperr` of `opprep`, `p5constapply` and `p5end`
off (without div0-string and div0-quick, whose compile divides by zero):
div0-* (div0-asm "Illegal Displacement"), type-shift and every
first-div0-* (then the second error) failed; (D) `typemode`'s
`fpconerr` off: size-point failed. data-expr pins `Data`'s reading (no
evaluation) and has no check of its own to disable.

## Findings

- The message of a library a constant evaluation may not use is
  "Illegal Constant Expression" (`badconerr`); "Can't use this Library!"
  (design D4, the spec delta's scenario "A library that cannot be used
  in a constant") is the comment at blitz2.s:5846. The tests assert the
  message the compiler gives.
- The spec delta's scenario "A constant computed in Float" (`#c=1.5*3`
  prints the value the previous commit's compiler gives): the previous
  compiler refuses it, "Illegal Constant Expression" (mathffp's library
  is not allowed in a constant evaluation); a constant evaluation
  computes no Float. Float folds exist only in expressions (const-fold).
- A product of two constants beyond 32 bits depended on the lmullib the
  compiler loaded only in an operand of the inline assembler (the build's
  code run); in a `#` constant and an expression the port gives the
  product modulo 2^32 with either library. Task 4.4 kept the loaded
  library's value through its routine (`p5libmul`); task 5.4 folds it by
  the port's rule in C as well (design D4, the user's decision of
  2026-12-07).
- `Data` is no constant evaluation (one literal).
