# Where a constant subtree is treated differently from its variable form

State: `main` at c0f378958. Read-only analysis by reading the code, the specs,
the tests and the round files; **nothing was run** (no emulator, no host
test). A value is from a test, a spec scenario or `design.md` where a source
is named, else it is marked "not measured" or "reasoned".

Question (the user, 2026-12-08, `rounds/first-release/decisions.md`, "A
shifted constant with a point: folded like a Quick variable"): `shifts_point`
is an exception that goes; "Gibt es noch andere Ausnahmen?"

Yardstick (the user, 2026-12-07, "\"Constant folding like variables\": what
was meant", and the delta requirement "A constant expression is computed like
its variable form"): a fold is not computed or rounded completely differently
from its variable form (each constant replaced by a variable of the constant's
type), its typing does not depend on the operand side, and a fold with the
exact written values may differ in the last bit of the destination type.

Classes: **(a)** intended and consistent with that meaning; **(b)** a decided
deviation; **(c)** an exception that conflicts with the meaning, like
`shifts_point`; **(d)** unclear, for the coordinator or the user.

Files: `X` = `programs/blitz2/src/exprtyping.c`, `E` =
`programs/blitz2/src/eval.c`, spec = `openspec/specs/compiler/expression-types/spec.md`
(the delta of this change is not synced into it yet), tree/first-release =
`~/.local/share/bb2-c-work/decisions/rounds/{tree,first-release}/decisions.md`.

## Summary

| # | Case | Class |
|---|---|---|
| 1.1 | a shift of a constant with a point is not folded (`shifts_point`, `p5shpoint`), with three consequences | **(c)** |
| 1.2 | `^` of two constants is never folded | (d) |
| 1.3 | function calls with constant arguments, strings (#1291) | (a), named only |
| 2.1 | a Float-class fold is computed with decimal fractions (D2f) | (a) |
| 2.2 | the lone literal's Float reading differs from the same literal in a fold (`f=1.3` / `f=1.3+0`) | (d) |
| 2.3 | a folded comparison of Float-class constants decides by the exact values | (b), see note |
| 2.4 | the difference can exceed "the last bit of the destination type" (`q=30000.3+0`) | (d), wording |
| 2.5 | a Quick-class fold under a Float top against its variable form (#1289) | (d) |
| 2.6 | a constant with a point is typed by its value (exact in 16.16) and its neighbour | (b) |
| 2.7 | 48.16 constants (#1250) | (b) |
| 2.8 | `Pi` | (a) |
| 2.9 | the FFP fallback | (a) |
| 2.10 | a literal 128..255 compared with a Byte variable (#978) | (b); lone literal against fold (d) |
| 2.11 | a library-dependent constant (`*` of lmullib, `Mod` of modlib) | (b) |
| 2.12 | the destination exceptions (whole division, shift), the negative whole constant under a Quick, the compile-time conversion | (a), no difference |
| 3.1 | a literal with a point as shift count is refused; a constant count is whole by its value | (b), re-ask? |
| 3.2 | a constant with a point under a bit operator, NOT or as the shifted operand under a Float destination is refused | (b), re-ask? |
| 3.3 | a constant that is a Float under a bit operator or as the shifted operand | (a) |
| 3.4 | "Division by Zero" of a constant divisor 0 | (b) |
| 3.5 | a tree deeper than 64 levels | (b), not specific to constants |
| 3.6 | constant evaluations (`#`, `CNIF`, sizes, `Data`, assembler operands) | (b) by the requirement; (d) with #1286 |
| 4 | strings | named only (#1291) |

No typing that depends on whether a constant is the left or the right operand
was found (section 5).

## 1. Constant subtrees that are not folded

### 1.1 A shift whose left operand contains a constant with a point — (c)

* Code: `shifts_point` `X:263-279`, `folded()` `X:282-285` (`isconst(n) &&
  !shifts_point(n)`); the same in the pass: `p5shpoint` `E:5518`, `p5folded`
  `E:5557-5560`. Every `folded(...)`/`p5folded(...)` test inherits it
  (`q48_class` `X:882`, `q_shift` `X:889`, `frac_side` `X:922`, `typed_pre`
  `X:1765`, `q16_range` `X:1912`, `exprtyping_type` `X:2072`, `X:2107`).
* What differs: `rb.b=1.5 LSL 2` is written as code (the constant loaded as a
  Quick, shifted at run time); every subtree that contains such a shift stays
  unfolded up to the root (`(1.5 LSL 2)+3`: the `+` too). The values are the
  variable form's: 6, 6, .75, 4 (spec:398-400, test
  `tests/blitz2/expr-tsr-shift-point.test.bas`). The classes already compute
  the value (`cls_shift` `X:391-427` handles a Quick left operand), so the
  fold has its rule.
* Consequences that go with it:
  1. **No "Division by Zero" check** for a divisor with such a shift:
     `p5divcheck` `E:8162-8165` ("computed at run time"); `x.f=1/(0.5 LSL 1 -
     1)` compiles and stops with the CPU's division trap at run time
     (`design.md` D6, lines 658-663; `reports/slice4.md:38`), while
     `x.f=1/(1-1)` is the compile error. Not measured here.
  2. **A branch of its own in the constant evaluation**: `p5constresult`
     `E:8214-8226` takes the classes' value for such a tree, only when whole
     (`#p5=1.5 LSL 2` is 6, `tests/blitz2/const-eval.test.bas:37`); a
     non-whole value (`#c=1.5 LSR 1`) has no value there ("Illegal Constant
     Expression", reasoned from `E:8221-8222`, not measured).
  3. The comment of `p5divcheck` (`E:8147-8148`) and `design.md` D6 describe
     it as intended ("as its variable form").
* Source: tree, "2026-11-25 expr-tree-5: division by 0 per format, q Mod 0.5,
  fraction left of a shift" ("Wie eine Quick-Variable (Recommended)"); the
  user's correction of 2026-12-08: about the value, not about leaving it
  unfolded.
* Occurrence: no count in the reports. tree, "2026-11-29 ... what the classes
  refuse" says of the neighbouring forms "no CD source has one"; whether a CD
  source has an exact `x.y LSL n` was not counted. Tests:
  `expr-tsr-shift-point`, `const-eval` (#p5), `expr-tsr-const-bitshift`.

### 1.2 `^` of two constants — (d)

* Code: `exprtyping_isconst` `X:187` (`n->op != ETO_POW`), `p5const`
  `E:5547`. `x.f=2^3` calls the power routine at run time; a subtree above it
  is not constant either (`2*3^2`), one below it is (`(1+2)^2` folds `1+2`).
* What differs: nothing in the value (it is the variable form's code). It is
  an unfolded constant, not a different rule.
* Source: none found for "not folded" (tree, Q3 "Immer Float" is about the
  type). Whether the original folds it was not looked up. In a constant
  evaluation (`#c=2^3`) the value is not known to the pass (reasoned: "Illegal
  Constant Expression"; not measured).
* Occurrence: not counted.
* Why (d): it does not conflict with the user's meaning (same value); whether
  the user counts it as an "exception" (a fold that is missing) is theirs to
  say.

### 1.3 Named only

* A function or intrinsic with constant arguments (`Int(1.5)`, `Abs(-3)`,
  `Sin(0.5)`) is a leaf of the tree, never folded; the value is the variable
  form's. (a).
* `NOT` of a constant is not `isconst` for the typing (`X:187-193`: only a
  minus sign and a binary operator), so it is typed as its variable form, and
  the pass folds its value (`p5const` `E:5545`). No difference found.
* A lone constant keeps its leaf's code (`P5F_BUILD`, `p5constapply`
  `E:8279-8285`) where it is taken in its leaf's type or the pass has no value
  for it; that is one move of a constant, not run-time arithmetic (686,763
  calls in the sets, 0 folds; `reports/inventory.md:173`). A literal beyond the
  pass's range under another type is written as its Float value and converted
  at run time (`r.l=-9E+18`, `E:8286-8291`): the variable form's conversion.
  (a).
* A numeric fold in a tree the pass refuses (a string in it) has no fold
  (`E:1416-1420`); the sets have none (`reports/inventory.md:171-172`, "0
  folds"). See section 4.

## 2. Constants folded by a rule that differs from the variable form's

### 2.1 A Float-class fold uses the written decimal values — (a)

* Code: `cv_node` `X:463-465` (`cv_dec`), `exprtyping_constvalue_dec`
  `X:682-691`, `p5qdec` `E:5779-5788`, `p5encode` `E:5925` ff. (converted once,
  `exprarith_q_ffp`).
* Examples (`design.md` D2.4, delta spec): `f.f=0.1*3*10` is $C0000042, its
  variable form $C0000142; `q.q=100.3*2` is $00C89999, variable form
  $00C8999A.
* Source: first-release, "constant-fold-pass-values: questions (a), (b), (d)"
  ("D2f Dezimalbrüche"), "D2f: why decimal fractions; what is not acceptable",
  "Constant values: a 1-bit difference is acceptable".
* Occurrence: Float-class constants under a wanted Quick 38 (CD 4,
  `CHECKBOARD.BB2:16/17`), `0.001*0.001` in `corpus` `t02_float.bas:8`
  (`reports/inventory.md:151`, findings 2).

### 2.2 The lone literal's Float reading against the same literal in a fold — (d)

* Code: `p5encode` `E:6017-6023` (a literal under a Float: its FFP value of the
  reader, #1239's old-path value), against `exprarith_q_ffp` for every fold
  (`E:6025-6026`).
* What differs: `f.f=1.3` is $A6666741, `g.f=1.3+0` is $A6666641 (delta spec,
  scenario "A lone constant and the same constant in a fold"). One bit, so
  inside the allowance; but it is two readings of one constant, and it shows
  as a whole boolean: `f=1.3 : If f=1.3+0` "can differ from the same
  comparison with the lone literal" (`design.md:199-201`; not measured).
  Only literals whose old-path FFP value is not the nearest Float are
  affected (which ones: not listed anywhere).
* Source: `design.md` D2.3 and contradiction 5 (named there, resting on
  answer (d) and the #1239 rule "literals the original reads keep their value
  bit for bit"); no user answer names this pair.
* Why (d): allowed by the 1-bit rule, but it is the kind "the same constant
  computed differently by its place" the user asks about.

### 2.3 A folded comparison of Float-class constants — (b), with a note

* Code: `cv_node` `X:488-503` (the exact difference), `p5cmpfall` `E:5891`
  only where the exact value is not known.
* What differs: `If 0.1*3=0.3` is decided on the decimal values (true); the
  variable form compares two FFP values at run time. In
  `tests/blitz2/const-fold-values-compare.test.bas` both are -1; the delta
  says they "can decide differently" (an intended deviation from the
  originals, kind-B row "A constant expression with a point is computed with
  its written decimal values").
* Source: delta requirement "A Float-class constant expression is computed
  with the written decimal values"; a consequence of answer (d). Note: the
  result differs by -1/0, not by a last bit; the round file has no quote of
  the user on the comparison itself.

### 2.4 The difference can be more than "the last bit of the destination type" — (d), wording

* `q.q=30000.3+0` is $75304CCC (delta spec, q4; so is the lone `q.q=30000.3`,
  #1250). Its variable form with a Float variable is $75304D00 (spec:546,
  `f.f=30000.3 : x.q=f`; `f+0` not measured): 52 units of 1/65536, because the
  Float holds 24 significant bits and the Quick destination shows more of the
  fraction. The same holds for any Float-class fold of a large value under a
  Quick destination.
* It follows from D2f and #1250 as decided (exact written values), so the
  value is intended; but the requirement's sentence "MAY differ ... in the
  last bit of the destination type" does not cover it. For the coordinator:
  reword (e.g. "in the last bit of the Float the variable form computes in")
  or ask.

### 2.5 A Quick-class fold under a Float top (#1289, open) — (d)

* `kv2.f=1.0/3*3`: constant $FFFF0040, variables $FFFC0040; `1.0/3+1.0/3`
  $AAAA0040 against $AAA80040; `1.0/3.0/7.0` $C30B6E3C against $C309253C
  (`design.md` D2.4 and contradiction 2;
  `tests/blitz2/const-fold-values-quick-class.test.bas`, which pins the
  variable forms on the port only).
* The fold is the classes' exact 48.16 value (`cv_node` `X:540-545`,
  `exprarith_q48_down`); the run-time quotient "looks one 16.16 LSB low".
  #1289 is not analysed: which side is wrong is open. More than a last bit in
  the Float result.

### 2.6 A constant with a point is typed by its value and its neighbour — (b)

* Code: `cls_node` `X:2280-2293`: a Quick when exact in 16.16
  (`cls_pcexact`) or beside a Quick-class operand, a Float as the operand of
  the top arithmetic operation under a Float destination (D, `CS_FTOP`), else
  a Float.
* What differs from a variable: a variable has one type; the constant's type
  depends on its digits and its operator. `r.l=-1.5` is -2 (exact: a Quick,
  rounded down) and `r1.l=-1.4` is -1 (a Float, cut towards zero)
  (spec:707-708); `l*0.5` is a Quick product, `l*0.1` a Float one
  (spec:520-521); `q+0.1` reads 0.1 as a Quick cut to 1/65536 (spec:524).
  Given that type, the fold equals the variable form of that type.
* Source: tree, "Type system rework, round 3" (the user: by the operands,
  `q+0.1` directly a Quick), "type-system-rework Q9, Q12, Q6, Q8" ("Quick nur
  wenn exakt (Recommended)"); spec "A constant with a point is read by its
  operands", "The top operation under a Float destination runs in Float".
* Occurrence: `WBSNAKE.BB2:45` is the declared CD case
  (`docs/blitz2/deviations.md:94`).

### 2.7 48.16 constants — (b)

* A constant with a point of 32768 or more, or a whole literal beyond the Long
  range, beside a Quick-class operand of `+ - * / Mod`, a comparison or as a
  `Case` of a 48.16 `Select` is a 48.16 constant (`X:2283-2284`, `X:2290`,
  `X:2356-2371`). There is no variable of that type: `r.l=q*100000.5` is
  200001 (spec:568). Under a bit operator or a shift it stays a Float and is
  refused (`r.l=q AND 40000.5`, spec:572).
* Source: #1250 (an extension of the port); spec:564-584.

### 2.8 `Pi` — (a)

* A Float beside every operand (`X:2281-2282`), also beside a Quick, where a
  written 3.14159265 would be a Quick. In a fold it is its FFP number taken as
  exact (`design.md` D7); `#p2=Pi` is 3 (`const-eval.test.bas:34`).
* Occurrence: 608 folds with `Pi` (CD 356), 12 CD values moved by D2f
  (`LINE_TORUS1-6`; `reports/inventory.md:160`).

### 2.9 The FFP fallback — (a)

* `p5ffpfall` `E:5836`, `p5cmpfall` `E:5891`: where the exact rational leaves
  64 bits the fold runs mathffp in the order of the classes, the variable
  form's value by construction. It depends on the mathffp the compiler runs
  with (answer (b), B2).
* Occurrence: no source of the sets (`reports/inventory.md`, finding 1); only
  the tests of task 1.1.

### 2.10 A literal 128..255 compared with a Byte variable (#978) — (b); (d) for the fold

* Code: `E:8417-8423` (`P5F_SIGNEXT`), `p5encode` `E:5995-5996`; build side
  `E:1691-1696`. In `=`/`<>` of a single Byte variable and a single integer
  constant from 128 to 255 the constant is the byte it stands for:
  `a.b=$90 : If a=$90` is true; the variable form `w.w=$90 : If a=w` is false
  (the rule of `docs/blitz2/deviations.md:86`; variable form not measured).
* A fold is not a single constant (`R->t.kind == ETN_CONST`): `If a=$80+$10`
  does not get the rule (reasoned, not measured), so the lone literal and the
  fold of the same value differ.
* Source: `areas/compiler.md:123` (2026-11-09, R4); kind F. The 6 cells of the
  2026-12-02 measurement (`decisions/tasks/constant-left-coverage.md:44`) are
  the only cells of 2905 where the constant form's value is not the variable
  form's.

### 2.11 A library-dependent constant — (b)

* A `*` beyond 32 bits and a `Mod` are folded in C by the port's rule, also
  with another library set (spec:982-987). With the CD's lmullib the variable
  form computes at run time with that library and can differ from the fold
  (`196608*30000`: the fold 1603272704; lmullib's #199).
* Source: first-release, "single-expression-emitter 5.4: constant Mod folding
  with shared code" and "the same for p5libmul (lmullib)" (2026-12-07). AB3
  mode (modlib of AmiBlitz3 for the variable form, spec:885) was not examined;
  the mode is suspended.

### 2.12 No difference found — (a)

* The whole-division exception (C1), a whole `/` beside a Quick (C3), the
  shift exception (E) and the left-shift wrap (J) are reached by the same
  class walk for constants and variables (`cls_node` `X:2423-2436`,
  `X:2326-2341`; `cls_shift` `X:401-414`); spec:648 "for constants and
  variables alike".
* A negative whole constant under a Quick (spec:238) is the fix of an original
  bug; it now equals the variable form.
* The conversion of a fold at compile time (`kfold` `E:9020`, `p5encode`
  `E:5963-5990`) follows the run-time conversions: a Float cut towards zero and
  wrapped (whole) or saturated (Quick), a 48.16 value rounded down and
  saturated, a `+`/`-` chain or minus sign of Quick class wrapped.
* The narrow paths for constants (`q16_narrow` `X:1940`, `narrow` `X:1982`,
  the Mod and division paths by a constant 2^k in `E`) are optimizations under
  "Optimizations keep the value"; not checked value by value here.

## 3. Refused or an error where the variable form compiles (or the reverse)

### 3.1 The shift count — (b), possibly to re-ask

* Code: `cls_node` `X:2325` (a literal with a point as count: refused,
  whatever its value), `counts_whole` `X:805-818` and `const_type` `X:837` (a
  constant expression as count: whole by its value, refused with a fraction).
* What differs: `rb.b=b LSL 2.0` is "Illegal Operator for Type"; `x LSL q2`
  with `q2=2.0` prints 12, and `x LSL qh` with `qh=2.5` prints 12 (the count
  rounded down; spec:388-404). `r.l=l ASR (3/1.5)` compiles (count 2),
  `r.l=l ASR (3/2.0)` is refused, while a Quick variable 1.5 as count is
  rounded down to 1. Three treatments: literal with a point, constant
  expression, Quick variable.
* Source: tree, "2026-11-25 expr-tree-5: bit operators and shifts with
  fractions" ("Immer ablehnen (Recommended)", replacing "Ja, ganzer Wert
  reicht"), "2026-11-29 ... Q-A", "Q-B" ("Option (a1)"), "O1-O3".
* Decided explicitly, so (b). It is, like `shifts_point`, a constant that is
  not treated as the Quick variable; the reason given then was "3.0 ist nie
  integral", not "wie eine Quick-Variable".

### 3.2 A constant with a point under a bit operator, NOT or as the shifted operand, under a Float destination — (b), possibly to re-ask

* Code: `float_point` `X:315-321`, `has_point_operand` `X:291-307`; refusals
  at `typed_pre` `X:1770-1772` (a constant subtree at the top) and
  `X:1794-1797`; `exprtyping_type` `X:2050`.
* What differs: `rf.f=vw AND (vq+0.5)` and `rf.f=1.5 LSL b` are "Illegal
  Operator for Type" (spec:358, 362); the same with a Quick variable compiles
  (`rf.f=q ASL 1` 2.5, spec:815; bit operators "with whole or Quick operands
  compile under a Float destination", tree 2026-11-28; `rf.f=vw AND vq` not
  measured). Under every other destination the constant is the Quick
  (`rb.b=b AND 1.5` 1, `rb.b=1.5 LSL 2` 6). Also a non-constant count with a
  point inside (`rf.f=q LSR (1.5*q)`, O3) is refused.
* Source: tree, "2026-11-28 type-system-rework: a shifted constant with a
  point under a Float destination" ("Ok, wie empfohlen": keep refusing, as
  the original; reading "under a Float destination 1.5 is a Float operand"),
  "2026-11-29 ... O1-O3"; spec "Bit operators take the whole part of a
  fraction".
* Decided, so (b); the constant is refused where the Quick variable compiles.

### 3.3 A constant that is a Float under a bit operator or as the shifted operand — (a)

* `rb.b=w AND 30000.3`, `rb.b=Not 0.1`, `0.1 LSL 2`, `q AND 40000.5` are
  refused (`X:2413`, `X:2309`, `X:2325`; spec:779, 572): the constant is a
  Float by 2.6 and a Float variable is refused too (`r.l=l AND f`). The
  refusal depends on the digits (1.5 compiles, 0.1 does not) only through
  2.6. Source: tree, "2026-11-29 ... Q-A" ("Option (a)"), Q17.

### 3.4 "Division by Zero" — (b)

* A divisor the fold computes as 0 is the compile error, also an exact 0 that
  FFP does not give (`x.f=1/(0.1*3*10-3)`); the variable form gives the
  run-time value or trap. `p5divzero` `E:8122`, `p5divcheck` `E:8150`,
  `exprtyping_divzero` `X:693`.
* Source: first-release, "constant-fold-pass-values: a constant divisor 0 is
  an error" (with the follow-up "Ja, Fehler bei exakt 0"); kind-B row
  `docs/blitz2/deviations.md:161`.
* Occurrence: 69 zero divisors in the sets, none in the CD
  (`reports/inventory.md:188-209`). The exception inside it: 1.1,
  consequence 1.

### 3.5 Depth above 64 — (b), not specific to constants

* "Expression too Complex" for any numeric tree deeper than 64 levels,
  constants and variables alike. first-release, "a tree deeper than 64 levels
  is an error"; `docs/blitz2/deviations.md:96`. No source of the sets.

### 3.6 Constant evaluations — (b) by the requirement, (d) with #1286

* Rule: spec:967-980 "A constant evaluation keeps its values and errors":
  whole numbers only, the value as a Long (`p5constresult` `E:8193-8245`),
  `kfold` off (`E:9017-9021`).
* What differs from the same expression in an assignment
  (`tests/blitz2/const-eval.test.bas`, `const-eval-errors.test.toml`):

  | Constant evaluation | Result | The expression under `.l` |
  |---|---|---|
  | `#c=1.5*2`, `#c=2.5+0.25`, `CNIF 1.5*2=3` | "Illegal Constant Expression" | 3, 2, true (not measured) |
  | `#c=7 Mod 3` | "Illegal Constant Expression" (modlib is not allowed in a constant) | 1 |
  | `#p1=1.9`, `#p8=32767.9`, `#p2=Pi` | 1, 32767, 3 | the same (`l.l=1.9` 1) |
  | `#p5=1.5 LSL 2`, `#p6=2.5 AND 1`, `#p7=Not 1.5`, `#p3=10/4` | 6, 0, -2, 2 | the same |
  | `a.w[2.5]` (a size) | "Fractions Not allowed in Constants" | - |
  | `#c=1 LSL 1.5` | "Illegal Operator for Type" | the same |
  | `MOVEQ #100000.5,d0` | "Illegal Displacement" | - |
  | `Data.l 2*3` | "Garbage at End of Line" (a `Data` value is one literal) | - |

  So inside the constant evaluations a Float or Quick operation is refused
  where the bit operators and shifts of the pass compute a constant with a
  point (`1.5 LSL 2`), and a whole `Mod` is refused for its library.
* Source: the requirement (from `single-expression-emitter`, "as the previous
  commit's compiler"); #1286 "A Float value in a constant evaluation" (open,
  enhancement). No user decision on the single rows was found.
* Occurrence: 164,137 assembler operands evaluated (CD 16,576), all with the
  classes' value (`reports/inventory.md:177-186`).

## 4. Strings

No string expression is folded (`"abc"+Chr$(34)+"def"`, `Len("abc")`); #1291
(open, enhancement; first-release, "Constant folding for strings: an issue",
"String folding: Len of a constant string"). A numeric fold in a tree with a
string: 1.3.

## 5. Left or right operand

* The classes treat both operands of every operator but the shifts alike
  (`cls_node` `X:2343-2391`: `ka`/`kb`, `lsib`/`rsib` mirrored).
* The operand typing types a constant after the other operand on either side
  (comparisons: `typed_compare` `X:1303-1317`; operators: `typed_pre`
  `X:1858-1864` and `typed_post` `X:1733-1741`).
* The measurement of 2026-12-02
  (`decisions/tasks/constant-left-coverage.md`, 2905 cells) found the constant
  form equal to its variable form on both sides, except #978 (2.10) and a
  refusal fixed since (#1243).
* Shifts are asymmetric by their nature (count against shifted operand): 1.1,
  3.1, 3.2.

## Open questions for the coordinator

1. 1.1 goes (decided). With it: consequence 1 (the "Division by Zero" check
   then covers such a divisor, `x.f=1/(0.5 LSL 1 - 1)` becomes a compile
   error: a named change) and consequence 2 (the branch of `p5constresult`).
2. 3.1 and 3.2 are explicit decisions that refuse a constant where the Quick
   variable compiles. Show them to the user as "other exceptions"?
3. 2.2 and 2.10: a lone literal read differently from a fold of the same
   value. Keep (#1239, #978) or align?
4. 2.4: the wording "last bit of the destination type" against
   `q=30000.3+0`.
5. 2.5: #1289 is unanalysed; the requirement holds for Quick-class folds under
   a Float top only after it.
6. 1.2: is an unfolded `^` of constants an exception in the user's sense?
7. 3.6: constant evaluations stay as they are until #1286?

Limits of this report: nothing was run; "reasoned" and "not measured" mark
what rests on reading the code. The CD was not searched for the forms of 1.1,
1.2, 3.1 and 3.2.
