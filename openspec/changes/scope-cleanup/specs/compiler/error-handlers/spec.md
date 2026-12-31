# compiler/error-handlers

## MODIFIED Requirements

### Requirement: A handler ends with its block
A SetErr written inside a For, While, Repeat, If or Select SHALL apply until
the innermost such block ends. Each branch of an If or Select, and the part of a
Select in front of its first Case, SHALL be a block of its own. Then the handler that applied before SHALL apply again, or none if
there was none. This SHALL hold with and without runtime error checking.

#### Scenario: An error behind the block
- **WHEN** handler A is installed, a block installs handler B and ends, and then a runtime error occurs
- **THEN** A runs, for each of For, While, Repeat, If, Else, Case and Default

#### Scenario: No outer handler
- **WHEN** a block installs the only handler and ends, and then a runtime error occurs
- **THEN** the error goes to the debugger or the error report

#### Scenario: The next pass
- **WHEN** a loop skips its SetErr with Goto in the second pass and a runtime error occurs there
- **THEN** the handler that applied before the loop runs, and not the one installed in the first pass

#### Scenario: Repeated installation
- **WHEN** a loop executes the same SetErr in 1000 passes and ends
- **THEN** the handler that applied before the loop applies again

#### Scenario: SetErr in front of the first Case
- **WHEN** a Select installs a handler in front of its first Case and ends, and then a library command raises an error
- **THEN** the handler that applied before the Select runs

#### Scenario: Nested blocks
- **WHEN** an outer and an inner block each install a handler and the inner block ends
- **THEN** an error in the rest of the outer block runs the outer block's handler

### Requirement: No memory for a handler
When SetErr cannot get memory for its handler, it SHALL raise "Out of Memory!"
without changing the registered handlers. Eight handlers and Defers registered at a
time SHALL need no allocation.

#### Scenario: An allocation fails in a recursion
- **WHEN** handler A is installed in the main program, a recursion installs handlers until an allocation for one fails
- **THEN** the handler of the innermost call that has one runs with the message "Out of Memory!"

### Requirement: Programs without a handler are unchanged
The compiler SHALL generate the same code as before this change for a program
without a SetErr and a Defer, also if it uses ClrErr, ErrFail or Pop Gosub. In a program where no call can execute a SetErr or a Defer, Gosub,
Return and Pop Gosub SHALL stay as they are.

#### Scenario: Comparison with the previous commit
- **WHEN** a program without SetErr and Defer is compiled with the same libraries by both compilers
- **THEN** the executables are byte-identical

#### Scenario: Only a handler at the start
- **WHEN** the only SetErr stands outside every loop in front of the first label
- **THEN** every Return has the same code as in the program without the SetErr

## ADDED Requirements

### Requirement: A handler in a loop ends with the pass
A SetErr in the body of a For, While or Repeat SHALL apply until the end of the pass that
executed it: in front of the Next, the Wend, the condition of Until or the Forever. The
condition of a While or Until SHALL be outside the pass.

#### Scenario: In front of the SetErr
- **WHEN** handler A is installed and a loop raises an error in front of its own SetErr, in the first pass or in a later one
- **THEN** A runs

#### Scenario: The condition of the loop
- **WHEN** handler A is installed, the body of a While or Repeat installs handler B, and the condition of the While or Until raises an error in any pass
- **THEN** A runs
