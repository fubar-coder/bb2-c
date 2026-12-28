# testing/performance-budgets Specification

## Purpose
Defines the library benchmark on the cycle-exact A500 in warp mode: cycles per command, tolerances for varying loops, one budget per command in tests/perf/budgets.txt with the original's value as the target, and its own ctest preset.

## Requirements

### Requirement: The benchmark measures cycles per command
A benchmark test SHALL run one loop per command in the emulated A500 (68000, Kickstart 1.3, ECS) with cycle-exact CPU, memory and blitter, runtime error checking off and the emulator in warp mode (no wait for the host clock). It SHALL run one emulator session per bench program, the sessions side by side, measure with a 32-bit CIA-B counter of 10-cycle units, subtract the empty loop, and report cycles per call. The values SHALL NOT depend on the host's load or on how many sessions run.

#### Scenario: A run
- **WHEN** the benchmark runs
- **THEN** it reports one value per command in cycles per call, the same whether one session or seven run at a time

#### Scenario: Repeated runs
- **WHEN** the benchmark runs a second time
- **THEN** a command the CPU does alone differs by at most 3 cycles per call, and a loop that waits for the blitter or follows the frame stays within its own tolerance

#### Scenario: A long loop
- **WHEN** a loop of 1000 calls of a command that costs about 206000 cycles runs
- **THEN** timer A of CIA-B counts the E clock over its full range and timer B its underflows, the value (about 20.6 million units of 10 cycles) is within their 32 bits, and the cycles per call are reported without a wrap

### Requirement: Varying loops carry a tolerance
A loop that waits for the blitter or depends on the frame (Cls, Circle, BBlit, PlayModule per frame), and a few small loops that move by 2 to 3 cycles, SHALL carry their own tolerance in the budget file, written `B~T`: `B` the highest value of at least five runs, `T` twice their spread; `B + T` is the limit.

#### Scenario: A varying loop
- **WHEN** a command's runs differ by more than the plain margin
- **THEN** its budget is `B~T`, and a failure names both values

### Requirement: Each command has a budget
A budget file SHALL state per measured command the highest allowed cycles per call (the larger value of two runs plus 1 %, rounded up, plus 3 cycles, or `B~T`) and the original's value as the target, shown with its factor and never judged. A command over its budget, a measured command without a budget and a budget without a measurement SHALL fail the test, naming the command and the values. A budget SHALL be tightened when a step makes the command faster.

#### Scenario: Over budget
- **WHEN** a library change makes `Peek.b` cost 217 cycles against a budget of 130
- **THEN** the test fails with the command, 217 and 130

#### Scenario: Within budget
- **WHEN** every command is within its budget
- **THEN** the test passes

### Requirement: The benchmark is its own preset
The benchmark SHALL carry the ctest label `perf` and SHALL run through `ctest --preset perf`. It SHALL NOT be part of `ctest --preset all`, `host` or `emulator`. It SHALL skip with return value 77 if Amiberry or the data are missing, as the other emulator tests do.

#### Scenario: The acceptance run
- **WHEN** `ctest --preset all` runs
- **THEN** the benchmark does not run

#### Scenario: Without the emulator
- **WHEN** `ctest --preset perf` runs without Amiberry
- **THEN** the test is skipped, not failed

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
