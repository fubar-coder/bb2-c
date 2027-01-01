# Design

## Context

Today the chain is a list of records of 32 bytes ([scope-cleanup](../archive/2027-01-01-scope-cleanup/design.md)). P, the depth, the links and A4 stand in
every record, a `Defer` has to be linked in below the handler of its block, and a running `Defer` is marked with a 0 in place of its routine.

What stays the same for the compiler: the tokens `$D800` to `$D80C`, their arguments, and the three values at `rectop` (P, address, d)
that the test in front of a removal reads.

## Goals / Non-Goals

**Goals:** the same behaviour with less memory; a form that takes the local memory and the variables of a call as fields; one way to run all entries.

**Non-Goals:** new rules for `SetErr` or `Defer`; the captured values themselves.

## The structure

**A stack of heads, one for each block or call that has something to clean up.** Operations:

- **open:** put a head on top, at the first handler or `Defer` of a block. A block without one pays nothing;
- **add:** put an entry on top. It always belongs to the top head, since what lies deeper is removed first;
- **close:** take the top head off: first its handler goes, then its entries run from the top down, then its fields are freed;
- **unwind:** close heads down to one that stays.

```
piece of the stack (link to the next piece)
+----------------------------------------------+
| head of a call: P, kind and d, head before,  |
|   A4; later: list of memory, table           |
|   Defer A                            4 bytes |
|   Defer B                            4 bytes |
+----------------------------------------------+
| head of an If: P, kind and d, head before, A4|
|   Defer C                            4 bytes |
+----------------------------------------------+  <- top
```

The rules of `scope-cleanup` follow: the handler goes before the `Defer`s by the order within *close*; the newest `Defer` runs first since it
lies on top; an error is an *unwind* to the head whose handler takes it.

## Decisions

### 1. An entry is the address of its routine

P, d and A4 are the same for all `Defer`s of a block, so they stand in the head. The runtime takes the top address off and jumps to it, until the head has no
entry left. Since it is off before the statement runs, an error cannot start it again, and the mark with 0 is not needed.

**Room for captured values.** A later `Defer(ByVal i) …` can put its values below the address. They must stay until the statement has ended: a Function called in it can
use the stack, and a captured string has to be freed even if the statement fails. So its routine first puts the address of a second routine
back on top, which frees and removes the values. An error then finds that one as the next entry. The rule to keep is: **the routine may put an entry back on top
before its statement runs, and what lies below its address belongs to it.** A `Defer` without values pays nothing for it. Nothing more is built now.

*Alternatives:* a length for each entry in the head, or a routine in the head that fits its entries. Both cost something for each head, while the address of the entry already tells its kind.

### 2. A stack in pieces

The first piece lies in the library (256 bytes, as the eight records today), further ones come from `AllocMem`, are linked and stay until the program ends. If an entry does not fit, a new piece
begins with a second head of the same block, with the same P and d; *unwind* compares only these and treats both as one. A failed allocation behaves as today: a `Defer` runs its statement at once.

*Alternative:* N places in each head, with N from the compiler. N is known for a block, but the outermost level of a program counts the `Defer`s of all its subroutines. On a stack the
top head grows without a reservation.

### 3. Reached again

A `Defer` that is reached again looks for its address among the entries of its block, as today. With captured values a word in front of the routine can hold the length to skip; it
is in the program and not on the stack.

### 4. The order of the writes

As today: an entry or head is complete before the top or the head leads to it, and the three values at `rectop` are written in the order P, address, d. On the system stack the routines change nothing.

## Costs

On a 68000 without checking, in cycles, without the statement. The new values are estimates; the prototype replaces them.

| | Original | Today | With heads |
|---|---|---|---|
| a `SetErr`, the end of its block, a pass | 108, 0, 108 | 333, 385, 718 | about the same |
| the first `Defer` of a block | none | 325 | 30 to 80 more |
| a further one in the same block | none | 325 | less |
| the end of a block with one `Defer`; two, five | none | 471; 1025, 1990 | the same; less |
| the end of a block with nothing to remove | 0 | 60 | unchanged |

| Bytes | Today | With heads |
|---|---|---|
| a block with one `Defer` | 32 | about 24 |
| each further one | 32 | 4 |
| a handler | 32 | 32 to 44 (open question) |
| a call with local memory (later) | 32 | about 24 |

**Limit:** if a block with one `Defer` and its end cost more than 100 cycles above today together, or a pass with a `SetErr` more than 50, the work stops and the user is asked.

## Risks / Trade-offs

- [A working runtime is rewritten] → the tests `seterr-*`, `defer-*`, `frames-*` and `debugger_defer` stay unchanged except where they read a record (`defer-setint-steps`), and so do all
  expected results.
- [A block with a handler and few `Defer`s gets larger] → the sizes are measured with the prototype.

## Open Questions

- Where the data of a handler lies (address, message, two list heads): in fields of every head of the main program, the only place for a `SetErr`, or in
  an entry of its own that the head points to. The first is faster, the second saves 16 bytes for a block without a handler. The prototype measures both; the behaviour is the same.
