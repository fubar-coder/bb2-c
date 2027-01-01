# compiler/error-handlers

## MODIFIED Requirements

### Requirement: No memory for a handler
When SetErr cannot get memory for its handler, it SHALL raise "Out of Memory!"
without changing the registered handlers. Eight handlers and Defers registered at a
time SHALL need no allocation.

#### Scenario: An allocation fails in a recursion
- **WHEN** handler A is installed in the main program, a recursion installs handlers until an allocation for one fails
- **THEN** the handler of the innermost call that has one runs with the message "Out of Memory!"

### Requirement: An empty SetErr is no handler
A SetErr block without a statement or label SHALL register no handler; an earlier
handler of the same block SHALL end there. A program whose SetErr blocks are all
empty and that has no Defer SHALL get no additional code in Gosub, Return and Pop Gosub.

#### Scenario: Only an empty SetErr
- **WHEN** the only SetErr of a program is empty and a runtime error occurs behind it
- **THEN** the error is reported as without a handler

#### Scenario: The error passes an empty SetErr
- **WHEN** handler A is installed, a loop contains an empty SetErr and a runtime error occurs behind it
- **THEN** A runs

### Requirement: Programs without a handler are unchanged
The compiler SHALL generate the same code as the previous version for a program
without a SetErr and a Defer, also if it uses ClrErr or Pop Gosub. In a program where no call can execute a SetErr or a Defer, Gosub,
Return and Pop Gosub SHALL stay as they are.

#### Scenario: Comparison with the previous commit
- **WHEN** a program without SetErr and Defer is compiled with the same libraries by both compilers
- **THEN** the executables are byte-identical

#### Scenario: Only a handler at the start
- **WHEN** the only SetErr stands outside every loop in front of the first label
- **THEN** every Return has the same code as in the program without the SetErr

### Requirement: A handler ends with its subroutine call
Every handler a subroutine called by Gosub or On..Gosub has installed SHALL end
with the Return or Pop Gosub of that call, and the handler that applied before
the call SHALL apply again. Each call SHALL have handlers of its own, also in a
recursion. This SHALL hold with and without runtime error checking.

#### Scenario: The subroutine has returned
- **WHEN** handler A is installed, a subroutine installs handler B and returns, other Gosubs use the same stack, and a runtime error occurs
- **THEN** A runs

#### Scenario: The same Gosub again
- **WHEN** handler A is installed, a loop calls a subroutine twice by the same Gosub, the first call installs handler B, and the second call raises an error before its SetErr
- **THEN** A runs

#### Scenario: The subroutine still runs
- **WHEN** a subroutine installs a handler and an error occurs in a deeper subroutine
- **THEN** the handler runs, and the Return behind it goes on behind the Gosub of its subroutine

#### Scenario: Recursion
- **WHEN** a subroutine that installs a handler calls itself to depth 20, the innermost call returns, and an error occurs in the call around it
- **THEN** the handler starts with the stack of that call, and all following Returns reach the statement behind their Gosub

#### Scenario: Pop Gosub
- **WHEN** handler A is installed, a nested subroutine installs handler B and leaves with two `Pop Gosub` and `Goto`, and then a library command raises an error
- **THEN** A runs

#### Scenario: A result in the registers
- **WHEN** a subroutine with a SetErr and without a Defer sets data and address registers in assembler in front of its Return
- **THEN** the code behind the Gosub finds them unchanged

#### Scenario: A loop at the start of the program
- **WHEN** a Repeat loop in front of all other code installs a handler and contains a label behind it, a Gosub to that label runs through the loop's end and returns, and then a library command raises an error in a second subroutine
- **THEN** the handler of the ended call does not run
