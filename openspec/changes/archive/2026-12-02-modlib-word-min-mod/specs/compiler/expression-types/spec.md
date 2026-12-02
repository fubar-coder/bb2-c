# Spec Delta

## MODIFIED Requirements

### Requirement: Mod takes the sign of the divisor
`Mod` SHALL give `a-b*floor(a/b)`: the remainder has the divisor's sign, computed exactly with the fractions of its operands, also for two constants. In AB3 mode a `Mod` of two whole operands calls AmiBlitz3's modlib when AmiBlitz3's modlib is linked, and SHALL then keep its value (as `^` keeps AmiBlitz3's library 44, #1189; D-030). A Word `Mod` of -32768 by -1 SHALL give 0 (the one overflow of `DIVS.W`; an intended deviation from the original, which gives -2: kind F, #1237). A divisor 0 at run time SHALL give the value or the trap of requirement "A division or Mod by a run-time 0 gives the originals' values".

#### Scenario: Signs
- **WHEN** a program evaluates `r1.l=-7 Mod 3`, `r2.l=7 Mod -3`, `r3.l=-7 Mod -3` and `r4.l=q Mod 2` with `q=-7`
- **THEN** r1 is 2, r2 is -2, r3 is -1 (before: -4, #1197) and r4 is 1

#### Scenario: Fractions
- **WHEN** a program evaluates `x.q=q Mod 2` with `q=7.5`, `y.q=q Mod p` with `p=0.5` and `z.q=b Mod 1.5` with `b.b=4`
- **THEN** x is 1.5, y is 0 and z is 1

#### Scenario: Two constants
- **WHEN** a program evaluates `x.q=5.25 Mod 2`, `y.w=5.25 Mod 2`, `z.q=-5.25 Mod 2` and `r.l=-5.25 Mod -2`
- **THEN** x is 1.25, y is 1, z is 0.75 and r is -2 (before: -4)

#### Scenario: Divisor 0
- **WHEN** a program evaluates `r.l=l Mod z` with `l.l=-7`, `z.l=0`, and `x.w=w Mod z` with `w.w=7`, `z.w=0`
- **THEN** r is -7, the dividend, as before, and the second raises the division trap

#### Scenario: Word dividend -32768, divisor -1
- **WHEN** a program evaluates `rw.w=w1 Mod w2` with `w1.w=-32768`, `w2.w=-1`
- **THEN** rw is 0 (the original: -2, the port before this change: -1)

#### Scenario: Divisor -1 with another dividend
- **WHEN** a program evaluates `rw.w=w1 Mod w2` with `w1.w=7`, `w2.w=-1`
- **THEN** rw is 0, as before

#### Scenario: Dividend -32768 with another divisor
- **WHEN** a program evaluates `rw.w=w1 Mod w2` with `w1.w=-32768`, `w2.w=2`
- **THEN** rw is 0, as before

#### Scenario: Constants give the value of the variables
- **WHEN** a program evaluates `x.l=-32768 Mod -1` and `y.l=-2147483648 Mod -1`, and the same operands as variables
- **THEN** the constant forms give the values of the variable forms: 0 and 0
