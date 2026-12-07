# compiler/fast-paths Specification

## Purpose

Says which faster code the compiler writes for an operation and which compilerlib routines it calls for it, that such a fast path gives exactly the value of the general path, the register contract of the routines without a register save and when the compiler may call them, and how each fast path is tested and measured.

## Requirements

### Requirement: A fast path gives the value of the general path
A fast path (code the compiler writes, or a compilerlib routine it calls, for a case it detects at compile time or at run time) SHALL give, for every operand value of its case, the value and the condition of the general code of the same operation under the rules of `compiler/expression-types`, including the saturation, the wrap and the division trap of a divisor 0.

#### Scenario: A whole-operand product
- **WHEN** a program evaluates `q3=q1*q7` and `q3=q7*q7` with `q1=12.5`, `q7=3.0`, and `q3=a*b` with `a=200`, `b=200` (beyond the Quick range)
- **THEN** q3 is 37.5, 9 and the saturated value of the general product, as without the fast path

### Requirement: A fast path is tested on its model first
Before the code of a fast path is written, a host test SHALL compare a model of its sequence with the model of the general path, for the edge values and a large sample of its case; where the domain is a Byte or a Word, for every value.

#### Scenario: The host test comes first
- **WHEN** a fast path's sequence is planned
- **THEN** its host test in `test_exprarith.cpp` exists and passes on the model before the 68000 code is written

### Requirement: Operator routines without the register save
compilerlib SHALL have, for each of its product and Mod routines that saves registers above d1 (`qmx`, `qmw`, `qqmult`, `q16mod`), a second entry under a new token (from `$D617` on) that computes the same value without the save. A second entry may change d0 to d5 and SHALL keep a0 to a7, d6 and d7. The existing tokens SHALL keep their contract: d0 and d1 changed, every other register kept.

#### Scenario: The contract of an existing token
- **WHEN** a program or a library calls `$D615` (qmx) directly
- **THEN** d2 to d7 and a0 to a7 are as before the call

### Requirement: The compiler calls an entry without the save only where d2 to d5 are free
The compiler SHALL call a second entry only where no register from d2 to d5 holds a live value across the call; elsewhere it SHALL call the existing token.

#### Scenario: A product near the top of an expression
- **WHEN** a program evaluates `q3=q1*q2` (the operands in d0 and d1)
- **THEN** the compiled code calls the entry without the save, and q3 is the value of the existing routine

#### Scenario: A product deep in an expression
- **WHEN** a product is evaluated while a value below it is held in d2 (deep right nesting, or the fourth parameter of a command)
- **THEN** the compiled code calls the existing token, and the value in d2 is kept

### Requirement: Mod by a constant power of two
In blitz2 a `Mod` whose divisor is a constant `2^k` or `-2^k` (for a Quick also `2^-k`) SHALL be computed without a division, with the value of requirement "Mod takes the sign of the divisor" of `compiler/expression-types` for every dividend of every type. In AB3 mode a `Mod` of two whole operands SHALL keep AmiBlitz3's modlib and its value; a Quick `Mod` SHALL follow blitz2.

#### Scenario: Signs and types
- **WHEN** a program evaluates `r1.l=-7 Mod 4`, `r2.l=7 Mod -4`, `w.w=w1 Mod 16` with `w1.w=-1`, `x.q=q Mod 16` with `q=-0.5` and `y.q=q2 Mod 0.25` with `q2=1.3`
- **THEN** r1 is 1, r2 is -1, w is 15, x is 15.5 and y is the floor Mod of 1.3 by 0.25 in 16.16, as with a variable divisor of the same value

#### Scenario: AB3 mode
- **WHEN** an AB3-mode source evaluates `r.l=l Mod 4` with `l.l=-7`
- **THEN** r is AmiBlitz3's value, computed by its modlib as before

### Requirement: Each fast path is measured
Each fast path SHALL have a loop of its own case in the benchmark (`testing/performance-budgets`) with a budget, added in the commit that adds the fast path or before it; the commit SHALL name the measured cycles before and after and tighten the budgets of the loops it makes faster. A fast path that does not make its own case faster SHALL NOT be kept.

#### Scenario: A new fast path
- **WHEN** Mod by a constant 16 becomes an AND
- **THEN** the loops `q3=q1 MOD 16` and `w3=w1 MOD 16` exist with budgets from the measurement after the step, and the commit names their cycles before and after

### Requirement: A condition whose last operation is a comparison branches on the condition codes
In both compiler modes, when the last operation of the condition of `If` (block or one-line), `While` or `Until` is a comparison, the compiler SHALL branch on the condition codes the comparison leaves, with the inverse condition, instead of `Scc : ext.w : tst.w : beq.w`, for every operator and operand type, also in parentheses. The branches and values SHALL be those of the kept code.

#### Scenario: Comparisons of every type and operator
- **WHEN** a program tests `If a<b`, `If a<>b`, `If a>=b` and the other operators with Byte, Word, Long, Quick, a Long with a Quick (with and without a fraction), 48.16, Float and string operands, in parentheses and as a comparison of two comparisons, on the true and on the false side, with and without runtime error checking
- **THEN** the condition's code ends with the inverse `Bcc.w` after the comparison, and the same branches are taken as with `Scc : ext.w : tst.w : beq.w`

#### Scenario: Statements and blocks
- **WHEN** such a comparison is the condition of a block `If` with `Else`, a one-line `If` with `Else`, `If a Then If b Then`, nested blocks, `While`/`Wend` and `Repeat`/`Until`
- **THEN** the branches go to the same places as before (Else, EndIf, the line end, after Wend, back to Repeat)

### Requirement: Other conditions keep their code
A condition whose last operation is not a comparison (an `And`, `Or` or `Not`, a value, a comparison the compiler folds to a constant) SHALL keep its `Scc` and the test; a comparison used as a value SHALL keep its `Scc`.

#### Scenario: Conditions that keep their code
- **WHEN** the condition is `a<b AND c>1`, `a<b OR c>1`, `NOT a<b`, a value `If a`, or a folded constant comparison `If 1<2`, `If #k=1`, `If (1<2) AND a`; or a program assigns a comparison `c=a<b`
- **THEN** the compiled code is the code without the branch on the condition codes (the `Scc` and the test), and the values are unchanged

### Requirement: The forms of the expression emitter are measured
The benchmark SHALL have a loop with a budget for each expression form that the previous emitter wrote faster or that the single emitter writes faster (the list: `tests/README.md`, "The benchmark", program `bexpr`). A change of the compiler's code generation SHALL NOT make one of them slower than its budget.

#### Scenario: A form regresses
- **WHEN** a compiler change converts the literal of `q=0.9` at run time again
- **THEN** the loop of `q=0.9` exceeds its budget and the benchmark fails

#### Scenario: A form gets faster
- **WHEN** a slice of the emitter writes `f=-2.5` as one move
- **THEN** the commit names the cycles before and after and tightens the loop's budget

### Requirement: Whole division by a constant power of two
In blitz2 a whole `/` (a Byte, Word or Long division) whose divisor is a constant `2^k` (`k >= 1`, within the range of the type the division is computed in) SHALL be computed without a division and without a library call, as an arithmetic shift with the correction for a negative dividend, with the value of the general path for every dividend: the quotient truncated towards zero. A division by a constant 0 SHALL be reported as before.

#### Scenario: Signs and types
- **WHEN** a program evaluates `r1.l=l/2` with `l.l=-3`, `r2.l=w/4` with `w.w=-7`, `r3.w=b/64` with `b.b=-128`, `r4.l=lm/65536` with `lm.l=-2147483647` and `r5.l=w/3`
- **THEN** r1 is -1, r2 is -1, r3 is -2, r4 is -32767 and r5 is -2, as with a variable divisor of the same value, and their code calls no library routine

#### Scenario: The benchmark
- **WHEN** the benchmark measures `c=ln/16`, `w=wn/16`, `c=wn/16` and `c=wn/10`
- **THEN** the commit of the fast path names their cycles before and after and tightens their budgets

### Requirement: Word division by a constant computed in a Long
In blitz2 a `/` of a value of the Word range by a constant of the Word range other than 0, 1 and -1 computed in a Long SHALL be computed by the processor's Word division inline, without a library call, with the value of the general path.

#### Scenario: A Word divided by a constant under a Long
- **WHEN** a program evaluates `r5.l=w/3` with `w.w=-7`
- **THEN** r5 is -2, as with a variable divisor of the same value, and its code calls no library routine

### Requirement: AB3 mode keeps the library division
In AB3 mode a whole division by a constant SHALL keep the library division, as a whole `Mod` by a constant power of two keeps modlib.

#### Scenario: AB3 mode
- **WHEN** a program in AB3 mode evaluates `r1.l=l/2`
- **THEN** its code calls the library division
