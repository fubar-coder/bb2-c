# Spec Delta

## ADDED Requirements

### Requirement: A library function of another form is called
An intrinsic SHALL apply only where the loaded library function has the
form it was written for (one parameter of unknown type, the type word
pushed for the routine); otherwise the compiler SHALL call the library as
before.

#### Scenario: A library function of another form
- **WHEN** a program uses a function that has an intrinsic, and the loaded library function does not have the form the intrinsic was written for
- **THEN** the compiled code calls the library function as without the intrinsic, with the same values

### Requirement: The intrinsics change no result
Every requirement above SHALL hold in the same way with runtime error
checking on and off, wherever the loaded library function has the
intrinsic's form. A program that uses an intrinsic SHALL print and write
the same as with the library call; only the executable differs.

#### Scenario: Corpus
- **WHEN** the corpus programs are compiled and run
- **THEN** their outputs equal the recorded ones; the executables of programs that use an intrinsic differ from the `prev` build (named by `PREV_INTENDED`), all others are byte-identical

## REMOVED Requirements

### Requirement: A library of another form is called
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): its AB3 scenario goes, and a MODIFIED block may not drop a scenario.
**Migration**: Replaced by the added requirement "A library function of another form is called" with the same text without AB3 mode.

### Requirement: The intrinsics apply in both modes and change no result
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15); "both modes" named BB2 and AB3 mode.
**Migration**: The added requirement "The intrinsics change no result" holds the same text without AB3 mode.
