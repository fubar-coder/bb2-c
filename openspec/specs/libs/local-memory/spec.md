# libs/local-memory Specification

## Purpose
Defines how memlib provides and returns the memory of procedure-local lists in Blitz programs: when exec is called, how much memory may stay allocated while the program runs, and what the end of the program frees.

## Requirements

### Requirement: List headers come from buckets
memlib SHALL keep the list headers of procedure-local memory in buckets of a fixed number of entries. A procedure entry SHALL take a free entry of the existing buckets without calling exec, and SHALL allocate a new bucket from exec only when every bucket is full.

#### Scenario: A loop of calls at one depth
- **WHEN** a program calls a procedure with a local string 2000 times in a loop
- **THEN** exec's AllocMem is called for no list header after the first call

#### Scenario: A deep recursion
- **WHEN** a procedure recurses to depth n with buckets of k entries
- **THEN** exec allocates at most ceil(n/k) buckets for the headers, plus the global list's

### Requirement: Empty buckets go back to the system
When a procedure exit leaves the last two buckets empty, memlib SHALL free the last one, so that at most two empty buckets stay allocated while the program runs.

#### Scenario: The recursion goes back
- **WHEN** a recursion of depth 40 with buckets of 8 entries returns to depth 1
- **THEN** at most two empty buckets are still allocated

#### Scenario: Calls at a bucket boundary
- **WHEN** a program calls and returns repeatedly so that the depth moves across the boundary of two buckets
- **THEN** no bucket is allocated or freed on these calls after the first time

### Requirement: The end of the program frees everything
The library finit and the token that frees all memory SHALL free every bucket and every memory block of every list, also when lists were left open by a runtime error, SetErr or the debugger.

#### Scenario: A runtime error inside a recursion
- **WHEN** a program raises a runtime error at depth 10 of a recursion and ends
- **THEN** all memory memlib took from exec has been freed

### Requirement: Programs see no other change
The procedure entry and exit SHALL keep their register contracts and results. A Blitz program SHALL see the same values and output as before; only the time and the moment memory goes back to the system change.

#### Scenario: The library tests
- **WHEN** the library tests of memlib run against the port
- **THEN** every case, including the KEEPS cases of newmem and freelast, is the same as before the change

#### Scenario: The benchmark
- **WHEN** the perf benchmark `bproc.pstr` runs
- **THEN** it is clearly below the original's value (the prototype of the simpler pool measured about 7800 against 10038)

### Requirement: A caught error frees abandoned local memory
When a SetErr handler takes a runtime error, the local memory of every
procedure the error left SHALL be freed before the first statement of the
handler, without a new allocation. Global memory SHALL stay unchanged. This
SHALL hold with and without runtime error checking.

#### Scenario: An error in a recursion
- **WHEN** an error occurs at depth 10 of a procedure with a local string and a handler takes it
- **THEN** inside the handler the blocks of the ten calls are free, and a global string has its value

#### Scenario: Unable to free global memory
- **WHEN** a global free inside a procedure raises "Unable to Free Memory" and a handler takes it
- **THEN** the local memory of the procedure is free inside the handler

#### Scenario: Repeated errors
- **WHEN** a loop calls such a procedure 100 times and its handler takes the error each time
- **THEN** the allocated memory after the last pass is that after the first

### Requirement: A caught "Out of Memory!" keeps global memory
When a handler takes "Out of Memory!" from a local allocation, a global
allocation or a procedure entry, global memory SHALL stay allocated and usable,
and later allocations SHALL work. Without a handler the program SHALL report the
error and free all memory as before.

#### Scenario: A global allocation fails inside a procedure
- **WHEN** a global allocation fails in a procedure with local memory and a handler takes the error
- **THEN** the procedure's local memory is free, global strings have their values, and the next procedure call works

#### Scenario: A procedure entry fails
- **WHEN** the entry of a nested procedure cannot get memory for its list and a handler takes the error
- **THEN** the lists of the callers are freed and global memory is unchanged

#### Scenario: No handler
- **WHEN** an allocation fails and no handler is registered
- **THEN** the error is reported and nothing stays allocated after the end
