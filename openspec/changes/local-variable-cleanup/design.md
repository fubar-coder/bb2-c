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

## The structure

All variables of a call that own memory are one entry in the chain of cleanups. Its release
routine is the same for every procedure and works through a table. Decided as the direction:

**A table** is fixed data in the program and says where something lies and of what type
it is. It describes an area of memory: the frame of a procedure or a NewType. One
routine of the runtime works through all of them.

```
the call's variables       head (free the list) | table of the procedure
```

## The table as a C library

Required: the table is written and read by a static C library, in a way that is fast and
easy to test.

One static library in C owns the format; nothing else knows its layout. Proposed parts:

| Part | Used by |
|---|---|
| write: from a list of fields (offset, type, count, nested type) to a table | the compiler |
| walk: every place in an area that a table describes, nested types and arrays included | the runtime: free, later copy; libraries of others |
| check and print: is this a table, what does it say | tests, the tools, checks in the build |

- **Testable:** it does not call exec, memlib or the compiler; what happens at a place is
  up to the caller. So it runs on the host with the sanitizers: written and read again,
  random nested types against a simple reference model, broken tables refused by the check.
  The same source is compiled for both sides, as in `shared/`; the format has a fixed byte
  order, since the tests and tools run on another machine.
- **Fast:** the walk is an inline function, so that a caller with a fixed action gets one
  loop without a call through a pointer for each field. It trusts the table: the check runs
  in the build and in the tests, not on the Amiga. Its cycles on the 68000 are measured
  against hand-written assembler for 1 and 5 strings and a nested type, with a budget in
  `tests/perf`.
- **For a type** the table also holds its size, so that a library can later get the
  table of an argument from the compiler and copy or compare any NewType, its strings
  included. `rilinkedlistlib` shows the need: it reads the size from the memory in front of
  the variable, which is wrong for an array element, and copies only the pointer of a
  string. The new kind of parameter itself is not part of this change (`TODO.md`).

**Where the compiler takes the data from** (decided). The code
that builds the tables of variables and types reads only the compiler's lists of variables
and types, once a procedure is complete. It is not called from the parser for single
statements and keeps no list of its own. So it stays the same if statements are later
compiled from a syntax tree, and debug information (#1430) can be built from the same
lists. To check first: whether the lists at the end of a procedure hold all that the
tables need.

## The tables do not follow pointers

Decided: objects behind pointers in a NewType are not freed.
- Who owns the object is not known: two pointers can lead to it, and it would be freed twice.
- `*next.node` in a NewType would free a whole list, and a ring would never end.
- How it was allocated is not known, nor its size, which `FreeMem_` needs.

It is also the rule of decision 6 for strings. The compiler marks a pointer field in its list
of fields, so the table leaves it out. A program that wants it freed says so with a `Defer`.

## Open questions

1. **An entry for each variable or one for each call?** One for each call is
   faster, but may need many generated routines. A third variant may take both: one entry for each call, whose
   routine is a general one of the runtime and whose pointer leads to a **table** of the
   procedure. Estimated bytes for each variable, to be checked:

   | | In the program | On the stack, in each call |
   |---|---|---|
   | an entry for each variable | about 10 to 14, the code that adds it | 8 |
   | one entry, a generated routine | about 10 to 12, address and call | 0 |
   | one entry, a table | 4, offset and type | 0 |

   Adding an entry takes code as well, so an entry for each variable does not save
   memory. A type is a table of the same form, for its fields. The entry of a call then
   needs the table and the frame. Generated routines remain for `Defer`. The table costs
   some cycles more for each variable than a generated routine.

   **Preferred: the table,** since it needs no release routine for each procedure. The runtime has one routine for all tables. The
   entry of a call needs three values: that routine, the frame and the table, since the entries of scope-cleanup lie in
   records outside the frame. A record has room for the table behind the routine and A4. The routine of a `Defer` gets A4 and A5 and not the
   address of its entry, so the general routine needs a kind of its own that passes the table. An entry at a fixed place in
   the frame, outside the chain, stays possible, as in question 1 of
   [call-memory-cleanup](../call-memory-cleanup/design.md). To be confirmed by the measurements below.
2. **Return values.** The result of a Function must survive the cleanups, a local string as
   the result too.
3. **The strings of an abandoned call:** how they are found, the first of the
   [contradictions](../archive/2026-12-31-seterr-scope/contradictions.md) between the plans
   for memory and the recovery as built.

## Costs (D-056)

To be measured before the choice in question 1, on a 68000: the entry and exit of a
procedure with 0, 1 and 5 local strings, a string assignment in it, and an error out
of it; today, in the original, and for both variants. A procedure without anything to
release has to keep its cycles and bytes.
