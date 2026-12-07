## RENAMED Requirements

- FROM: `### Requirement: A constant expression gives the value of its variable form`
- TO: `### Requirement: A constant expression is computed like its variable form`

## MODIFIED Requirements

### Requirement: A constant expression is computed like its variable form
Folding SHALL type a constant expression by the same rules as its variable form (the same expression with each constant replaced by a variable of the constant's type: a whole constant its smallest type, a constant with a point by the requirement "A constant with a point is read by its operands"), independent of whether a constant is the left or the right operand, and SHALL compute and round it in the same way. A fold that computes with the exact written values (requirement "A Float-class constant expression is computed with the written decimal values") MAY differ from the variable form in the last bit of the destination type.

#### Scenario: Division (#1225)
- **WHEN** a program evaluates `x.l=1-1.25/3` and `y.l=1-q/3` with `q=1.25`
- **THEN** x and y are both 0

#### Scenario: Mod over a division (#1229)
- **WHEN** a program evaluates `x.l=(7/-3) Mod 3` and `y.l=100 Mod (7/3)`
- **THEN** x is 1 and y is 0, as with variables

#### Scenario: Shifts (#1233, the constant shift beside a Quick)
- **WHEN** a program executes `NPrint (-8 ASR 40)+qh` and `NPrint (bn ASR b40)+qh` with `qh=0.5`, `bn.b=-8`, `b40.b=40`
- **THEN** both print -.5

### Requirement: Only the Float reading of a constant takes its FFP value
A constant with a point SHALL be read from its digits in every reading but the Float one: as a Quick, as a 48.16 constant, in the test whether it is whole (the Byte sizing of a constant) and by `Data.q` and `Data.b` (#1250). Read as a Float it SHALL be its FFP value, as before, except inside a constant expression of Float class, where it is its exact written decimal value (requirement "A Float-class constant expression is computed with the written decimal values").

#### Scenario: A Float keeps its FFP value
- **WHEN** a program evaluates `f.f=30000.3 : x.q=f`
- **THEN** f is the FFP value of 30000.3 and x is $75304D00: the Float is read as a Float, the conversion is that of a Float

#### Scenario: Exact by its digits
- **WHEN** a program evaluates `r.l=w AND 0.0000152587890625` with `w.w=5` and `r2.l=l/0.0000152587890625` with `l.l=3`
- **THEN** the constant (1/65536, 16 fraction digits) is exact in 16.16, a Quick also beside a whole operand: r is 0 (its whole part 0) and r2 is 196608, computed in 48.16 (before: a Float, which `AND` refused; the original refuses the literal, #1239)

#### Scenario: Inside a Float-class constant expression
- **WHEN** a program evaluates `q.q=30000.3+0`
- **THEN** q is $75304CCC (300003/10 cut), not the FFP value of 30000.3 cut ($75304D00)

## ADDED Requirements

### Requirement: A Float-class constant expression is computed with the written decimal values
A constant expression of Float class SHALL take each constant with a point at its exact written decimal value, be computed exactly, and be converted once at its destination: to a Float the nearest Float, to a Quick cut towards zero to 1/65536, to a whole number cut towards zero. Its value can differ from its variable form in the last bit, and a comparison of such constants can decide differently from its variable form (an intended deviation from the originals).

#### Scenario: A Float-class constant under a Quick destination
- **WHEN** a program evaluates `q1.q=0.1*3`, `q2.q=0.7*10`, `q3.q=1-32767.9999`, `q4.q=30000.3+0` and `q5.q=100.3*2`
- **THEN** q1 is $00004CCC, q2 is $00070000, q3 is $80010007, q4 is $75304CCC and q5 is $00C89999: the exact decimal value cut towards zero (the originals: $4CCB, $6FFFE, $80010000, $75304D00, $C8999A)

#### Scenario: A Float-class product inside a Quick division
- **WHEN** a program evaluates `z.q=352/(260*0.05)`
- **THEN** z is $001B13B1, 352/13 cut (the originals: $001B1562)

#### Scenario: Float operations of constants
- **WHEN** a program evaluates `f.f=0.1*3*10` and `g.f=a*b*c` with `a.f=0.1`, `b.b=3`, `c.b=10`
- **THEN** f is 3.0 ($C0000042), and g is the variable form's value ($C0000142 on the Kickstart ROM's mathffp, the originals' value of both)

#### Scenario: A lone constant and the same constant in a fold
- **WHEN** a program evaluates `f.f=1.3` and `g.f=1.3+0`
- **THEN** f keeps the FFP value of the literal ($A6666741) and g is the nearest Float of 1.3 ($A6666641)

#### Scenario: A comparison of Float-class constants
- **WHEN** a program executes `If 0.1*3=0.3 Then NPrint "a"` and `If x*3=0.3 Then NPrint "b"` with `x.f=0.1`
- **THEN** it prints a; whether it prints b is the comparison of the two Float values at run time

### Requirement: A constant with a point is never cut to a whole number before its operation
A constant with a point or an exponent SHALL keep its fraction in its operation, folded or not; only the destination's conversion SHALL cut the result.

#### Scenario: Never cut to a whole number before its operation
- **WHEN** a program evaluates `r.l=-1.3*l`, `w.w=-1.3*l` and `x.q=-1.3*l` with `l.l=10`, and `r2.l=-1.3*10`
- **THEN** r, w and r2 are -13 and x is $FFF30000, not -10 and $FFF60000 (the constant read as -1)

### Requirement: A constant beyond the exact arithmetic is still folded
A constant expression of Float class whose exact value the compiler cannot hold in 64-bit numerators and denominators SHALL still be folded to one constant: computed in Float one operation after the other in the order of its classes by the mathffp.library the compiler runs with, the value of its variable form.

#### Scenario: Products of small point constants
- **WHEN** a program evaluates `f.f=1E-6*1E-6*1E-6*1E-6` and `f2.f=a*a*a*a` with `a.f=1E-6`
- **THEN** f equals f2 when compiled on an Amiga or in the emulator, and the code of the first assignment is one move of a constant

#### Scenario: Within the exact arithmetic
- **WHEN** a program evaluates `f.f=0.1*0.1*0.1`
- **THEN** f is the nearest Float of 0.001 ($83126F37), written as one constant

