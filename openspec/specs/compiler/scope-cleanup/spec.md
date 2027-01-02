# compiler/scope-cleanup Specification

## Purpose
Defines when the statement of a `Defer` runs: at which ends of a block, a call and
the program, in which order, and what an error does to it.

## Requirements

### Requirement: A Defer runs its statement when its block ends
`Defer <statement>` SHALL not run the statement where it stands but when the innermost
open For, While, Repeat, If or Select around it ends; each branch of an If or Select, and
the part of a Select in front of its first Case, is a block of its own. Outside every block it SHALL be the end of the subroutine call, of the Statement
or Function, or of the program. A Defer that is not reached SHALL run nothing.

#### Scenario: A block
- **WHEN** an If opens a file, executes `Defer CloseFile 0` and goes on using the file
- **THEN** the file is open up to the End If and closed behind it

#### Scenario: ClrErr and SetErr in the same block
- **WHEN** a block executes a Defer, a SetErr, ClrErr, a second SetErr and an empty SetErr and ends
- **THEN** the statement runs once, at the end of the block

#### Scenario: A Defer in a handler
- **WHEN** the handler of a block takes an error, executes a Defer and goes on in the block by Goto
- **THEN** the statement runs once, at the end of the block

#### Scenario: A branch that does not run
- **WHEN** a Defer stands in the Else of an If whose condition is true
- **THEN** its statement does not run

#### Scenario: A procedure
- **WHEN** a Statement or Function executes a Defer outside every block and ends, at its end, with `Statement Return`, `Function Return` or `AsmExit`
- **THEN** the statement runs once, while the local variables of the call are still there

### Requirement: A Defer in a loop runs at the end of each pass
A Defer in the body of a For, While or Repeat SHALL run its statement at the end of the
pass that executed it: in front of the Next, the Wend, the condition of Until or the
Forever.

#### Scenario: Each pass of a loop
- **WHEN** a For loop opens file `i` in each pass and executes `Defer CloseFile i`
- **THEN** each file is closed at the end of its pass, with the `i` of that pass

#### Scenario: Next i,j
- **WHEN** two nested For loops, each with a Defer in its body, end with one `Next j,i`
- **THEN** each Defer runs at the end of each pass of its own loop

#### Scenario: A loop without a pass
- **WHEN** the condition of a While with a Defer in its body is false at once
- **THEN** no statement runs

### Requirement: Leaving a block runs its Defers
A Goto out of a block SHALL run the Defers of the blocks it leaves, from the inside out.
Pop For, Pop While, Pop Repeat, Pop If and Pop Select SHALL run those of the block they
belong to and of the blocks inside it, at the Pop. Return and Pop Gosub SHALL run all
Defers of the subroutine call. A Goto within
the same block SHALL run none.

#### Scenario: Goto out of two blocks
- **WHEN** a While with a Defer contains an If with a Defer and a Goto in the If leaves both
- **THEN** the statement of the If runs, then that of the While, then the code at the label

#### Scenario: Pop For and Goto
- **WHEN** a For loop with a Defer is left with `Pop For` and `Goto`
- **THEN** the statement runs once, at the Pop For

#### Scenario: Return out of a block
- **WHEN** a subroutine executes a Defer in front of an If and one in it, and returns from inside the If
- **THEN** both statements run, that of the If first, and the program goes on behind the Gosub

### Requirement: A Goto out of a For ends the loop
In a program with a Defer or a SetErr that is not empty, a Goto that leaves a For without a Pop For SHALL act as
if the Pop For stood in front of it, for each loop it leaves, with and without runtime error checking. Behind a
Pop Gosub it SHALL leave the loops around it as they are, since they are those of the caller, but not a For that begins
behind it.

#### Scenario: A For left with Goto
- **WHEN** a For loop executes a Defer and is left with Goto and without Pop For
- **THEN** the statement runs once, at the Goto, and the stack pointer is the one from before the loop

#### Scenario: A While around the For
- **WHEN** a While with a Defer contains a For with a Defer, and a Goto in the For leaves both without Pop For
- **THEN** the statement of the For runs, then that of the While, then the code at the label

#### Scenario: A For inside a While
- **WHEN** a While with a Defer contains a For that is left without Pop For to a label in front of the Wend, with runtime error checking
- **THEN** the statement runs once in each pass, at the Wend

#### Scenario: Behind a Pop Gosub
- **WHEN** a For loop with a variable as its limit executes a Defer and a Gosub, and the subroutine executes `Pop Gosub` and a Goto to a label behind the loop
- **THEN** the statement does not run at the Goto, and the values of the loop stay on the stack

#### Scenario: A For that begins behind a Pop Gosub
- **WHEN** a subroutine executes `Pop Gosub` and then a For loop with a variable as its limit, leaves the loop with Goto and returns
- **THEN** the Return goes back behind the Gosub of the caller's call

### Requirement: Exits that do not run Defers
An `On..Goto` out of a block and an assembler jump SHALL run no Defer at the jump. They MAY leave
the Defers waiting, drop them, or let them run later in another call.

#### Scenario: A For left without Pop For
- **WHEN** a For loop in a subroutine executes a Defer and is left with On..Goto and without Pop For, its bounds are constants, and the subroutine returns, in a program without runtime error checking
- **THEN** the statement runs once, at the latest at the Return and not at the jump

#### Scenario: On..Goto out of an If, and a block behind it
- **WHEN** an If in a subroutine executes a Defer and is left with On..Goto, and an If behind it executes a Defer of its own
- **THEN** both statements run, each once, at the latest at the Return

### Requirement: Ends of a call without its Defers
An assembler `RTS` out of a call with a Defer or a SetErr is not supported; `AsmExit` SHALL run the
Defers of a Statement or Function. In a subroutine in the text of a For with values on the stack a
Defer MAY never run if the Gosub or the Return stands outside that For.

#### Scenario: AsmExit
- **WHEN** a Statement executes a Defer and then leaves with `AsmExit`
- **THEN** the statement runs once, before the program goes on behind the call

#### Scenario: A subroutine in the For that calls it
- **WHEN** a For loop with a variable as its limit contains a Gosub to a label in the loop, and the code there executes a Defer and ends with a Return in the loop
- **THEN** the statement runs once at each of these Returns

### Requirement: A Goto behind Pop Gosub or out of a Select without Pop
A Goto behind a Pop Gosub that leaves the block of the Gosub SHALL run none of the caller's
Defers: its blocks count as not left. It leaves what the For loops of the caller have on the stack, and a
Goto out of a Select in front of its first Case without Pop Select leaves the value of the Select. The Defers
that wait in the call MAY then run later, up to the end of the program, or never.

#### Scenario: Goto out of the caller's block
- **WHEN** a While executes a Defer and a Gosub, the subroutine executes `Pop Gosub` and a Goto to a label behind the While, and the program ends
- **THEN** the statement does not run at the Goto

### Requirement: The last Defer runs first, each once
The Defers of a block SHALL run in the reverse order in which they were executed. A Defer
that is executed again while its statement is still waiting in the same call and block
SHALL change nothing and SHALL keep its place.

#### Scenario: The reverse order
- **WHEN** a block executes Defers A, B and C and ends
- **THEN** C runs, then B, then A

#### Scenario: Reached again
- **WHEN** a block executes Defers A and B, goes back by Goto and executes A again
- **THEN** B runs, then A, each once

### Requirement: Each call has Defers of its own
A Defer SHALL belong to the call that executes it, also in a recursion of a subroutine by
Gosub or of a procedure.

#### Scenario: A recursion by Gosub
- **WHEN** a subroutine opens file `i`, executes `Defer CloseFile i`, calls itself with `i` one higher and sets `i` back behind the Gosub, to depth 20
- **THEN** each Return closes the file of its call

#### Scenario: A subroutine inside a procedure
- **WHEN** a Statement executes a Defer and calls a subroutine of its own that executes a Defer and returns
- **THEN** the statement of the subroutine runs at the Return, and that of the Statement at its end

#### Scenario: A subroutine without a Defer
- **WHEN** a block executes a Defer and then calls a subroutine that returns
- **THEN** the statement does not run at that Return

### Requirement: The variables of a deferred statement
The values of the variables in the deferred statement are undefined when the program
changes them between the Defer and the end of the block. If they are unchanged, the
statement SHALL run with these values. Local variables of the call SHALL be readable.

#### Scenario: Unchanged variables
- **WHEN** a procedure passes a local string to a Statement in a Defer and does not change the string
- **THEN** the Statement gets that string at the end of the procedure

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

### Requirement: The end of the program runs the open Defers
The open Defers of all calls and blocks SHALL run, the newest first, at `End`, at the end
of the source, when Ctrl-C ends the program, and at an error without a handler, there before
the message is shown when the program runs without the debugger. They SHALL not run when
the debugger ends the program, also when it had stopped there at an error. The statements SHALL run before the libraries end.

#### Scenario: End in a procedure
- **WHEN** the main program executes a Defer and a procedure with a Defer of its own executes `End`
- **THEN** the statement of the procedure runs, then that of the main program

#### Scenario: End in a deferred statement
- **WHEN** a block with two Defers ends and the one that runs first calls a Statement that executes `End`
- **THEN** the other one runs once and the program ends

#### Scenario: An error without a handler
- **WHEN** a program with runtime error checking runs without the debugger, executes a Defer and raises an error without a handler
- **THEN** the statement runs, and then the error is reported as in the same program without the Defer

#### Scenario: Out of memory without a handler
- **WHEN** a Defer uses a global string and "Out of Memory!" is raised without a handler
- **THEN** the statement finds the string unchanged

#### Scenario: Ctrl-C
- **WHEN** a program with runtime error checking has an open Defer and Ctrl-C ends it at a Print
- **THEN** the statement runs and the return code is 20

### Requirement: A Defer that fails at the end of the program
When a deferred statement that runs at `End`, at the end of the source or after Ctrl-C raises an
error and a handler is registered, the program SHALL go on in that handler. The Defers of the
block of the handler and those further out SHALL keep waiting.

#### Scenario: At End with a handler
- **WHEN** the main program executes a Defer A and installs a handler, a block executes Defers B and C and then `End`, C fails, and the handler goes on behind the block by Goto
- **THEN** B runs once before the handler, and A runs once, when the program ends

### Requirement: Errors that run no Defers
After an error in a SetInt routine, and after an error in a run from the editor without the
debugger's module `blitz2:defaultdbug`, the open Defers MAY be left without running. The error
SHALL be reported, and the program SHALL end, as without a Defer.

#### Scenario: An error in a SetInt routine
- **WHEN** a program with an open Defer runs without the debugger and a SetInt routine raises an error
- **THEN** the error is reported as in a program without a Defer

### Requirement: The debugger goes through Defers in order
With the debugger an error without a handler SHALL stop the program at its place before any
Defer has run, and the program SHALL be able to go on from there as without Defers. A
deferred statement SHALL be shown with its source line when it runs, and a step SHALL stop
at it.

#### Scenario: Going on after an error
- **WHEN** a block executes a Defer, an error without a handler stops in the debugger, and the user skips the statement
- **THEN** the program goes on in the block, and the deferred statement runs at the end of the block

#### Scenario: Stepping
- **WHEN** the user steps over the end of a block with a Defer
- **THEN** the debugger stops at the deferred statement with its line

### Requirement: A Defer holds one call
The deferred statement SHALL be one call: of a Statement, of the operating system, of a
command or function of a library, or `Free` with an object. The result of a function SHALL
be dropped. Any other statement SHALL be a compile error at its line with the text
`Not allowed in Defer`; a call of a Function of the program MAY keep the error it gives as a
statement elsewhere. `Defer(` SHALL be a compile error with the text
`Defer with a variable list is not supported`.

#### Scenario: Functions of a library
- **WHEN** a Defer holds a numeric function and another a string function of a library, and the program builds strings behind the end of the block
- **THEN** both functions run at the end of the block, and the strings are right

#### Scenario: Allowed statements
- **WHEN** a program contains `Defer CloseFile 0`, `Defer Free BitMap 0`, `Defer MyCleanup{i}` and `Defer CloseLibrary_ *base`
- **THEN** it compiles

#### Scenario: Refused statements
- **WHEN** a Defer holds a Goto, Return, Pop, SetErr, ClrErr, ErrFail, Dim, End, If, a second Defer, a label or an assignment
- **THEN** the compiler reports `Not allowed in Defer` at its line

### Requirement: Where a Defer is refused
A Defer between SetInt and End SetInt SHALL be a compile error with the text `Defer not
allowed in SetInt`. In a line executed by the debugger it SHALL be refused with "Illegal
direct mode command". A Defer in a subroutine or procedure that a SetInt routine calls
SHALL leave the Defers of the interrupted program unchanged. In a Statement or Function its statement
SHALL run as elsewhere; in a subroutine it MAY never run.

#### Scenario: In an interrupt routine
- **WHEN** a SetInt block contains a Defer
- **THEN** the compiler reports `Defer not allowed in SetInt` at its line

#### Scenario: A subroutine called from an interrupt routine
- **WHEN** the main program has an open Defer and a SetInt routine calls a subroutine with a Defer
- **THEN** only the statement of the main program runs, once, at the end of its block

#### Scenario: A Statement called from an interrupt routine
- **WHEN** the main program has an open Defer and a SetInt routine calls a Statement with a Defer
- **THEN** the statement of the routine runs once for each call, at its end, and that of the main program once, at the end of its block

### Requirement: No memory for a Defer
A Defer of a Statement or Function that none of its own subroutines executes SHALL need no allocation, and
neither SHALL one of the main program in front of its first label that stands in no loop with a label. When any
other Defer cannot get memory for the Defer block of its call, it SHALL run its statement at once and then raise "Out of Memory!",
without changing what is registered.

#### Scenario: A deep recursion of a Statement
- **WHEN** a Statement with a Defer calls itself to depth 100
- **THEN** AllocMem is called for no Defer, and the statement runs once for each call, at its end

#### Scenario: An allocation fails in a recursion
- **WHEN** each call of a recursion by Gosub opens a file and executes a Defer that closes it, until an allocation for a Defer fails, and a handler outside takes the error
- **THEN** every file is closed, each once, when the handler starts

### Requirement: More Defers than there is room for
When a procedure or the main program needs more than 4000 places for its Defers, or the Defer blocks need more than half of
the 64 KB of the variable area, the compiler SHALL report `Too many Defers or SetErrs` at a Defer or SetErr.

#### Scenario: A subroutine with very many Defers
- **WHEN** a program has no Defer but 1000 in a subroutine, outside every block
- **THEN** the compiler reports `Too many Defers or SetErrs` at the first of them and writes no executable

### Requirement: Running Defers keeps results
The Defers that run at an end SHALL not change the result of a Function or the value of a
Select. A Return or Pop Gosub that runs a Defer MAY change the registers.

#### Scenario: A string result
- **WHEN** a Function returns a string and a Defer in it calls a Statement that builds strings, and the Function is called in `"abc"+f{1}`
- **THEN** the expression has the same value as without the Defer

#### Scenario: A numeric result
- **WHEN** a Function returns a number and a Defer in it calls a library command
- **THEN** the result is the same as without the Defer

#### Scenario: The value of a Select
- **WHEN** a Defer stands in a Select in front of its first Case
- **THEN** its statement runs at the first Case, and the Case that matches the value is taken

### Requirement: Defers work with the original libraries
A program compiled with the original `acidlibs` SHALL run its Defers at every end of a
block, a call and the program that is no error. The Defers that an error leaves MAY be
dropped without running there.

#### Scenario: A block with the CD's libraries
- **WHEN** a program with a Defer in a loop and in a subroutine is compiled with the CD's `acidlibs`
- **THEN** the statements run at the end of each pass and at the Return
