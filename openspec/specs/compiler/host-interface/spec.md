# compiler/host-interface Specification

## Purpose

Says what the compiler library leaves to the program that uses it (the
editor, the command-line compiler, the test programs): it has no user
interface, takes its settings as data and reports what happens, so that
each program shows it in its own way.

## Requirements

### Requirement: The compiler library has no user interface
The compiler library SHALL NOT open, draw or read a window, requester,
menu or screen, and SHALL NOT contain the texts or layouts of dialogs. The
build SHALL fail when the library refers to intuition.library or
graphics.library.

#### Scenario: A reference to Intuition
- **WHEN** a source of the compiler library calls a function of intuition.library
- **THEN** the build stops and names the reference

#### Scenario: Command-line compiler
- **WHEN** `blitz2-compiler` compiles a source
- **THEN** it does so without any dialog of the editor being part of the program

### Requirement: Settings are data
A host SHALL be able to read and set every compiler setting (the switches,
the buffer sizes, the library maximums, the residents, the CLI argument,
the executable's name) as data, without a dialog. Loading an `.xtra` file
and saving it without a change of a setting SHALL give the same bytes as
before this change, including the bits of a switch's word that have no
meaning to the compiler.

#### Scenario: Round trip
- **WHEN** an `.xtra` file is loaded and saved without a change of the settings
- **THEN** the written file is byte-identical to the one the previous build writes

#### Scenario: Cancel in the options
- **WHEN** the user changes switches, buffer sizes or residents in the Compiler Options and chooses CANCEL
- **THEN** the settings are those before the requester was opened

### Requirement: Errors and warnings are reported to the host
The compiler SHALL report each error and each enabled warning to the host
when it occurs, with its text and, if it has one, its line, and SHALL NOT
show it itself. Out of memory SHALL stay a returned status and no
reported error.

#### Scenario: Error in a compile from the editor
- **WHEN** a source with an error is compiled from the editor
- **THEN** the editor closes the STOP window, shows the message, and after OK the cursor is on the line of the error

#### Scenario: Error in a command-line compile
- **WHEN** the same source is compiled with `blitz2-compiler`
- **THEN** the message is printed on the console with file and line

### Requirement: The host can stop a compile
The host SHALL be able to request a stop at any time during a compile. The
compile SHALL end at the next statement as after an error, without a
message.

#### Scenario: STOP during a compile
- **WHEN** the user clicks STOP while a source is compiled
- **THEN** the compile ends, no message is shown, and the next compile works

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

### Requirement: Direct mode is a service of the compiler
While a program runs, the host SHALL be able to have one line compiled in
the context of that program: its variables, types and the locals of the
current procedure. The compiler SHALL return the address of the code or an
error text, and SHALL NOT take the debugger's trap or run the code itself.

#### Scenario: A line in the debugger
- **WHEN** a program is stopped in the debugger and the user executes a line that changes a variable
- **THEN** the variable has the new value when the program goes on

#### Scenario: An error in the line
- **WHEN** the line has a syntax error
- **THEN** the debugger shows the error's text and the program can go on

### Requirement: The host decides when the object buffers are too small
When a compile does not fit its buffers, the compiler SHALL ask the host
whether to enlarge the buffers and compile again, to make the buffers fit
the program, or to give up, and SHALL go on accordingly. A host without a
user SHALL be able to answer without a dialog.

#### Scenario: Enlarge
- **WHEN** a program overflows the object buffer in COMPILE & RUN and the user chooses "INCREASE 150% - RECOMPILE"
- **THEN** the source is compiled again with the larger buffers

#### Scenario: Cancel
- **WHEN** the user chooses to cancel the compile
- **THEN** the compile ends as after an error and the buffer sizes are unchanged

### Requirement: The state of a running program is protected
While a program runs, the compiler SHALL refuse every call that would
change the compiled program, its symbols or its buffers, and SHALL leave
them unchanged. Direct mode SHALL be available only while a program runs.

#### Scenario: Compile during a run
- **WHEN** the host asks for a compile while a program runs
- **THEN** the call reports that the compiler is busy, and the program and direct mode go on unchanged

#### Scenario: Direct mode without a program
- **WHEN** a line is handed over while no program runs
- **THEN** the host gets an error text and nothing is compiled
