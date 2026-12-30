# Spec Delta

## MODIFIED Requirements

### Requirement: SetErr restores the frame
The handler of SetErr SHALL start with A4, the list of active Gosubs and the
list of open For loops as they were when that SetErr was executed, also when an
inner handler was registered and ended in between.

#### Scenario: An error in a nested procedure
- **WHEN** SetErr is executed in a subroutine reached by Gosub, and a runtime error occurs in a procedure called from a deeper subroutine
- **THEN** the handler can use Gosub and Return, and the Return of the subroutine with the SetErr goes on behind its Gosub

#### Scenario: An error in a loop
- **WHEN** SetErr is executed outside every loop, a runtime error occurs inside two nested For loops, and the handler runs a For loop
- **THEN** the handler's loop runs without an error

#### Scenario: An inner handler has ended
- **WHEN** a subroutine executes SetErr, a loop in it with a SetErr of its own ends, and then an error occurs in a deeper subroutine
- **THEN** the subroutine's handler can use Gosub and For, and its Return goes on behind its Gosub
