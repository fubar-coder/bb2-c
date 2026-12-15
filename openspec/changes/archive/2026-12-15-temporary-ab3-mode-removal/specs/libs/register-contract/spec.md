# Spec Delta

## MODIFIED Requirements

### Requirement: Exceptions exist only for known callers
An entry SHALL keep registers beyond the rule only if a third-party library or a CD program with inline assembler is shown to need them, found by an analysis and covered by a KEEPS test. Each exception SHALL name its callers in `docs/libs/deviations.md`.

#### Scenario: A listed entry
- **WHEN** a library such as wzlib calls `EMouseY` and uses the result as `EMouseX<<16 | EMouseY` with a0 live
- **THEN** a0 and the upper word of d0 are as before the call

#### Scenario: The list
- **WHEN** the exceptions are listed
- **THEN** they are: `RawStatus` keeps a1; `EventWindow` keeps a1; `EventCode` keeps a0 and the upper word of d0 (zero or kept); `EMouseX` keeps a0; `EMouseY` keeps a0 and the upper word of d0; `InitSound` keeps a0; `Rnd` keeps a0 and a1; `WBWidth`, `WBHeight` and `WBDepth` keep a0 and a1; `ExecVersion` returns a zero-extended long

#### Scenario: An entry without a known caller
- **WHEN** a statement is not in the list
- **THEN** no register beyond the rule is required of it, and it SHALL NOT get a thunk for an imagined caller
