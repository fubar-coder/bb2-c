# Design

Status: the structure and the open questions, no decisions yet.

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
| `Defer` | generated from the deferred statement | the values kept in the entry |
| the local list of memlib | `release` | the list to keep |

### The entry and the table

Agreed with the user as the direction (2026-12-31, accepted):

- **An entry** is made at run time on a stack of entries. All have the same head: the
  entry before, the scope (call and block), the release routine. Behind it lie the data
  of the entry, whose size the compiler knows: for the variables of a call the table and
  the frame, for a `Defer` the values of its arguments, as many as the command or
  procedure has. Constants need no place, they are in the generated routine.
- **A table** is fixed data in the program and says where something lies and of what type
  it is. It describes an area of memory: the frame of a procedure, a NewType, or the data
  of a `Defer` entry, whose copies of strings have to be freed after it has run. One
  routine of the runtime works through all of them.

```
Defer SaveIt{i,a$,x+1}     head (Defer1) | i | copy of a$ | x+1
Defer CloseFile i          head (Defer2) | i
the call's variables       head (free the list) | table of the procedure | frame
```

If there is no memory for the entry of a `Defer`, the resource would stay open with
nothing to close it. Proposed: the cleanup runs at once, and then "Out of Memory!" is
raised.

### The table as a C library

Required by the user (2026-12-31): the table has to be analysed and generated
by a static C library, in a way
that is fast and easy to test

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

**Where the compiler takes the data from** (agreed with the user, 2026-12-31). The code
that builds the tables of variables and types reads only the compiler's lists of variables
and types, once a procedure is complete. It is not called from the parser for single
statements and keeps no list of its own. So it stays the same if statements are later
compiled from a syntax tree, and debug information (#1430) can be built from the same
lists. Not covered is the entry of a `Defer`: which values it holds follows from the
statement, not from a list, so the statement has to describe them; to be worked out with
`Defer`. To check first: whether the lists at the end of a procedure hold all that the
tables need.

### Where the entries lie

Proposed, to be confirmed by measurements (question 2). The entries are a chain, each
points to the one before, so they can lie in two places:

- the entry for the variables of a call: in the frame, at a fixed place. At most one for
  each call, no allocation, and its address gives the frame;
- the entry of a `Defer`: in blocks of memory of the runtime, filled one behind the
  other and kept for later, as the records of the handlers. The number is known only at
  run time, and on the processor's stack an entry would move A7 inside a block.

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

## What is given already

- Local variables are cleared at the entry of a procedure (`clrloc`). A routine that
  skips 0 can therefore run after an error at any place in the procedure.
- `seterrlib` starts a handler at one place, which already frees the local lists.

## Open questions

Where the user has said what they lean to (2026-12-31), it is quoted. These are first
thoughts, not decisions.

1. **An entry for each variable or one for each call?** The user: one entry for each call is
   better for speed, one for each
   variable for memory, since otherwise many
   synthetic procedures may be needed; undecided A third variant may take both: one entry for each call, whose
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

   **Preferred, agreed with the user as the direction (2026-12-31): the table.** The user:
   with tables in use, a release routine
   per function is to be avoided The runtime has one routine for all tables. The
   entry of a call is (that routine, the table) and lies at a fixed place in the frame. A
   release routine gets the address of its entry, so this one finds the frame from the
   entry and the table in it. An entry of a `Defer` is (its generated routine, the values of its arguments).
   If question 2 puts the entries outside the frame, this one needs the frame as a third
   value. To be confirmed by the measurements below.
2. **Where do the entries lie?** On a stack of their own like the handlers, on the
   same one, or in the frame on the processor's stack, linked. In the frame the address
   of an entry says its place against P of a handler, and a call needs no allocation;
   but a `Defer` in a block would change A7 there. The user: that needs
   an analysis. To be compared: cycles and bytes of adding and unwinding, the order against
   the handlers, procedures in a SetInt routine, and what a `Defer` in a loop needs.
3. **The order at an error.** The variables lie on the part of the stack that the
   error leaves. The cleanups have to run before the stack pointer goes back to the
   handler's. Today `start` of seterrlib sets it first and then calls `release`.
4. **An error in a cleanup.** The user: it should either replace the
   error or extend it. To extend it needs memory for a joined message, at a time
   when "Out of Memory!" may be the error; to replace it needs nothing. Open: do the
   remaining cleanups run (proposed: yes)? An entry has to leave the list before it runs, or it
   runs again.
5. **`Defer`:**
   - When are its arguments evaluated? Proposed: **at the `Defer`**, and the entry keeps
     the values. The cases below need it. The entry is then (generated routine, values),
     the routine finds the values from the address of its entry, and the frame is not
     needed. A string value needs a copy that belongs to the entry.
   - One statement, or a block up to an `End Defer`? Values can be kept for the
     arguments of one command or procedure call only, which speaks for that form.
   - In a loop: a loop is one scope for all its passes (`seterr-scope` D1), so a
     `Defer` in it would add an entry in each pass and run them all at the exit.
     Or it runs at the end of each pass. The user: the end of each pass
     seems the better place The end of a pass is then a place in
     the nesting that handlers do not have; only a loop with a `Defer` pays for it.
   - **Reached twice in one pass** by a `Goto` back inside the block. The user's case:

     ```
     For i=1 To 10
       OpenFile i, "File" + Str$(i) + ".txt"
     DoSomeStuff1:
       ; do some stuff 1
       Defer CloseFile i
       ; do some stuff 2
       If RetrySomeStuff=1
         Goto DoSomeStuff1
       EndIf
     Next
     ```

     An entry for each time would close the file twice. Running the cleanup at the
     `Goto` back would close it before "stuff 1" runs again. Agreed with the user
     (2026-12-31, the replacing rule fits): a `Defer` reached again replaces its
     own entry, as a `SetErr` replaces the handler of its block; different `Defer`s of a
     block stay side by side.
   - **A loop made of `Goto`s** is no scope and has no passes. The user's case:

     ```
       i.l=1
     LoadNext:
       If i>=10 Then Goto LoadEnd
         OpenFile i, ...
         Defer CloseFile i
       i=i+1
       Goto LoadNext
     LoadEnd:
     ```

     Replacing by the statement alone would keep one entry of nine. Proposed, for both
     cases: an entry is replaced when the statement **and the values** are the same.
     Here nine entries stay and close the files 1 to 9 at the end of the scope around
     them; in the case before, one entry stays. It fits the numbered objects of Blitz: the
     same number is the same object. A pointer from `AllocMem_` differs each time, so
     each block is freed. Costs: a search through the entries of the scope at each
     `Defer`, and a number of entries that only the program run decides, which speaks
     against places in the frame (question 2).
   - In the main program outside all blocks: does it run at `End`, and what when the
     debugger ends the program? The user on the end of the program: a leaning to yes, it runs, perhaps
     with a switch to turn it off Open: how to switch it off.
   - Which statements are refused in it (`Goto`, `Return`, `Pop`, `SetErr`)?
   - In a SetInt routine: refused, as `SetErr` is?
6. **Exits past the compiler.** `AsmExit`, an assembler `RTS` and `Pop Gosub` out of a
   subroutine: which of them unwind?
7. **Return values.** The result of a Function must survive the cleanups, a local
   string as the result too.
8. **The libraries of the CD**, whose memlib has no `release` and whose errtraplib has
   one handler: which part works with them?
9. **Without a `SetErr`** an error ends the program and all memory is freed. Do the
   `Defer`s run then? Yes, by the same answer of the user. The end of the program then
   has to unwind before memlib and the other libraries end.

## Costs (D-056)

To be measured before the choice in question 1, on a 68000: the entry and exit of a
procedure with 0, 1 and 5 local strings, a string assignment in it, and an error out
of it; today, in the original, and for both variants. A procedure without anything to
release has to keep its cycles and bytes.
