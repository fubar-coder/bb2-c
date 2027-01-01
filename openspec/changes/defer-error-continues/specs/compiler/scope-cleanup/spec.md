# Spec Delta

## MODIFIED Requirements

### Requirement: An error runs the Defers it leaves
When a handler takes a runtime error, the Defers of all calls and blocks inside the
block of the handler SHALL run before the first statement of the handler, from the inside
out. The Defers of the block of the handler itself SHALL keep waiting, wherever they stand
to the SetErr, since that block goes on.

#### Scenario: Out of nested calls
- **WHEN** a handler is installed, a procedure with a Defer calls a second one with a Defer, and the second raises an error
- **THEN** the statement of the second procedure runs, then that of the first, then the handler

#### Scenario: The same block
- **WHEN** a pass of a loop executes a SetErr and a Defer and an error enters the handler, which goes on in the pass by Goto
- **THEN** the statement runs once, at the end of the pass and behind the handler

#### Scenario: End SetErr
- **WHEN** handler A is installed and handler B of a block with a Defer takes an error and reaches its End SetErr
- **THEN** the statement of the Defer runs, then A with the message of that error

#### Scenario: The handler leaves the block
- **WHEN** a While body executes a SetErr and a Defer and the handler leaves the loop with Goto
- **THEN** the statement runs at that Goto

### Requirement: An error in a deferred statement
An error in a deferred statement SHALL be raised as any other runtime error and SHALL not
run that statement again. The Defers that still wait, those of its own block included, SHALL
run as after any other error, or wait for their own end.

#### Scenario: At a Return
- **WHEN** a subroutine installs a handler that ends with Return, and returns from an If whose Defer fails
- **THEN** the failed statement has run once, the program goes on behind the Gosub, and later Gosubs return as usual, with and without runtime error checking

#### Scenario: The other Defers of the block
- **WHEN** a subroutine with a handler executes Defers A, B and C in an If, and B fails at a Return in the If, and the handler leaves with Return
- **THEN** C, B and A have run in this order, once each, before the handler starts

#### Scenario: A Defer of an outer block
- **WHEN** a subroutine with a handler executes Defer A and, in an If, Defers B and C, and B fails at a Return in the If, and the handler leaves with Return
- **THEN** C and B have run once each before the handler, and A runs once, at the Return of the handler

#### Scenario: Two blocks inside the handler
- **WHEN** a handler is installed, an If executes Defer A and an If inside it Defers B and C, a Goto leaves both, and C fails
- **THEN** B and then A run once each before the handler

#### Scenario: The error does not come from a Defer
- **WHEN** a subroutine with a handler executes a Defer, another statement raises an error, and the handler leaves with Return
- **THEN** the statement of the Defer runs once, at that Return

#### Scenario: A Defer of the caller
- **WHEN** the caller has an open Defer and a Defer of the subroutine fails at its Return, with a handler in the subroutine
- **THEN** the statement of the caller runs once, at the end of the caller's block

#### Scenario: At the end of a block
- **WHEN** handler A is installed and a block executes a Defer whose statement fails, and ends
- **THEN** A runs with the message of that error, and the statement has run once

#### Scenario: In a loop
- **WHEN** handler A is installed in front of a loop and the statement of a Defer fails at the end of a pass or at a Pop
- **THEN** A runs once

### Requirement: A Defer that fails at the end of the program
When a deferred statement that runs at `End`, at the end of the source or after Ctrl-C raises an
error and a handler is registered, the program SHALL go on in that handler. The Defers of the
block of the handler and those further out SHALL keep waiting.

#### Scenario: At End with a handler
- **WHEN** the main program executes a Defer A and installs a handler, a block executes Defers B and C and then `End`, C fails, and the handler goes on behind the block by Goto
- **THEN** B runs once before the handler, and A runs once, when the program ends

## ADDED Requirements

### Requirement: The last error is the one that arrives
When an error is raised while the Defers left by another error run, the later error SHALL
replace the earlier one: the handler SHALL start once, with the message of the last error, and
without a handler the last error SHALL be the one reported.

#### Scenario: Two Defers fail
- **WHEN** a handler is installed, a block inside it executes Defers A, B and C, and C and B fail with different messages when the block ends
- **THEN** A runs once, and the handler starts once, with the message of B

#### Scenario: Without a handler
- **WHEN** the same block ends in a program with runtime error checking that has no handler and runs without the debugger
- **THEN** A runs once, and the message of B is reported
