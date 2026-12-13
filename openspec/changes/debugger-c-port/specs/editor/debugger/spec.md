# Spec Delta

## Purpose

Says what the debugger module `blitz2:defaultdbug` shows and does when a
program run from the editor with runtime error checking stops, steps,
traces or runs into a runtime error, so that a TED user can follow and
examine the program as with the debugger of Blitz Basic 2.

## ADDED Requirements

### Requirement: The module and its start
`blitz2:defaultdbug` SHALL be a program of this repository written in C,
loaded by the editor and started by `dhandlerlib` as today, on Kickstart
1.3 and later, on a 68000 and later CPUs. It SHALL use only what
`dhandlerlib` and `debuglib` offer a debugger module and SHALL need no
change of the compiler, TED or a library.

#### Scenario: Kickstart 1.3
- **WHEN** a program with a runtime error is run from the editor on an A500 with Kickstart 1.3 and 1 MB
- **THEN** the window "Blitz Debugger" opens and shows the line of the error

#### Scenario: Results unchanged
- **WHEN** the change is built with the prev build of the commit before it
- **THEN** executables, the files TED writes, `acidlibs`, `deflibs` and every library file are byte-identical

### Requirement: The window and its sizes
The module SHALL open a window "Blitz Debugger" on the front screen in
three sizes as `dhandler.bb2`: tiny (top right, while the program runs),
small (one text area and the gadget row) and big (a larger text area).
A stop, a step, a trace or an error SHALL show at least the small window.
Gadgets that do not fit the screen width SHALL be left out as in
`dhandler.bb2`.

#### Scenario: Running
- **WHEN** a program runs from the editor and has not stopped
- **THEN** the tiny window shows the gadgets END and STOP

#### Scenario: A stop
- **WHEN** the program stops
- **THEN** the small or big window is open with the gadget row END, STOP, RUN, STEP, TRACE, `<<`, `>>`, SHOW ALL/SHOW LEVEL, EVALUATE/EXECUTE and the input field

### Requirement: The current line is shown
At every stop, step, trace step and runtime error the window SHALL show
the source line of the statement that runs next, detokenised with the
token names of the editor, a literal character as its character, and
the statement's place in the line marked. A line in an included file
SHALL be shown as the editor's `Include` line, without a mark and with the note "(in an included file)".

#### Scenario: Stop
- **WHEN** a program with the lines `a=1`, `Stop`, `b=2` runs from the editor
- **THEN** the window shows the line `b=2` as the current line

#### Scenario: Runtime error
- **WHEN** a program `Dim a(5)`, `i=10`, `a(i)=1` runs into its error
- **THEN** the window shows the error message and the line `a(i)=1`

#### Scenario: Several statements in a line
- **WHEN** the program stops before the second statement of `a=1:b=2`
- **THEN** the line `a=1:b=2` is shown with `b=2` marked

### Requirement: The end of the program
When the program ends normally the window SHALL show "End of Program" and
wait for END, as today.

#### Scenario: End
- **WHEN** a program without an error ends
- **THEN** the window shows "End of Program" and the editor goes on after END

### Requirement: RUN, STOP, END
RUN SHALL let a stopped program go on; STOP SHALL stop a running or
tracing program before its next statement; END SHALL end the program and
return to the editor.

#### Scenario: STOP during a loop
- **WHEN** a program loops and STOP is pressed
- **THEN** the program stops and the window shows the line of the next statement

#### Scenario: END
- **WHEN** END is pressed at a stop
- **THEN** the program ends and the editor is idle again

### Requirement: STEP
STEP SHALL run the shown statement of a stopped program and stop before
the next one, which the window then shows; with SHOW LEVEL the next one
is the next statement at the same or an outer level.

#### Scenario: Two steps
- **WHEN** a program stopped before `a=1` of `a=1`, `b=2`, `c=3` gets two STEPs
- **THEN** the window shows `b=2`, then `c=3`

### Requirement: TRACE
TRACE SHALL run the program statement by statement and show each
statement's line as it runs, until STOP, END, a runtime error or the end
of the program; with SHOW LEVEL only the statements at the level at which
TRACE was pressed or an outer one are shown.

#### Scenario: Trace and stop
- **WHEN** TRACE is pressed on a loop and then STOP
- **THEN** the lines of the loop were shown in turn and the program is stopped at a statement of the loop

### Requirement: The history of executed statements
The module SHALL keep the last 1024 executed statements. At a stop `<<`
SHALL show the statement executed before the one shown, `>>` the one
after it; the shown history entry SHALL be marked differently from the
current statement. `>>` past the current statement SHALL show "AT END OF
BUFFER". RUN, STEP and TRACE SHALL go on from the current statement.

#### Scenario: Back and forward
- **WHEN** a program stopped after `a=1`, `b=2` before `c=3` gets `<<`, `<<`, `>>`
- **THEN** the window shows `b=2`, then `a=1`, then `b=2`, each marked as a history entry

#### Scenario: End of buffer
- **WHEN** `>>` is pressed while the current statement is shown
- **THEN** the window shows "AT END OF BUFFER"

### Requirement: SHOW LEVEL
The toggle SHOW ALL/SHOW LEVEL SHALL choose whether STEP and TRACE stop at
every statement (SHOW ALL, the default) or only at statements that are
not inside a For..Next loop, a Gosub subroutine or a procedure entered
after the level was taken (SHOW LEVEL). The level SHALL be taken at the
stop where STEP or TRACE is pressed.

#### Scenario: A subroutine is stepped over
- **WHEN** SHOW LEVEL is on and STEP is pressed at `Gosub sub` whose subroutine has three statements
- **THEN** the program stops at the statement after the Gosub, not inside the subroutine

#### Scenario: A loop is stepped over
- **WHEN** SHOW LEVEL is on and STEP is pressed at a `For` line of a loop with two statements in its body
- **THEN** the program stops at the first statement after `Next`

### Requirement: EVALUATE and EXECUTE
With the toggle on EVALUATE, Return in the input field SHALL have the
typed expression printed by the program in direct mode and the result
shown in the window; with EXECUTE the typed text SHALL be run in direct
mode and any output or error message shown. A request made while the
program is stopped SHALL be served at once and the program SHALL stay
stopped; one made while it runs SHALL be served before its next
statement.

#### Scenario: Evaluate a variable
- **WHEN** a program stopped after `i=10` gets EVALUATE `i`
- **THEN** the window shows `10` and the program stays stopped

#### Scenario: Execute, then evaluate
- **WHEN** EXECUTE `i=5` and then EVALUATE `i` are entered at the stop
- **THEN** the window shows `5`

#### Scenario: Direct mode error
- **WHEN** EVALUATE names a variable the program does not have
- **THEN** the window shows the compiler's message "Can't Create in Direct Mode" and the program stays stopped

### Requirement: A gadget without a function is shown disabled
A gadget of the module that has no function in a situation SHALL be shown
disabled (ghosted) there and SHALL do nothing when pressed.

#### Scenario: History while running
- **WHEN** the program runs and the small window is open
- **THEN** `<<` and `>>` are disabled

### Requirement: The window follows the front screen
When the front screen changes while the module waits for input, the
module SHALL reopen its window in the same size on the new front screen,
as `dhandler.bb2` does.

#### Scenario: Program screen in front
- **WHEN** the program's own screen is in front at a stop
- **THEN** the window "Blitz Debugger" is open on that screen
