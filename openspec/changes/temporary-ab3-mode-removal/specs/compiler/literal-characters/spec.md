# Spec Delta

## MODIFIED Requirements

### Requirement: A literal character in a string compiles to its byte
Wherever the compiler reads the characters of a string literal, of a
`Data$` or `Dc.b` string and of a quoted character constant (`"ab"` as a
number), a literal character `$90 cc` SHALL give the one byte `cc`. The mapping of the codes 26 to 31 in strings
(`gs`) SHALL stay as it is: the code 27 gives the byte $F6.

#### Scenario: String literal
- **WHEN** a source has `a$="Gr` `ö` `$90 DF` `e"` (ö as the code 27) and prints the string
- **THEN** the compiled string holds the bytes `47 72 F6 DF 65`

#### Scenario: Quoted constant
- **WHEN** a source has the pair `$90 DF` between the quotes of a one-character constant in an assembler operand
- **THEN** the constant is $DF

#### Scenario: No change for other sources
- **WHEN** a source has no literal character
- **THEN** the executable is byte-identical to the one the `prev` build makes

## ADDED Requirements

### Requirement: A literal character outside a string ends the compile
A literal character outside a string and a comment SHALL end the compile
with an error at its line, and the compiler SHALL NOT call a library
function or write code for it. With the library of `libs/literal-library`
loaded (blitz2-c's `acidlibs`, or the userlib with the original compiler)
the error SHALL be "Syntax Error", as the entries have neither the
statement nor the function flag. It needs no new compiler code.

#### Scenario: Stray character as a statement
- **WHEN** a source has `$90 E9` where a statement is expected and the library is loaded
- **THEN** the compile stops with a syntax error and the editor shows that line

#### Scenario: Stray character in an expression
- **WHEN** a source has `a=` `$90 E9` and the library is loaded
- **THEN** the compile stops with a syntax error at that line

## REMOVED Requirements

### Requirement: A literal character outside a string is an error
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): its AB3 scenario goes, and a MODIFIED block may not drop a scenario.
**Migration**: Replaced by the added requirement "A literal character outside a string ends the compile" with the same text without AB3 mode.
