## MODIFIED Requirements

### Requirement: The first of two errors is reported
When an expression contains two errors, the compiler SHALL report the one the previous commit's compiler reports, with its message and line. Exception: a "Division by Zero" of two constants SHALL be reported at the end of the expression, after an error read before that end, unless its divisor is whole constants with operators that cannot cut and every intermediate value within -128..127. A divisor the fold computes as 0, also one that is 0 exactly but not in FFP, SHALL be "Division by Zero"; only the moment varies.

#### Scenario: Illegal operator before an unknown function
- **WHEN** a source has `a$*2+nofunc{}`
- **THEN** the message is the one the previous compiler gives for it

#### Scenario: A constant divisor 0 before an unknown function
- **WHEN** a source has `a.l=1/(2-2)+nofunc{}`
- **THEN** the compile stops with "Division by Zero" at that line, as before

#### Scenario: A divisor that is 0 only under a whole division
- **WHEN** a source has `a.l=1/(1/2)+nofunc{}`, whose divisor `1/2` is 0 only because the whole expression is whole
- **THEN** the compile stops with the error of the unknown function at that line

#### Scenario: A divisor of whole constants beyond the early range
- **WHEN** a source has `a.l=1/(100+28-128)+nofunc{}`, whose divisor is 0 in every type but has an intermediate value beyond 127
- **THEN** the compile stops with the error of the unknown function at that line

#### Scenario: A point divisor that is 0 in Float
- **WHEN** a source has `x.f=1/(0.1*3-0.3)`
- **THEN** the compile stops with "Division by Zero" at that line, as before

#### Scenario: A point divisor that is 0 exactly but not in FFP
- **WHEN** a source has `x.f=1/(0.1*3*10-3)`, which the originals compile (0.1*3*10 is 3.0000002 in FFP)
- **THEN** the compile stops with "Division by Zero" at that line
