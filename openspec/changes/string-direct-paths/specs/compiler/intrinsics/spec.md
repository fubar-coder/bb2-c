# Spec Delta

## ADDED Requirements

### Requirement: Len and Asc of a string field or element read the header
When the argument of `Len` or `Asc` is a string field, an array element or a
field of an element of a NewType array or of the current element of a List,
also through a pointer, the compiler SHALL read the length or the first
character from the string's memory, as for a plain string variable, and SHALL
NOT copy the string into the work area. An index may be any expression.

#### Scenario: The arguments
- **WHEN** a program evaluates `Len` and `Asc` of `v\s$`, `*p\s$`, `a$(i)`, `a$(f{})`, `v(i)\s$` and `ll()\s$`, each with a text, empty and never assigned
- **THEN** `Len` is the length and `Asc` the first character (0 and -1 for an empty string), as with the library

### Requirement: Len and Asc of an element keep its runtime checks
With runtime error checking, `Len` and `Asc` of an element SHALL check the
subscript or the current element as before.

#### Scenario: A subscript out of range
- **WHEN** a program with runtime error checking evaluates `Len(a$(i))` with `i` beyond the array
- **THEN** it stops with the same error as before

### Requirement: Len and Asc of an expression, a function result or a literal call the library
An expression (`Len(a$+b$)`), a function result (`Len(Left$(a$,2))`), a
literal, an argument in further brackets (`Len((a$(i)))`) and a path whose
name begins with `_` SHALL be compiled as before, and so SHALL every argument
in direct mode and in a constant expression.

#### Scenario: Expression argument
- **WHEN** a program has `c=Len(a$+b$)`
- **THEN** the string is built in the work area and the library is called, as before

#### Scenario: Function result
- **WHEN** a program has `c=Len(Left$(a$,2))`
- **THEN** the compiled code is the same as before this change

## REMOVED Requirements

### Requirement: Len and Asc do not use the intrinsic for other arguments
**Reason**: Fields and array elements use the intrinsic now.
**Migration**: The arguments that still call the library are in "Len and Asc of an expression, a function result or a literal call the library".
