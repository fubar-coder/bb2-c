# editor/help-text Specification

## Purpose

Where the help text that the Help key shows in TED's screen title comes
from, the call of TED into the compiler that fetches it from a library
file, and what is shown when it cannot be fetched.

## Requirements

### Requirement: TED asks the compiler for an empty help text
TED's Help key SHALL, for a token whose help text in the token list is
empty, call `b2_helptext` of the compiler interface (`b2api.h`) with the
token, a buffer and its size, and show the returned text in the screen
title exactly as it shows a help text from the token list. A token whose
help text is in the list SHALL be shown from the list without the call.

#### Scenario: A library token
- **WHEN** the cursor is on `NPrint` in TED-C and Help is pressed
- **THEN** the title shows the name and the help text as with the previous blitz2-c and TED-C (`ted_ab` script 27-help, and `ted_ab_originals` 27-help against the original unchanged)

#### Scenario: A token with a help text in the list
- **WHEN** Help is pressed on a token whose help text is in the token list
- **THEN** the title shows it from the list and `b2_helptext` is not called

### Requirement: The compiler returns the help text of a library token
`b2_helptext(h, token, buf, size)` SHALL read the help text of a token of
`acidlibs` or `deflibs` from the library file without keeping it, copy
it into `buf` (at most `size` bytes) and return its length. It SHALL open
and close the file itself and SHALL work after RELOAD ALL LIBS. It SHALL
return 0 when the file cannot be opened, has changed since the libraries
were loaded, cannot be read or memory runs out.

#### Scenario: After RELOAD ALL LIBS
- **WHEN** RELOAD ALL LIBS has run and `b2_helptext` is called for a library token
- **THEN** it returns the help text of the file

### Requirement: A help text that cannot be read
When `b2_helptext` returns 0, TED SHALL show the name alone, as for a
token with an empty help text, without a requester or another message.

#### Scenario: The library file was removed
- **WHEN** `acidlibs` is renamed after the start and Help is pressed on a token of `acidlibs`
- **THEN** the title shows the token's name and no help text, and the editor goes on

#### Scenario: The file was replaced after the start
- **WHEN** `acidlibs` is replaced by a file of another size or date after the start and Help is pressed on a token of `acidlibs`
- **THEN** the title shows the token's name and no help text, and after RELOAD ALL LIBS the help text is shown
