# compiler/select-case Specification

## Purpose

Defines how Select chooses the body it runs, what it keeps on the stack
meanwhile, how a program leaves it, and which forms the compiler refuses.

## Requirements

### Requirement: The value is computed once
Select SHALL compute its value once. The Case expressions SHALL be evaluated
in source order up to the first one that is equal, and none behind it.

#### Scenario: A Function as the value
- **WHEN** `Select f{}` has three Cases and none matches
- **THEN** `f` was called once

#### Scenario: A Case changes the variable
- **WHEN** `x=2`, `Select x` has `Case g{}`, where `g` sets `x=5` and returns 1, and then `Case 2`
- **THEN** the body of `Case 2` runs

#### Scenario: Cases behind the match
- **WHEN** the first Case matches and the second is `Case g{}`
- **THEN** `g` is not called

### Requirement: One body runs
Select SHALL run the body of the first Case that is equal, else the body of
Default if there is one, and go on behind End Select.

#### Scenario: A repeated Case
- **WHEN** `x=2` and a Select has `Case 2 : NPrint "a"` and `Case 2 : NPrint "b"`
- **THEN** only "a" is printed

#### Scenario: An empty Case
- **WHEN** `x=2` and a Select has `Case 2` without a body and then `Case 3 : NPrint "b"`
- **THEN** nothing is printed

### Requirement: The value survives the Case expressions
The value SHALL stay unchanged while Cases are compared, for every type of
value and Case, whatever a Case expression calls.

#### Scenario: Calls in a Case
- **WHEN** a Select of a Byte, Word, Long, Quick, Float, 48.16 or string value has a Case that calls a Function with a Select of its own, followed by the Case that matches
- **THEN** the matching body runs

#### Scenario: A stop in the debugger
- **WHEN** the debugger stops at a Case, evaluates an expression with EVL and goes on
- **THEN** the matching body runs

### Requirement: No stack use in a body
In the body of a Case or of Default a Select SHALL have nothing on the stack,
with and without runtime error checking, and a string value SHALL be freed.

#### Scenario: The stack pointer
- **WHEN** a body of a Select of any type, or of a Select nested in a body, reads the stack pointer
- **THEN** it is the one before the outer Select

#### Scenario: A string without a match
- **WHEN** a string Select without Default and without a match runs 1000 times
- **THEN** the stack pointer and the free memory are as before

### Requirement: A body can be left by a jump
Goto and Return out of a body SHALL work without Pop Select. Pop Select in a
body SHALL have no effect.

#### Scenario: Return in a body
- **WHEN** a subroutine executes Return in the body of a Case, without and with Pop Select before it
- **THEN** the program goes on behind the Gosub, with and without runtime error checking

#### Scenario: Goto in a loop
- **WHEN** a loop leaves a string Select with Goto from a body 1000 times
- **THEN** the stack pointer and the free memory are as before

### Requirement: Code before the first Case
Statements between Select and its first Case, Default or End Select SHALL run
whatever matches, and SHALL NOT change the value. A jump out of them SHALL
need Pop Select.

#### Scenario: The variable changes there
- **WHEN** `x=1` and `Select x` is followed by `x=2`, `Case 1` and `Case 2`
- **THEN** the body of `Case 1` runs

#### Scenario: Recursion there
- **WHEN** a Gosub before the first Case enters the same Select again with another value, a number or a string
- **THEN** the outer Select still compares its own value

#### Scenario: Leaving with Pop Select
- **WHEN** that code executes `Pop Select:Goto out`
- **THEN** the stack pointer at `out` is the one before the Select

### Requirement: Default is the last part
A Case or a second Default behind the Default of a Select SHALL be a compile
error at its line, with the text `Case behind Default` or `Second Default in
Select`.

#### Scenario: Case behind Default
- **WHEN** a Select has `Case 1`, `Default` and then `Case 2`
- **THEN** the compiler reports `Case behind Default` at the line of `Case 2`

#### Scenario: A Select inside Default
- **WHEN** the body of Default contains a Select with Cases of its own
- **THEN** there is no error

### Requirement: Cases stand in the block of their Select
A Case or Default inside an If, While, Repeat, For or SetErr that was opened
after its Select and is still open SHALL be a compile error at its line, with
the text `Case inside another block`.

#### Scenario: A Case in an If
- **WHEN** a Select is followed by `If a`, `Case 1` and `End If`
- **THEN** the compiler reports `Case inside another block` at the line of the Case
