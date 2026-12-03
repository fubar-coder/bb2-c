## MODIFIED Requirements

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
