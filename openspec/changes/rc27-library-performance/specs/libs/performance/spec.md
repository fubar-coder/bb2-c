## MODIFIED Requirements

### Requirement: C first, assembler where C stays behind
A hot routine SHALL first be written in C and measured. It MAY be an assembler block in its C file only where C stays more than about 1 to 2 % behind the original's cycles per call, with the original's algorithm from the CD's library or a faster one shown by measurement. A block SHALL keep the registers its entry requires under `libs/register-contract`, SHALL keep the decided fixes at its entry, and SHALL be covered by a library test case that the original and the C build both pass.

#### Scenario: The order of the work
- **WHEN** the change is carried out
- **THEN** it goes: the loop of long and quick division (ldivlib, modlib); the string copy loops of strings1lib and strings2lib (C, no block needed); the small entries (Peek/Poke, Joy*, Mouse*, RawStatus, DoColl/SColl/PColl, ShapeWidth/ShapeHeight/Handle, Colour/Locate, QLimit/Rnd, Plot/Point, Int/Sgn/Abs, the event getters of windowslib); the blit core and sortlib; then the remaining slow commands (text, graphics primitives, collisions, display and palettes, Frac, the players, Polyf)

#### Scenario: A small entry
- **WHEN** `Peek.b` is an assembler routine
- **THEN** it costs within the measured budget of the original (60 cycles instead of 146) and returns the same value

#### Scenario: Division
- **WHEN** a program divides two longs
- **THEN** the quotient is as before and the call costs no more than the budget of the benchmark (original 2661 cycles, port before the change 5674)

#### Scenario: A C version reaches the original
- **WHEN** the C copy loop of `copstring` measures within 1 to 2 % of the original's assembler
- **THEN** no assembler block is added

#### Scenario: A faster algorithm than the original's
- **WHEN** FNSPrint's row loop is an assembler block that sorts the plane pointers into set and clear lists once per text line
- **THEN** it is measured faster than the block with the original's algorithm, draws the same as before, and a library test covers a colour change inside a line

### Requirement: The speed profile
The libraries SHALL be built at `-Os` except those in the speed profile, built at `-O2` with the profile's flags: the acidlibs of `ACIDLIBS_SPEED` (bitmaplib, medlib, sortlib, stringfunclib, trackerlib, vallib) and the RWE userlib rianimlib. A library joins it only where the measurement shows a gain on its hot path worth its size; strings1lib and strings2lib are not in it (they measured faster at `-Os` after their copy loops were rewritten, design.md Decision 15).

#### Scenario: The profile list
- **WHEN** the library build is configured
- **THEN** the six acidlibs and rianimlib (in every RWE variant) are compiled at `-O2` with the profile's flags and every other library at `-Os`

#### Scenario: A per-frame decoder
- **WHEN** rianimlib is built on the speed profile
- **THEN** `RINextAnimFrame` of the benchmark's ANIM5 costs about 9400 cycles per frame instead of 31210 at `-Os`, for 184 bytes more code

## ADDED Requirements

### Requirement: The block layout of the size profile
A library built at `-Os` SHALL use the simple block layout (`-freorder-blocks-algorithm=simple`), which keeps a hot path in line; the toolchain's STC layout merges shared tails and adds taken jumps on hot paths. 2dlib, collslib and rifnslib SHALL keep STC: with simple their commands measure slower or their code larger without a gain. A library changes its layout only after a measurement of its commands and its size.

#### Scenario: A string copy
- **WHEN** strings2lib is built at `-Os`
- **THEN** it uses the simple layout, and its copy loop costs no more per copy than the budgets of `bstr` allow

#### Scenario: A library that keeps STC
- **WHEN** collslib is built
- **THEN** it is compiled at `-Os` with the STC layout, and `ShapesHit`, `SpritesHit` and `RectsHit` stay within their budgets
