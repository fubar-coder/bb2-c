# Proposal

## Why

A message of the compiler is a short text such as `Illegal Type`, and nothing says where to read more about it. Warnings are
explained on three pages of the site, most errors nowhere. A fixed number makes a message something a reader can look up.

## What Changes

- Every warning has a number `BBW001` to `BBW017`, every error a number `BBE001` to `BBE133` ([messages.md](messages.md)). A number is
  never given to another message.
- The console shows it, and an error says that it is one:

  ```text
  prog.bas:9: warning BBW014: Goto out of a For loop without Pop For
  prog.bas:2: error BBE010: Syntax Error
  ```

  Until now these lines are `prog.bas:9: warning: Goto out of a For loop without Pop For [forleave]` and `prog.bas:2: Syntax Error`.
- TED shows the number in the message requester, left of OKAY. The text stays as it is.
- The debugger shows `BBE131: Can't Create in Direct Mode` for an error in a typed line.
- `-w` and `-werr` take the number: `-w all,-BBW007`. The names stay valid there, so existing calls work on.
- The site has a page of all warnings and one of all errors: for each what triggers it, and how to avoid or fix it. A test compares
  the pages with the compiler.

**Breaking** for a script that reads the console: it finds neither `[NAME]` nor the text directly behind the line number.

## Not in scope

- Runtime errors. They can get a prefix of their own later.
- The messages about the command line and the files of a run, and the editor's own messages.
- New texts. The original's spelling stays.
- Warnings that the editor does not show today.

## Capabilities

### New Capabilities

- `compiler/message-numbers`: which message has a number, what a number promises, where it is shown, and its entry on the site.

### Modified Capabilities

- `compiler/warnings`: the number in place of the name in a message.
- `compiler/command-line-compiler`: the form of a message on the console, and the number in `-w` and `-werr`.

## Impact

- `programs/blitz2/src/` (a new list `errlist.h`, `parse.c` and the places that raise a composed text, the messages of the console),
  `shared/cmdline/`, `programs/ted/src/` (`host.c`, `reqs.c`).
- No executable, library or file that TED writes changes. `ted` gets 272 bytes smaller, `blitz2-compiler` 44 bytes larger
  (prototype).
- Tests: 218 lines in 44 `.expect` files and the usage text. No `.test.toml`, `.orig` or table of the CD changes.
- After `defer-block-heads`, which touches the same files and may still change the list of messages.
