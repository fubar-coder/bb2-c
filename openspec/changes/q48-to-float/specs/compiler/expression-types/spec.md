## ADDED Requirements

### Requirement: A 48.16 value converts to a Float as a Quick does
A 48.16 value converted to a Float (a Quick-class operand of a Float operation, a Float `Select` or `Case`, the Float form of an untyped parameter) SHALL take every one of its bits into the conversion; in the Quick range it SHALL give the bits of the conversion of a Quick variable of the same value, and 1/65536 SHALL NOT become 0. A fix of a bug of the port (#1289: bit 0 of the 16.16 value was dropped and the value rounded twice).

#### Scenario: A quotient below a Float sum
- **WHEN** a program evaluates `x.f=q1/b3+f0`, `y.f=q1/b3+q1/b3` and `z.f=qn/b3+f0` with `q1=1.0`, `qn=-2`, `b3.b=3`, `f0.f=0`
- **THEN** x is $AAAA003F, y is $AAAA0040 and z is $AAAB00C0, the Floats of the 48.16 quotients $5555 and -$AAAB (before: $AAA8003F, $AAA80040 and $AAAA00C0)

#### Scenario: The smallest fraction
- **WHEN** a program evaluates `x.f=qa*qb+f0` and `y.f=-(qa*qb)+f0` with `qa` holding 1/65536 (`Poke.l &qa,1`), `qb=1`, `f0.f=0`
- **THEN** x is $80000031 and y is $800000B1, not 0

#### Scenario: The same bits as a Quick variable
- **WHEN** a program evaluates `x.f=(q256+qe)+f0` and `t.q=q256+qe : y.f=t+f0` with `q256=256`, `qe` holding 1/65536, `f0.f=0`
- **THEN** x and y are both $80000049 (256.0: the fraction lies below the mantissa), and for every Quick value v a 48.16 subtree with the value v gives the bits of `f.f=v` with a Quick variable

### Requirement: A 48.16 value beyond the Quick range converts by the same rule
A 48.16 value outside the Quick range converted to a Float SHALL be its magnitude rounded to the 24-bit mantissa, up from the midpoint, except that a fraction none of whose bits lies inside the mantissa SHALL be dropped and the whole part rounded alone (the original's sum of the Float of the whole part and the Float of the fraction); the sign SHALL be applied after the rounding.

#### Scenario: Beyond the Quick range
- **WHEN** a program evaluates `x.f=ql*wm+f0` with `ql=30000.5`, `wm.l=5`, and `y.f=(lx+qh)+f0` and `z.f=(lx+q3h)+f0` with `lx.l=8388608`, `qh=0.5`, `q3h=0.75`, `f0.f=0`
- **THEN** x is $927CA052 (150002.5), y and z are $80000058 (8388608.0: the fraction lies below the mantissa), and a value with a whole part of more than 24 bits is its whole part rounded to the nearest Float, up from the midpoint

### Requirement: A Quick-class constant expression converts to a Float with the bits of its variable form
A constant expression of Quick class whose 48.16 value goes to a Float SHALL be converted when the program is compiled by the rule of the requirement "A 48.16 value converts to a Float as a Quick does", so that it gives the bits of the same expression with variables. A constant expression of Float class keeps its own rule (requirement "A Float-class constant expression is computed with the written decimal values").

#### Scenario: A folded quotient and its variable form
- **WHEN** a program evaluates `x.f=1.0/3+f0` and `y.f=q1/b3+f0` with `q1=1.0`, `b3.b=3`, `f0.f=0`
- **THEN** x and y are both $AAAA003F

#### Scenario: A folded value whose fraction lies below the mantissa
- **WHEN** a program evaluates a constant expression of Quick class with the 48.16 value 256 + 1/65536 below a Float operation, and the same expression with variables
- **THEN** both give $80000049 (before: the folded form $80000149, rounded up from the midpoint)
