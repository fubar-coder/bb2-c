# Tasks

After `defer-block-heads`. Groups 1 and 2 show nothing yet; group 3 is one commit, so that no state shows only a part of the numbers.
Groups 1 to 3 are pushed together.

## 1. The lists

No message changes in this group.

- [ ] 1.1 Compare [messages.md](messages.md) with the source after `defer-block-heads`, work in what it added or removed and correct the numbers named in the specs of this change; verify that each text given to `err` is in the table once
- [ ] 1.2 Add `programs/blitz2/src/errlist.h` with the errors in the order of the table and make names and text block from it; `err` takes an entry, `errtext` an entry and a composed text, and both hand the number on in `kind`. A static assert stops at 255 entries. Verify that every executable, library and `.expect` file is unchanged, and that no call passes a text alone
- [ ] 1.3 Add the text to `shared/cmdline/warnlist.h` as a third column, put `forleave` in front of `popforstay` and make the table in `parse.c` from it; adapt the users of the list (`cmdline.[ch]`, `parse.h`, `caserun.c`); verify `test_cmdline` and the `warn_*` cases without a changed expectation

## 2. The pages

- [ ] 2.1 Add the chapter `docs/messages/` with its overview (what a number is, where it is shown, how to find an entry) and the card on the start page of the documentation; verify `site_starlight`
- [ ] 2.2 Write `warnings.md`: 17 entries, from "Warnings" and "The warnings about For loops" of `editor-and-compiler.md` and "The exceptions and their warnings" of `compiling.md`. The long explanations stay there and are linked. Compile each example and verify that it gives the warning
- [ ] 2.3 Write `errors.md`, first half: the groups from "The compiler itself" to "Arrays and lists". Take the triggers from the places that raise the error; `decisions/tasks/parse-errstubs.md` has a minimal source for many. Compile each example and verify that it gives the error; an error that no source can give says what it means
- [ ] 2.4 Write the second half in the same way: the groups from "Blocks" to "Direct mode of the debugger"
- [ ] 2.5 Add `cmake/check-messages.cmake` and the test `compiler_messages` in `host`, with a test on broken input for each: an entry missing on the page, an entry the compiler does not have, another text, another option name, a number twice. Describe it in `tests/README.md` and `site/README.md`; verify that the test passes and each broken one fails with its message

## 3. The numbers are shown

One commit.

- [ ] 3.1 Console: write `PLACE: warning NUMBER: TEXT (DETAIL)` and `PLACE: error NUMBER: TEXT`, also outside a compile, for out of memory and for a warning that is an error. Change the 195 warning lines and 23 error lines of the `.expect` files by a rule, not by recording them anew, and verify with `git diff` that in each line only the number, `error` and `[NAME]` differ
- [ ] 3.2 Options: accept `BBW007` in `-w` and `-werr` and name it in the usage text; verify `test_cmdline` with a number, a number in lower case, a removed one, `BBW000`, `BBW018`, `BBW07` and `BBE001`, and a case of `compiler-cli` that gives number and name the same result
- [ ] 3.3 TED: show the number left of OKAY, empty for the editor's own messages, and clear it behind each message. Add `; @ignore errornumber` for the two dumps with a host test on `teddump_compare`. Add a script for TED-C alone that waits for `BBE010` and then opens a file that does not exist; verify it, `07-error`, `30-stripe` and the other scripts with an OKAY requester, in `ted_ab` and `ted_ab_originals`
- [ ] 3.4 Debugger: put the number in front of the text of an error in a typed line; verify the sessions `flow`, `linerr` and `loops`, with the number in the text that one of them waits for
- [ ] 3.5 Site: the new form in the four outputs of `editor-and-compiler.md` and `compiling.md` and in those of `first-program` and `library-variant`, the options, and the change on `extensions.md`. Where the 9 pages name a warning by its short name, name the number and link its entry; verify with `ctest --preset site` and `compiler_messages`
- [ ] 3.6 Docs: `architecture.md` (the section on `err` and on warnings), `blitz2/CONVENTIONS.md` (how an error is raised and added), `blitz2/expression-types.md`, `blitz2/for-loops.md`, `blitz2/call-frames.md`, `blitz2/deviations.md`, and the requester in `ted/deviations.md`; verify that no text shows the old form

## 4. Whole change

- [ ] 4.1 Measure `ted` and `blitz2-compiler` against the table in design.md and record the result there; report more than 300 bytes above it
- [ ] 4.2 Run `all`, `bug-orig`, `originals` and `site` with a clean rebuild; verify no warnings, and that the prev build finds no difference
