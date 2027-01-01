# Design

Status: a sketch. It builds on the chain of
[scope-cleanup](../archive/2027-01-01-scope-cleanup/design.md), whose decisions 1 to 9 hold here too.

## The chain as scope-cleanup built it

What the sketch below has to fit to ([design](../archive/2027-01-01-scope-cleanup/design.md), `libs/seterrlib/seterrlib.c`):

- The entries are records of 32 bytes in seterrlib, not in the frame: eight in the library, more in blocks of eight from
  `AllocMem`. Only a program with a `SetErr` or a `Defer` has seterrlib and with it a chain.
- An entry has P (the stack pointer at its statement), a kind (0 a handler, 1 a `Defer`), the depth d of its block, the links in both
  directions, the routine and A4. A `Defer` has two longs free.
- The order is that of (P, d). The handler of a block is its newest entry, a `Defer` goes in below it. Every removal works from the
  top, and nothing is taken out of the middle.
- A `Defer` has 0 in place of its routine while its statement runs. If it fails, the `Defer`s directly below it with the same P and d
  are dropped without running. So an entry of another purpose needs a kind of its own, or it would be dropped with them.
- The end of a procedure calls seterrlib (`recproc`) only when the procedure has a `Defer` in its own body.
- At an error the `Defer`s run first, with the stack of the error. Then `start` of seterrlib frees the local lists of memlib
  through its `release`, all but the global one. The memory of a call is no entry of the chain today.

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

The entry of the call has to lie below all `Defer`s of the call: they can still use its memory, and it goes last. The chain of today adds
on top or directly below the handler of a block, so an entry made at the first `localloc` needs an insertion further down;
one made at the start of the procedure does not.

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

1. **Where the entry lies:** in the records of seterrlib, as the `Defer`s, or at a fixed
   place in the frame. The records were needed for a recursion by `Gosub`, which has no frame; a procedure always can have one.
   As records the entries would bring seterrlib (2880 bytes) into every program with local memory, also without a
   `SetErr` and a `Defer`. A `Defer` costs 325 cycles to add and 471 at the end of its block, the measure for an entry of a call.
2. **Telling libraries apart:** for `localloc` the token suffices. A flag in the header for each
   property is a topic of its own (`TODO.md`).
3. **The libraries of the CD,** whose memlib has no `release`: which part works with them?
4. **What `memlib-object-allocator` still needs** when the local lists are entries.

## Costs (D-056)

To be measured on a 68000: the entry and exit of a procedure with and without local
memory, `localloc` and `locfree`; today, in the original, and with the entry. A procedure
without anything to release has to keep its cycles and bytes.
