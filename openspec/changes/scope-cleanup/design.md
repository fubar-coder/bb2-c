# Design

Status: the structure, what is decided about it, and the open questions. Issue: #1477. The groundwork
is in [analysis.md](analysis.md), the review of the plan in [review.md](review.md).

The change [seterr-pass-scope](../archive/2026-12-31-seterr-pass-scope/design.md) comes before this one: it lets a handler
end with each pass of a loop and refuses `ErrFail` outside a handler (17, 23 and 29 below).

This change is the first of three: the chain of cleanups with `Defer`, then
[call-memory-cleanup](../call-memory-cleanup/design.md), then
[local-variable-cleanup](../local-variable-cleanup/design.md). The decisions 1 to 9
hold for all three.

## Decided (2026-12-31)

1. **A framework, not the solution alone.** While local strings lie in the memory list of
   their call, that list already frees them at the end and after an error. The gain
   comes with those who use the framework.
2. **Three changes, `Defer` first.** One change for each step, in the order above. #1461
   and #1467 are fixed with the second one, not before. One acceptance run can cover
   several of them.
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
   and does not matter for its caller. A command of an original or old library has none, so
   its `localloc` belongs to the calling procedure, which needs an entry then.
10. **The first `Defer` is a simple one:** one entry for each `Defer` statement and call, see
    17. Whether the values of its variables are kept is undefined at first. A program must
    not rely on it and has to keep the variables used in a `Defer` unchanged.
11. **The scope of a `Defer` is the block around it.** In a loop this is its body, so the
    `Defer` runs at the end of each pass, before the `Next` changes the variable of the
    loop. The same holds for a `SetErr` (17).
12. **The form of the statement:** `Defer <statement>` or
    `Defer(variable-capture-list) <statement>`. The list is for later, for example
    `Defer(ByVal i, ByRef GlobalArray) <statement>`; it says what is kept, so that the
    compiler need not guess.
13. **An error taken by a handler of the same block** does not run the `Defer`s of that
    block, also when the block is the body of a loop: the pass goes on. They run at its
    end, or when the handler leaves the loop with a Goto. A `For` left by `Goto` without
    `Pop For` counts as still open, as for a handler, so its `Defer`s wait (25).
14. **The order is the reverse one:** the statement of the `Defer` executed last runs first. A
    `Defer` reached again while its entry is in the chain keeps its place: after `A`, `B`
    and `A` again, `B` runs first, then `A`.
15. **An error in a `Defer`** drops the other `Defer`s of the same block that had still to run. Those of
    blocks and calls further out are not touched: they run before the handler when the error leaves
    them, and otherwise at their own end, also at a `Return` in the handler. The error is raised as
    any other. The newest handler that is registered takes it, also one of the call that is
    ending; it finds its call intact and can leave with `Return`.
16. **The end of the program:** the open `Defer`s run at `End`, at the end of the source, after
    Ctrl-C, and after an error without a handler, before the message is shown. Under the
    debugger such an error stops the program first (26). They do not run when the
    debugger aborts the program. A switch that leaves the cleanup at the end out is a
    later option of very low priority.
17. **A `SetErr` is a `Defer` with a small special treatment:** it registers a handler, and
    what it defers is the removal of that handler. Both have the same scope, the block
    around them, in a loop its body: a handler installed in a pass ends with the pass, which
    may make a loop with a `SetErr` slower. Both belong to their call, also with `Gosub`: in
    a recursion each call has entries of its own, which end at the `Return` or `Pop Gosub`
    of that call. A call is known by A7 (`compiler/error-handlers`, "A handler ends with its
    subroutine call").
18. **The special treatment:** when a block ends, its handler is removed before all `Defer`s of
    the block run, wherever the `SetErr` stands between them. A block has at most one
    handler, a second `SetErr` in it replaces the first. So as built an error of a `Defer` at
    the end of a block goes to the next handler outside (15).
19. **What a `Defer` can hold:** a call: of a `Statement`, of the operating system, or of a command
    or function of a library, whose result is dropped. A `Function` of the program may come
    later, perhaps with a warning. The statements of the compiler itself are refused, so
    `Goto`, `Return`, `Pop`, `SetErr`, `ClrErr`, `Dim` and `End`. The one exception is `Free`,
    which only calls the library of the object (`Defer Free BitMap 0`).
20. **One statement,** no block. A block may come later, for example as `Defer With` up to
    `End Defer`, or in a better form.
21. **`Defer(` is a compile error** until the capture list exists.
22. **An assembler `RTS`** out of a procedure or subroutine does not run the `Defer`s of the call.
    They are dropped later, or run later in another call. A program that leaves this way has
    to answer for the result.
23. **A pass of `While` and `Repeat` ends in front of the condition,** as that of `For` ends in
    front of `Next`. An error in the condition of `While` or `Until` goes to the handler
    outside the loop, in the first pass as in all others.
24. **Without memory for its entry** a `Defer` runs its statement at once and then raises "Out of
    Memory!". So nothing stays open that no handler knows of. Nothing is registered.
25. **Leaving a block:** a `Pop` of a block runs its `Defer`s, at the place where it removes the
    handler today. A `Goto` out of a `For` without `Pop For` and an `On..Goto` out of a block
    run none, as they remove no handler today. This is documented, without a new warning.
26. **The debugger goes through everything in order.** An error without a handler stops the
    program at its place, before any `Defer` has run. A step then goes on as the program does,
    and stops in the handlers and at the statements of the `Defer`s too. If the user ends the
    program at that stop, no `Defer` runs (16).
27. **SetInt:** a `Defer` in a SetInt routine is refused, which may be lifted later. One in a
    subroutine or procedure that such a routine calls is not detected: it registers nothing
    and its statement never runs. To be documented.
28. **The errtraplib of the CD** has moved the stack pointer before the runtime gets control. The
    `Defer`s that an error leaves behind there are dropped without running. To be documented.
29. **`ErrFail` stands only in a handler,** between `SetErr` and `End SetErr`; elsewhere it is a compile
    error. The original manual describes it for handlers only, and no program found uses it
    elsewhere: the five uses on the CD stand in handlers, and the sources of AmiBlitz 2 and 3
    only name the token. So no exit takes a handler out of the middle of the chain.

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

When a block ends, its handler goes first, then its `Defer`s run, the newest first (decided,
18). An unwinding that leaves several blocks, as a `Goto` or `Return` does, takes the entries from
the top, so it ends the blocks one after the other from the inside out.

**The exit unwinds first.** A Return with runtime error checking takes the entry of the Gosub out of
its list and moves the return addresses, and a Pop Gosub takes the address off the stack.
Both run the `Defer`s before that. So a handler of the call that takes an error of a `Defer` finds
its call as it was, and its `Return` goes behind the Gosub.

**An error in a `Defer` drops the other `Defer`s of its block** (decided, 15), and nothing else. The entry of a
`Defer` stays in the chain while its statement runs, with 0 in place of its routine. So it does not run twice, and an
error finds which `Defer` has failed. It leaves the chain when the statement has ended. What the statement opens itself
lies above it. So an error, or an `End` in the statement, finds everything it needs in the chain from the top down to the handler:

- a `Defer` is run, also one that the failing `Statement` has executed itself (decided);
- an entry without a routine only goes.

**An error takes two steps:** first each entry without a routine above the handler passes this on to the next entry below, when
that is a `Defer` of the same block (the same P and d), and nothing runs; only then the walk runs
the `Defer`s that are left. In one step an `End` in a `Defer` further up would run one that has to be dropped. The same holds for an
error without a handler: in `Defer A : Defer Fail : End`, A does not run, and a `Defer` in front of a block around the two does.

The entries to be dropped always lie directly below the failed one: the `Defer`s of a block lie together, and the handler of the
block has gone before the first of them runs (18). So the handler that takes the error lies below them all, and nothing
is taken out of the middle.

When a statement has ended, entries above its own can only come from an assembler `RTS`; they go without
running.

Exits that lie inside one another need nothing of their own, since nothing is noted about an exit. Checked on the host model
([model.md](model/model.md)).

At `End` and after Ctrl-C a handler that is still registered can take such an error, and the program goes
on in it (decided).

**The registers.** The end of a block, a pass, a `Goto`, a `Pop` and the end of a procedure keep D0, the value of a
`Select` or the result of a Function, at the end of a string Function A3, and what the generated code relies on (A4, A5, the string work area). A
Return and a Pop Gosub that run a `Defer` keep no more than that: they are BASIC statements, and assembler must not
expect unchanged registers behind them, as behind a `SetErr`. Without a `Defer` to run they change no register, as today.

The pointer names the variable, not the memory it owns at the moment. A new buffer for
`a$` changes nothing in the list, and nothing is searched.

| Case | Release routine | Pointer |
|---|---|---|
| a local string | the string release of the runtime | the variable |
| a local NewType | generated for the type | the variable |
| a local array or List | generated for the element type, or a general one with a description | the variable |
| all locals of a call | one of the runtime | the table of the procedure (`local-variable-cleanup`) |
| `Defer` | generated from the deferred statement | the frame (A4) |
| the local list of memlib | `release` | the list to keep |

### The entry

An entry has a head: the entry before, the scope (call and block) and the release
routine. Behind it lies what the routine needs, for a `Defer` the frame, from which its
routine reads the variables. The entries of the two later changes have the same head.

### Where the entries lie

In the records of seterrlib, handlers and `Defer`s alike, in one chain: eight records in the
runtime, further ones by `AllocMem`. A place in the frame was the other candidate:

- a Gosub makes no frame, so a recursion by `Gosub` needs the records anyway, and the main
  program has no frame either;
- `UNLK a4 : RTS` is the documented end of an assembler procedure
  (`docs/blitz2/call-frames.md`, "The rule for A4"). An entry in the frame would then be read
  from a stack that is no longer in use; a record outlives it.

The price, measured on the prototype ([prototype.md](prototype/prototype.md)): to add a `Defer` costs what a
`SetErr` costs, 319 cycles, and the end of its block 446 against 421. With more than eight entries at a
time it can need memory (decided, 24). The entries of the two later changes are to be looked at again there.

**The handler is the newest entry of its block.** Checked against a literal reading of the decisions
on a host model ([model.md](model/model.md)). A `Defer` that is executed when the newest
entry is the handler of the same block is linked in below it: six links are written, since the free
records follow by the links as well, and the head stays. So every exit takes entries from the top only, and the decisions follow from the
order: at the end of a block the handler goes first (18), and an error it takes leaves the
`Defer`s of its block alone (13). `SetErr` and `ClrErr` remove and run what lies deeper than
their block, and replace or remove the handler of the block; its `Defer`s stay. A `Defer` also first
removes and runs what lies deeper than its block, left by an `On..Goto` or a `For` without
`Pop For`. `ClrErr`, `SetErr` and the end of a block are one operation today and become two.
A `Defer` in the body of a handler belongs to the block of the `SetErr`.

The **head of the chain** is what seterrlib keeps of its newest record today: P, the address and d,
which the test in front of a removal reads without a call. An error can happen in a library, with
any values in A4 and A5, so nothing in a register can lead to it. A program has one chain.
Every change writes the finished entry first and the head last. A `Defer` that runs stays in the chain, and
the head moves when its statement has ended. **The three values are written in the order P, address, d.** Each is one
write, and only the address is followed: P and d repeat what the entry holds and are only compared
by the test in front of a call, and a routine that is called on the system stack changes
nothing. So an interrupt routine that calls a subroutine sees a valid chain at every instruction, in any
order of the three, as long as the entry is complete before the address leads to it. A `Defer`
below the handler writes the link of the handler to it last. Checked on a 68000 at every instruction
boundary by the trace exception, with two controls broken on purpose (`prototype.md`, "The order of the
writes").

**An entry fits the 32 bytes of a record:**

| at | handler | `Defer` |
|---|---|---|
| 0 | P, A7 at the statement | the same |
| 4, word | kind, 0 | kind, 1; 2 while its statement runs |
| 6, word | d | the same |
| 8 | the entry before it | the same |
| 12 | the record behind it | the same |
| 16 | the handler | the routine, 0 while its statement runs |
| 20 | the message of its error | A4 at the `Defer` |
| 24 | head of the list of Gosubs (checking) | free |
| 28 | head of the list of For loops (checking) | free |

Every removal works from the top, so the entry that stays cannot leave the chain before one above it, also at an `End`.

The records do not stay in the order of their addresses, so a block of `AllocMem` has a link of its own
in front (260 bytes).

**At an error** the handler is chosen first. While the entry at the head belongs to a
scope inside that of the handler (a call further in, or the same call and a greater
depth), it is taken from the chain and run. The stack pointer stays where the error
happened, below all frames that are left, so their variables are still there. Only then
it goes back to P of the handler, and the handler starts.

**An error without a handler.** Three cases, told apart by the runtime error handling the program
is built with (run, [prototype-end/end.md](prototype-end/end.md)). The compiler links debuglib or
rundebuglib (`compile.c:778-787`) and says so in the word that the init of seterrlib gets today for the
checking (`libcall.c:989`), a value of its own for the debugger, in the same bytes:

- *under the debugger:* nothing is unwound. The debugger shows the place and waits. As today
  the program can then go on: a step or RUN executes the statement again, SKP passes over
  it. The `Defer`s run when their blocks end. Running them at the error would take from the
  program what it still needs. Ending the program there is an abort (16);
- *with runtime error checking, without the debugger:* the `Defer`s run, then the error is raised
  again at its own place: with its stack pointer and registers but D1, which no trap handler reads.
  The requester shows the message of the error. It shows no place, today neither;
- *without checking:* the `Defer`s run, then the error is raised again in the same way and goes to
  exec as today ("Software Failure").

After two errors no `Defer` runs (run; decided: a limit to be documented): one in a SetInt routine, which
rundebuglib shows from the next statement of the main program, and one in a run from the editor
without the debugger's module `blitz2:defaultdbug`: debuglib is linked, and it ends the program without a message.

When an exit lies inside another, as an `End` in a deferred statement, an error ends them all, and each
deferred statement it ends drops the others of its block ("The structure").

A deferred statement has a debugger's trap with its source line, as a handler's statements
have, so a step stops there.

**The end of the source** is a runtime error of its own with checking ("End of Program"). The open
`Defer`s run in front of it, so also under the debugger.

**Ctrl-C** ends the program through `ctrlcend` of runerrlib, which jumps to the end and leaves the
stack. Proposed: in a program with a `Defer` the compiler links the calls of `ctrlcend` (token `$C321`,
`fixjsrs`) to a routine of seterrlib. That one runs the chain and then jumps to `ctrlcend`, whose
address the init gets. runerrlib and exitslib stay as they are, and so does every program without a `Defer`. Run
at an NPrint ([prototype-end/end.md](prototype-end/end.md), with the other ways looked at):

- the statements run on the stack of the place, with A4 and A5 right and before the libraries end, and the
  return code is 20;
- Ctrl-C while a `Defer` runs ends that statement, and the older ones run; so also after an error
  without a handler, whose requester does not come then;
- a handler does not start. While one runs, its `Defer`s and those around it run;
- an error in a `Defer` that runs after Ctrl-C is raised as at `End`: a handler still registered takes
  it and the program goes on; without one the requester comes and the return code is 0.

**The end of a pass** is where `seterr-pass-scope` removes the handler: in a loop with a `SetErr`
directly in its body, and here also in one with a `Defer` there. A loop that has them only in a
block inside it keeps the removal at its exit.

**"Out of Memory!" without a handler:** `err1` of memlib frees all memory before it raises
the error, unless a handler will take it (`live` of seterrlib, #1472). The `Defer`s that run
then (decided, 16) would read freed strings. So `live` answers "keep" also while the chain
holds a `Defer`; memlib stays as it is, and its end frees the memory.

**The first `Case`:** the removal stands in front of taking the value of the `Select` off the stack. Behind it
A7 is higher, and the `Defer`s count as those of a call that has ended and would be dropped (run).

**A procedure with a `Defer` always gets a frame,** also without parameters and locals. Otherwise A4 is the
caller's, and the end of the procedure would run the `Defer`s of the caller (run).

**The end of a string Function:** its result lies in the string work area. The base of the work
area is moved behind it while the cleanups run, or a `Defer` that builds a string would
overwrite it.

**A library function as the statement** is a "Syntax Error" today. Behind `Defer`, and only there, it
is compiled as an expression whose result is dropped; for a string the work area goes back to
where it was.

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

1. **Records or a place in the frame:** the records are chosen, see "Where the entries lie". To
   be confirmed by the measurements.
2. **Ctrl-C:** a way without a change of runerrlib or exitslib has been run, see "Ctrl-C". That
   the program goes on in a handler after Ctrl-C when a `Defer` fails is decided.
3. **`Defer`**, in its first, simple form (decided, 10):
   - Proposed: its routine reads the variables when it runs. A program must not rely on
     that, so a later version may keep the values from the `Defer`. The entries of a call
     run before its variables are freed, so they are still there.
   - **Reached again while its entry is in the chain:** nothing changes, the
     entry keeps its place (decided, 14). The case of a `Goto` back inside the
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
   - **`SetErr` and `Defer` in the body of the same loop** have the same scope, the pass
     (decided, 17). For an error that this handler takes the `Defer` does not run then, since
     the pass goes on (decided, 13). It runs at the end of the pass, or when the handler
     leaves the loop with a Goto.
   - **The capture list** (decided, 12). ByVal keeps the value in the entry, ByRef the
     address. The compiler knows the size of the list; whether it fits a record is open.
     A string by value is a copy, which needs a table to free it, so the list comes at the
     earliest with the tables. Until then `Defer(` is a compile error that says so
     (decided, 21). Proposed: `ByVal` and `ByRef` are words only inside the list, no tokens, so that programs with
     variables of these names stay as they are. What a `Defer` with a list does with
     a variable that is not in it: open.
   - **`Defer` as a new token** takes a name from no source of the CD or of AmiBlitz3 (searched;
     one LZX archive of the CD was not unpacked). Its number must not be one that AmiBlitz3
     uses; the first free in both is 220.
   - **At the end of the program:** decided, 16.
   - **Switching the cleanup at the end off** is meant for programs that want all of the RAM
     and leave the system unusable, so that only a reset is left. Such a program can reset the machine itself and never reaches
     its end, so nothing runs then. A switch of the compiler would save memory: the code
     that frees at the end, and the links of the list of strings, which only the end needs.
     The cleanup at the end of a scope stays, it gives memory back while the program runs.
     Not in this change (decided, 16). Proposed: the freeing at the end is kept apart from that of
     the scopes where it costs nothing, so that it can be left out later. How much it saves is not measured.

## Costs (D-056)

On a 68000 without checking, in cycles. "Original" is from `seterr-scope`, the other columns are measured
with the prototype of the runtime (records; [prototype.md](prototype/prototype.md), with all values
and the method). A pass is that of the statement alone; the 760 of `seterr-pass-scope` have the jump over the
handler in addition:

| | Original | Today | With this change |
|---|---|---|---|
| `SetErr`, new; replacing one | 108 | 319; 450 | 323; 369 |
| the end of a block with one handler | 0 | 421 | 381 |
| the end of a block with nothing to remove | 0 | 60 | 60 |
| a pass of a loop with a `SetErr` in its body | 108 | 740 | 704 |
| a Return in a program with a handler that a call can reach | 16 | 54 | 54 |
| a Return with one handler to remove | - | 289 | 309 |
| an error to its handler | - | 1182 | 1103 |
| a `Defer` | - | - | 319 |
| the end of its block | - | - | 446 and the statement; two 1001, five 2073 |
| a pass of a loop with a `Defer` in its body | - | - | 764 and the statement |
| the same with a `SetErr` and a `Defer` | - | - | 1800 and the statement |

A `Defer` costs what a `SetErr` costs: 764 for a pass against 740 today.

Measured beside these:

- the registers: an unwinding saves D0, at the end of a procedure also A3. All 15 would cost 261 cycles;
- the search whether the `Defer` is reached again: 293 for a `Defer` that is the newest entry, 86 more
  for each entry in front of it;
- a Return with a `Defer` to run: 663, each further one 338. Every Return in a program with an entry that
  a call can reach pays the test, 54. Of the procedures only one with a `Defer` in its own body pays
  at its end, 32 for the test; with one `Defer` to run the procedure costs 986 more, and a frame where it has none
  (about 28, estimated);
- keeping the place of the exit while a `Defer` runs is in these values: two writes into the entry;
- an error that passes 0, 1 and 5 `Defer`s: 1103, 1800 and 3528;
- the size of a program with a `Defer` and no `SetErr`: 3316 bytes against 304 of the empty one (with checking
  6408 against 3400). seterrlib grows from 1780 to 2960 bytes, and with it a program with a `SetErr`
  and no `Defer` by 1080 bytes. In the code a `Defer` takes 22 to 24 bytes and its statement, the end of
  its block 14, the end of a procedure 14.

A program with a `Defer` is compiled twice, as one with a `SetErr`. A program
without a `Defer` and a `SetErr` has to stay byte-identical; Ctrl-C needs no change of runerrlib.

## The runtime as built (group 3)

The ends of blocks, passes and calls; errors, `End` and Ctrl-C are group 4. The interface is in the header of
`libs/seterrlib/seterrlib.c`. What differs from the prototype or was open:

- **Three new routines:** `recclh` ($D803), `recclr` for `ClrErr` and an empty `SetErr` in a program with a `Defer`: it
  keeps the `Defer`s of its block; `recproc` ($D809), the end of a procedure; `reccall` ($D80A), in front of the inline code that
  ends a call: Pop Gosub, and a Return behind `RunErrsOff`. The prototype's `recblk` is not taken over: `recclr`
  has the fast path for a single `Defer` itself. A program with a `SetErr` and no `Defer` uses none of the
  three, so its code is unchanged and only the library is larger.
- **The removal comes first** in `recret` and `recpop` too, in a program without a `Defer` as well, which nothing can notice there.
- **The registers:** no exit without a `Defer` to run changes a register (test `defer-calls`, case `registers`).
  One that runs a `Defer` keeps D0, A4 and A5, at the end of a procedure A3 as well. D1 at the first `Case` needs nothing: the removal
  stands in front of the taking back of the value.
- **The CD's errtraplib** has one handler for the whole program. It is cleared when no *handler* is left in the chain; with a
  `Defer` left the chain is not empty then.
- **The order of the writes** was checked on the library itself at each of 5549 instruction boundaries of a run that adds and removes
  entries (`defer-setint-steps`, on the a500 and the a600): no invalid chain. Two controls broken on purpose, the address before the entry
  is complete and the link of the handler first, gave 85 and 11 invalid ones.

Cycles on a 68000 without checking, by the method of the prototype:

| | Before | Prototype | Built |
|---|---|---|---|
| `SetErr`, new; replacing one | 319; 450 | 323; 369 | 333; 391 |
| the end of a block with one handler | 421 | 381 | 385 |
| the end of a block with nothing to remove | 60 | 60 | 60 |
| a pass of a loop with a `SetErr` in its body | 740 | 704 | 718 |
| a Return with no entry; with one handler to remove | 54; 289 | 54; 309 | 54; 311 |
| a `Defer` | - | 319 | 326 |
| the end of its block, without the statement | - | 446; two 1001, five 2073 | 480; 1041, 2030 |
| a pass of a loop with a `Defer` in its body | - | 764 | 804 |
| a Return with a `Defer` to run; two | - | 663; 1001 | 642; 951 |

The library has 2596 bytes instead of 1804 (prototype 2960). A program with a `SetErr` grows by 740 bytes, by the library alone.
The smallest programs, without and with checking: empty 268 and 3324 bytes, one `SetErr` 2932 and 6004, one `Defer` 3036 and 6180,
both 3092 and 6268.

## The runtime as built (group 4)

Errors, `End`, the end of the source and Ctrl-C. What differs from the prototypes or was open:

- **Two new routines.** `recall` ($D80B) runs all open `Defer`s. The compiler calls it in a program with a `Defer` in front
  of the code of `End`, and at the end of the source between `finalscheck` and the debug record of the last line, so a
  stack error there is still found first and the `Defer`s run in front of "End of Program". `recctrlc` ($D80C) is `recall` and a jump
  to runerrlib's `ctrlcend`. `fixjsrs` links it in place of `ctrlcend` in a program with a `Defer`; runerrlib and exitslib
  are unchanged.
- **The arguments of the init.** Its first long has the bit 1 in addition under the debugger, and the address of
  `ctrlcend` is a fifth long. Both only in a program with a `Defer`, so a program with only a `SetErr` keeps its own code.
- **`choose` changes nothing** but the field for the handler that it found. Where the program goes on is its answer: `start` (a handler),
  `final` (no handler, and there are entries), or 0 (nothing to run, or the debugger).
- **The two steps** are one routine, `leave`, for both. The first is one walk from the top to the handler that compares each
  entry without a routine with the next one. Groups 3 and 4 were first built with a note of the exit in each running entry, and
  an error dropped all that this exit had still to run, also in other blocks; that was a wrong reading of 15.
- **The error again.** `final` keeps all registers on the stack, runs the `Defer`s and raises the error at the `TRAP #0` of the program
  itself. The trap handler behind errtraplib gets the same place, stack pointer and registers as without a
  `Defer` but D1, which has the answer of the hook; none reads it (`defer-place`).
- **The CD's errtraplib** gets a start of its own, `direct`: it takes the newest handler and drops the `Defer`s above it. Without
  a handler the error is reported as without a `Defer`, and none runs. The normal exits and `End` run them (`defer-cdlibs`).
- **The handler in the block of the failing `Defer`.** At a Return the handler is the newest entry of its block and goes first
  (decision 18). So a `Defer` of the same block that fails there is an error for the handler further out; the one of the
  subroutine takes it only from a block inside. The scenarios of a Return are
  tested so.
- **The end of the source with runtime error checking in a subroutine** is a "Stack Error on Exit" first, as without a `Defer`. A handler
  takes that error, and the `Defer`s run on the way to it.
- **The debugger.** A step over the last statement of a body stops at the `Next` first, which has a line, then at
  each deferred statement (`debugger_defer`). An error inside a deferred statement stops there, STP repeats it, and behind SKP the
  exit goes on with the older `Defer`s.
- **`End` in a deferred statement** runs the `Defer`s that the exit around it still had to run.

Cycles on a 68000 without checking, by the method of the prototype:

| | Group 3 | Prototype | Built |
|---|---|---|---|
| an error to its handler, past no `Defer` | 1269 | 1103 | 1105 |
| the same past one and past five `Defer`s | - | 1800; 3528 | 2011; 3658 |
| the end of a block with one `Defer`; two, five | 480; 1041, 2030 | 446; 1001, 2073 | 479; 1069, 2070 |
| a Return with a `Defer` to run; two | 642; 951 | 663; 1001 | 665; 979 |
| a `SetErr`, the end of its block, a pass, a Return with one handler | 333, 385, 718, 311 | 323, 381, 704, 309 | unchanged |

The prototype kept fewer registers for an error past a `Defer`. With checking an error past no `Defer` costs 1158.

## The runtime as built (final)

With the rule that a `Defer` that fails drops the others of its own block only. Cycles as above, measured with the compiled
statement ([perf-built.bas.in](prototype/perf-built.bas.in)), the call of the empty deferred `Statement` (36) taken off:

| | Before the rule | Final |
|---|---|---|
| a `Defer` | 326 | 325 |
| the end of its block; two, five | 479; 1069, 2070 | 471; 1025, 1990 |
| a pass of a loop with a `Defer` in its body | 804 | 796 |
| a Return with a `Defer` to run; two | 665; 979 | 634; 935 |
| an error to its handler, past no `Defer`; one, five | 1105; 2011, 3658 | 1104; 1951, 3566 |
| a `SetErr`, the end of its block, a pass, a Return with one handler | 333, 385, 718, 311 | unchanged |

With runtime error checking: an error past no `Defer` 1158, a `Defer` 758, of which 432 are the trap in front of every statement.

Sizes: seterrlib.obj 2880 bytes (before the change 1780). A program with a `SetErr` and no `Defer` grows by 976 bytes: each of the 124
compared programs whose size differs. Programs without both are byte-identical to the build before the change (fc0d82acb), and of 803 library
files only seterrlib.obj differs. All differences are listed in [prev-intended.txt](prev-intended.txt).

Free memory on the a500 (`memory_a500`): 2776 bytes less than before the change, with memsrc loaded 2800; accepted as the new reference values. TED with the compiler is
2800 bytes longer.

The library has 2916 bytes instead of 2596. A program with a `SetErr` and no `Defer` grows by 272 bytes, by the library alone
(98 programs of the tests, each by exactly that), one with a `Defer` by 284 to 392, and every other is unchanged.
The results that differ from the build before the change are in `prev-intended.txt`, one entry of `PREV_INTENDED` a line.
