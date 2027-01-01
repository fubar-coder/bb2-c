# Spec Delta

## Purpose

Gives every warning and every error of the compiler a fixed number, so that a
message can be looked up on the site whatever its text says.

## ADDED Requirements

### Requirement: Every message of the compiler has a number
Every warning of the compiler SHALL have a number `BBW` and every error a
number `BBE`, each with three digits, from 001. A message that the compiler
composes (`Token Not Found : $1B01.`) SHALL have the number of its kind, and
so SHALL the text of a `CERR`. The messages about the command line and the
files of a run of blitz2-compiler, the editor's own messages and the runtime
errors of a compiled program SHALL have none.

#### Scenario: A composed message
- **WHEN** two sources use two tokens of libraries that are not loaded
- **THEN** both errors have the number `BBE005`, each with its own token in the text

#### Scenario: An argument error
- **WHEN** blitz2-compiler is started with an unknown option
- **THEN** its message has no number

### Requirement: A number keeps its meaning
A number SHALL never be given to another message. A new message SHALL get the
number behind the last one. The number of a message that no longer exists
SHALL stay unused, and the site SHALL say so.

#### Scenario: A message goes
- **WHEN** an error is removed from the compiler and another one is added
- **THEN** the new one has a number that no error had before

### Requirement: The console shows the number
blitz2-compiler SHALL print a message of the compiler as
`PLACE: warning NUMBER: TEXT` or `PLACE: error NUMBER: TEXT`, PLACE being the
file, with its line where there is one (`FILE:LINE`, else `FILE`). A warning that is an
error SHALL be an `error` with the number of the warning. Each message SHALL take exactly one
line and have this form, so that a tool can read it; no other line of output SHALL have it.

#### Scenario: A tool reads the output
- **WHEN** a source gives two warnings and an error, and the lines of the form `PLACE: warning NUMBER: TEXT` and `PLACE: error NUMBER: TEXT` are taken from the output
- **THEN** these are exactly the three messages

#### Scenario: A warning
- **WHEN** line 9 of `prog.bas` is a `Goto` out of a `For` loop that gives a warning
- **THEN** the console shows `prog.bas:9: warning BBW014: Goto out of a For loop without Pop For`

#### Scenario: An error
- **WHEN** line 2 of `prog.bas` has a syntax error
- **THEN** the console shows `prog.bas:2: error BBE010: Syntax Error`

### Requirement: The editor shows the number
The editor's message requester SHALL show the number of a message of the
compiler beside its button and the text as without a number. For a message of
the editor itself the place SHALL be empty.

#### Scenario: A compile error in the editor
- **WHEN** a source with a syntax error is compiled in the editor
- **THEN** the requester shows `Syntax Error` and `BBE010`, and the cursor is at the line of the error afterwards

#### Scenario: An error of the editor behind one of the compiler
- **WHEN** a compile error has been shown and then a file cannot be opened
- **THEN** the requester shows the editor's message and no number

### Requirement: The debugger shows the number
An error of a line that is typed in the debugger SHALL reach the debugger as
`NUMBER: TEXT`.

#### Scenario: An error in a typed line
- **WHEN** a line typed in the debugger creates a variable
- **THEN** the debugger shows `BBE131: Can't Create in Direct Mode`

### Requirement: The site documents every message
The site SHALL have a page of all warnings and a page of all errors. Each
message SHALL have an entry there with its number and text as the heading and
the number as the anchor, which says what triggers it and how to avoid or fix
it. A warning's entry SHALL name its option name. A test SHALL fail when a
message has no entry, an entry has no message, or number and text of the two
differ.

#### Scenario: A reader looks up a number
- **WHEN** a reader searches the site for `BBE042`
- **THEN** the entry of that error is found, and the link `#bbe042` of the page of errors leads to it

#### Scenario: A message without an entry
- **WHEN** an error is added to the compiler and the page of errors is not changed
- **THEN** the test fails and names the number and the text
