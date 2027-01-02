# Design

## Context

Today every `Defer` that waits and every `SetErr` handler is a record of 32 bytes in one linked list
([scope-cleanup](../archive/2027-01-01-scope-cleanup/design.md)): stack pointer, depth, two links, routine, A4. Each
statement tells the runtime the depth and the bytes on the stack, and the runtime searches the list with them.

Words used here:

- a **program block** is a loop, a branch of an `If`, a `Case` and so on; the code of a handler is none, it belongs to the block of
  its `SetErr`;
- a **call** is a running Statement or Function, a running subroutine behind a `Gosub`, or the main program;
- the **Defer block** is the memory for the `Defer`s of one call;
- an **entry** is a `Defer` that waits or a handler that is installed.

## Goals / Non-Goals

**Goals:** the rules of today with 4 bytes for each `Defer` and a fraction of the cycles; a `Return` that is an `RTS`
wherever nothing can wait; a form that takes the local memory and the variables of a call later.

**Non-Goals:** a smaller library; captured values now; `Defer` and `SetErr` in a call that assembler leaves with its own `RTS`.

## The structure

**Each call that can have a `Defer` has one Defer block: a head and N places.** A place holds the address of the routine of a
`Defer`, or 0. The compiler knows N and gives each `Defer` statement its place.

```
Statement load{f$}                            frame of the call
  If ReadFile(0,f$)                           +----------------------------+
    Defer CloseFile 0          -> place 0     | head: link to the Defer    |  4 bytes
    If big                                    |    block of an outer call  |
      Defer Free BitMap 1      -> place 1     | place 0: CloseFile 0       |  4
      ...                                     | place 1: Free BitMap 1     |  4
    EndIf                      <- place 1     +----------------------------+
  EndIf                        <- place 0     | parameters, local variables|
End Statement                                 +----------------------------+
```

There are four operations:

- **A `Defer`** writes the address of its routine into its place.
- **The end of a program block** runs what its places hold, the last place first. Each place is cleared before its statement
  runs. So an error cannot run a statement twice, and the other places stay as they are.
- **The end of a call** does the same with all places of the call.
- **An error** does the same with every call inside that of the handler, the innermost one first, and then, in the call of the
  handler, with the program blocks inside that of the handler. `End` and Ctrl-C do it with all calls.

The places follow the nesting: a program block further in has higher ones. So "the last place first" means "from the inside
out, the last `Defer` first". That is why a place needs no depth, no stack pointer, no link and no A4.

| Call | Where its Defer block lies | Head |
|---|---|---|
| Statement, Function | in its frame, directly below A4, with runtime error checking below the two list heads | 4 bytes: link |
| main program | in the variable area, at A5 | 12 bytes, like a subroutine |
| subroutine | in a store of eight Defer blocks; then eight more at a time from `AllocMem` | 12 bytes: link, stack pointer, next |

## Decisions

### 1. N always suffices

A `Defer` that is reached again while it waits keeps its place, and the end of each pass of a loop runs the `Defer`s of that
pass. So a `Defer` statement has at most one place in a call. The compiler can count them: a program with a `Defer` is compiled
twice already, the first pass counts and the second one uses it.

So no Defer block has to grow, and none needs a pointer to a further one. Nor does the head need a pointer to a routine that
works off the places: the compiler knows each program block and calls the fitting one.

A call can have 4000 places, and all Defer blocks together can take half of the 64 KB of the variable area; the rest is for the
variables. More is a compile error.

In the store all Defer blocks have the size that the largest procedure or main program with such code needs. What the compiler cannot know is how many calls run
at the same time; the store is for that.

*Alternative:* one stack for the `Defer`s of all calls, without a count. It needs searches and comparisons at each statement and can
run out of memory in a procedure too.

### 2. Which Defers share a place

| In the source | Places | Because |
|---|---|---|
| program blocks beside one another | shared | only one of them is open at a time |
| a program block that can be *left without its end* | its own | its `Defer`s still wait when the next one begins |
| `Defer`s outside every program block, in two subroutines | shared, unless the two are *connected* | a call runs only one of them |
| the same in a procedure or main program with a `Pop Gosub` | their own | the call of the caller goes on behind it, in another subroutine |

**Left without its end** can be

- each program block that an `On..Goto` leaves;
- a program block that contains a `Gosub`, in a procedure or main program with a `Pop Gosub`: the `Goto` behind that can leave it.

Its `Defer`s run at the latest when the program block around it or the call ends. Those of an `If` also run when the program comes to
the same `If` again and skips it, since the code for its end stands behind the branch.

**Connected** are two subroutines if a `Goto`, also the one behind a `Pop Gosub`, or an `On..Goto` leads from one into the other,
directly or by way of further ones. A subroutine begins at a label directly behind a `Goto`, `Return`, `Statement Return`,
`Function Return`, `AsmExit` or `End`, if both stand outside every program block. None begins in the code of a handler or of a `SetInt` routine: the text
behind it goes on in the subroutine in front of it.

**Order.** As a rule `Defer`s run in the order of the source, and each has a fixed place. The order can be another one where

- a `Goto` leads back over a `Defer` of the same program block;
- the program block has a `SetErr`: an error leads back to its handler from anywhere;
- the program block can be left without its end, and entered again while its old `Defer`s still wait;
- the `Defer`s stand outside every program block and there is a `Pop Gosub`.

There every `Defer` takes the first free place of its program block, not counting those of the program blocks inside it, or none if it
has one already. For the `Defer`s outside every program block the first two points hold for all connected subroutines together, and
the places are those of all of them. If inline assembler has jumped out of a program block, all places can be taken; then the last
one is used again.

**A `Goto` out of a `For`** leaves none open. In a program with a `Defer` or a `SetErr` that is not empty the compiler writes a missing
`Pop For` itself, for each loop the `Goto` leaves, and warns (`forleave`). Otherwise the values of the loop would stay on the stack, with
runtime error checking those of every loop, and decision 3 would not find the call any more. A program that jumps back into the loop
breaks; `forenter` warns of it, and none of 640 sources of the CD does it. Before an `On..Goto` no `Pop For` can be written, so there the
warning is all. Nor is one written behind a `Pop Gosub`, where the loop is that of the caller. Programs without a `Defer` and `SetErr`
stay as they are.

### 3. Directly or by the stack pointer

Two kinds of code:

- **Code that no `Gosub` can run** reaches a place directly, at `d(a4)` in a procedure and at `d(a5)` in the main program. That is all
  code in front of the first label, unless it stands in a loop that contains a label. If a procedure, or the main program, has no
  `Gosub`, `On..Gosub`, `?label` and inline assembler, it is all of its code.
- **All other code** first finds the Defer block of its call by the stack pointer, as today. That is one comparison as a rule, and it
  makes this code slower ("Costs"). A call takes its Defer block from the store at its first `Defer` or `SetErr`.

In a procedure the second kind first compares the stack pointer with that of the procedure itself. The size of the frame is known
from the first pass. If they are equal, it goes on directly.

The stack pointer that counts is the one at the start of the call. The compiler adds what the `For`s and `Select`s around the
statement have put on the stack. A `Return` or `Pop Gosub` in the text of a `For` adds it as well: there the loop is that of the
caller, which has called a label in its own loop.

A `Return` without a test (decision 4) can leave the empty Defer block of its call in the store. Each search for a Defer block first
gives those of calls that have ended back to the store.

On the system stack, in a subroutine that a `SetInt` routine calls, nothing is registered, as today. Only programs with a `SetInt` pay for
that test. A Statement or Function reaches its places by A4 on any stack. So its `Defer`s run in an interrupt too; to ignore them there
would need a test in every procedure.

### 4. Return

A `Return` or `Pop Gosub` has a test only where a `Gosub` can run a `Defer` or `SetErr` at all, and something of its call can
wait. Connected subroutines count as one:

- in front of it stands a `Defer` or `SetErr`, outside every program block or in one that is open around it;
- a `Goto` leads back over one;
- a program block of the subroutine that has one, also further in, can be left without its end;
- the subroutine has a `Pop Gosub`.

Everywhere else it has the code of a program without a `Defer`, an `RTS`. With runtime error checking a `Return` calls seterrlib's routine
wherever it does today, since gosublib's changes A0 and assembler in front of a `Return` can have a result there. At
a `Return` the test is one comparison and one branch in the code itself, 42 cycles together with the `RTS`. A `Pop Gosub` and a `Return`
in the text of a `For` call the runtime for it.

*Alternative:* put another return address on the stack at the first `Defer`, so that every `Return` is an `RTS`. Dropped in
[seterr-scope](../archive/2026-12-31-seterr-scope/design.md): it has to know exactly where that address lies.

### 5. SetErr

A program block has at most one handler, so a handler has a fixed place as well. It holds the address, the message and the stack
pointer: 12 bytes, 20 with runtime error checking. Handlers stand in the main program only, so the Defer block of a procedure has no
place for one. `SetErr` writes three longs, and the end of its program block clears one, and those of program blocks that were left
open inside it.

The place of a handler follows the nesting only. So the handler of a program block left without its end stays at most until one beside
it has a `SetErr`. Today it goes at the next `Defer`, `SetErr` or end of a program block.

In front of the code of a handler stands a word: the first place behind the `Defer`s of its own program block. From it the runtime
knows which places an error has to run, and that a handler ends before the `Defer`s of its own program block run.

An errtraplib that holds only one handler (the CD's) is told by a call behind each `SetErr` and each end of a handler.

### 6. The chain of the procedures

At an error and at `End` the runtime needs the Defer blocks in the frames. A variable leads to the innermost one, and the link in each head
to the next one further out. The link is an odd number, so it also marks the end of the places.

A procedure with a `Defer` adds its Defer block to this chain at its start and takes it out at its end. At its end it also ends the
calls of its own subroutines that still run (`Statement Return` inside one). Where a procedure is left without its end, the chain is put
back by others:

| Left by | The chain is put back by |
|---|---|
| an error that a handler takes | the runtime, when the places are done |
| an error in a `SetInt` routine | that routine: it saves the chain in front of all else and restores it behind the label to which the error leads |
| an error in a line of the debugger's direct mode | the runtime, called by debuglib before that resets the stack |
| an error with the CD's errtraplib | the routine that starts the handler |

A `SetInt` routine saves and restores through the runtime, since A5 is not the program's at both places.

**Assembler.** A call with a `Defer` or a `SetErr` that leaves with an `RTS` of its own is not supported. It has left the ways of BASIC, and
code that the compiler added there would change flags or registers. `AsmExit` is the way out of a procedure.

### 7. What comes later

- **Captured values** lie beside the place of their `Defer`, where its routine reads them. Other `Defer`s pay nothing for it.
- **The local memory and the variables of a call** get its first places, so they are freed behind all its `Defer`s.

## Costs

On a 68000 without runtime error checking, in cycles, without the deferred statement. "New" is measured with the prototype
([prototype.md](prototype/prototype.md)), "Today" in `scope-cleanup` and `defer-error-continues` by the same method. The pass of a loop is
the sum of its two statements. The original has no `Defer`.

| | Original | Today | New |
|---|---|---|---|
| a `Defer` | | 325 | **34** |
| one that takes the first free place | | 325 | 103 |
| the end of a program block with one `Defer`; two; five | | 471; 1025; 1990 | **120**; 470; 872 |
| the same, if none of them was reached: one; two | | 222 (counted) | 26; 273 |
| the end of one with `Defer`s only in program blocks inside it | | 60 | 0 |
| the pass of a loop with a `Defer` | | 796 | **154** |
| a procedure with one `Defer`, more than without | | 986 | **369**; 291 if it has local variables |
| a `SetErr`; the end of its program block; the pass of a loop with it | 108; 0; 108 | 333; 385; 718 | **74; 24; 98** |
| a `Return` without the test | 16 | 54 | **16** |
| a `Return` with the test, and nothing waits | 16 | 54 | 42 |
| *code that a `Gosub` can run:* the first `Defer` of a call; each further one | | 325 | 259; 122 |
| the same in a procedure, at its own level | | 325 | 56 |
| the end of a program block with one `Defer`; not reached | | 471; 222 (counted) | 317; 28 to 263 |
| a `Return` with one `Defer`; two; only a handler | | 634; 935; 311 | 518; 760; 319 |
| a `SetErr` | 108 | 333 | 317 |
| *an error* to its handler; past one `Defer`; past five; past one of a procedure | | 1104; 1825; 3112; 1825 | 1512; 2439; 3754; 2301 |

Slower than today are an error, by a fifth to more than a third, since the runtime looks through all places then, and two cases in which the end of a
program block finds nothing that waits. A `Return` that only ends a handler costs the same, and 341 in a program that also has a
`Defer` there.

| Bytes | Today | New |
|---|---|---|
| a `Defer` that waits | 32 | **4** |
| a call of a procedure with a `Defer` | | 4 on the stack, and a frame if it has none today |
| a call of a subroutine with an entry | | 12 and its places |
| a handler | 32 | 12; 20 with checking |
| the runtime, code and data | 2328 | 2316 |
| beside it: the main program; the store, if a `Gosub` can run a `Defer` or `SetErr` | in it | 28 and its places; eight Defer blocks |
| code: a `Defer`; the end of a program block; a `Return` | 22 to 24; 14 to 32; 6 | 14, if a `Gosub` can run it 20 to 24; 20; 2, with the test 14 |
| code: a procedure with one `Defer`, in all | 36 to 38 | 54 to 66 |

The fixed part does not shrink. It is about the same as long as no subroutine has an entry. Then the store adds 128 bytes for one
`Defer` in a call, 224 for a `Defer` and a handler.

The values for an error are measured in a real program: the prototype leaves out the release of the local memory and the string base.

Measured in finished programs, the others are within two cycles of "New":

| | New | Built |
|---|---|---|
| a `Return` with one `Defer`; two | 518; 760 | 540; 783 |
| a `Return` that only ends a handler; in a program that also has a `Defer` | 319; 341 | about 340; 360 |
| the runtime, code and data | 2316 | 2492 |
| the smallest program with a `Defer`; with a `SetErr` | | about 190 bytes more than today |
| while a program is compiled: a label; one that begins a subroutine | | 7 bytes; 8 more in a table, if something in the subroutine needs it |

**Limit:** if the final code misses a value of "New" by more than a tenth, or the fixed part grows by more than 300 bytes, the work
stops and the user is asked. New values of `memory_a500` are shown to the user as well.

## Evidence

- **The rules** are checked on a host model ([model.md](model/model.md)). Against a literal reading of the spec 450000 random
  programs show no difference. Of 247000 with jumps that the reading cannot follow, 24 differ from the runtime of today, all
  where the spec leaves the time open. Each rule was broken on purpose and found.
- **The prototype** of the runtime runs 145000 programs of the model with the same trace, and gives the cycles and the size
  ([prototype.md](prototype/prototype.md)).
- **In neither:** inline assembler, code on the system stack, the debugger. The tests of the tasks 2.1, 4.3 and 4.7 are for them.

## Risks / Trade-offs

- [A case is missing in decision 2: two `Defer`s that wait at the same time share a place, and one is lost] → the model, a host test
  for each rule, and the tests of group 2, written before the change.
- [A subroutine stands in the text of a `For` with values on the stack, and its `Gosub` or its `Return` outside that loop] → its
  `Defer`s can be lost, and a `Goto` out of the loop takes the values of the caller's loop from the stack, as a `Pop For` there. Today both
  work. Documented, with the warning `forleave`.
- [An `On..Goto` leaves a `For` with values on the stack] → the `Defer`s of its call can run later or be lost. Documented, with that warning.
- [Inline assembler jumps out of a program block or into another subroutine, or runs BASIC code in an interrupt server of its own]
  → its `Defer`s can be lost. Documented.
- [A deep recursion needs more stack] → 8 bytes for each call with one `Defer`. Documented.
- [`SKP` of the debugger on the end of a program block passes its code by] → its `Defer`s stay in their places and can run at the end of
  another program block or be dropped. Documented.
- [A second task that runs Basic code with a `Defer` (`CreateThread`) shares the chain] → not supported, as today. Documented.

## Open Questions

None.
