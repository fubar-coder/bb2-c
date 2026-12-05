# Spec Delta

## REMOVED Requirements

### Requirement: Compiling from the editor and with the original compiler
**Reason**: Its scenario C5 (TED-C with the original compiler) no longer exists: TED-C runs only with its linked compiler, and the pairing C5 is removed without replacement (decisions repository, `rounds/first-release/decisions.md`, entry "2026-12-06 Architecture: plan first; the ted_ab cross tests go").
**Migration**: The requirement "Compiling from the editor" below keeps the Cc case and the include case with both compilers.

## ADDED Requirements

### Requirement: Compiling from the editor
A source that holds literal characters in strings and comments only SHALL
compile from TED-C (combination Cc) to the string bytes the characters
show; also when the literal characters are in an `Include`d file, where
blitz2-c and the original compiler SHALL give the same bytes.

#### Scenario: Cc
- **WHEN** TED-C holds a program with `ß` in a string and compiles it with its linked compiler (Cc)
- **THEN** the string in the executable holds the byte $DF

#### Scenario: Include with a literal character
- **WHEN** an included tokenised file holds a string with `$90 DF`
- **THEN** the including program compiles the string with the byte $DF, with blitz2-c and with the original compiler
