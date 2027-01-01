# Spec Delta

## REMOVED Requirements

### Requirement: Where a Defer is refused
**Reason**: A Defer is allowed in a SetInt routine and in what it calls; only direct mode still refuses one.
**Migration**: None. A source that compiled before still compiles; a Defer in a subroutine or procedure that a SetInt routine calls now runs its statement. The rule for direct mode is "A Defer in direct mode is refused".

## ADDED Requirements

### Requirement: A Defer in direct mode is refused
In a line executed by the debugger a Defer SHALL be refused with "Illegal
direct mode command".

#### Scenario: A line of the debugger
- **WHEN** the debugger executes a line with a Defer
- **THEN** it reports "Illegal direct mode command", and the Defers of the program are unchanged

### Requirement: Defers in a SetInt routine
A Defer between SetInt and End SetInt, and one in a subroutine or procedure that a SetInt
routine calls, SHALL run its statement when its block or call ends, at the latest at End SetInt.

#### Scenario: In the block of the routine
- **WHEN** a SetInt block executes a Defer outside every other block
- **THEN** its statement runs once in each run of the routine, at its end

#### Scenario: A procedure called from both
- **WHEN** the main program and a SetInt routine call the same Statement with a Defer
- **THEN** the statement runs once for each call

#### Scenario: A SetErr in the routine
- **WHEN** a SetInt block contains a SetErr
- **THEN** the compiler reports `SetErr not allowed in SetInt` at its line

### Requirement: An interrupt leaves the Defers of the program alone
A SetInt routine SHALL leave the Defers and handlers of the interrupted program unchanged, at
whatever instruction it comes, also when several SetInt routines interrupt one another.

#### Scenario: At every instruction
- **WHEN** a routine with Defers of its own interrupts a program behind each instruction while it adds and removes Defers and handlers
- **THEN** every statement of the program and of the routine runs as often as without the other

#### Scenario: Nested interrupts
- **WHEN** a SetInt routine with a Defer is interrupted by a second one with a Defer
- **THEN** each statement runs once, at the end of its own routine

### Requirement: An error in a SetInt routine ends its Defers
After an error in a SetInt routine the Defers of that routine MAY be dropped without running.
Those of the interrupted program SHALL stay as they were until the error is reported.

#### Scenario: The program goes on up to the report
- **WHEN** a program with runtime error checking has an open Defer and a SetInt routine with a Defer of its own raises an error
- **THEN** the error is reported as in a program without a Defer, and no statement of a Defer runs twice
