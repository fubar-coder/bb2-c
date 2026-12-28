# compiler/library-loading Specification

## Purpose

What of the library files `acidlibs` and `deflibs` blitz2 keeps in
memory, when it reads a library's code from the file, how it deals with
the file and with out of memory, and that none of it changes what a
compile produces.

## Requirements

### Requirement: Only the headers of acidlibs stay resident
After the start and between compiles, blitz2 SHALL keep of every library
in `acidlibs` only its header (structure, token table, max-info block)
and where its code and relocations lie in the file.

#### Scenario: Start without a source
- **WHEN** blitz2 has started with `acidlibs` and `deflibs` and shows the editor
- **THEN** no code of an `acidlibs` library other than the `LIBF_CONSTOK` ones is in memory

### Requirement: Some library code stays resident
The code SHALL stay resident for a library that constant evaluation runs
in place (flag `LIBF_CONSTOK`), for the libraries of `deflibs`, for the
compiler's own library and for the userlibs of `blitz2:userlibs/`.

#### Scenario: Constant evaluation
- **WHEN** a constant expression calls a routine of a `LIBF_CONSTOK` library during the compile
- **THEN** the routine runs from memory without a read of the file

### Requirement: The library file format stays
The library files SHALL be read in their existing format; no library
file is written, converted or required in another layout.

#### Scenario: The original's acidlibs
- **WHEN** blitz2-c starts with the `acidlibs` of the CD
- **THEN** it loads and compiles with it as before

### Requirement: A used library's code is read at compile time
The first use of an `acidlibs` library in a compile pass SHALL read its
code and relocations from the library file. Nothing read SHALL serve the
next compile or the next pass of the same compile ("make smallest code",
the retry after "Not Enough Object Memory"): they read again.

#### Scenario: Two compiles
- **WHEN** a program that uses a library is compiled twice
- **THEN** both compiles read that library's code from the file

### Requirement: Direct mode after a compile
What the direct mode and the calculator need of the libraries the
compiled program uses SHALL be available after the compile; a further
read of the file SHALL happen only for code that was not copied into the
program (the error check area without runtime error checking, a library
area that ran full).

#### Scenario: Direct mode after a run
- **WHEN** a program is compiled and run from the editor and a direct mode line calls a command of a library the program uses
- **THEN** the line compiles and runs as with the previous blitz2

### Requirement: The results do not depend on where the code comes from
Every executable, every program run from the editor, every resident and
every file TED writes SHALL be byte-identical to what the previous blitz2
produces from the same source and options, with and without runtime
error checking and with "make smallest code", apart from the differences
a change names as intended (`PREV_INTENDED`).

#### Scenario: The prev comparison
- **WHEN** `ctest --preset all` runs with the `prev` build of the commit before the change
- **THEN** the corpus, the CD corpus, the compiler tests, `ted_ab` and the site examples report no difference that the change does not name as intended

### Requirement: The library file is open only during a compile
blitz2 SHALL open a library file at the first read of a compile and close
it when the compile ends, also when it ends with an error or is stopped.
A read outside a compile (direct mode, help text) SHALL open and close
the file itself.

#### Scenario: Compile ended by an error
- **WHEN** a compile that has read a library ends with a syntax error
- **THEN** the library file is closed

### Requirement: A missing, changed or unreadable library file
Before the first read of a compile blitz2 SHALL check that the file's
size and date are those it had when the libraries were loaded. If the
file cannot be opened, has changed, or a read returns less than asked,
the compile SHALL end with an error that names the file, at the line
that needed the library; the editor SHALL stay usable and RELOAD ALL
LIBS SHALL load the file again.

#### Scenario: The file was deleted after the start
- **WHEN** `acidlibs` is renamed after the start and a program is compiled
- **THEN** the compile ends with the error for a library file that cannot be opened, and the cursor is on the line that used the first library

#### Scenario: The file was replaced after the start
- **WHEN** `acidlibs` is replaced by a file of another size or date after the start and a program is compiled
- **THEN** the compile ends with the error for a changed library file, and after RELOAD ALL LIBS the same compile succeeds

### Requirement: Out of memory while reading a library
If the memory for a library's code or for the relocations kept for the
compile cannot be allocated, the compile SHALL end with the error "Out of
Memory" at the line that used the library, without a retry.

#### Scenario: No memory for the code
- **WHEN** a compile uses a library and the allocation for its code fails
- **THEN** the compile ends with "Out of Memory" and the editor stays usable

### Requirement: Help texts are not kept
The headers of `acidlibs` and `deflibs` SHALL be kept without their help
texts (the help call, editor/help-text, fetches them from the file). A
`LIBF_CONSTOK` library and a library whose header offsets cannot be
mapped SHALL be kept as in the file. One test option of the headless
editor SHALL turn the compaction off, so that a compile with the headers
as in the file stays testable.

#### Scenario: Start
- **WHEN** blitz2-c starts
- **THEN** the help texts of the `acidlibs` and `deflibs` tokens are not in memory, and the names are

#### Scenario: The test option
- **WHEN** blitz2-c starts under the headless editor with the option that turns the compaction off
- **THEN** the token list holds the help texts as in the file, and a compile gives the same results

### Requirement: The token list keeps its layout
The token list SHALL keep its layout (`next`, number, name, help text,
even) for every reader (TED, the debugger, `debuglib`); a help text left
out is the empty string.

#### Scenario: The debugger
- **WHEN** a program compiled stops in `defaultdbug`
- **THEN** the debugger shows the token names of the source lines as before

### Requirement: defaultdbug is loaded at the first compile that needs it
`Blitz2:defaultdbug` SHALL NOT be loaded when blitz2 starts. It SHALL be
loaded at the first compile that needs it (one that does not create an
executable) and stay loaded afterwards. A CREATE EXECUTABLE SHALL NOT
load it. A file that cannot be loaded SHALL leave the compile without
the debugger, without a message, as the start did before; the next
compile that needs it SHALL try again. The compiled programs SHALL stay
byte-identical.

#### Scenario: Start
- **WHEN** blitz2 has started and shows the editor
- **THEN** `defaultdbug` is not in memory

#### Scenario: The first COMPILE & RUN
- **WHEN** the first compile after the start is a COMPILE & RUN with the debugger
- **THEN** `defaultdbug` is loaded at that compile, the debugger works, and a second compile does not load it again

#### Scenario: CREATE EXECUTABLE first
- **WHEN** the first compile after the start is a CREATE EXECUTABLE
- **THEN** `defaultdbug` is not loaded and the executable is byte-identical to the previous build's

#### Scenario: defaultdbug missing
- **WHEN** `Blitz2:defaultdbug` cannot be loaded and a compile needs it
- **THEN** the program runs without the debugger and no message is shown, as after the start before; a later compile after the file is restored loads it
