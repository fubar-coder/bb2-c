# Issues for the inherited bugs (task 1.6)

A to D are on GitHub. E and F follow when task 5.1 shows them on the original.
Every one is a bug of the original, measured or read in [probes.md](probes.md), with and without runtime
error checking. Each gets one fix commit with its test (`fixed-orig = N`), the
kind-F entry in the deviations and `Fixes #N` (`docs/development.md`, "Fixing an
original bug"). Everything else in this change is an extension and stays with
#1466 (`extension = 1466`).

## A (#1468). [compiler] A SetErr handler installed in a For loop still runs after the loop has ended

Labels: bug, bug-orig, compiler, wrong-result

**Description.** A `SetErr` inside a `For` stores the stack pointer inside the
loop. Nothing removes the handler at the end of the loop. A later error starts it
on the stack of the ended loop, which other code has reused by then.

**Reproduction.** The adapted For probe in `probes.md`. Expected: the error behind
the loops is reported as without a handler. Observed: the handler runs, 12 bytes
(14 with checking) below the main program's stack, and finds the limit and the
index address of the *second* loop.

**Cause.** errtraplib keeps one handler and one stack pointer (`dosettrap`), and
the compiler emits nothing at `Next` or `Pop For`.

**Fix.** The handler ends with its block (design D1, D2).
**Tasks:** 3.1 to 3.4, for `For`; the other blocks belong to the extension.

## B (#1469). [compiler] A SetErr handler installed in a subroutine still runs after its Return

Labels: bug, bug-orig, compiler, crash

**Description.** After the `Return` the handler stays registered with a stack
pointer below the caller's. A later error starts it there, and its `Return` goes to
whatever address lies there by then.

**Reproduction.** The Gosub probe in #1466. Expected: the error is reported as
without a handler. Observed: the handler runs with the return address of the
second Gosub on top of its stack.

**Cause.** As in A; nothing happens at `Return` or `Pop Gosub`.

**Fix.** The test in the Return (design D3, D4).
**Tasks:** 4.1, 4.2.

## C (#1470). [compiler/errtraplib] After a caught error in a Function, strings start behind the unfinished one

Labels: bug, bug-orig, compiler, memory

**Description.** A Function called while a statement builds a string gets the string
work area behind the unfinished string. If an error leaves the Function for a
handler, the shared base is not set back. Every such error makes the usable work
area smaller by the length of the unfinished string, for the rest of the program.

**Reproduction.** The string probe in #1466. Expected: 0. Observed: 3 for the
prefix `"abc"`, 6 for `"abcdef"`, 5 for two nested Functions.

**Cause.** The base is saved on the stack around the call (blitz2.s:10538-10545,
10590-10602) and lost with it.

**Fix.** Recovery writes the start value back (design D7).
**Tasks:** 4.5.

## D (#1471). [errtraplib] The local memory of the procedures a caught error leaves stays allocated until the program ends

Labels: bug, bug-orig, memory

**Description.** An error that a handler takes leaves the procedures without their
end code. Their local strings and arrays stay allocated, and the next procedure
puts its list in front of theirs.

**Reproduction.** The fourth program in `probes.md`. Expected: 0 bytes less free in
the handler. Observed: 5032 (original), 5024 (port) for a local string of 5000
characters; a normal call leaves 0.

**Cause.** `ercont` of errtraplib loads the stack pointer and jumps; nothing calls
memlib's `freelast`.

**Fix.** Recovery frees the local lists before the handler starts (design D6).
**Tasks:** 5.1, 5.2.

## E. [memlib] "Out of Memory!" frees the program's global memory although a SetErr handler takes the error

Labels: bug, bug-orig, memory, crash

**Description.** When an allocation fails, memlib frees every list, also the global
one, and only then raises the error. A handler that takes it goes on with global
strings and arrays whose memory is already free. #1071 kept the header of the
global list usable, not its blocks.

**Reproduction.** To be written with task 5.1 (an allocation that fails under a
handler; a global string must keep its value). So far read in the source, not run.

**Cause.** `err1` calls `codefinit` before its trap (bblibsrc/memlib).

**Fix.** `err1` frees nothing while a live handler exists (design D6).
**Tasks:** 5.1, 5.3.

## F. [memlib] A failing global allocation or free hides the local memory lists

Labels: bug, bug-orig, memory

**Description.** `globalloc` and `globfree` make the global list the current one
during their work and put the old one back afterwards. An error in between ("Out of
Memory!", "Unable to Free Memory") never puts it back: the lists of the running
procedures are lost and are not freed at the end of the program either.

**Reproduction.** To be written with task 5.1. So far read in the source, not run.

**Cause.** The old list is only on the stack while `localloc` or `locfree` raises
the error (bblibsrc/memlib, `globalloc`, `globfree`).

**Fix.** Restore the list before the error is raised (design D6).
**Tasks:** 5.1, 5.3.

## The extension (#1466)

Tasks 2.1 to 2.3 and 3.2 (the ground all of them need), the blocks other than
`For`, `Goto` out of a block, handlers per call in a recursion, `ClrErr` of its own
scope, `End SetErr` and `ErrFail` passing the error on, the empty `SetErr`, further
blocks of records (3.5), the compile errors and warnings (3.9), direct mode (3.8),
SetInt routines (4.4), the libraries of the CD (4.3).

A and B cannot be fixed without the runtime of 3.2. Order of the commits: the
runtime and the extension on blocks, then A, B, C, D, F, E.
