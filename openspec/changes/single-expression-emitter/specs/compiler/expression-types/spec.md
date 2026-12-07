## ADDED Requirements

### Requirement: A constant is converted to its consumer when the program is compiled
A constant, a negated constant or a folded constant expression whose value goes to a destination, a parameter or an operand of another type SHALL be written as the value of that type when the program is compiled; the compiled program SHALL NOT convert or negate it at run time. The value SHALL be the one the run-time conversion of the previous compiler gave: a constant read by its digits (a Quick or 48.16 reading) converted from its digits, a constant read as a Float converted from its FFP value.

#### Scenario: A literal under a Quick destination
- **WHEN** a program evaluates `q.q=0.9`, `q2.q=30000.3` and `q3.q=32767.9999`
- **THEN** q is $0000E666, q2 is $75304CCC and q3 is $7FFFFFF9, and the code of each assignment calls no library routine

#### Scenario: A literal under a Float destination
- **WHEN** a program evaluates `f.f=0.5` and `g.f=-2.5`
- **THEN** f and g are the FFP values of 0.5 and -2.5 and the code of each assignment calls no library routine

#### Scenario: A literal with a point under a Long destination
- **WHEN** a program evaluates `l.l=1.9` and `m.l=-1.9`
- **THEN** l is 1 and m is -1, as before, and the code of each assignment calls no library routine

#### Scenario: A literal as a Quick parameter
- **WHEN** a program evaluates `q.q=QLimit(0.9,0,1)`
- **THEN** q is $0000E666 and the code passes the constant without a conversion routine

### Requirement: A constant evaluation keeps its values and errors
A constant evaluation (a `#` constant, a `CNIF` or `CSIF` condition, a `Data` value, an array or field size, an operand of the inline assembler) SHALL give the value and the compile error, with its message and line, that the previous commit's compiler gives. It computes whole numbers only, as before; a Float operation in it is refused.

#### Scenario: A constant computed in Float
- **WHEN** a source has `#c=1.5*3`
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as before

#### Scenario: A library that cannot be used in a constant
- **WHEN** a constant expression needs a library routine that the previous commit's compiler refuses in a constant
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as before

#### Scenario: Division by zero of two constants
- **WHEN** a source has `x=1/(2-2)+nofunc{}`
- **THEN** the compile stops with the error the previous commit's compiler gives first, at that line

### Requirement: A library-dependent constant takes the port's rule
Where a constant's value depends on the library loaded (a `*` of `lmullib`, a `Mod` of `modlib`), the compiler SHALL fold it by the port's rule in C, the value of the port's libraries, also with another library set (the user's decisions of 2026-12-07).

#### Scenario: A constant product beyond 32 bits
- **WHEN** an operand of the inline assembler is `196608*30000`
- **THEN** its value is 1603272704, the product modulo 2^32, with the port's and with the CD's lmullib

