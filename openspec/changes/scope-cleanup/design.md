# Design

Status: the structure, what is decided about it, and the open questions.

## Decided (2026-12-31)

1. **A framework, not the solution alone.** While local strings lie in the memory list of
   their call, that list already frees them at the end and after an error. The gain
   comes with those who use the framework.
2. **#1461 and #1467 are fixed with or after this change,** not before it, so that one
   acceptance run covers all of it.
3. **One chain, not a second one beside memlib's lists.** An entry names a release routine
   and a resource, and the local list of memlib is one kind of entry.
4. **A variable is cleared before its memory is freed.** See "What is given already".
5. **`Defer` is a feature of its own.** The entry has room for it.
6. **Strings behind pointers** are not freed when a scope ends. The program allocated what
   holds them and frees them itself.
7. **The end of the program** frees all memory the runtime manages, as before. A block the
   program took with `AllocMem_` comes from exec, and the runtime has no influence on it. A
   string comes from memlib, also when its variable lies in such a block, so it is freed
   at the end, as the requirement "The end of the program frees everything" of
   `libs/local-memory` asks.
8. **Large local arrays of strings** are unusual. Looking at each element at the end, the
   empty ones included, is no reason against the table, but may be optimised later.
9. **Called procedures and called libraries.** A called procedure has an entry of its own
   and does not matter for its caller. A library command has none, so its `localloc`
   belongs to the calling procedure, which needs an entry then.
10. **The first `Defer` is a simple one:** one entry for each `Defer` statement. Whether the
    values of its variables are kept is undefined at first. A program must not rely on it
    and has to keep the variables used in a `Defer` unchanged.
11. **The scope of a `Defer` is the block around it.** In a loop this is its body, so the
    `Defer` runs at the end of each pass, before the `Next` changes the variable of the
    loop. The scope of a `SetErr` stays the whole loop.
12. **The form of the statement:** `Defer <statement>` or
    `Defer(variable-capture-list) <statement>`. The list is for later, for example
    `Defer(ByVal i, ByRef GlobalArray) <statement>`; it says what is kept, so that the
    compiler need not guess.
13. **An error taken by a handler of the same block** does not run the `Defer`s of that
    block, also when the block is the body of a loop: the pass goes on. They run at its
    end, or when the handler leaves the loop with a Goto.
14. **The order is the reverse one:** the statement of the `Defer` executed last runs first. A
    `Defer` reached again while its entry is in the chain keeps its place: after `A`, `B`
    and `A` again, `B` runs first, then `A`.
15. **An error in a `Defer`** replaces the one on its way, and the other `Defer`s still run. The
    model is that of nested `using` blocks of C#, not one `finally` with a loop over a list,
    where an error would end the loop:

    ```
    using (cleanupFunc1()) { using (cleanupFunc2()) { throw new Exception(); } }
    ```

16. **The end of the program:** the open `Defer`s run at `End` and at the end of the source,
    and after an error without a handler, before the message is shown. They do not run
    when the debugger aborts the program. A switch that leaves the cleanup at the end out
    is a later option of very low priority.

Not part of this change: to hand a local array over to a global one. It becomes possible
once the memory of variables is managed in one way.

## The structure

A cleanup is a pair: a **release routine** and a **pointer** to what it releases. It
belongs to a scope, as a `SetErr` handler does: to a call, and in it to a block. Scopes
end from the inside out, so the cleanups are a stack, and there are two operations:

- **add** an entry to the innermost scope;
- **unwind to a place** in the nesting: take every entry from there on, the newest
  first, and run it.

These are the operations of the handlers in `seterr-scope` (D2 there). The difference
is what happens to an entry when its scope ends:

| Entry | The scope ends | An error passes through |
|---|---|---|
| handler | removed | takes the error, the unwinding ends |
| cleanup | run and removed | run and removed |

The pointer names the variable, not the memory it owns at the moment. A new buffer for
`a$` changes nothing in the list, and nothing is searched.

| Case | Release routine | Pointer |
|---|---|---|
| a local string | the string release of the runtime | the variable |
| a local NewType | generated for the type | the variable |
| a local array or List | generated for the element type, or a general one with a description | the variable |
| all locals of a call | generated for the procedure | the frame (A4) |
| `Defer` | generated from the deferred statement | the frame (A4) |
| the local list of memlib | `release` | the list to keep |

### The entry and the table

Decided as the direction:

- **An entry** has a head: the entry before, the scope (call and block), the release
  routine, and behind it what the routine needs: for the variables of a call the table,
  for a `Defer` the frame, from which its routine reads the variables.
- **A table** is fixed data in the program and says where something lies and of what type
  it is. It describes an area of memory: the frame of a procedure or a NewType. One
  routine of the runtime works through all of them.

```
Defer CloseFile i          head (Defer1) | frame
the call's variables       head (free the list) | table of the procedure
```

### The table as a C library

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

### Where the entries lie

Proposed, to be confirmed by measurements (question 2). Against the frame speaks that
after an assembler `RTS` out of a procedure the head points into stack that is no longer
in use; a header outside the stack, as memlib's today, does not have this. The entries are a chain, each
points to the one before, so they can lie in two places:

- the entry for the variables of a call: in the frame, at a fixed place. At most one for
  each call, no allocation, and its address gives the frame;
- the entry of a `Defer`: one for each `Defer` statement (decided, 10), so the compiler
  knows their number and gives each a fixed place, in the frame of its procedure, and for
  the main program in its variables. Each call of a recursion has its own. No
  allocation, so no "Out of Memory!" at a `Defer`, and no search.

The **head of the chain** is one long in the data of the runtime, beside `topsp` of
seterrlib. An error can happen in a library, with any values in A4 and A5, so nothing in
a register can lead to it. A program has one chain. Every change writes the finished
entry first and the head last, and every removal moves the head before the entry runs. An
interrupt routine that calls procedures leaves the head as it found it.

**At an error** the handler is chosen first. While the entry at the head belongs to a
scope inside that of the handler (a call further in, or the same call and a greater
depth), it is taken from the chain and run. The stack pointer stays where the error
happened, below all frames that are left, so their variables are still there. Only then
it goes back to P of the handler, and the handler starts.

Handlers and cleanups stay two stacks. What counts between them is the scope, not the
time: a `Defer` behind the `SetErr` of the same block does not run when that handler takes
an error, since the block goes on.

## Proposed, not decided

### localloc adds to the entry of the call

`localloc` could become a routine that adds memory to the running call's cleanups. The memory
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

**Telling libraries apart.** A way to tell the original libraries from those built with
bb2-c is needed. For `localloc` the token suffices. In
general proposed: a flag in the header for each property, as `BL_RECOVER`, which is 0 in
the originals, and not one for the origin, since libraries change one by one. Open.

### Strings in one list of the program

Every string of the runtime in one doubly linked list, used only to free what is left at
the end of the program. It takes 4 bytes more for each string than today's header and
needs no search when a string is freed.

### Order of the work

`Defer` is preferred as the first step: it is the hardest part, it can be tested by itself,
and it needs a complete base. The order from that:

1. **`Defer`**: the chain, its head, the scopes, unwinding at an error, the end of the
   program. A program without a `Defer` stays byte-identical.
2. **The local memory of a call** as an entry, also as the fallback for procedures that use
   `localloc` directly or indirectly. Fixes #1461 and #1467. From here on the programs with
   local memory change.
3. **The local variables**: the type tables, and the routine that frees by them
   (NewTypes, strings, arrays, Lists). Fixes #1455.

Open: how the steps are divided into changes. `Defer` is a feature of its own (decided, 5)
and is now also the first user of the framework.

### The tables do not follow pointers

Proposed: objects behind pointers in a NewType are not freed.
- Who owns the object is not known: two pointers can lead to it, and it would be freed twice.
- `*next.node` in a NewType would free a whole list, and a ring would never end.
- How it was allocated is not known, nor its size, which `FreeMem_` needs.

It is also the rule of 6 above for strings. The compiler marks a pointer field in its list
of fields, so the table leaves it out. A program that wants it freed says so with a `Defer`.

## What is given already

- Local variables are cleared at the entry of a procedure (`clrloc`), so a routine can
  skip 0. **This is not enough after an error at any place:** `stringass` of
  `strings2lib` frees the old memory, allocates the new and only then writes the variable.
  After an "Out of Memory!" in between, the variable points to freed memory, and a
  cleanup would free it twice. So the variable is cleared before its memory is freed
  (decided, 4 above). Only the path that frees pays for it. Arrays and Lists
  (`arrayslib`) free and allocate in the same order. Supposed, not run: a global string
  is left so today after a caught error.
- `End`, `Return` and `AsmExit` in a procedure lead to one place at its end (`eos_` and
  `endstate` in `tokens2.c`). Only an assembler `RTS` passes it by.
- `seterrlib` starts a handler at one place, which already frees the local lists.

## Open questions

Points that name a number of "Decided" are settled; the rest are first thoughts.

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
   entry of a call is (that routine, the table) and lies at a fixed place in the frame. A
   release routine gets the address of its entry, so this one finds the frame from the
   entry and the table in it. An entry of a `Defer` is (its generated routine, the frame).
   If question 2 puts the entries outside the frame, this one needs the frame as a third
   value. To be confirmed by the measurements below.
2. **Where do the entries lie?** On a stack of their own like the handlers, on the
   same one, or in the frame on the processor's stack, linked. In the frame the address
   of an entry says its place against P of a handler, and a call needs no allocation;
   but a `Defer` in a block would change A7 there, unless its place is fixed. To be compared: cycles and bytes of adding and unwinding, the order against
   the handlers, and procedures in a SetInt routine. With one entry for each `Defer` the
   last objection to the frame is an assembler `RTS`.
3. **The order at an error.** The variables lie on the part of the stack that the
   error leaves. The cleanups have to run before the stack pointer goes back to the
   handler's. Today `start` of seterrlib sets it first and then calls `release`.
4. **An error in a cleanup** (decided, 15) behaves as in nested `using` blocks. The chain gives
   this without nested code: the head moves to the entry before, and only then the entry
   runs. An error in it starts the unwinding again with the rest of the chain and its own
   message, so nothing runs twice and nothing is left out. Extending the message is left for later: it needs memory, and "Out of
   Memory!" may be the error. Without another error on its way it is a runtime error like
   any other. Open: at the normal end of a block with a `SetErr` and a `Defer`, whether the
   handler of the block still takes an error of the `Defer`.
5. **`Defer`**, in its first, simple form (decided, 10):
   - Proposed: its routine reads the variables when it runs. A program must not rely on
     that, so a later version may keep the values from the `Defer`. The entries of a call
     run before its variables are freed, so they are still there.
   - **Reached again while its entry is in the chain:** nothing changes, the
     entry keeps its place (decided, 14). So nothing is ever searched. The case of a `Goto` back inside the
     block so closes the file once:

     ```
     For i=1 To 10
       OpenFile i, "File" + Str$(i) + ".txt"
     DoSomeStuff1:
       Defer CloseFile i
       If RetrySomeStuff=1
         Goto DoSomeStuff1
       EndIf
     Next
     ```

   - **A loop made of `Goto`s** is no scope and has no passes. A `Defer` in it has one entry
     for all rounds, so of nine files opened one is closed. It follows from the simple form;
     to be named in the documentation. Comparing the values is left out with it.
   - **In a loop** it runs at the end of each pass (decided, 11). When the loop is left, only
     one file of the case above would be closed, and `i` would be 11. Only a loop with a
     `Defer` pays for it.
   - **`SetErr` and `Defer` in the body of the same loop.** The scope of the handler is the
     loop, that of the `Defer` the pass inside it. The difference can be
     read as an optimisation of `SetErr`. It can be seen in one case: a pass that skips its `SetErr` still has the
     handler of an earlier pass (`compiler/error-handlers`, "The next pass"); that stays.
     For an error that this handler takes (decided, 13): the `Defer` does not run then, as in any
     block of both, since the pass goes on. It runs at the end of the pass, or when the
     handler leaves the loop with a Goto. Both have the same depth in the source, so the
     comparison needs no special case.
   - **The capture list** (decided, 12). ByVal keeps the value in the entry, ByRef the
     address. The compiler knows the size of the list, so the entry keeps its fixed place.
     A string by value is a copy, which needs a table to free it, so the list comes at the
     earliest with the tables. Proposed until then: `Defer(` is a compile error that says so,
     and `ByVal` and `ByRef` are words only inside the list, no tokens, so that programs with
     variables of these names stay as they are. What a `Defer` with a list does with
     a variable that is not in it: open.
   - **`Defer` as a new token** takes the name from variables, labels and procedures of old
     programs. To be checked in the sources of the CD, tokenised ones included.
   - **A subroutine that calls itself with `Gosub`** has no frame of its own, so a `Defer` in
     it has one entry for all its calls. When it runs then: open.
   - One statement, or a block up to an `End Defer`? Keeping values spoke for one
     statement; without them a block is possible, like the handler of a `SetErr`.
     Proposed: one statement first.
   - **At the end of the program:** decided, 16.
   - **Switching the cleanup at the end off** is meant for programs that want all of the RAM
     and leave the system unusable, so that only a reset is left. Such a program can reset the machine itself and never reaches
     its end, so nothing runs then. A switch of the compiler would save memory: the code
     that frees at the end, and the links of the list of strings, which only the end needs.
     The cleanup at the end of a scope stays, it gives memory back while the program runs.
     Not in this change (decided, 16). Proposed: the freeing at the end is kept apart from that of
     the scopes where it costs nothing, so that it can be left out later. How much it saves is not measured.
   - Which statements are refused in it (`Goto`, `Return`, `Pop`, `SetErr`)?
   - In a SetInt routine: refused, as `SetErr` is?
6. **Exits past the compiler.** An assembler `RTS` and `Pop Gosub` out of a subroutine:
   which of them unwind? `AsmExit` does, it goes through the end of the procedure.
7. **Return values.** The result of a Function must survive the cleanups, a local
   string as the result too.
8. **The libraries of the CD**, whose memlib has no `release` and whose errtraplib has
   one handler: which part works with them?
9. **Without a `SetErr`** an error ends the program and all memory is freed. Do the
   `Defer`s run then? Yes (decided, 16). The end of the program then
   has to unwind before memlib and the other libraries end.

## Costs (D-056)

To be measured before the choice in question 1, on a 68000: the entry and exit of a
procedure with 0, 1 and 5 local strings, a string assignment in it, and an error out
of it; today, in the original, and for both variants. A procedure without anything to
release has to keep its cycles and bytes.
