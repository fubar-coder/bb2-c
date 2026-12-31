# Design

Status: a sketch. It builds on the chain of
[scope-cleanup](../scope-cleanup/design.md), whose decisions 1 to 9 hold here too.

## The structure

The local memory of a call is one entry in the chain of cleanups. Its scope is the call.
`localloc` adds a block to it, `locfree` takes one out, and the end of the call or an
error that leaves it frees what is left. It is also the fallback for procedures that use
`localloc` directly or through a library.

### localloc adds to the entry of the call

Decided as the direction: `localloc` becomes a routine that adds memory to the running call's cleanups. The memory
hangs on the entry of the running call, not on the top of the chain. An entry of its own
on top would belong to the innermost block once there are `Defer`s in blocks, but the
memory has to live until the call ends.

```
head --> [Defer] --> [call lies] --> [call lade] --> [main program]
                      | table         (the same)      | global memory
                      | memory blocks
                             ^
                             +-- localloc adds here
```

This entry would replace the list headers of memlib, their buckets, `newmem` and
`freelast` in the code of the port; the CD's memlib needs the old way. To check: whether a
library reads the lists directly.

### Which procedures get an entry

Those that own memory (a string, a string parameter, a NewType, an array, a List) and
those that use a library calling `localloc` or `locfree`. The compiler sees the latter in
the library: the call is the token `$C000` or `$C001`, which it resolves when it links the
library. #1461 is an entry without a need, #1467 a missing one.

Scanned on 2026-12-31 (the sources of the port; the binaries of the CD, Aminet, Bernd's
collection and AmiBlitz 3 for the two tokens):

| | Libraries that use the local list |
|---|---|
| port | `strings2lib`, `maxlenlib`, `arrayslib`, `staticslib`, `compilerlib`: all called by the compiler for variables |
| port, command libraries | none, they use `globalloc` |
| CD | those of the compiler, and at least `polylib` and `sis2dlib` |
| AmiBlitz 2 and 3 | also `linklistlib` |

The scan is rough: two places in the CD's `acidlibs` could not be assigned to a library,
and calls through memlib's jump table were not followed.

## Open questions

1. **Where the entry lies:** in the records of seterrlib, as the `Defer`s of scope-cleanup, or at a fixed
   place in the frame. To be looked at when scope-cleanup is built and measured.
2. **Telling libraries apart:** for `localloc` the token suffices. A flag in the header for each
   property is a topic of its own (`TODO.md`).
3. **The libraries of the CD,** whose memlib has no `release`: which part works with them?
4. **What `memlib-object-allocator` still needs** when the local lists are entries.

## Costs (D-056)

To be measured on a 68000: the entry and exit of a procedure with and without local
memory, `localloc` and `locfree`; today, in the original, and with the entry. A procedure
without anything to release has to keep its cycles and bytes.
