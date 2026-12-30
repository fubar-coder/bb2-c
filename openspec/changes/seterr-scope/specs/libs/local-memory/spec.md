# Spec Delta

## ADDED Requirements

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
