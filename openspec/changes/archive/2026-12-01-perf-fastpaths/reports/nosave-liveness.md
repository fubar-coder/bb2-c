# perf-fastpaths task 1.1: liveness of d2-d5 at the calls of qmx, qmw, qqmult and q16mod

State: main 9b6516466 (code of 56ac399ff). Line numbers are those of
`programs/blitz2/src/eval.c` unless a file is named. Nothing in the
repository was changed; the measured runs used the binaries of
`build/amiga` (read) and a throw-away worktree build in the scratchpad
(removed).

## Result

- **The rule: the no-save entry where `regat <= 2` at the call, the
  existing token where `regat >= 3`.** It is the same for the four
  routines and it is not narrower than design decision 1 assumed. It
  cannot be wider: at `regat` 3 the pending value in d2 is live and every
  one of the four routines uses d2.
- The rule holds at every call site, in both modes, including the call of
  `mixedop` that the old evaluator shares (2462): design decision 1's
  reservation "the old evaluator's calls keep the existing tokens unless
  1.1 shows the same condition holds there" is answered with "it holds".
- Nothing outside the evaluator holds a value in d2-d5 across an
  expression at `regat` <= 2. Every statement that evaluates an expression
  while it holds a value in a data register holds it **below** `regat`
  (d0, sometimes d1), where `domylib`'s `savereg` saves it.
- One thing is observable and is not a liveness of the compiler's code:
  **inline assembler** that keeps a value in d2-d5 across a BASIC
  statement (section 5). Not promised by any rule, already not kept by
  the port for d2/d3, no case in the CD's or Aminet's sources by a crude
  scan. For the coordinator to note, perhaps to decide.
- Two findings beside the question: the prep call of `p5bin` does not
  know the final `regat` (section 6, matters for the implementation), and
  **a miscompile on main** found while testing: a call (library function,
  procedure, `Peek`) as the right operand of an operation whose left
  operand is a 48.16 pair gets its arguments one register too high
  (section 7). It is not caused by and does not endanger the no-save
  entries, but the BASIC test of task 2.1 must not step on it.

## 1. The call sites

All four routines are called through `domylib` (2857-2866): `savereg`
(4820-4838) saves d0 when `regat` >= 1 and d1 when `regat` >= 2,
`ritetod0` (3141) moves D(regat), D(regat+1) to d0, d1, `ritefromd0`
(3154) moves d0 to D(regat). `tokuse` sites write no code.

| site | routine | reached from | `regat` at the call |
|---|---|---|---|
| 7812 `domylib(tok)` | qmx (`P5F_SATTOP`), qmw (`P5F_LOWTERM`) | `p5bin`, `ETY_Q48` with `P5F_QMUL` (7803-7814; set in `p5fastmark` 7256, 7304) | r of the node, set by `p5operands` (6793-6802). qmx is the root of an evaluation under a wanted Quick (8773): r is the register the evaluation starts in. qmw is a term of a + or - chain (8611, 8778): any r |
| 7661 `domylib(q16mod)` | q16mod | `p5qmod`'s `.call` path (run-time divisor with a fraction, or 0 after the trap), from 8004 | r of the node; `p5scratchend` has run before it |
| 8012 `domylib(q16mod)` | q16mod | `p5bin`, default path, a constant divisor with a fraction | r of the node |
| 2462 `domylib(qqmult)` in `mixedop` | qqmult (and mixmult) | `p5bin` `ETY_MIXED` (7988; `p5mixfloor` 8526, `p5qqmul` 8489) **and** the old evaluator's `operate` (1624) | r of the node in both |
| 7810, 7984, 8010, 1879 | - | `tokuse` only (prep, `binopprep`) | no code |

r runs from 0 to 6 (an operand beyond d7 is refused: `exprtree_pre` 2166,
`p5reg` 6529, `p5check` 9033).

AB3 mode: `blitz2-ab3` is the same `blitz2_core` (programs/blitz2/CMakeLists.txt:38-42);
`eval.c`, `exprtyping.c` and `exprtype.c` have no mode test in the
operator code, and compilerlib is linked first in both modes
(asmlibs.c:1512-1514). The same source compiled by `blitz2-ab3` gives the
same call pattern (measured, section 4). What differs in AB3 mode does
not touch the four routines: a Mod of two whole operands calls
AmiBlitz3's modlib, a procedure has up to ten parameters (the 7th on at
`regat` 6, pushed: ab3proc.c:13-24).

## 2. Why nothing above D(regat+1) is live (the evaluator)

The registers are a stack: a pending left operand stays in D(r) and the
right operand is computed in D(r+1) (`exprtree_enter` 2217 `regat++`,
`exprtree_emit` 2229 `regat--`). A value is never left in a register
above the one being computed. The places that set `regat`:

- A library function in an expression: `libenter` (4583-4601) saves
  d0..D(regat-1) with a `movem`, the arguments start again at `regat` 0
  (4737-4738), argument k is in D(k) (`putapincreg` asmlibs.c:746-749; a
  pushed argument does not advance `regat`, asmlibs.c:728-743). Also for
  an intrinsic compiled inline (4275-4277).
- A procedure call: `procenter` (5305-5319, `savem` 5277) saves
  d0..D(regat-1), the parameters start at `regat` 0 (5387-5388).
- An OS call: `osenter` (4099-4110), parameters pushed and popped.
- An array element: the first index in D(regat), later ones one higher
  (`stepdone` parse.c:1549-1562), `makelmul` keeps D(r-1) on the stack
  for its own code (parse.c:1425-1440).
- 48.16 pairs of the typing pass: D(r) and D(r+1); the right operand of
  an operation with a pair on the left is computed in D(r+2) (`p5shift`
  8129-8137, called at 8356-8357; `p5bin`'s `q`, 7790). A `P5Y_SUMV` sum
  is a pair too (8378-8381), so `P5Y_CMPV`'s right operand is at r+2.
- `fuckpos` (`savereg` 4831) is set only around `convtypef`'s conversion
  (785-787), never at a `domylib` call.
- `regat` >= 6: push mode (`maineval` 1043-1047), getelement's d6/d7
  spill (3178-3197). Not d2-d5 at `regat` <= 2, and d6/d7 are kept by the
  new entries.

So at an operator call at `regat` r the live data registers are
d0..D(r-1); D(r) and D(r+1) are the consumed operands. For r <= 2 the
only live ones are d0 and d1, which `savereg` saves.

The port's code relies on the same fact already: `p5scratch` (6967-6979)
takes D(r+2), D(r+3) unsaved up to d5 (at r = 2: d4 and d5), `p5callin`
(6726) loads d0-d3 and saves only the registers below r, the `P5Y_LOW`
product uses D(r+2), D(r+3) (7902-7914), `p5shiftop` D(r+2) (7731-7737).
What the no-save entries add is d4 (qmx at r = 0) and d5 (qqmult, q16mod
at r = 0 and 1): the same stack argument, no new assumption.

## 3. Outside the evaluator

Every expression of a statement starts at `regat` 0 (`stmtvars`
compile.c:1198), except where a statement has put a value into a
register first; then that value is below `regat`:

| statement | what it holds | where | evidence |
|---|---|---|---|
| command parameters | parameter k in D(k) while k+1.. are computed | below | asmlibs.c:746-749; `Line q1,q2,q4*q5,q1*q2,1`: 3rd at `regat` 2 (`movem d0-d1`), 4th at `regat` 3 (d2 live, not saved) |
| a command with a size (`Poke.l a,v`) | `moveq #type,d0`, then the parameters from d1 | below | `sizespec` compile.c:1654-1664; the value of `Poke.l l1,q1*q2` is at `regat` 2. So with a size the **third** parameter is the first one at `regat` 3 |
| assignment to an array element | the right side's value in d0, the indexes from `regat` 1 | below | `dolet2` tokens2.c:1347, 1354, `letaddr` 1264-1277 |
| `Dim` | the element size in d0, each dimension at `regat` 1 | below | `dodim` tokens2.c:1473, `dimwit` 1537-1549 |
| `MaxLen` | the address in d0, the length at `regat` 1 | below | tokens1.c:154-157 |
| `For` | index address, limit and step on the stack | - | `dofor` tokens2.c:1195-1213 |
| `Select`/`Case` | the Select value on the stack | - | `doselect` tokens1.c:1407-1424, `docase` 1330-1386 |
| string expressions | start in D(regat), end in a3, length on the stack | below / not a data register above | eval.h:19-21; `a$=Str$(q1*q2)+Str$(q4*q5)`: the second `Str$` at `regat` 1, its argument at 0 after `movem d0` |
| procedure entry | the parameters d0-d5 until the prologue stores them; no expression in between | - | tokens2.c:451-460, ab3proc.c:258-294 (AB3 defaults: constants written after the arguments, 334-383) |
| `GetReg`/`PutReg` | every register but the target saved around the expression | - | `dosetreg` stmts.c:1620-1635, `regmovems` 1569-1574 |
| interrupt code (`SetInt`) | d2-d7/a2-a4 saved by its prologue | - | stmts.c:48-49, 600 |
| code the compiler runs itself (constants, the constant fold, the check of a constant division by 0) | always through `callregs`, which saves d2-d7/a2-a6 | - | libcall.c:1468, eval.c:1521, 2539; glue.c:21, 50 |

There is no `With` statement (`UsePath` is a text substitution,
stmts.c:128). `a0`-`a7` (the variable address in a2, the string pointer
a3) are kept by the new entries by their contract.

## 4. Measured

The shapes program and its output on main are kept in `reports/nosave-liveness/` (`shapes.bas`, `shapes.out`; the shapes are listed in
section 8); compiled in Amiberry with `build/amiga/blitz2/blitz2` through
`amiga_run`.

**Call pattern (BB2 mode, `q1..q6` Quick, `l1`, `l2` Long).** Excerpt of
the disassembly; `0x1b5c` qmx, `0x1bc2` qmw, `0x1542` qqmult, `0x19d8`
q16mod:

```
q3=q1*q2                     ; regat 0
   move.l q1,d0 : move.l q2,d1 : jsr qmx : move.l d0,q3
q3=q1+(q2+q4*q5)             ; regat 2: d0, d1 pending and saved, d4/d5 free
   move.l q1,d0 : move.l q2,d1 : move.l q4,d2 : move.l q5,d3
   movem.l d0-d1,-(sp) : move.l d2,d0 : move.l d3,d1 : jsr qmw
   move.l d0,d2 : movem.l (sp)+,d0-d1 : add.l d2,d1 : add.l d1,d0
q3=q1+(q2+(q4+q5*q6))        ; regat 3: d2 = q4 pending, kept only by qmw's movem
   ... move.l q4,d2 : move.l q5,d3 : move.l q6,d4
   movem.l d0-d1,-(sp) : move.l d3,d0 : move.l d4,d1 : jsr qmw
   move.l d0,d3 : movem.l (sp)+,d0-d1 : add.l d3,d2 : add.l d2,d1 : add.l d1,d0
q3=q1+(q2+(q4 Mod q5))       ; regat 2: the inline lane takes d4, d5 as scratch today
   ... move.l d3,d5 : ... move.l d2,d4 : ... divu.w d5,d4 ...
   .call: movem.l d0-d1,-(sp) : move.l d2,d0 : move.l d3,d1 : jsr q16mod
q3=f{q1*q2,q1*q2,q1*q2,q1*q2}; parameters at regat 0, 1, 2, 3; the 4th with d2 live
```

`l1=q1*q2` and `l1=l2+q1*q2` call qqmult at `regat` 0 and 1 through
`mixedop` (2462).

**AB3 mode.** The same statements compiled by `blitz2-ab3` (AmiBlitz3's
libraries from the build's `Blitz3:` tree) give the same sequence of
`jsr` and `movem` at `regat` 0 to 3; a procedure with eight Quick
parameters has the 7th and 8th product at `regat` 6 with d6 pushed
(existing token there).

**Poison run.** A throw-away build in a scratch worktree with one change
in `domylib`: behind the `jsr` of one of the four tokens at `regat` <= 2
the code `moveq #-1,d2` .. `moveq #-1,d5` (what a no-save entry may
destroy at most; before `ritefromd0`). A value live in d2-d5 across such
a call would change a test's output.

- The shapes program of section 8 (28 poisoned calls: the executable is
  224 bytes longer): output identical to the unchanged compiler's.
- The tests on values of the scratch build, `ctest -R
  '^(blitz2|corpus|ab3|compiler|regression)'` without the labels
  oracle, originals, bug-orig, bug-port, perf (the tests of
  `tests/blitz2`, the expression matrix `corpus_exprmatrix_*`, the AB3
  model and cli tests): of 825 tests 818 passed and 7 were skipped (the
  CD passes `corpus_cd*` without the CD, four regression tests of other
  machines and libraries), **no value differs**. Of these the `ab3_*`
  tests and `corpusrun_bundle` ran in a second call, after AmiBlitz3's
  fetched files were linked into the worktree; `ab3_bb2_equivalence` and
  `ab3_bb2_equivalence_runerr` (compile only, blitz2 against blitz2-ab3)
  ran into their 600 s session limit the first time and passed alone
  (409 s, 565 s): the machine was loaded by other test runs, the source
  they stopped behind (`compiler-reloc32-one-block`) took 359 s with the
  unchanged compiler and 152 s with the poisoned one in the same hour.
- The tests of fixed original bugs on Quick arithmetic, `ctest -R
  '^bug_orig_compiler.*(expr|quick|mod|mul|operand)'` (the expression
  matrix's `compiler-expr-1178-*`, `-1179-`, `-1188-`, `-1189-`,
  `-1209-`, `-1235-*`, `compiler-quick-*`, `compiler-mod-quick-below-one`,
  `compiler-operand-order*`, `compiler-operand-beyond-d7*`): 146 passed,
  146 `_originals` skipped (no CD in the worktree), none failed.
- How many poisoned calls these tests run was not counted (the runner
  removes the executables of passed tests); the shapes program is the
  counted one. The run shows no counter-example; the argument is
  sections 2 and 3.

## 5. Inline assembler across a statement (for the coordinator)

A program may write `MOVE.l x,d4`, then a BASIC statement, then read d4.
With a no-save entry `q3=q1*q2` between them changes d2-d4 (qmx), a Mod
or a Long product d2-d5; with the existing tokens it changes d0 and d1
only.

- No rule promises it. `libs/register-contract` and
  `docs/libs/deviations.md:38` say what an operator token keeps is "what
  [the compiler's] generated code holds across them"; a deeper expression
  (three pending values) uses d2 in the original too, and `GetReg` saves
  every register around its expression because an expression may change
  them (stmts.c:1620-1635).
- The port does not keep it today for d2/d3: every 48.16 routine changes
  d2 and d3 (5450-5452), `p5scratch` takes d2/d3 at `regat` 0 (e.g. a
  Quick divided by a whole constant, the inline Mod lane above).
- Crude static scan (a non-assembler line with `*` or `Mod` that has
  assembler lines naming the same register d2-d5 within four lines before
  and after): 724 detokenised CD sources (81 with assembler) and 261
  Aminet sources (148 with assembler): **no hit**. A guess as far as
  completeness goes (window of four lines, no flow analysis).

Proposed, not decided: no exception; if the coordinator wants it stated,
it is the wording of `docs/libs/deviations.md:38` ("Observable only by
inline assembler around a command"). design.md's non-goal "no new
deviation in `docs/*/deviations.md`" would then need a look: the values
of BASIC programs do not change, but this is observable by assembler in
the same way as the libs' register rule, which has a row there.

## 6. The prep call does not know the final `regat`

`p5binapply` runs `p5bin` in prep mode with `p->x->reg` (8388-8390), the
build's register. `p5shift` of an enclosing operation comes later (8357
of the parent) and raises the register of the action (`ctx[0]`, 8134),
once per enclosing pair. The code is written with the action's `regat`
(`p5binopact` 8034-8037, `exprtree_runact` 267). So:

- the choice of the token must be made where the code is written (in
  `domylib`, or at 7812, 7661, 8012, 2462 from the current `regat`), not
  from a value kept at prep time;
- prep (7810, 7984, 8010, and `binopprep` 1879) cannot name the one token
  the code will call. Both tokens are entries of compilerlib and have no
  libraries of their own (`BLITZ_NULLSUB(.., 0, 0)`,
  libs/compilerlib/compilerlib.c:117-138), so a `tokuse` of the existing
  token should serve for both; **not verified** (`jsruse3`
  libcall.c:1146-1191 was read, the linking of an entry not named by a
  `tokuse` was not run). Task 2.1 should check it with a program whose
  only compilerlib call is a no-save entry, or use both tokens in prep.

## 7. A miscompile on main found on the way (not part of this change)

`p5shift` (8129-8137) raises the register of **every** action of the
right operand, also those of the arguments of a call inside it (`p5check`
9028-9030 says so: "also those of evaluations inside it"). But the
arguments of a library function or a procedure start at `regat` 0 by
themselves (4738, 5388), so they end up in d1.. while the call takes
them from d0..:

```
q1=1.5:q2=2.5:q4=3.5:q5=4.5:q6=5.5
l1=q1*q2*q4+Abs(q5*q6)             ; 26, expected 37
l1=q1*q2*q4+f{q5*q6,q1*q2,q1,q2}   ; 56, expected 45 (f returns a+b+c+d)
l1=q1*q2*q4+g{7}                   ; 860174, expected 21 (g returns a+1)
l1=q1*q2*q4+Abs(q5)                ; 26, expected 17
l1=q1*q2*q4+Int(q5)                ; 26, expected 17
```

(run in Amiberry with the build of main; in the code of the first line
the argument is computed into d1/d2 and `Abs` is called with d0 = the low
half of the pair.) Not found in `TODO.md`, the tests or the docs by
`grep p5shift`. It is the port's bug (the 48.16 pass), not an original
one. For this change: the liveness rule is not affected (a product in
such an argument runs at `regat` 1 instead of 0, d0 is saved without
need), but the BASIC test of 2.1 must keep calls out of the right side of
a pair until this is fixed, or it fails for another reason.

## 8. What the test of task 2.1 must cover

Each value compared with the same computation through a temporary
variable (`t=q5*q6 : q3=q1+(q2+(q4+t))`), in the same program. The
operands must reach the routines' general paths (both factors with a
fraction and of both signs, a divisor with a fraction; after task 2.2 a
whole operand leaves early and uses no scratch register). The pending
values must differ from each other, so that a lost one shows.

1. Depth, for each routine: `regat` 0, 1, 2 (no-save) and 3, 4
   (existing token): `q3=q1*q2`, `q3=q1+q2*q4`, `q3=q1+(q2+q4*q5)`,
   `q3=q1+(q2+(q4+q5*q6))`, one more level; the same with `l1=` and a
   Long on the left for qqmult (`l1=l2+q1*q2`, ...), and with `Mod`
   (`q3=q1+(q2+(q6 Mod q2))`, a run-time divisor with a fraction and a
   constant one, `Mod 2.25`).
2. Procedure parameters 1 to 6 as products and as Mods
   (`f{q1*q2,q1*q4,q1*q6,q2*q4,q2*q6,q4*q6}` with a weighted sum as the
   result, so that an exchanged or lost parameter shows): parameters 3
   (`regat` 2) and 4 (`regat` 3) are the border. A Long procedure for
   qqmult.
3. A library command with four and more numeric parameters, and a
   command with a size (`Poke.l adr,q1*q4`: the address in d1 is live
   while the value is computed at `regat` 2).
4. Array indexes on the right and on the left side with three
   dimensions (`a(i,j,k)=q1*q2` has its indexes at `regat` 1, 2, 3 with
   the value in d0), `Dim a(q1*q2,..)`.
5. A product inside a call inside a deep expression
   (`q3=q1+(q2+(q4+Abs(q5*q6)))`, the same with a procedure): the
   argument is at `regat` 0 with d0-d2 on the stack.
6. `For q3=q1*q2 To q4*q6 Step q1*q4`, `Select q1*q2` / `Case q1*q2`,
   `If q1*q2<q4*q6`, a string expression with two `Str$` of products,
   a Word destination (`w1=q1*q2+q4*q6`: qmw twice).
7. The same program in AB3 mode, with a procedure of more than six
   parameters.
8. Not in it: a call as the right operand of a 48.16 pair (section 7).

The spec's scenario "the compiled code calls the entry without the save"
is not something a value shows; it is shown by the perf loops (the
cycles) or by a check of the executable's code, as the implementer's
step chooses.

The shapes program used here (its output is the same with the unchanged
and with the poisoned compiler) had these lines; it can serve as the
start of the test:

```
q1=1.5:q2=2.25:q4=3.5:q5=-4.75:q6=5.125:l2=1000
q3=q1*q2                                  ; 3.375
q3=q1+q2*q4                               ; 9.375
q3=q1+(q2+q4*q5)                          ; -12.875
q3=q1+(q2+(q4+q5*q6))                     ; -17.0938
q3=q1+(q2+(q4+(q6+q5*q6)))                ; -11.9688
l1=q1*q2                                  ; 3
l1=l2+q1*q2                               ; 1003
l1=h{q1*q2,q2*q4,q4*q6,q6*q6}             ; 27773 (a+b*10+c*100+d*1000)
q3=q6 Mod q2                              ; .625
q3=q1+q6 Mod q2                           ; 2.125
q3=q1+(q2+(q6 Mod q2))                    ; 4.375
q3=q1+(q2+(q4+(q6 Mod q2)))               ; 7.875
q3=q6 Mod 2.25                            ; .625
q3=f{q1*q2,q1*q4,q1*q6,q2*q4,q2*q6,q4*q6} ; 866.125 (a+b*2+c*4+d*8+e*16+g*32)
q3=f{q6 Mod q2,q6 Mod q1,q4 Mod q2,q4 Mod q1,q6 Mod q4,q5 Mod q2} ; 100.875
q3=a(q1*1.0-0.5,q2*q1-1.375,q4*q1-2.25)   ; the element (1,2,3)
a(q1*1.0-0.5,q2*q1-1.375,q4*q1-2.25)=q1*q2
q3=q1+(q2+(q4+Abs(q5*q6)))                ; 31.5938
q3=q1+(q2+(q4+f{q5*q6,q1*q2,q1,q2,q4,q6}))  ; 233.6563
a$=Str$(q1*q2)+Str$(q4*q6)
If q1*q2<q4*q6 Then ...
For q3=q1*q2 To q4*q6 Step q1*q4 ... Next ; 3 passes
Select q1*q2 : Case q1*q2 ...
Poke.l ?dat,q1*q4                         ; 5
w1=q1*q2+q4*q6                            ; 21
```

## 9. Conflicts with the spec or the design

- None with the spec. Its scenario "the fourth parameter of a command"
  is right for a command without a size; with a size (`Poke.l`) the
  third parameter is already at `regat` 3 (section 3). The requirement
  itself ("only where no register from d2 to d5 holds a live value") is
  met by `regat` <= 2.
- design.md decision 1, "The old evaluator's calls (`eval.c:1879`,
  `2462`) keep the existing tokens unless 1.1 shows the same condition
  holds there": 2462 is not the old evaluator's alone, `p5bin` calls
  `mixedop` too (7988), and it is the call of bmath.qqmul's `l=q*q`; the
  condition holds there in both uses. 1879 writes no code.
- design.md's non-goal "no new deviation" against section 5 (inline
  assembler), if the coordinator wants that stated.
- Section 6 is not a conflict but a constraint the design does not name.
