## ADDED Requirements

### Requirement: A host compile uses the port's mathffp.library
Every volamos call of a host compile SHALL load the project's own mathffp.library, an FFP written in C and built for the 68000 whose results equal the Kickstart ROM's mathffp.library on the ROM reference data of the tests, in place of volamos' built-in one, so that a value the compiler computes through mathffp is the same under volamos as in the emulator. The library SHALL be built by the project; without it the host compile SHALL NOT run under volamos.

#### Scenario: The arguments of a host compile
- **WHEN** a comparison with the prev build compiles a source under volamos
- **THEN** the volamos call names the directory of the project's mathffp.library as its library directory

#### Scenario: The library's results
- **WHEN** the host test of the C FFP runs over the ROM reference data
- **THEN** every result equals the ROM's, bit for bit

#### Scenario: Without the library
- **WHEN** the project's mathffp.library is not built
- **THEN** the candidates compile in the emulator and the output names the reason, as without a usable volamos
