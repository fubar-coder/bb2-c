# Spec Delta

## MODIFIED Requirements

### Requirement: List headers come from buckets
memlib SHALL keep the list headers of procedure-local memory in buckets of a fixed number of entries, in every program whose procedures use memlib's lists: those of the original compiler. A procedure entry SHALL take a free entry of the existing buckets without calling exec, and SHALL allocate a new bucket from exec only when every bucket is full.

#### Scenario: A loop of calls at one depth
- **WHEN** a program calls a procedure with a local string 2000 times in a loop
- **THEN** exec's AllocMem is called for no list header after the first call

#### Scenario: A deep recursion
- **WHEN** a procedure of a program compiled with the original compiler recurses to depth n with buckets of k entries
- **THEN** exec allocates at most ceil(n/k) buckets for the headers, plus the global list's

### Requirement: Empty buckets go back to the system
When a procedure exit leaves the last two buckets empty, memlib SHALL free the last one, so that at most two empty buckets stay allocated while the program runs.

#### Scenario: The recursion goes back
- **WHEN** a recursion of depth 40 with buckets of 8 entries, in a program compiled with the original compiler, returns to depth 1
- **THEN** at most two empty buckets are still allocated

#### Scenario: Calls at a bucket boundary
- **WHEN** such a program calls and returns repeatedly so that the depth moves across the boundary of two buckets
- **THEN** no bucket is allocated or freed on these calls after the first time

## ADDED Requirements

### Requirement: A call frees its local memory
The memory that a Statement or Function allocates for its local strings, arrays, Lists and
NewTypes and for its string parameters SHALL be free when the call ends, whatever other
procedures stand in the source and in which order.

#### Scenario: Two procedures with a local array
- **WHEN** two Statements with the same body dimension a local array, and each is called once
- **THEN** after each call as much memory is free as before it

#### Scenario: An array in the main program first
- **WHEN** the main program dimensions an array in front of a Function that dimensions a local one
- **THEN** after a call of the Function as much memory is free as before it

#### Scenario: Every way out
- **WHEN** a procedure with a local string ends with `Statement Return`, `Function Return`, `AsmExit` or at its end
- **THEN** the memory is free and the result of a Function is unchanged

### Requirement: Local memory of a library command belongs to the calling procedure
Memory that a library command allocates as local memory SHALL be freed when the procedure
that contains the command ends, in every procedure that uses the command.

#### Scenario: The second procedure
- **WHEN** two Statements each call a command of a library that allocates local memory and does not free it
- **THEN** after a call of either as much memory is free as before it

### Requirement: A procedure without local memory pays nothing
A procedure that allocates no local memory and calls no library command that may do so SHALL
contain no code for it. Its code SHALL not depend on which library an earlier or later part
of the source uses first.

#### Scenario: Only global strings
- **WHEN** a Statement only assigns global strings
- **THEN** a call adds and removes no entry for local memory

#### Scenario: The order of two definitions
- **WHEN** two Functions with the same body use `String$` in an expression, and their definitions are swapped
- **THEN** neither has code for local memory in either order

### Requirement: Local memory is freed behind the Defers of its call
The local memory of a call SHALL be usable in every Defer of this call and be freed behind
them, before a Defer of a call further out runs. This SHALL hold at the end of the call, at an
error, at End and after Ctrl-C.

#### Scenario: A command that frees in a Defer
- **WHEN** an outer procedure gets local memory from a library command and defers the command that frees it, and an inner procedure with local memory raises an error that a handler takes
- **THEN** the deferred command frees the memory without an error, and the handler gets the message of the first error

#### Scenario: A failing Defer
- **WHEN** a Defer of a procedure with a local string fails at the end of the procedure
- **THEN** the memory of the string is free when the handler starts

### Requirement: Local memory in a SetInt routine
A procedure with local memory that a SetInt routine calls SHALL get and free its memory as in
the main program, and the local memory of the interrupted procedures SHALL stay unchanged, at
whatever instruction of the program outside exec the interrupt comes.

#### Scenario: At every instruction
- **WHEN** such a routine interrupts calls of procedures with local memory behind each instruction outside the ROM
- **THEN** no memory is lost and every local string keeps its value

#### Scenario: An error in the routine
- **WHEN** a procedure with local memory raises an error inside a SetInt routine in a program with runtime error checking
- **THEN** the error is reported and nothing stays allocated after the end of the program

### Requirement: No memory for the entry of a call
When a procedure call cannot get memory for its entry, "Out of Memory!" SHALL be raised and
the local memory of the calls around it SHALL be freed as after any other error.

#### Scenario: A deep recursion
- **WHEN** a procedure with local memory recurses until an allocation for an entry fails, and a handler takes the error
- **THEN** the local memory of all calls is free in the handler and global strings have their values

### Requirement: Entries stay reserved for later calls
The memory for the entries of a program SHALL be used again by later calls and MAY stay
allocated until the program ends.

#### Scenario: The same recursion again
- **WHEN** a recursion of depth 40 runs twice
- **THEN** exec is called for no entry in the second run

### Requirement: Local memory works with the original libraries
A program compiled with the original `acidlibs` SHALL free the local memory of a call at its
end. After an error that a handler takes it MAY keep that of the abandoned procedures until
the program ends.

#### Scenario: A local array with the CD's libraries
- **WHEN** a program with two procedures that dimension a local array is compiled with the CD's `acidlibs`
- **THEN** after a call of either as much memory is free as before it
