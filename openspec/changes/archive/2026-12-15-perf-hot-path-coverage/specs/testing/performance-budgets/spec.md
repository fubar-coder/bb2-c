## ADDED Requirements

### Requirement: The hot path of the libraries has loops
The benchmark SHALL have a loop for each library command on the hot path of D-032 (called per frame, per character or per element, or such a loop itself), as listed in `tests/README.md`, "The benchmark". Loading and unpacking loops, compiler code without a library and commands whose time the operating system dominates are not on this list.

#### Scenario: A per-frame command gets a loop
- **WHEN** animlib's `NextFrame` is measured on the CD's `INTRO.ANIM`
- **THEN** `budgets.txt` has the line `banim.nextframe` with a budget, the value in cycles per frame

#### Scenario: An unpacker
- **WHEN** a command only unpacks a file once per load (`PPDecrunch`, `DecodeILBM`)
- **THEN** the hot-path list does not require a loop for it

### Requirement: A hot-path loop has the original's target
A hot-path loop SHALL carry the original's value as its target, measured with the CD's libraries (`perf-original`) or, for an RWE userlib, with the library's reference binary (the program's own pass, tag `orig`). A loop without a target SHALL name the reason in a comment of `tests/perf/budgets.txt`. The gap to the target SHALL NOT fail the benchmark; only the budget does.

#### Scenario: A command without a target
- **WHEN** the original library of a measured command cannot run on the A500 of the benchmark (rimapshapeslib's init calls `AllocVec`, #1141)
- **THEN** its lines carry `-` as the target and a comment of `budgets.txt` names the reason

#### Scenario: A new loop behind the original
- **WHEN** a new loop measures 10 % or more above its target
- **THEN** its budget is still set from the measurement, the test passes, and the command is reported with port, target and ratio for a decision of its own
