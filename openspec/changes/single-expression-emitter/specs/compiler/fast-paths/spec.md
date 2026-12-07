## ADDED Requirements

### Requirement: The forms of the expression emitter are measured
The benchmark SHALL have a loop with a budget for each expression form that the previous emitter wrote faster or that the single emitter writes faster (the list: `tests/README.md`, "The benchmark", program `bexpr`). A change of the compiler's code generation SHALL NOT make one of them slower than its budget.

#### Scenario: A form regresses
- **WHEN** a compiler change converts the literal of `q=0.9` at run time again
- **THEN** the loop of `q=0.9` exceeds its budget and the benchmark fails

#### Scenario: A form gets faster
- **WHEN** a slice of the emitter writes `f=-2.5` as one move
- **THEN** the commit names the cycles before and after and tightens the loop's budget

### Requirement: Whole division by a constant power of two
In blitz2 a whole `/` (a Byte, Word or Long division) whose divisor is a constant `2^k` (`k >= 1`, within the range of the type the division is computed in) SHALL be computed without a division and without a library call, as an arithmetic shift with the correction for a negative dividend, and a `/` of a value of the Word range by a constant of the Word range other than 0, 1 and -1 computed in a Long SHALL be computed by the processor's Word division inline; both with the value of the general path for every dividend: the quotient truncated towards zero. A division by a constant 0 SHALL be reported as before. In AB3 mode a whole division SHALL keep the library division, as a whole `Mod` by a constant power of two keeps modlib.

#### Scenario: Signs and types
- **WHEN** a program evaluates `r1.l=l/2` with `l.l=-3`, `r2.l=w/4` with `w.w=-7`, `r3.w=b/64` with `b.b=-128`, `r4.l=lm/65536` with `lm.l=-2147483647` and `r5.l=w/3`
- **THEN** r1 is -1, r2 is -1, r3 is -2, r4 is -32767 and r5 is -2, as with a variable divisor of the same value, and their code calls no library routine

#### Scenario: The benchmark
- **WHEN** the benchmark measures `c=ln/16`, `w=wn/16`, `c=wn/16` and `c=wn/10`
- **THEN** the commit of the fast path names their cycles before and after and tightens their budgets
