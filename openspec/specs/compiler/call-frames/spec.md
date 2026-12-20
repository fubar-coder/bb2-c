# compiler/call-frames Specification

## Purpose

With runtime error checking every invocation of a program (the main program,
a Statement or Function, a SetInt routine) has a frame on A4 and a list of
its active Gosubs. Return and Pop Gosub are checked against the list, and a
debugger can find the callers without searching the stack.

## Requirements

### Requirement: Every invocation has a frame with runtime error checking
In a program compiled with runtime error checking every Statement and
Function SHALL establish a frame with LINK on A4 and remove it with UNLK,
also without parameters and local variables. `(a4)` SHALL hold the caller's
A4, `4(a4)` the return address, and `-4(a4)` the head of the list of active
Gosubs of this invocation, 0 at its start. String parameters SHALL keep their
offsets from A4.

#### Scenario: A procedure without parameters and locals
- **WHEN** a Statement without parameters and locals is called from the main program
- **THEN** inside it `(a4)` is the A4 of the main program and `-4(a4)` is 0

#### Scenario: Recursion
- **WHEN** a Function calls itself from a subroutine reached by Gosub
- **THEN** the inner invocation starts with an empty list, and the outer one finds its own list and locals unchanged after the call

#### Scenario: Leaving a procedure from a subroutine
- **WHEN** `Statement Return` or `Function Return` is executed inside a subroutine reached by Gosub in the same procedure, with or without parameters
- **THEN** the procedure returns to its caller with the stack balanced

#### Scenario: A procedure that removes its frame itself
- **WHEN** a procedure with parameters begins with `UNLK a4` and ends with its own `RTS`
- **THEN** it runs as before this change

### Requirement: The topmost frame is recognisable
The main program SHALL have a frame of the same layout whose saved A4 is 0.
It SHALL exist before the init of every library but varslib and until the
finits of the libraries have run.

#### Scenario: Walking to the top
- **WHEN** the saved A4 values are followed from a procedure nested three deep
- **THEN** the walk passes three frames, ends at the main program's, and the saved A4 there is 0

#### Scenario: End from inside a procedure
- **WHEN** `End` is executed in a subroutine of a nested procedure
- **THEN** the finits run with A4 at the main program's frame and the program returns to its caller with return code 0

#### Scenario: Ctrl-C at a console input
- **WHEN** a program waiting in a console input gets Ctrl-C
- **THEN** it ends with return code 20

### Requirement: Active Gosubs form a list
Gosub and a taken On..Gosub SHALL push the current head at `-4(a4)` and make
the address of that long the new head; the return address SHALL lie in the
long below it. On..Gosub without a matching label SHALL leave the stack and
the head unchanged. Return SHALL restore the previous head and go on behind
the Gosub; Pop Gosub SHALL restore it and go on with the next statement.

#### Scenario: Nested subroutines
- **WHEN** a subroutine reached by Gosub calls a second one and the list is read there
- **THEN** it has two entries, the newest first, whose return addresses lie behind the two Gosubs

#### Scenario: A label shared by Goto and Gosub
- **WHEN** the same code is reached once by Gosub, once by Goto and once by falling through, the last two leaving it without Return
- **THEN** the list has an entry only during the Gosub

#### Scenario: Pop Gosub
- **WHEN** a subroutine executes Pop Gosub and leaves with Goto
- **THEN** the list is as before the Gosub, and an enclosing Gosub can still Return

### Requirement: Return and Pop Gosub are checked against the list
With checks on, Return and Pop Gosub SHALL raise the runtime error "Return
without Gosub" unless the newest entry of the list is the one on top of the
stack.

#### Scenario: Return without Gosub
- **WHEN** Return is executed with no active Gosub, in the main program or in a procedure
- **THEN** the error "Return without Gosub" is raised

#### Scenario: Data that looks like the old marker
- **WHEN** the word `$6753` lies on the stack where the old check looked and no Gosub is active
- **THEN** Return raises "Return without Gosub"

#### Scenario: Return with an open For
- **WHEN** Return is executed in a For loop started in the subroutine
- **THEN** the error "Return without Gosub" is raised, as before this change

### Requirement: The directives keep the layout
The option for runtime error checking at the start of the compile SHALL
decide the layout of the whole program. RunErrsOff and RunErrsOn SHALL only
switch the checks, for calls those of Return and Pop Gosub and the stack
check in front of a Gosub.

#### Scenario: Gosub checked, Return unchecked, and the reverse
- **WHEN** a Gosub lies outside a RunErrsOff section and its subroutine inside, or the reverse
- **THEN** Return goes on behind the Gosub with the stack balanced

#### Scenario: A procedure in an unchecked section
- **WHEN** a procedure is defined between RunErrsOff and RunErrsOn and called from outside
- **THEN** it has the same frame as any other

### Requirement: SetInt routines have a root frame of their own
The code of a SetInt routine SHALL run with a frame of its own that does not
lead to the interrupted code's frames and whose list of Gosubs is empty; the
interrupted code SHALL find A4 and its list unchanged.

#### Scenario: Gosub in both
- **WHEN** a SetInt routine uses Gosub and calls a Statement while the main program runs nested Gosubs
- **THEN** both return correctly, and the main program's list is never changed by the routine

### Requirement: SetErr restores the frame
The handler of SetErr SHALL start with A4 and the head of the Gosub list as
they were when SetErr was executed.

#### Scenario: An error in a nested procedure
- **WHEN** SetErr is executed in a subroutine reached by Gosub, and a runtime error occurs in a procedure called from a deeper subroutine
- **THEN** the handler can use Gosub and Return, and the Return of the subroutine with the SetErr goes on behind its Gosub

### Requirement: A4 belongs to the frame
The documentation SHALL state that, with runtime error checking, assembler
which changes A4 restores it before the next Basic statement.

#### Scenario: Assembler that saves A4
- **WHEN** assembler in the main program saves A4, uses it and restores it
- **THEN** Gosub, Return and procedure calls after it work

### Requirement: Programs without runtime error checking are unchanged
An executable compiled without runtime error checking SHALL be byte-identical
to the one before this change.

#### Scenario: Comparison with the previous commit
- **WHEN** the sources of the prev comparison are compiled without runtime error checking by both compilers
- **THEN** every executable is byte-identical

### Requirement: The original libraries still work
A program compiled with runtime error checking SHALL run with the original
`acidlibs` of Blitz Basic 2.10, "Return without Gosub" included.

#### Scenario: The CD's libraries
- **WHEN** a program with Gosub, Return and an invalid Return is compiled with the CD's `acidlibs`
- **THEN** the valid ones work and the invalid one raises "Return without Gosub"
