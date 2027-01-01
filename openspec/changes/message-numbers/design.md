# Design

## Context

See [proposal.md](proposal.md) for the reason and [messages.md](messages.md) for the list. All errors of the compiler end in
`errmessage` (`parse.c:618`), all warnings in `warn` or `typewarn` (`:699`, `:780`). From there a message takes one of these ways:

| Way | Code | Shown today |
|---|---|---|
| Error in the editor | `host_message` (`incmsg_ed.c:30`), `prog_error` (`ted/src/host.c:20`), `errortry` (`reqs.c:195`) | the text in a requester; then the cursor goes to the line, which is the return value of the compile |
| Warning in the editor | the same, only without a line (`resclash`) | `Warning: ` and the text; type, loop and handler warnings are not shown |
| Error on the console | `compargs.c:86`, `clirun.c:93`, printed in `run` | `FILE:LINE: TEXT` |
| Warning on the console | `clijob.c:45` | `FILE:LINE: warning: TEXT (DETAIL) [NAME]` |
| `-werr`, ERRORS | as an error, with the warning's number in `kind` | `FILE:LINE: TEXT` |
| A line typed in the debugger | `errmsg`, `b2direct.error` (`stmts.c:2262`) | the debugger writes the text |
| Out of memory | status `B2_NOMEM` | an alert in the editor; `FILE:LINE: Out of Memory` on the console |
| The test editor (`tedstub-c`) | `prog_error` (`shared/edstub/direct.c:120`) | `RESULT j000 error LINE TEXT` in its log |

Nothing in TED compares or cuts a text. The status line shows none. `kind` has the warning's number in its low byte already.

## Goals / Non-Goals

**Goals:** the number comes from one place for every way; no byte more than needed in `ted`.

**Non-Goals:** severity levels, translation, a help command, a link in the message.

## The structure

A message is an entry of a list, and **its number is its place in the list**. There are two lists, one for warnings and one for
errors. Two operations work on them: raise entry N, and find the text of entry N. Each way to show a message gets the kind (warning
or error), N and the text, and writes the number itself from kind and N.

All that was decided follows from this:

- No message without a number: the compiler has no function left that takes a text alone.
- No number twice: one place holds one entry.
- No number given again: new entries go to the end. An entry that goes leaves an empty text in its place.

What does not fit are texts that are put together (a token, a file name, `CERR`). They are raised with their entry and their own text.

## Decisions

### 1. The errors are one block of text

`errlist.h` has one line for each error, `X(SYNTAX, "Syntax Error")`, in the order of the numbers. The compiler makes the names
(`E_SYNTAX`) and one string from it, each text with its 0. To find text N it skips N-1 zeros. The small functions stay, with their
comments: `NORETURN void syntaxerr(void) { err(E_SYNTAX); }`. `errtext(N, TEXT)` raises a composed text.

Measured on the source of `8b193750a`, file sizes in bytes:

| | `ted` | `blitz2-compiler` |
|---|---|---|
| Today | 294028 | 236024 |
| The number as a second argument beside each text | +572 | +424 |
| The number as a byte in front of each text | +168 | +176 |
| **One block** | **-568** | **-516** |
| One block, with everything this change shows | -272 | +44 |

The block is smaller than today, since a call passes a small number where it passed an address. The search reads at most 3 KB, once,
when the compile has ended anyway.

*Alternative:* a table of addresses. It needs 4 bytes and a relocation for each text more than the block.

### 2. The warnings keep their list

`warnlist.h` gets the text as a third column, so that number, name and text stand together; the table of texts in `parse.c` is made
from it. `forleave` moves in front of `popforstay` and gets `BBW014`. The order of the list is stored nowhere: the `.xtra` file has
only on, off and errors. The numbers in the code start at 0, the shown ones at 1.

### 3. The editor shows the number beside the button

The requester is 312 pixels wide, room for 37 characters. In front of the text a number would take 8 of them, and 17 of the 133
errors would no longer fit. Left of OKAY there are 14 free cells. So `errorreq` gets a second text there, empty for the editor's own
messages. The requester keeps its size, and no text has to be copied.

One text is too long today: `Defer with a variable list is not supported` has 43 characters. This change does not touch that.

### 4. The test editor does not log the number

`prog_error` gets the kind, and that of `tedstub-c` ignores it. Its log is compared with that of the original compilers, which have no
numbers. With the number in the text at least 115 exact expectations in 101 `.test.toml` files would change, and the table of the CD
would need a rule to ignore it in 219 rows.

This hides nothing, because the number is checked where it is shown:

- on the console in the 44 `.expect` files that change;
- in the editor by a new script that waits for the number in the requester;
- in the debugger by the session that types a wrong line;
- each number with its text by the comparison with the site (decision 6).

The runner needs no change: it reads the names of warnings only from old forms of this log.

### 5. Two screen dumps leave out the number

`07-error.drv` and `30-stripe.drv` dump the screen while the requester is open, and compare it with that of the original TED.
A `dump` line can say `; @ignore errornumber` there: the comparison then clears the field of the number in both dumps, as it does
with the free memory in the status line. Everything else of the picture is still compared.

*Alternative:* mark the pair as differing (`@fixed-orig`). Then the picture would only have to differ somehow, and the progress bar
that the dump is for would no longer be checked.

### 6. Two pages on the site, compared by a CMake script

A chapter **Compiler messages** (`docs/messages/`) gets an overview, `warnings.md` and `errors.md`. An entry is a heading with the
text as in the list, its anchor the number:

```md
### BBW007: Float beyond the Long range wraps {#bbw007}

Option name: `longwrap`.
```

Then what triggers it, a few lines of source where they help, and how to avoid or fix it. The errors stand in the groups of
`messages.md`. The table of contents shows only the groups. A reader finds a number with the search of the site, with the browser's
search on the page, or with the link `.../messages/errors/#bbe042`.

One page for each message would be 150 files, most with a few lines. The long explanations of today stay on their pages, and the
entries link to them.

`cmake/check-messages.cmake` reads the two lists and the headings of the two pages. It fails and names number and text when an entry
is missing on either side, when a text or an option name differs, or when a number occurs twice. As a test in `host` it runs without
Node.js and without the emulator. So a number that is moved or given again is found as well: the page still has the old text.

*Alternative:* a check in the build of the site, as for the fixed bugs. It would need the lists as a file below `site/data`, and a
tool that writes it.

### 7. An option takes number or name

`-w` and `-werr` compare an item with the names as today, and with `BBW` and three digits. The usage text and the message about an
unknown warning name both.

## Risks / Trade-offs

- [A script of a user reads the console] → named as breaking in the proposal and on the site's page of extensions.
- [`defer-block-heads` changes the list] → task 1.1 reads the list again before numbers are fixed.
- [Other open changes add messages] → they append to the list and write the entry; the test asks for it.
- [A wrong explanation on the site] → each entry is written from the places that raise the message, and its example is compiled.
- [An original debugger module gets a longer text] → it only prints it.
- [A kind has one byte for the number] → room for 255 errors; a check in the build stops at the limit.

## Migration Plan

The pages are written before the numbers are shown, and groups 1 to 3 are pushed together. So no published state shows a number
without its entry.
