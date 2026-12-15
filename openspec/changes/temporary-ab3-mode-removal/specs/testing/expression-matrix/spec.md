# Spec Delta

## MODIFIED Requirements

### Requirement: Every cell is measured with the originals and the port
Every cell SHALL be measured with the CD's blitz2 2.10, blitz2 1.95 built from `blitz2.s`, and the port with the CD's libraries and with the C libraries, before its expected value is set. AmiBlitz3 v3.14.0's values recorded so far SHALL stay in the measured table as a reference column; a new cell SHALL NOT need an AmiBlitz3 value. A cell that does not compile with an original SHALL be recorded as such and left out of the test sources.

#### Scenario: The originals disagree
- **WHEN** 2.10 and 1.95 do not give the same value for a cell
- **THEN** the cell is reported with their values and gets no expected value until the user decides

#### Scenario: A new cell
- **WHEN** a cell is added to the matrix
- **THEN** it is measured with 2.10, 1.95 and the port, and its AmiBlitz3 value in the measured table stays empty

## REMOVED Requirements

### Requirement: AmiBlitz3 checks the agreement cells
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): the tests of `tests/ab3/model/exprmatrix` and the preset `oracle` go with AB3 mode.
**Migration**: None; the agreement and fixed cells stay tests of the port in `tests/corpus` and `tests/bug-orig`. AmiBlitz3's recorded values stay in the measured table as a reference.
