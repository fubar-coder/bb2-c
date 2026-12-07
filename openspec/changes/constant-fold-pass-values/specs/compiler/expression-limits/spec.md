## MODIFIED Requirements

### Requirement: The limits of an expression stay those of the original
The compiler SHALL report "Expression too Complex" when an expression has more than 32 pending elements or an operator's right operand would need a register beyond d7, and "Precedence Stack Overflow" when it has more than 64 pending operators, at the same line as the previous commit's compiler. Exception: a numeric expression tree deeper than 64 levels (the operand counted, each `NOT`, each run of minus signs and each right operand one more) SHALL be "Expression too Complex", although the original compiles it (a declared deviation).

#### Scenario: Too many pending operators
- **WHEN** a source has an expression with 65 nested brackets
- **THEN** the compile stops with "Precedence Stack Overflow" at that line

#### Scenario: Operand beyond d7
- **WHEN** a source has an expression whose operator would take its right operand from a register beyond d7
- **THEN** the compile stops with "Expression too Complex" at that line

#### Scenario: A numeric tree deeper than 64 levels
- **WHEN** a source has 32 times `NOT -` around a variable (`tests/blitz2/expr-limits.test/nesting65.bas`, 65 levels), which the original compiles
- **THEN** the compile stops with "Expression too Complex" at that line (a declared deviation, kind B)

#### Scenario: A numeric tree of 64 levels
- **WHEN** a source has an expression of 64 levels (`tests/blitz2/expr-limits.test/minus64.bas`)
- **THEN** the compile succeeds
