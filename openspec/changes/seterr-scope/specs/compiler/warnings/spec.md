# Spec Delta

## ADDED Requirements

### Requirement: A ClrErr without a handler in its block warns
A ClrErr inside a block (For, While, Repeat, If, Select) with no SetErr in that
block, before or behind it, SHALL give the warning `clrerrscope` with the text `ClrErr
without SetErr in this block`, at the line of the ClrErr.

#### Scenario: ClrErr in an If
- **WHEN** a SetErr stands outside every block and `If ready`, `ClrErr`, `End If` follow
- **THEN** the line of the ClrErr gives `clrerrscope`

#### Scenario: SetErr and ClrErr in the same block
- **WHEN** a For loop contains a SetErr and behind it a ClrErr
- **THEN** no warning is given

### Requirement: A subroutine that only installs a handler warns
A Return outside every block whose preceding statement is the End SetErr of a
SetErr outside every block, with no label between them, SHALL give the warning
`seterrreturn` with the text `Return ends the SetErr of this subroutine`, at the
line of the Return, with and without runtime error checking.

#### Scenario: A helper that installs a handler
- **WHEN** a subroutine consists of a SetErr block whose handler ends with `End`, and `Return`
- **THEN** the line of the Return gives `seterrreturn`

#### Scenario: A subroutine that guards its commands
- **WHEN** a subroutine contains a SetErr block, a command and Return
- **THEN** no warning is given
