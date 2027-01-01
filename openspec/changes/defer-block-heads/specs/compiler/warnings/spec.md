# Spec Delta

## MODIFIED Requirements

### Requirement: A Goto out of a loop without Pop For warns
A Goto or On..Goto that leaves more For loops than the Pop For before it have
removed SHALL give the warning `forleave` with the text `Goto out of a For
loop without Pop For`, when one of the loops left over has anything on the
stack in this compile, or when the compiler ends it in place of the Pop For.

#### Scenario: A dynamic loop
- **WHEN** the body of `For i=1 To n` contains `Goto out` without Pop For and `out` lies behind the loop
- **THEN** the line gives `forleave`

#### Scenario: A constant loop
- **WHEN** the same is done in `For i=1 To 10`
- **THEN** the line gives `forleave` with runtime error checking and no warning without it

#### Scenario: A constant loop in a program with a Defer
- **WHEN** the same is done in `For i=1 To 10` in a program with a Defer
- **THEN** the line gives `forleave` with and without runtime error checking
