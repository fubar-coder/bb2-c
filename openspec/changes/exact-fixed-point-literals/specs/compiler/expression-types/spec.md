# Spec Delta

## MODIFIED Requirements

### Requirement: A whole constant takes its smallest type
A constant written without a point SHALL be a Byte from -128 to 127, a Word from -32768 to 32767, else a Long; `DEFTYPE` SHALL NOT change it. A `$` or `%` constant SHALL be whole. A minus before a constant SHALL be the unary minus, one step wider (`-8` a Word). A whole constant beyond the Long range SHALL be read as requirements "A whole constant beyond the Long range beside a Quick is a 48.16 constant" and "A whole literal that does not fit a Long is refused" say.

#### Scenario: Constants in a sum
- **WHEN** a program executes `NPrint 100+100` and `NPrint 20000+20000`
- **THEN** it prints 200 and 40000

#### Scenario: A negated constant
- **WHEN** a program executes `NPrint -8 LSR 1`
- **THEN** it prints 2147483644, as the original (`-8` a Word, shifted as a Long; before: 32764)

#### Scenario: DEFTYPE has no influence
- **WHEN** a program with `DEFTYPE .f` evaluates `x.l=7/2`
- **THEN** x is 3

### Requirement: A constant with a point is read by its operands
A constant with a point or an exponent SHALL never be whole. It SHALL be a Quick when its value is exact in 16.16 or when a Quick is the other operand of the same operator, also with a unary minus before the constant; else the Float of the written value. Read as a Quick, it SHALL be its written value read from its digits, the magnitude cut down to 1/65536, a minus before it an operator (the original cuts its FFP value: kind F, #1250).

#### Scenario: A point and no fraction
- **WHEN** a program executes `NPrint 3/2.0` and `NPrint 7/2.0+0.5`
- **THEN** it prints 1.5 and 4 (before: 1 and 3.5; the original: 1 and 3; #1231)

#### Scenario: Beside a Quick
- **WHEN** a program evaluates `If q=0.1` with `q=0.1` and `x.q=(0.1=0.1)`, `y.q=(1.3<1.3)`
- **THEN** the condition is true, x is -1 and y is 0 (#1230)

#### Scenario: Under a unary minus and beyond the exact value
- **WHEN** a program evaluates `x.q=q+(-0.1)` with `q=3`, `y.q=q2+30000.3` with `q2=1` and executes `NPrint q3*(-0.3)` with `q3=157`
- **THEN** x is $0002E667, y is $75314CCC (before and in the original: $75314D00, the FFP value cut) and it prints -47.0981, as the original

#### Scenario: Beside whole numbers
- **WHEN** a program evaluates `r.l=l*0.5` with `l.l=-3`, `r2.l=l2*0.1` with `l2.l=100` and executes `NPrint l3*0.001` with `l3.l=1000000`
- **THEN** r is -2 (0.5 is exact: a Quick; before: -1), r2 is 10 and it prints 1000 (0.1 and 0.001 are not exact: Floats)

#### Scenario: Beside a Quick variable
- **WHEN** a program evaluates `x.q=q+0.1` with `q=1`
- **THEN** x is $00011999

#### Scenario: The written value, not the FFP value
- **WHEN** a program evaluates `x.q=30000.3`, `y.q=13333.2`, `z.q=128.1`, `w.q=q+32767.9999` with `q=0`, and reads `Data.q 30000.3` into `d.q`
- **THEN** x and d are $75304CCC, y is $34153333, z is $00801999 and w is $7FFFFFF9 (before: $75304D00, $34153340, $0080199A, and a Float operand for w)

## ADDED Requirements

### Requirement: A constant with a point under a Quick destination saturates beyond the Quick range
A constant with a point whose value is beyond the Quick range and that is assigned to a Quick or passed as a `.q` parameter SHALL be the largest Quick of its sign: $7FFFFFFF, or $80000000 for a negated constant. A constant inside the range SHALL keep its value cut down to 1/65536. (`Data.q`: requirement "A Data.q value with a point is read in the Quick range".)

#### Scenario: Beyond the range
- **WHEN** a program evaluates `q1.q=40000.5`, `q2.q=32768.0` and `q3.q=-40000.5`
- **THEN** q1 and q2 are $7FFFFFFF and q3 is $80000000

#### Scenario: Just below the limit
- **WHEN** a program evaluates `q1.q=32767.9999` and `q2.q=32767.99998`
- **THEN** q1 is $7FFFFFF9 and q2 is $7FFFFFFE (before: $7FFFFFFF both, the FFP value 32768.0 clamped, #1070)

### Requirement: Only the Float reading of a constant takes its FFP value
A constant with a point SHALL be read from its digits in every reading but the Float one: as a Quick, as a 48.16 constant, in the test whether it is whole (the Byte sizing of a constant) and by `Data.q` and `Data.b` (#1250). Read as a Float it SHALL be its FFP value, as before.

#### Scenario: A Float keeps its FFP value
- **WHEN** a program evaluates `f.f=30000.3 : x.q=f`
- **THEN** f is the FFP value of 30000.3 and x is $75304D00: the Float is read as a Float, the conversion is that of a Float

#### Scenario: Exact by its digits
- **WHEN** a program evaluates `r.l=w AND 0.0000152587890625` with `w.w=5` and `r2.l=l/0.0000152587890625` with `l.l=3`
- **THEN** the constant (1/65536, 16 fraction digits) is exact in 16.16, a Quick also beside a whole operand: r is 0 (its whole part 0) and r2 is 196608, computed in 48.16 (before: a Float, which `AND` refused; the original refuses the literal, #1239)

### Requirement: A Data.q value with a point is read in the Quick range
A `Data.q` value with a point SHALL be valid from -32768 up to below 32768 by its written value and SHALL be its written value cut down to 1/65536, a minus before it negating it; a value outside that range SHALL be "Bad Data", as in the original (#1250).

#### Scenario: Inside the range
- **WHEN** a program reads `Data.q 30000.3,32767.9999,-32767.9999,-32768.0` into `d.q`
- **THEN** d is $75304CCC, $7FFFFFF9, $80000007 and $80000000 in turn

#### Scenario: Outside the range
- **WHEN** a program contains `Data.q 32768.0`, another one `Data.q -32768.00001`, another one `Data.q 40000.5`
- **THEN** compiling each gives "Bad Data" at its line, as in the original

### Requirement: A constant with a point beyond the Quick range beside a Quick is a 48.16 constant
A constant with a point of 32768 or more, or of -32768 or less after a minus, that is an operand beside a Quick-class operand of `+`, `-`, `*`, `/` or `Mod`, an operand of a comparison with one, or a `Case` of a 48.16 `Select` SHALL be a 48.16 constant of its written value, the magnitude cut down to 1/65536 (an extension of the port, #1250; before and in the original a Float operand). Under a bit operator (`AND`, `OR`, `EOR`, `NOT`) and a shift it SHALL stay a Float.

#### Scenario: A constant with a point beyond the Quick range beside a Quick
- **WHEN** a program evaluates `r.l=q*100000.5` with `q=2` and `x.q=(q2+100000.3)-100000` with `q2=0.5`
- **THEN** r is 200001 and x is $0000CCCC (before: Float operands)

#### Scenario: Not under a bit operator
- **WHEN** a program contains `r.l=q AND 40000.5` with `q.q=1.5`
- **THEN** compiling it gives "Illegal Operator for Type" at its line: the constant is a Float, which `AND` refuses, as before and in the original

### Requirement: A whole constant beyond the Long range beside a Quick is a 48.16 constant
A whole constant from 2147483648 up to 2^47-1 SHALL be a 48.16 constant of its written value where it is an operand beside a Quick-class operand of `+`, `-`, `*`, `/` or `Mod`, an operand of a comparison with one, or a `Case` of a 48.16 `Select` (an extension of the port, #1250).

#### Scenario: A whole constant beyond the Long range beside a Quick
- **WHEN** a program evaluates `r.l=q*5368709117` with `q=0.25`, `r2.l=q*2147483648` with `q=0.25`, and `If l*q2*65536=4294967296` with `l.l=65536`, `q2=1`
- **THEN** r is 1342177279, r2 is 536870912 (before: -536870912) and the condition is true (before and in the original: the constants wrap or are refused)

#### Scenario: A whole constant beyond the Long range as a Case of a 48.16 Select
- **WHEN** a program executes `Select lb*q+k` with `lb.l=2147483647`, `q=2.5`, `k.l=0` and the cases `Case 5368709117.5` and `Case 5368709117`
- **THEN** the first case is taken (before: the whole constant wraps to 1073741821)

### Requirement: A whole literal that does not fit a Long is refused
Where a whole constant is not a 48.16 constant, 2147483648 to 4294967295 SHALL be the Long of their bit pattern, as in the original, and a larger whole literal SHALL be refused with "Numeric Over Flow" at its line, in BB2 and AB3 mode (the original wraps the value when its reading carries: kind F, #1248). Beyond 2^47-1 a whole constant SHALL be refused everywhere.

#### Scenario: A whole constant beyond the Long range where a Long is wanted
- **WHEN** a program contains `r.l=5368709117`, another one `r.l=4294967296`, another one `Data.l 4294967301`, another one `#c=4294967297`
- **THEN** compiling each gives "Numeric Over Flow" at its line (before and in the original: refused, 0, 5 and 1)

#### Scenario: The bit patterns of a Long stay
- **WHEN** a program evaluates `r.l=4294967295` and `r2.l=-2147483648`
- **THEN** r is -1 and r2 is -2147483648, as in the original

#### Scenario: Beyond 48 bits
- **WHEN** a program contains `x.q=q+140737488355328`
- **THEN** compiling it gives "Numeric Over Flow" at its line
