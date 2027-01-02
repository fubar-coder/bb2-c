# Spec Delta

## ADDED Requirements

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

### Requirement: More Defers than there is room for
When a procedure or the main program needs more than 4000 places for its Defers, or the Defer blocks need more than half of
the 64 KB of the variable area, the compiler SHALL report `Too many Defers or SetErrs` at a Defer or SetErr.

#### Scenario: A subroutine with very many Defers
- **WHEN** a program has no Defer but 1000 in a subroutine, outside every block
- **THEN** the compiler reports `Too many Defers or SetErrs` at the first of them and writes no executable

## REMOVED Requirements

### Requirement: Blocks around a For left without Pop For
**Reason**: no For stays open behind a Goto.
**Migration**: "A Goto out of a For ends the loop".

## MODIFIED Requirements

### Requirement: A Goto behind Pop Gosub or out of a Select without Pop
A Goto behind a Pop Gosub that leaves the block of the Gosub SHALL run none of the caller's
Defers: its blocks count as not left. It leaves what the For loops of the caller have on the stack, and a
Goto out of a Select in front of its first Case without Pop Select leaves the value of the Select. The Defers
that wait in the call MAY then run later, up to the end of the program, or never.

#### Scenario: Goto out of the caller's block
- **WHEN** a While executes a Defer and a Gosub, the subroutine executes `Pop Gosub` and a Goto to a label behind the While, and the program ends
- **THEN** the statement does not run at the Goto

### Requirement: Exits that do not run Defers
An `On..Goto` out of a block and an assembler jump SHALL run no Defer at the jump. They MAY leave
the Defers waiting, drop them, or let them run later in another call.

#### Scenario: A For left without Pop For
- **WHEN** a For loop in a subroutine executes a Defer and is left with On..Goto and without Pop For, its bounds are constants, and the subroutine returns, in a program without runtime error checking
- **THEN** the statement runs once, at the latest at the Return and not at the jump

#### Scenario: On..Goto out of an If, and a block behind it
- **WHEN** an If in a subroutine executes a Defer and is left with On..Goto, and an If behind it executes a Defer of its own
- **THEN** both statements run, each once, at the latest at the Return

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
