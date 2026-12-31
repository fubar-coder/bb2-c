# Proposal

Status: a first sketch, to be discussed. Nothing in it is decided except where
a decision is quoted.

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

The idea is the user's (2026-12-31): in place of localloc/locfree a system built on SetErr,
comparable to defer in other languages, by which the
compiler could free memory or other resources, as a list with two pointers per entry, one
to a release routine and one to what
defines the resource to free; it could serve
every local variable whose memory has to be
freed separately, and for a NewType the routine
could be a procedure the compiler generates

## What Changes

- **A list of cleanups.** An entry names a release routine and what it releases.
  The end of a scope runs the entries of that scope, the newest first; a runtime
  error runs all entries between it and the handler that takes it.
- **Local variables.** The compiler generates the release routines: for a type
  (the string fields of a NewType, nested ones included) and, as a variant to be
  measured, one for all local variables of a procedure.
- **`Defer`, an extension of the port.** The compiler makes a routine of the
  deferred statement and enters it like every other cleanup:

  ```
  If ReadFile(0,"data")
    Defer CloseFile 0
    ...
  EndIf
  ```

- Programs that use none of it keep their code and their speed.

## Not in scope

- The format and the allocation of strings
  ([string-memory-management](../string-memory-management/proposal.md)) and the
  allocator ([memlib-object-allocator](../memlib-object-allocator/proposal.md)).
- Removing `localloc`, `locfree` and the local lists: libraries of others use them.

## Capabilities

### New Capabilities

- `compiler/scope-cleanup`: what is released when a procedure or a block ends or
  an error leaves it, in which order, and the statement `Defer`.

### Modified Capabilities

- `libs/local-memory`: to be checked; the local lists become one kind of cleanup.
- `compiler/error-handlers` (added by `seterr-scope`): to be checked; cleanups run
  before a handler starts.

## Impact

- After [seterr-scope](../archive/2026-12-31-seterr-scope/proposal.md), whose stack of handlers and
  whose start of a handler it extends. The order against `memlib-object-allocator`
  and `string-memory-management` is open; it should be settled before the latter
  gets its tasks, since both say how the strings of a call left by an error are found.
- [contradictions.md](../archive/2026-12-31-seterr-scope/contradictions.md) lists seven
  places where the plans of these two changes do not fit the recovery as built. None is
  settled. This change is expected to settle the first (how the strings of an abandoned
  call are found); the others are to be read again when the two changes are taken up.
- `programs/blitz2/src/` (procedure entry and exit, blocks, the new statement),
  `libs/seterrlib`, memlib's `release`, the editor's token list, the site.
