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

### Requirement: A Mod by a constant power of two needs no division
In blitz2 a `Mod` whose divisor is a constant `2^k` or `-2^k` (for a Quick also `2^-k`) SHALL be computed without a division, with the value of requirement "Mod takes the sign of the divisor" of `compiler/expression-types` for every dividend of every type.

#### Scenario: Signs and types
- **WHEN** a program evaluates `r1.l=-7 Mod 4`, `r2.l=7 Mod -4`, `w.w=w1 Mod 16` with `w1.w=-1`, `x.q=q Mod 16` with `q=-0.5` and `y.q=q2 Mod 0.25` with `q2=1.3`
- **THEN** r1 is 1, r2 is -1, w is 15, x is 15.5 and y is the floor Mod of 1.3 by 0.25 in 16.16, as with a variable divisor of the same value

### Requirement: Which strings are read without a call
The compiler SHALL treat as a string read without a call: a literal, a
variable, a field, an array element, a field of an element of a NewType array
and of the current element of a List, each also through a pointer. A call in
an index SHALL count as a call.

#### Scenario: A source with a call
- **WHEN** a program has `r$=f${}`, `r$=Str$(n)` or `r$=a$(f{})`
- **THEN** the compiled code is the same as before this change

### Requirement: A string that is read without a call is assigned with one copy
An assignment of a single string read without a call to a string variable or
to a string field without an index, also through a pointer, SHALL copy the
characters directly into the target, without the string work area. This holds
for each further target of a comma list (`rr\a$="x","y"`) too. The
target's memory SHALL be reused when the string fits; otherwise it SHALL be
freed before new memory is allocated.

#### Scenario: The sources
- **WHEN** a program assigns to `r$` a literal, a variable, `a$(i)`, `v\s$`, `v(i)\s$`, `*p\s$` and `ll()\s$`, each empty, never assigned, shorter and longer than what `r$` holds
- **THEN** `r$` and `Len(r$)` are those of the source, the source is unchanged, and the compiled code makes no copy into the work area

#### Scenario: A field assigned to itself through a pointer
- **WHEN** `*p` points to `rr` and a program runs `*p\name=rr\name` and `rr\name=*p\name`
- **THEN** `rr\name` keeps its characters and its length

### Requirement: Two strings read without a call are joined in the target
An assignment of `x+y`, two strings read without a call, to such a target that
is not named as an operand SHALL, where no path goes through a pointer, copy both parts directly into the target. The
target's memory SHALL be reused when the result fits; otherwise it SHALL be
freed before new memory is allocated. A concatenation for a further target of
a comma list (the second value of `rr\a$="x",a$+b$`) SHALL be compiled as
before this change.

#### Scenario: Variables and literals
- **WHEN** a program runs `r$=a$+b$`, `r$="x"+a$`, `r$=a$+"x"` and `rr\name=a$(i)+v(i)\s$`, with empty parts, and with a result that fits and one that does not
- **THEN** the target holds the first part followed by the second, and the operands are unchanged

#### Scenario: The target is named as an operand
- **WHEN** a program has `a$=a$+b$`, `a$=b$+a$` or a concatenation of three parts
- **THEN** the compiled code is the same as before this change

### Requirement: A concatenation with a pointer uses the work area
Where the path of the target or of an operand of a concatenation goes through
a pointer, the assignment SHALL be compiled as before this change.

#### Scenario: The target is an operand through a pointer
- **WHEN** `*p` points to `rr` and a program runs `*p\name=rr\name+x$`, `*p\name=x$+rr\name`, `rr\name=*p\name+x$` and `rr\name=x$+*p\name`, also with a pointer field in the path (`rr\next\name`), with a result that fits the old memory and one that does not
- **THEN** the target holds the two parts as they were before the assignment, and the compiled code is the same as before this change

### Requirement: A comparison reads each string without a call in its own memory
In `=`, `<>`, `<`, `<=`, `>` and `>=` of two strings, as a condition and as a
value, the compiler SHALL read each operand that is a string read without a
call in its own memory, whatever the other operand is. An operand with a call
or an operator is evaluated into the work area as before. The result SHALL be
that of the general path.

#### Scenario: Every pair of operands
- **WHEN** a program compares, with every operator, a literal, a variable, `a$(i)`, `v\s$`, `v(i)\s$`, `*p\s$`, `ll()\s$` and `UCase$(a$)` with each other, with equal strings, a prefix of the other, empty strings and characters from `$80`
- **THEN** each result is that of the general path, in `If`, `While`, `Until` and as a value

### Requirement: A comparison keeps the order of its operands
A left operand SHALL be copied as before when the right one calls a Function
of the program, a library function that takes a variable by its address or a
whole array or List, or AmigaOS. An index and the current element of a List
SHALL be evaluated in their place in the source.

#### Scenario: A Function that changes the left operand
- **WHEN** a program has `If a$=f${}` and `f$` assigns a longer string to `a$`
- **THEN** the comparison uses `a$` as it was before the call

#### Scenario: A library function that writes the left operand
- **WHEN** a program has `If p$=FileRequest$("",p$,f$)`
- **THEN** the compiled code is the same as before this change

#### Scenario: A library function that writes an array
- **WHEN** a program has a comparison of `a$(i)` with `Str$()` of a library function that takes the whole array `a$()`
- **THEN** the compiled code is the same as before this change

#### Scenario: An AmigaOS call that writes the left operand
- **WHEN** a program has a comparison of `a$` with `Str$()` of an AmigaOS call that writes into the characters of `a$`
- **THEN** the comparison uses `a$` as it was before the call

#### Scenario: A List whose current element changes
- **WHEN** a program has `If ll()\s$=Str$(NextItem(ll()))` and `If Str$(NextItem(ll()))=ll()\s$`
- **THEN** the first compares the element before `NextItem`, the second the one behind it

### Requirement: A Case reads a string without a call in its own memory
A `Case` of a string Select whose expression is a single string read as above
SHALL be compared directly with the Select's string; another expression is
evaluated into the work area as before. The Select's string is copied once.

#### Scenario: Cases of a string Select
- **WHEN** a Select of `a$` has the Cases `"x"`, `b$`, `c$(i)`, `v\s$` and `f${}`, and a body assigns to `a$`
- **THEN** the same body runs as before this change, and only `f${}` is copied into the work area
