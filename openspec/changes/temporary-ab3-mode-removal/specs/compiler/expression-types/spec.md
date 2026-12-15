# Spec Delta

## MODIFIED Requirements

### Requirement: Mod takes the sign of the divisor
`Mod` SHALL give `a-b*floor(a/b)`: the remainder has the divisor's sign, computed exactly with the fractions of its operands, also for two constants. A Word `Mod` of -32768 by -1 SHALL give 0 (the one overflow of `DIVS.W`; an intended deviation from the original, which gives -2: kind F, #1237). A divisor 0 at run time SHALL give the value or the trap of requirement "A division or Mod by a run-time 0 gives the originals' values".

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

## ADDED Requirements

### Requirement: An operation's type and format do not depend on the order of its operands
The compiler SHALL give each operation its type and its format (whole number, 48.16, Float) from its operator and its operands' types, never from the order of its operands, the place of a subexpression in a chain or the destination. The values in both orders SHALL agree unless a Long or 48.16 intermediate wraps.

#### Scenario: Base plus scaled Quick
- **WHEN** a program evaluates `adr.l=base+q*4` and `adr2.l=q*4+base` with `base.l=2097152`, `q=1.5`
- **THEN** adr and adr2 are both 2097158

#### Scenario: Chain of Words and a Quick under a Word destination
- **WHEN** a program evaluates `x.w=w+v+q*2` and `y.w=q*2+w+v` with `q=1.5`, `w=3`, `v=4`
- **THEN** x and y are both 10

#### Scenario: Comparison of a chain
- **WHEN** a program evaluates `If l+q*2>12` and `If q*2+l>12` with `l=10`, `q=1.5`
- **THEN** both conditions are true

#### Scenario: Chain of a Long and Quicks
- **WHEN** a program evaluates `r.l=l+q+p` and `r.l=q+p+l` with `l=10`, `q=1.5`, `p=2.75`
- **THEN** both give 14

#### Scenario: Bit operator, shift and Not of a mixed chain
- **WHEN** a program evaluates `r.l=(l+q+p) AND 255` and `r.l=(q+p+l) AND 255`, `r.l=(l+q+p) LSL 1` and `r.l=(q+p+l) LSL 1`, `r.l=Not (l+q+p)` and `r.l=Not (q+p+l)` with `l=10`, `q=1.5`, `p=1.5`
- **THEN** they give 13 and 13, 26 and 26, -14 and -14

#### Scenario: A Float in the chain
- **WHEN** a program evaluates `r.l=l+q+f` and `r.l=f+q+l` with `l=10`, `q=1.5`, `f.f=0.5`
- **THEN** both give 12

#### Scenario: Overflow of a Word sum in both orders
- **WHEN** a program executes `NPrint w+v+q` and `NPrint q+w+v` with `w=20000`, `v=20000`, `q=0.5`
- **THEN** both print 40000.5 (before: -25535.5)

#### Scenario: The limit: an intermediate leaves its format
- **WHEN** a program evaluates `x.q=q*q2*r` and `x.q=r*q*q2` with `q=300`, `q2=300`, `r=0.25`
- **THEN** both give 22500 (before: 6116 and 22500); only a 48.16 intermediate beyond 48 bits wraps

### Requirement: The mixed rule does not depend on the library set
The port SHALL compile `r.l=l*q`, `r.l=q*p` and `r.l=l/q` with the same results with its own libraries and with the CD's libraries: the routines of these operations come with the compiler (its internal library), not from the library set.

#### Scenario: Any library set
- **WHEN** the port compiles `r.l=l*q`, `r.l=q*p` or `r.l=l/q` with its own libraries or with the CD's libraries
- **THEN** the program compiles and gives the same results

## REMOVED Requirements

### Requirement: The type and format of an operation do not depend on the order of its operands
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): its AB3 scenario goes, and a MODIFIED block may not drop a scenario.
**Migration**: Replaced by the added requirement "An operation's type and format do not depend on the order of its operands" with the same text without AB3 mode.

### Requirement: Comparisons follow the same rule in both compiler modes
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15); D-058 lifts every special rule of AB3 mode.
**Migration**: None; blitz2's rule is unchanged.

### Requirement: The rule is the same in both compiler modes
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15); D-058 lifts every special rule of AB3 mode.
**Migration**: Its scenario "Any library set" without AB3 mode is the added requirement "The mixed rule does not depend on the library set".

### Requirement: AB3 mode keeps AmiBlitz3's power
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15); D-058 lifts every special rule of AB3 mode.
**Migration**: None; blitz2's rule is unchanged.

### Requirement: Both compiler modes follow the rework's rules
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15); D-058 lifts every special rule of AB3 mode.
**Migration**: None; blitz2's rule is unchanged.
