# Spec Delta

## MODIFIED Requirements

### Requirement: The observation names a crash
The observation of a bug-orig test of the old form (`[session]`) SHALL
accept `crash` beside `done`, `timeout` and `halt`, and that of a TED
bug-orig test SHALL accept `CRASH` beside `OK`, `FAIL`, `TIMEOUT` and
`HALT`; a recorded observation and a live one that differ only in
`timeout` against `crash` SHALL differ.

#### Scenario: A TED original that crashes
- **WHEN** the recorded `ID.orig` of an open TED bug-orig test says `CRASH` and the TED-C run (Cc) crashes the same way
- **THEN** the verdict is REPRODUCED

#### Scenario: An old record
- **WHEN** an `ID.orig` still says `TIMEOUT` and the session now ends with a crash
- **THEN** the verdict is DIFFERS, naming both observations

## ADDED Requirements

### Requirement: TED bug-orig tests run TED-C with its linked compiler
A TED bug-orig test SHALL run TED-C only as the program with its linked
compiler and the build's libraries (Cc); no run SHALL pair TED-C with
the original compiler. The recorded original (R5) and its compare test
SHALL stay as they are.

#### Scenario: A fixed TED bug
- **WHEN** a TED bug-orig test with `; @fixed-orig #N` runs in the presets `all` and `originals`
- **THEN** `all` runs Cc and judges it by the script's expectations, `originals` runs only the compare test of R5 against `ID.orig`, and no run of TED-C under blitz2 2.10 is made
