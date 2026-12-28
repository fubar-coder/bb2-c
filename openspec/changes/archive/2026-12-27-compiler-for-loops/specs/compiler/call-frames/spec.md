# Spec Delta

## MODIFIED Requirements

### Requirement: Every invocation has a frame with runtime error checking
In a program compiled with runtime error checking every Statement and
Function SHALL establish a frame with LINK on A4 and remove it with UNLK,
also without parameters and local variables. `(a4)` SHALL hold the caller's
A4, `4(a4)` the return address, `-4(a4)` the head of the list of active
Gosubs of this invocation and `-8(a4)` the head of the list of its open For
loops, both 0 at its start. String parameters SHALL keep their
offsets from A4.

#### Scenario: A procedure without parameters and locals
- **WHEN** a Statement without parameters and locals is called from the main program
- **THEN** inside it `(a4)` is the A4 of the main program and `-4(a4)` and `-8(a4)` are 0

#### Scenario: Recursion
- **WHEN** a Function calls itself from a subroutine reached by Gosub
- **THEN** the inner invocation starts with an empty list, and the outer one finds its own list and locals unchanged after the call

#### Scenario: Leaving a procedure from a subroutine
- **WHEN** `Statement Return` or `Function Return` is executed inside a subroutine reached by Gosub in the same procedure, with or without parameters
- **THEN** the procedure returns to its caller with the stack balanced

#### Scenario: A procedure that removes its frame itself
- **WHEN** a procedure with parameters begins with `UNLK a4` and ends with its own `RTS`
- **THEN** it runs as before this change

### Requirement: SetInt routines have a root frame of their own
The code of a SetInt routine SHALL run with a frame of its own that does not
lead to the interrupted code's frames and whose lists of Gosubs and of open
For loops are empty; the interrupted code SHALL find A4 and its lists
unchanged.

#### Scenario: Gosub in both
- **WHEN** a SetInt routine uses Gosub and calls a Statement while the main program runs nested Gosubs
- **THEN** both return correctly, and the main program's list is never changed by the routine

#### Scenario: Loops in both
- **WHEN** a SetInt routine runs a For loop while the main program is inside nested For loops
- **THEN** all loops make the right number of passes

### Requirement: SetErr restores the frame
The handler of SetErr SHALL start with A4 and the heads of the lists of
Gosubs and of open For loops as they were when SetErr was executed.

#### Scenario: An error in a nested procedure
- **WHEN** SetErr is executed in a subroutine reached by Gosub, and a runtime error occurs in a procedure called from a deeper subroutine
- **THEN** the handler can use Gosub and Return, and the Return of the subroutine with the SetErr goes on behind its Gosub

#### Scenario: An error in a loop
- **WHEN** SetErr is executed outside every loop, a runtime error occurs inside two nested For loops, and the handler runs a For loop
- **THEN** the handler's loop runs without an error

### Requirement: Programs without runtime error checking are unchanged
An executable compiled without runtime error checking SHALL contain no
frames other than those of procedures with parameters or local variables, and
no list of Gosubs or of open For loops.

#### Scenario: Comparison with the previous commit
- **WHEN** the sources of the prev comparison that contain no For are compiled without runtime error checking by both compilers
- **THEN** every executable is byte-identical

## ADDED Requirements

### Requirement: A failed debugger line leaves the lists as they were
When a line entered in the debugger ends with a runtime error, the lists of
Gosubs and of open For loops of the stopped program SHALL be as they were
before the line.

#### Scenario: An error in a loop
- **WHEN** a program is stopped inside a For loop, and a line given to EVL or EXC calls code of the program that raises a runtime error inside a For loop
- **THEN** the program goes on, and its own loop makes the right number of passes without an error
