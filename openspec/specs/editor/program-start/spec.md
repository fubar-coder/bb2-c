# editor/program-start Specification

## Purpose

Says how Blitz Basic 2 is started in the port: the small program `blitz2`
runs the editor with the compiler linked in, or the command-line
compiler, so that the user starts and leaves BB2 as with BB2 2.10.

## Requirements

### Requirement: blitz2 starts the editor with the compiler
Started from the CLI with at most a file name, or from the Workbench
(its own icon or a project icon), `blitz2` SHALL run `Blitz2:ted`, the
editor with the compiler linked in, which SHALL behave as BB2 2.10 does
at start: the version requester, the file loaded into the editor.

#### Scenario: CLI start with a file
- **WHEN** `Blitz2:blitz2 prog.bb2` is run in a shell
- **THEN** the editor opens with the version requester, and after "OKEE DOKEE" `prog.bb2` is in the editor

#### Scenario: Workbench start with a project icon
- **WHEN** a project icon whose default tool is `Blitz2:blitz2` is opened from the Workbench
- **THEN** the editor opens with that project loaded, as from BB2 2.10

### Requirement: The shell waits for the editor
`blitz2` SHALL return only when the program it runs has ended, with
that program's return code; it SHALL pass the argument line on
unchanged and SHALL run the program in its own process.

#### Scenario: Shell returns when the editor ends
- **WHEN** `Blitz2:blitz2` is run in a shell and the user quits the editor
- **THEN** the shell prompt comes back only then, and `$RC` is the editor's return code

### Requirement: Kickstart 1.3 and later
`blitz2`, `ted` and `blitz2-compiler` SHALL start from the CLI and from
the Workbench on Kickstart 1.3 and on Kickstart 2.0 and later, using
only calls that Kickstart 1.3 has.

#### Scenario: A500 with Kickstart 1.3
- **WHEN** `Blitz2:blitz2` is started on a 68000 with Kickstart 1.3
- **THEN** the editor opens and a program compiles and runs from it

### Requirement: The programs are found in Blitz2:
`blitz2` SHALL load the program it runs from `Blitz2:`. When that file
cannot be loaded, it SHALL print a message naming the file on the
console (CLI start only) and end with return code 20.

#### Scenario: ted missing
- **WHEN** `Blitz2:ted` does not exist and `Blitz2:blitz2` is run in a shell
- **THEN** the console names `Blitz2:ted`, and the return code is 20

### Requirement: The stack of compiled programs
A program run from the editor (COMPILE & RUN, RUN) SHALL get the stack
size of the start of `blitz2`: the CLI's stack, or the stack in the
icon `blitz2.info` from the Workbench, as in BB2 2.10.

#### Scenario: Stack from the icon
- **WHEN** `blitz2` is started from its icon with a stack of 20000 bytes and a program is run from the editor
- **THEN** the program's process has a stack of 20000 bytes

### Requirement: blitz2 runs the command-line compiler
Started from the CLI with an argument line whose first argument begins
with `-`, `blitz2` SHALL run `Blitz2:blitz2-compiler` with the same
argument line instead of the editor.

#### Scenario: Compiler options
- **WHEN** `Blitz2:blitz2 -s prog.bb2 -e RAM:prog` is run
- **THEN** no editor opens, `RAM:prog` is written as by `blitz2-compiler -s prog.bb2 -e RAM:prog`, and the return code is the compiler's

### Requirement: The structure changes no result
Running the compiler from the editor, from `blitz2-compiler` or from the
test programs SHALL write the same executables as before this change;
the files TED writes and all library files SHALL stay byte-identical.

#### Scenario: Corpus before and after
- **WHEN** the corpus, the CD sources and the compiler tests are compiled with the build before this change and with the build after it
- **THEN** every executable is byte-identical
