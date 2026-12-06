# Spec Delta

## MODIFIED Requirements

### Requirement: #__debug tells whether runtime debugging is on
In both modes the constant `#__debug` SHALL be predefined with the value −1 when the program is compiled with runtime error checking (the runtime debugger) and 0 otherwise; it SHALL be usable wherever a constant is (expressions, `CNIF`) without being defined by the source.

#### Scenario: Debug build
- **WHEN** a program with `NPrint #__debug` is compiled with runtime error checking on
- **THEN** it prints -1

#### Scenario: Release build
- **WHEN** the same program is compiled without runtime error checking (e.g. `blitz2-compiler -r`)
- **THEN** it prints 0

#### Scenario: Debug-only code
- **WHEN** a program has `CNIF #__debug : Stop : CEND` and is compiled without runtime error checking
- **THEN** it compiles (the `Stop` is skipped) and runs to its end

#### Scenario: A source's own definition
- **WHEN** a program defines `#__debug = 5` and then prints `#__debug`
- **THEN** it prints 5: the source's definition replaces the predefined one, as an ordinary constant AmiBlitz3 defines before the source

#### Scenario: A resident's definition
- **WHEN** a program is compiled with a resident that has its own `#__debug` (AmiBlitz3's `all.res`, `#__debug = 0`) and with runtime error checking on
- **THEN** `#__debug` is −1: the compile sets the resident's constant to its own value, as AmiBlitz3 overwrites the entry at the start of a compile
