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
