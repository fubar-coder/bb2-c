# Proposal

Status: a sketch, the first of three changes. What is decided about it, and what is open, is in
[design.md](design.md).

## Why

What a procedure or a block has taken has to be given back when it ends, on every
way out: at its end, through a Return or a Goto, and when a runtime error leaves it
for a `SetErr` handler. Today this exists for one resource only, the local memory
of memlib: a list of blocks for each procedure call, which `freelast` frees at the
end and seterrlib before a handler starts. Each block is in the list by itself, so
an explicit free searches the list, and a variable that gets another buffer changes
it. The strings of `string-memory-management` belong to their variables and need
a way of their own, also after an error. For files, windows or bitmaps a program
has nothing.

The idea: instead of `localloc` and `locfree`, a system built on that of `SetErr`, like
`defer` in other languages, with which the compiler can release memory or other
resources. It is a list with two pointers in each entry: a release routine, and what
describes the resource to be released.

## What Changes

The chain of cleanups and its first user, `Defer`. The local memory of a call
([call-memory-cleanup](../call-memory-cleanup/proposal.md)) and the local variables
([local-variable-cleanup](../local-variable-cleanup/proposal.md)) follow as changes of their own.

- **A list of cleanups.** An entry names a release routine and what it releases.
  The end of a scope runs the entries of that scope, the newest first; a runtime
  error runs all entries between it and the handler that takes it.
- **`Defer <statement>`, an extension of the port:** the statement, in the first version a call, runs when the block around it
  ends, on every way out; in a loop at the end of each pass. The compiler makes a routine of it and
  enters it like every other cleanup. It belongs to its call, also in a recursion by `Gosub`.

  ```
  If ReadFile(0,"data")
    Defer CloseFile 0
    ...
  EndIf
  ```

- **`SetErr` follows the same rule:** it is a `Defer` that removes its handler. In a loop the
  handler now ends with each pass and no longer with the loop. When a block ends, its handler is
  removed before its `Defer`s run.
- **`ErrFail` stands only in a handler;** elsewhere it is a compile error. No program found uses it there.
- Programs that use none of it keep their code and their speed, except for what Ctrl-C needs in
  runerrlib.

## Not in scope

- The local memory of a call and the local variables, with #1461, #1467 and #1455: the two changes
  named above.
- The capture list of `Defer`, a block as its body, and a switch for the cleanup at the end.
- Freeing strings behind pointers when a scope ends: the program allocated what holds
  them and frees them itself.
- The format and the allocation of strings
  ([string-memory-management](../string-memory-management/proposal.md)) and the
  allocator ([memlib-object-allocator](../memlib-object-allocator/proposal.md)).
- Removing `localloc`, `locfree` and the local lists: libraries of others use them.

## Capabilities

### New Capabilities

- `compiler/scope-cleanup`: what is released when a procedure or a block ends or
  an error leaves it, and in which order.

### Modified Capabilities

- `compiler/error-handlers`: a handler in a loop ends with the pass; `ErrFail` outside a handler is a
  compile error; eight handlers and `Defer`s together need no memory.

## Impact

- After [seterr-scope](../archive/2026-12-31-seterr-scope/proposal.md), whose stack of handlers and
  whose start of a handler it extends, and whose rule for loops it changes: programs with a
  `SetErr` change, as do its tests and the two articles on it on the site. Then `call-memory-cleanup` and `local-variable-cleanup`.
  Decided: `memlib-object-allocator` is measured against the design of the cleanups and cut, then
  `string-memory-management` is built on it.
- [contradictions.md](../archive/2026-12-31-seterr-scope/contradictions.md) lists seven
  places where the plans of these two changes do not fit the recovery as built. None is
  settled. `local-variable-cleanup` is expected to settle the first (how the strings of an abandoned
  call are found); the others are to be read again when the two changes are taken up.
- `programs/blitz2/src/` (the statement, the exits of blocks, calls and the program),
  `libs/seterrlib`, runerrlib (Ctrl-C), the site.
