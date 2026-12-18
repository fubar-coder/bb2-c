## MODIFIED Requirements

### Requirement: The host runs the compiled program
The compiler library SHALL NOT start the compiled program. It SHALL
describe the last compiled program to the host: its address, length and
entry, and whether the source asked to close the editor (`CloseEd`) or to
have no console (`NoCli`). It SHALL report that there is no program when the
last compile failed or the buffers were replaced since. Running a program
from the editor SHALL behave as before: stack size, CLI argument, current
directory, console and debugger; PANIC as in "PANIC ends a running program".

#### Scenario: RUN without a new compile
- **WHEN** a program was compiled and run, and the user chooses RUN
- **THEN** it runs again without a compile

#### Scenario: No program
- **WHEN** the last compile ended with an error and the user chooses RUN
- **THEN** nothing is started

#### Scenario: PANIC during a run
- **WHEN** the user clicks PANIC while a program runs
- **THEN** the program ends or its process is removed, and the editor is usable again

## ADDED Requirements

### Requirement: PANIC ends a running program
PANIC SHALL first ask a program that runs with the debugger to end itself;
the program then ends at its next statement with its normal end, as after
the debugger's own end. While it waits, the editor SHALL show that it waits
for the program's end. The editor SHALL remove the program's process when
the program has not begun to end after about two seconds, when the user
clicks PANIC again while it waits, or at once when the program runs without
the debugger. It SHALL NOT remove a program that has begun to end.

#### Scenario: PANIC with the debugger
- **WHEN** the user clicks PANIC while a program with the debugger runs, or is stopped in the port's debug module, and it opened a screen and a file
- **THEN** the program ends within the wait, its screen is closed, the file can be opened for writing again, and the next run works

#### Scenario: PANIC with a program that does not reach its next statement
- **WHEN** the user clicks PANIC while a program with the debugger waits in one statement that does not return within two seconds
- **THEN** the editor shows that it waits, removes the program's process after about two seconds, and is usable again

#### Scenario: PANIC again while the editor waits
- **WHEN** the user clicks PANIC a second time while the editor waits for the program's end
- **THEN** the program's process is removed at once and the editor is usable again

#### Scenario: PANIC without the debugger
- **WHEN** the user clicks PANIC while a program without the debugger runs
- **THEN** the program's process is removed at once and the editor is usable again
