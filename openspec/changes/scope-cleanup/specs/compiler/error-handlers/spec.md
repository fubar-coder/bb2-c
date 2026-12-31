# compiler/error-handlers

## MODIFIED Requirements

### Requirement: A handler ends with its block
A SetErr written inside an If or Select SHALL apply until the innermost such block
ends; one in the body of a loop until the end of the pass ("A handler in a loop ends
with the pass"). Each branch of an If or Select, and the part of a Select in front of
its first Case, SHALL be a block of its own. Then the handler that applied before SHALL apply again, or none if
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
The compiler SHALL generate the same code as the previous version for a program
without a SetErr and a Defer, also if it uses ClrErr or Pop Gosub. In a program where no call can execute a SetErr or a Defer, Gosub,
Return and Pop Gosub SHALL stay as they are.

#### Scenario: Comparison with the previous commit
- **WHEN** a program without SetErr and Defer is compiled with the same libraries by both compilers
- **THEN** the executables are byte-identical

#### Scenario: Only a handler at the start
- **WHEN** the only SetErr stands outside every loop in front of the first label
- **THEN** every Return has the same code as in the program without the SetErr

### Requirement: Leaving a block ends its handler
Pop For, Pop While, Pop Repeat, Pop If and Pop Select SHALL end the handler of
the block they belong to and those of blocks inside it, also when the SetErr
stands behind the Pop in the source. A Goto out of a block SHALL end the handlers
of the blocks it leaves. A For loop left by Goto without Pop For SHALL count as
still open. A Goto within the same block SHALL end no handler.

#### Scenario: The handler leaves its block with Goto
- **WHEN** handler A is installed, an If installs handler B, an error enters B, and B leaves the If with Goto
- **THEN** the next runtime error runs A

#### Scenario: The guarded code leaves the block with Goto
- **WHEN** handler A is installed, a While loop installs handler B and is left with Goto, and then a runtime error occurs
- **THEN** A runs

#### Scenario: Another attempt
- **WHEN** a handler jumps with Goto to a label in the block of its SetErr, and the command there fails again
- **THEN** the same handler runs again

#### Scenario: Pop For before the SetErr
- **WHEN** a For loop contains an If with `Pop For` and `Goto` and behind it a SetErr, and a Goto behind the SetErr goes back in front of the If in the same pass, which then leaves through it
- **THEN** the handler does not run for a later error

#### Scenario: Pop For and Goto
- **WHEN** a For loop installs handler B over handler A and is left with `Pop For` and `Goto`, and then a runtime error occurs
- **THEN** A runs

#### Scenario: Pop For in an inner block
- **WHEN** an If inside a For loop installs handler B over handler A, executes `Pop For` and leaves the loop with `Goto`, and then a runtime error occurs
- **THEN** A runs

#### Scenario: A block left with Goto is entered again
- **WHEN** a While loop with a SetErr is left with Goto, entered again and ends normally
- **THEN** the handler that applied before the first entry applies again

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

### Requirement: ErrFail passes the error to the outer handler
ErrFail SHALL be allowed only between a SetErr and its End SetErr. There it SHALL do the
same as reaching the End SetErr. The innermost handler that still applies SHALL receive
the error; with no outer handler it SHALL go to the debugger or the error report. In a
handler that has taken no error it SHALL do nothing. Anywhere else, also in a subroutine
that a handler calls, ErrFail SHALL be a compile error at its line with the text
`ErrFail outside SetErr`.

#### Scenario: Rethrow
- **WHEN** handler A is installed, handler B of a loop traps an error and executes ErrFail
- **THEN** A runs and finds the message of the original error

#### Scenario: ErrFail after ClrErr inside an If
- **WHEN** handler B executes ClrErr and then, inside an If, ErrFail
- **THEN** A runs

#### Scenario: ErrFail in a subroutine of the handler
- **WHEN** a subroutine, a procedure or the main program contains an ErrFail that stands in no handler
- **THEN** the compiler reports `ErrFail outside SetErr` at its line, also when only a handler calls the subroutine

#### Scenario: Recursion
- **WHEN** a subroutine calls itself three times, each call has a handler that reaches its End SetErr, and the innermost call raises an error
- **THEN** each handler runs once, from the innermost to the outermost, with the same message

#### Scenario: ErrFail without an outer handler
- **WHEN** the only handler executes ErrFail
- **THEN** the error is reported as without a handler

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
