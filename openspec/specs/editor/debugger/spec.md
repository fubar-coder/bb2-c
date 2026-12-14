# editor/debugger Specification

## Purpose

Says what the debugger module `blitz2:defaultdbug` shows and does when a
program run from the editor with runtime error checking stops, steps,
traces or runs into a runtime error, so that a TED user can follow and
examine the program as with the debugger of Blitz Basic 2.

## Requirements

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

### Requirement: The window
The module SHALL open one window "Blitz Debugger" on the front screen,
as the original module of Blitz Basic 2.1: a row of the gadgets BRK, STP,
OVR, SKP, TRC, RUN, `<<`, `>>`, EXC and EVL, below it a text area of source
lines and a message line.

#### Scenario: Running
- **WHEN** a program runs from the editor and has not stopped
- **THEN** the window "Blitz Debugger" shows the gadget row BRK, STP, OVR, SKP, TRC, RUN, `<<`, `>>`, EXC, EVL

### Requirement: A help in the title
While the pointer is over a gadget of the row, the window's title SHALL
show a short help for that gadget after the title "Blitz Debugger"; when
the pointer leaves the gadgets or the window becomes inactive, the title
SHALL be "Blitz Debugger" again.

#### Scenario: Pointer over OVR
- **WHEN** the pointer moves over the gadget OVR
- **THEN** the window's title is "Blitz Debugger - OVR: step over procedures, Gosub and loops"

#### Scenario: Pointer leaves the gadgets
- **WHEN** the pointer moves from a gadget to the text area
- **THEN** the window's title is "Blitz Debugger"

### Requirement: The window's size
The window SHALL have a size gadget; its text area SHALL show as many
source lines as its height holds, at least one. While the program runs
and nothing was shown yet the window SHALL hold the gadget row only. A
stop, a step, a trace or an error SHALL show at least one source line and
the message line.

#### Scenario: A taller window
- **WHEN** the window is made taller with its size gadget at a stop
- **THEN** it shows more source lines around the shown statement

### Requirement: The source lines around the shown statement
At every stop, step, trace step and runtime error the window SHALL show
the source line of the statement that runs next in the middle of its text
area, with the lines before and after it from the editor's text above and
below as far as they fit, detokenised with the token names of the editor
and a literal character as its character. The statement's place in its
line SHALL be marked.

#### Scenario: Stop
- **WHEN** a program with the lines `a=1`, `Stop`, `b=2` runs from the editor
- **THEN** the window shows the line `b=2` marked as the current statement

#### Scenario: Runtime error
- **WHEN** a program `Dim a(5)`, `i=10`, `a(i)=1` runs into its error
- **THEN** the window shows the error message and the line `a(i)=1` marked

#### Scenario: Several statements in a line
- **WHEN** the program stops before the second statement of `a=1:b=2`
- **THEN** the line `a=1:b=2` is shown with `b=2` marked

#### Scenario: Context
- **WHEN** the window holds three source lines and the program stops at `b=2` of the lines `a=1`, `b=2`, `c=3`
- **THEN** the window shows `a=1`, `b=2` (marked), `c=3` in this order

### Requirement: A statement in an included file
A statement of an included file SHALL be shown as the editor's `Include`
line, without a mark and with the note "(in an included file)".

#### Scenario: Include
- **WHEN** a program stops at a statement of a file it includes with `Include`
- **THEN** the window shows the `Include` line with "(in an included file)" and no statement mark

### Requirement: An error brings the window forward
At a runtime error the module SHALL beep (DisplayBeep), bring its screen
to the front and activate its window.

#### Scenario: Error
- **WHEN** a program runs into a runtime error
- **THEN** the screen of the window "Blitz Debugger" is the front screen and the window is active

### Requirement: The end of the program
When the program ends normally the window SHALL show "End of Program" and
wait until the program is ended with Esc or the close gadget.

#### Scenario: End
- **WHEN** a program without an error ends
- **THEN** the window shows "End of Program" and the editor goes on after the close gadget

### Requirement: RUN, BRK, Esc and the close gadget
RUN SHALL let a stopped or tracing program go on; BRK SHALL stop a running
or tracing program before its next statement; Esc and the close gadget
SHALL end the program and return to the editor.

#### Scenario: BRK during a loop
- **WHEN** a program loops and BRK is pressed
- **THEN** the program stops and the window shows the line of the next statement

#### Scenario: Close gadget
- **WHEN** the close gadget is pressed at a stop
- **THEN** the program ends and the editor is idle again

### Requirement: STP and SKP
STP SHALL step into: it SHALL run the shown statement of a stopped program
and stop before the next one, also inside a procedure, a subroutine or a
loop, which the window then shows. SKP SHALL pass over the shown
statement without running it and stop before the next one.

#### Scenario: Two steps
- **WHEN** a program stopped before `a=1` of `a=1`, `b=2`, `c=3` gets two STP
- **THEN** the window shows `b=2`, then `c=3`

#### Scenario: Skip
- **WHEN** a program stopped before `a=5` of `a=5`, `b=a` gets SKP
- **THEN** the window shows `b=a`, and EVL `a` gives `0`

### Requirement: OVR
OVR SHALL step over: it SHALL run the shown statement of a stopped program
and stop at the next statement on the same or an outer level, so that a
procedure call, a Gosub subroutine and a For..Next loop started by the
shown statement run through without a stop.

#### Scenario: A subroutine is stepped over
- **WHEN** a program stopped at `Gosub sub` whose subroutine has three statements gets OVR
- **THEN** the program stops at the statement after the Gosub, not inside the subroutine

#### Scenario: A loop is stepped over
- **WHEN** a program stopped at the `For` line of a loop with two statements in its body gets OVR
- **THEN** the program stops at the first statement after `Next`

#### Scenario: An ordinary statement
- **WHEN** a program stopped before `a=1` of `a=1`, `b=2` gets OVR
- **THEN** the window shows `b=2`, as after STP

### Requirement: TRC
TRC SHALL run the program statement by statement and show each
statement's line as it runs, until BRK, RUN, a runtime error or the end
of the program.

#### Scenario: Trace and stop
- **WHEN** TRC is pressed on a loop and then BRK
- **THEN** the lines of the loop were shown in turn and the program is stopped at a statement of the loop

### Requirement: The history of executed statements
The module SHALL keep the last 1024 executed statements. At a stop `<<`
SHALL show the statement executed before the one shown, `>>` the one
after it, each with the source lines around it; a history entry SHALL be
marked differently from the current statement. `<<` at the oldest kept
statement and `>>` at the current statement SHALL show "AT END OF
BUFFER" and stay where they are. STP, OVR, SKP, TRC and RUN SHALL go on
from the current statement.

#### Scenario: Back and forward
- **WHEN** a program stopped after `a=1`, `b=2` before `c=3` gets `<<`, `<<`, `>>`
- **THEN** the window shows `b=2`, then `a=1`, then `b=2`, each marked as a history entry

#### Scenario: End of buffer forward
- **WHEN** `>>` is pressed while the current statement is shown
- **THEN** the window shows "AT END OF BUFFER" and the current statement

#### Scenario: End of buffer back
- **WHEN** `<<` is pressed while the oldest kept statement is shown
- **THEN** the window shows "AT END OF BUFFER" and that statement

### Requirement: EVL and EXC
EVL SHALL ask for an expression in a second small window "Evaluate...",
and Return there SHALL have it printed by the program in direct mode and
the result shown on the message line; EXC SHALL ask in a window
"Execute..." for a text, run it in direct mode and show any output or
error message. A request made while the program is stopped SHALL be
served at once and the program SHALL stay stopped; one made while it
runs SHALL be served before its next statement.

#### Scenario: Evaluate a variable
- **WHEN** a program stopped after `i=10` gets EVL `i`
- **THEN** the message line shows `10` and the program stays stopped

#### Scenario: Execute, then evaluate
- **WHEN** EXC `i=5` and then EVL `i` are entered at the stop
- **THEN** the message line shows `5`

#### Scenario: Direct mode error
- **WHEN** EVL names a variable the program does not have
- **THEN** the message line shows the compiler's message "Can't Create in Direct Mode" and the program stays stopped

### Requirement: A gadget without a function is shown disabled
A gadget of the module that has no function in a situation SHALL be shown
disabled (ghosted) there and SHALL do nothing when pressed.

#### Scenario: History while running
- **WHEN** the program runs
- **THEN** `<<`, `>>`, STP, OVR and SKP are disabled

### Requirement: The window follows the front screen
When the front screen changes while the module waits for input, the
module SHALL reopen its window in the same size on the new front screen.

#### Scenario: Program screen in front
- **WHEN** the program's own screen is in front at a stop
- **THEN** the window "Blitz Debugger" is open on that screen
