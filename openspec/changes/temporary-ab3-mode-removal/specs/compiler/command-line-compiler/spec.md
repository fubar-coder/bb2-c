# Spec Delta

## MODIFIED Requirements

### Requirement: Usage and argument errors
`-h` SHALL print the supported options with return code 0. A missing
`-s` or `-e`, a missing source file or an unknown option SHALL print a
message and the usage and end with return code 20, without compiling.

#### Scenario: Unknown option
- **WHEN** `blitz2-compiler -s prog.bb2 -e RAM:prog -mode ab3` is run
- **THEN** the console says that `-mode` is an unknown option, nothing is compiled, and the return code is 20
