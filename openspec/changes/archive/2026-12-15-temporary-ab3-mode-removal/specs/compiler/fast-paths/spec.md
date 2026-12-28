# Spec Delta

## ADDED Requirements

### Requirement: A Mod by a constant power of two needs no division
In blitz2 a `Mod` whose divisor is a constant `2^k` or `-2^k` (for a Quick also `2^-k`) SHALL be computed without a division, with the value of requirement "Mod takes the sign of the divisor" of `compiler/expression-types` for every dividend of every type.

#### Scenario: Signs and types
- **WHEN** a program evaluates `r1.l=-7 Mod 4`, `r2.l=7 Mod -4`, `w.w=w1 Mod 16` with `w1.w=-1`, `x.q=q Mod 16` with `q=-0.5` and `y.q=q2 Mod 0.25` with `q2=1.3`
- **THEN** r1 is 1, r2 is -1, w is 15, x is 15.5 and y is the floor Mod of 1.3 by 0.25 in 16.16, as with a variable divisor of the same value

## REMOVED Requirements

### Requirement: Mod by a constant power of two
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15): its AB3 scenario goes, and a MODIFIED block may not drop a scenario.
**Migration**: Replaced by the added requirement "A Mod by a constant power of two needs no division" with the same text without AB3 mode.

### Requirement: AB3 mode keeps the library division
**Reason**: AB3 mode is removed from the repository for a later new start (round temporary-ab3-mode-removal, 2026-12-15); D-058 lifts every special rule of AB3 mode.
**Migration**: None; blitz2's whole division by a constant is unchanged.
