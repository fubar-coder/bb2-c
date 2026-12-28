# Spec Delta

## MODIFIED Requirements

### Requirement: Programs without runtime error checking are unchanged
An executable compiled without runtime error checking SHALL contain no
frames other than those of procedures with parameters or local variables, and
no list of Gosubs or of open For loops.

#### Scenario: Comparison with the previous commit
- **WHEN** the sources of the prev comparison that contain no For and no Select are compiled without runtime error checking by both compilers
- **THEN** every executable is byte-identical
