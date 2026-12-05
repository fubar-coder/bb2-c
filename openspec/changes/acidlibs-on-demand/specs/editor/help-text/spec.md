# editor/help-text

## Purpose

Where the help text that the Help key shows in TED's screen title comes
from, the call between TED-C and the compiler that fetches it from a
library file, and what is shown when it cannot be fetched; so that each
side works with the other side's original.

## ADDED Requirements

### Requirement: TED-C announces the help call and uses it for an empty help text
TED-C SHALL announce in its editor services table a place for the
compiler's help call. When the Help key finds a token whose help text in
the token list is empty and the compiler has filled in the call, TED-C
SHALL ask the compiler for the token's help text and show it in the
screen title exactly as it shows a help text from the token list. A token
whose help text is in the list SHALL be shown from the list without the
call.

#### Scenario: A library token under blitz2-c
- **WHEN** the cursor is on `NPrint` in TED-C under blitz2-c and Help is pressed
- **THEN** the title shows the name and the help text as with the previous blitz2-c and TED-C (`ted_ab` script 27-help)

#### Scenario: The original compiler
- **WHEN** TED-C runs under the original blitz2 2.10
- **THEN** the call stays unset and the help texts come from the token list as before

### Requirement: The compiler fills in the call only for an editor that announces it
blitz2-c SHALL fill in the help call only when the editor announces it,
before the libraries are loaded, and SHALL then keep the library headers
without their help texts (compiler/library-loading). With the original
TED, the edstub without the announcement or `ab3cli` it SHALL change
nothing in the editor's table.

#### Scenario: The original TED under blitz2-c
- **WHEN** the original TED 1.1 runs under blitz2-c and Help is pressed on a library token
- **THEN** the title shows the name and the help text from the token list (`ted_ab_originals`, pair R5-Rc of 27-help unchanged)

### Requirement: A help text that cannot be read
The compiler's help call SHALL read the help text from the library file
without keeping it; it SHALL return nothing when the file cannot be
opened, has changed since the libraries were loaded, cannot be read or
memory runs out. TED-C SHALL then show the name alone, as for a token
with an empty help text, without a requester or another message.

#### Scenario: The library file was removed
- **WHEN** `acidlibs` is renamed after the start and Help is pressed on a token of `acidlibs`
- **THEN** the title shows the token's name and no help text, and the editor goes on
