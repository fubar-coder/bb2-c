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

## MODIFIED Requirements

### Requirement: Exits that do not run Defers
A For left by Goto without Pop For SHALL count as still open: its Defers wait,
at the latest until the call ends. The next Defer, SetErr, ClrErr or end of a block outside
that loop in the same call MAY run them. An
`On..Goto` out of a block and an assembler jump MAY leave the Defers waiting, drop
them, or let them run later in another call.

#### Scenario: A For left without Pop For
- **WHEN** a For loop with constant bounds in a subroutine executes a Defer and is left with Goto and without Pop For, and the subroutine returns, in a program without runtime error checking
- **THEN** the statement runs once, at the Return and not at the Goto

#### Scenario: A For left open and a block behind it
- **WHEN** a For loop with constant bounds in a subroutine executes a Defer and is left with Goto and without Pop For, and an If behind it executes a Defer of its own, in a program without runtime error checking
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
other Defer cannot get memory for its entry, it SHALL run its statement at once and then raise "Out of Memory!",
without changing what is registered.

#### Scenario: A deep recursion of a Statement
- **WHEN** a Statement with a Defer calls itself to depth 100
- **THEN** AllocMem is called for no Defer, and the statement runs once for each call, at its end

#### Scenario: An allocation fails in a recursion
- **WHEN** each call of a recursion by Gosub opens a file and executes a Defer that closes it, until an allocation for a Defer fails, and a handler outside takes the error
- **THEN** every file is closed, each once, when the handler starts
