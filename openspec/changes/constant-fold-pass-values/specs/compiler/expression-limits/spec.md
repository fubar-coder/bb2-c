## MODIFIED Requirements

### Requirement: The first of two errors is reported
When an expression contains two errors, the compiler SHALL report the one the previous commit's compiler reports, with its message and line. Exception: a "Division by Zero" of two constants whose divisor is 0 only in the type the whole expression gives it SHALL be reported at the end of the expression, after an error read before that end.

#### Scenario: Illegal operator before an unknown function
- **WHEN** a source has `a$*2+nofunc{}`
- **THEN** the message is the one the previous compiler gives for it

#### Scenario: A constant divisor 0 before an unknown function
- **WHEN** a source has `a.l=1/(2-2)+nofunc{}`
- **THEN** the compile stops with "Division by Zero" at that line, as before

#### Scenario: A divisor that is 0 only in the type of the whole expression
- **WHEN** a source has `a.l=1/(1/2)+nofunc{}`, whose divisor `1/2` is a whole division only because of the types of the whole expression
- **THEN** the compile stops with the error of the unknown function at that line

#### Scenario: A point divisor that is 0 in Float
- **WHEN** a source has `x.f=1/(0.1*3-0.3)`
- **THEN** the compile stops with "Division by Zero" at that line, as before
