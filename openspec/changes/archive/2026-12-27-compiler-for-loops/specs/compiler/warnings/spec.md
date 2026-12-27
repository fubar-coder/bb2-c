# Spec Delta

## ADDED Requirements

### Requirement: A jump into a loop warns
A Goto or On..Goto that enters the body of a For loop and leaves no other
loop SHALL give the warning `forenter` with the text `Jump into a For loop`,
at the line of the jump. A Gosub and a jump to the For itself SHALL NOT give
it.

#### Scenario: Out and back
- **WHEN** code behind a loop jumps with Goto to a label in its body
- **THEN** the line gives `forenter` and the executable is the same as with the warning disabled

#### Scenario: A subroutine in the body
- **WHEN** a Gosub outside a loop calls a label in its body
- **THEN** no warning is given

### Requirement: A block that goes on behind its Pop For warns
A block (If, Select, While, Repeat, SetErr), or a branch of it, that contains
a Pop For with no unconditional Goto, Return or End behind it in the same
block SHALL give the warning `popforstay` with the text `Pop For without leaving
the loop`, at the line of the Pop For.

#### Scenario: An If block that falls through
- **WHEN** a loop contains `If j=2`, `Pop For`, `End If`
- **THEN** the line of the Pop For gives `popforstay`

#### Scenario: Statements between Pop For and the jump
- **WHEN** an If block contains `Pop For`, further statements and then `Goto out`
- **THEN** no warning is given

#### Scenario: Jumps in an inner block
- **WHEN** an If block contains `Pop For` and behind it an If that jumps out in both of its branches
- **THEN** the line of the Pop For gives `popforstay`, since the jumps are not in the same block

### Requirement: A Goto out of a loop without Pop For warns
A Goto or On..Goto that leaves more For loops than the Pop For before it have
removed SHALL give the warning `forleave` with the text `Goto out of a For
loop without Pop For`, when one of the loops left over has anything on the
stack in this compile.

#### Scenario: A dynamic loop
- **WHEN** the body of `For i=1 To n` contains `Goto out` without Pop For and `out` lies behind the loop
- **THEN** the line gives `forleave`

#### Scenario: A constant loop
- **WHEN** the same is done in `For i=1 To 10`
- **THEN** the line gives `forleave` with runtime error checking and no warning without it

### Requirement: Where the loop warnings are shown
The warnings `forenter`, `popforstay` and `forleave` SHALL be printed on the
console for every place, as `SOURCE:LINE: warning: MESSAGE [NAME]`, and SHALL
NOT be shown in the editor, as the type warnings.

#### Scenario: The text on the console
- **WHEN** line 9 of `prog.bas` is a Goto into a loop and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:9: warning: Jump into a For loop [forenter]`
