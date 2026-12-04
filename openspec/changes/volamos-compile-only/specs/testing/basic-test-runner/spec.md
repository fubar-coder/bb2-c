# Spec Delta

## ADDED Requirements

### Requirement: Cells compiled on the host are not grouped into sessions
A cell whose compile runs on the host (`testing/host-compile`) SHALL NOT
be grouped into an emulator session; a cell that falls back to the
emulator SHALL be grouped by its session settings like any other cell.

#### Scenario: A compile-only cell on the host
- **WHEN** a compile-only case has one cell on the side port and volamos is usable
- **THEN** the case test starts no emulator session

#### Scenario: A host cell that falls back
- **WHEN** the host compile of such a cell ends with exit status 98
- **THEN** the cell runs in an emulator session keyed by its session settings as before
