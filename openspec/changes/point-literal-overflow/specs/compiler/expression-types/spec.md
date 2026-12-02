# Spec Delta

## ADDED Requirements

### Requirement: A number with a point or an exponent is read up to the range of a Float
A number written with a point or an exponent SHALL compile to its written value rounded to the nearest Float, whatever the number of its digits before and after the point; "Numeric Over Flow" SHALL be reported only when that value is above the largest Float, and a value below the smallest Float SHALL be 0. A literal the original reads exactly SHALL keep its value bit for bit. An intended deviation from the original, which refuses a whole part or a fraction of 8388608 or more (kind F, #1239).

#### Scenario: A whole part of 2^23 and more
- **WHEN** a program evaluates `rf.f=8388608.0`, `rg.f=2147483647.0`, `rh.f=-2147483648.0` and `ri.f=9000000e1`
- **THEN** rf is 8388608, rg is 2^31 (`$80000060`), rh is -2^31 and ri is 90000000 (the original: "Numeric Over Flow" for each)

#### Scenario: A fraction of 8388608 and more
- **WHEN** a program evaluates `rf.f=3.14159265`, `rg.f=3.1415926535`, `rh.f=.123456789` and `ri.f=2.147483647e9`
- **THEN** rf and rg are `$C90FDB42`, rh is 0.123456789 rounded to the nearest Float and ri is 2^31 (the original: "Numeric Over Flow" for each)

#### Scenario: A whole part from 2^32
- **WHEN** a program evaluates `rf.f=4294967296.0` and `rg.f=5000000000.0`
- **THEN** rf is 2^32 (`$80000061`; before and in the original: 0, the whole part wrapped) and rg is 5000000000 (`$9502F961`; the original: "Numeric Over Flow")

#### Scenario: The largest Float and beyond
- **WHEN** a program contains `rf.f=9223371487098961920.0`, and another one `rg.f=10000000000000000000.0`
- **THEN** rf is the largest Float (`$FFFFFF7F`), and compiling the other gives "Numeric Over Flow" at its line

#### Scenario: A value between two Floats
- **WHEN** a program evaluates `rf.f=16777217.0` and `rg.f=l` with `l.l=16777217`
- **THEN** rf equals rg: a whole part above 2^24 is rounded as the conversion of a Long

#### Scenario: A fraction of 10 and more digits
- **WHEN** a program evaluates `rf.f=0.0000000001`
- **THEN** rf is 1e-10 rounded to the nearest Float (before and in the original: about 7.09e-10, the divisor 10^10 wrapped)

#### Scenario: Literals the original reads are unchanged
- **WHEN** a program contains `1.5`, `0.1`, `8388607.0`, `.25`, `1e10`, `1.0e5` and `32767.9999`
- **THEN** each compiles to the same FFP value as before this change

#### Scenario: A number without a point or an exponent
- **WHEN** a program contains `r.l=99999999999`
- **THEN** compiling it gives "Numeric Over Flow" at its line, as before
