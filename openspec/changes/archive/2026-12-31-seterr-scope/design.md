# Design

## Context

Motivation and rule: [proposal.md](proposal.md). What exists today:

- `doseterr` emits the handler inline and skips it. errtraplib keeps one
  handler address and one stack pointer. With runtime error checking, three
  static longs per `SetErr` keep A4 and the heads of the lists of Gosubs and
  loops ([call-frames.md](../../../../docs/blitz2/call-frames.md)).
- `SetErr` is refused in procedures, and a label belongs to its procedure
  (`eval.c:4914`). A handler therefore always belongs to the main program and
  its root frame.
- `For` keeps 0 to 12 bytes of values on the stack while its body runs, with
  checking also its list entry. A `Select` keeps its value until the first
  `Case`. Nothing else stays there.
- Without checking a Gosub is a `jsr` and a Return an `rts`. With checking a
  list entry lies above the return address, and the Return moves the address up
  one long before its `rts`.
- `compile.c` can run its pass again: for "smallest", which every executable
  gets, and after too small object buffers.
- Programs on the CD: 45 handlers with instructions; all leave with `End`,
  `Goto` or `ErrFail`, none reaches `End SetErr` (script, heuristic). Most stand
  at the start. `SHAPESMAKER.BB` (lines 83, 123, 130) puts `SetErr` and the
  guarded command into one `If`, and the handler leaves with `Goto here2`.
  `INTUITOOLS.BB` (line 929) has one in a `Repeat`, `Case` and `If`, with
  `ClrErr`. `FAST21.BB2` (lines 499, 710-714) installs it in a Gosub helper.
  `ERRHANDLER.BB` reads the message from D0.

The way to this design and the rejected forms:
[debate/summary.md](debate/summary.md). The rules of D2 to D4 come from the two
reports of round 8 there, checked in models on the host. Of these, the records of
D2, the Return and Pop Gosub of D3 and the choice of the record in D5 **have run
as 68000 code** on the emulated 68000 and 68040, in both modes and behind
`RunErrsOff` ([prototype.md](prototype/prototype.md)): every handler started on
the stack of its `SetErr` and every Return went on behind its Gosub. The hook of
the port's errtraplib, the entry for the CD's (D5) and the release of local
memory (D6) have run too ([hook.md](prototype-hook/hook.md)). **Not yet run on an
Amiga:** depth and K from the compiler (D1, D4), `Goto` and the blocks other than
`For` (D2), `End SetErr` and `ErrFail` (D5).

## Goals / Non-Goals

**Goals:** the same rule with and without runtime error checking; no change in
programs without handlers; no allocation during recovery; a handler does not run
on reused stack, except in the cases listed under "Limits".

**Non-Goals:** the exclusions of the proposal. Closing files or other resources
an abandoned call opened. Undoing assignments. Repairing a misused `Goto`.

## Decisions

### D1 A block is a scope

The scope of a `SetErr` is the innermost open block in the source: `For`,
`While`, `Repeat`, a branch of `If` (up to `Else` or its end, for a one-line
`If` the end of the line), a branch of `Select` (up to the next `Case`,
`Default` or `End Select`) or the part of a `Select` in front of its first
`Case`. Outside every block it is the running subroutine, else the main program.
Conditional compilation (`CNIF`) is no block. The body of a handler belongs to
the block of its `SetErr` and is no block of its own.

The stack cannot tell the blocks of one call apart, since most keep nothing
there. The compiler gives each operation two numbers:

- **depth d:** the number of blocks open around it in the source;
- **K:** the bytes these blocks keep on the stack at that place, without those a
  `Pop` has removed: values of the loops, with checking 4 more for each, and the
  value of a `Select` in front of its first `Case`.

A block that begins in front of a `SetErr` must not end inside its handler, since
depth and K would have no meaning there: `If x Then SetErr` with the handler on
the next lines, whose `If` ends with its line. This is a compile error, as it is
for a `Case` (`caseblock`, `tokens1.c:1336`). The CD has no such program.
The reverse, a block that begins inside a handler and is still open at its
`End SetErr`, is a compile error too. The CD has none of these either.

`fordepth()` (`tokens2.c:1131`) is not this depth: it also counts an open
`SetErr`, which `popforstay` needs.

### D2 Records on a stack of their own

**The structure.** The registered handlers are a stack. Its key is the place of a
handler in the nesting of the program: first the call, then the block in it (depth
d). Calls and blocks end from the inside out, and a new handler always stands in
the innermost call and block, so the stack is ordered by the key without sorting.
Behind every statement this holds: the handlers on the stack belong to calls that
run and blocks that are open, the innermost on top, and each block has at most one.

- **The call** has no number, but it has a part of the stack. P, the stack pointer
  at the `SetErr`, tells which call a handler belongs to: P < A7 is a call that has
  ended, A7 <= P <= A7+K the running one, P > A7+K a call around it. K, the bytes of
  the open blocks, is the size of the running call's part.
- **The block** cannot be seen on the stack, since most blocks keep nothing there
  (D1). The compiler knows d.

**The operations** are two: *remove down to a place* (call, d), which takes every
handler from the top that lies at the place or further inside, and *add*.

| Statement | Remove down to | Then |
|---|---|---|
| `SetErr` | the running call, d of its block | add; with the one removed this replaces the handler of the block |
| `ClrErr`, end of a block, `Pop` of a block, `Goto` out of a block | the running call, d | - |
| `Return`, `Pop Gosub` | the call that ends, d = 0: every P <= A7 (D3) | - |
| taking an error | the running call, without its blocks: every P < A7 of the error | the newest handler starts (D5) |
| `End SetErr`, `ErrFail` in the handler | the running call, d of its `SetErr` | the error is raised again with the message in the handler's record |
| `ErrFail` elsewhere | the newest handler that has taken an error, that one included | the same |

For a block end, a `Pop` and a `Goto`, d is the depth inside the outermost block
that ends. The removal runs before the block's values leave the stack. That of a
loop stands at its exit (behind the test of `Next`, at the target of `While`'s
branch, behind the branch of `Until`) and not in each pass, so the handler of one
pass applies in the next. The value of a `Select` without a `Case` leaves at its
`Default` or `End Select`.

Two questions about the key, checked with the models of "The rework" below:

- **Is K needed?** Yes, in every removal and in `SetErr`. It is no special case but
  the other end of the running call's part of the stack; with K = 0 the test is
  P = A7. Leaving it out fails in two ways. `Pop While` in a `For` inside that
  `While` removes a block whose handler lies above the values of the `For`. And after
  a `Goto` out of a `For` without `Pop For`, back to the start of that loop, the values
  of the abandoned loop stay on the stack: only A7+K reaches the handler of the same
  block below them, and `SetErr` replaces it. Without K in `SetErr` it stays under the
  new one, and an `ErrFail` in a subroutine of the new handler finds it.
- **Does the compiler know something better?** The place of the block itself, A7 plus
  the bytes of the blocks inside it, is 0 bytes away for everything but such a `Pop`,
  and P and d would then be a pure lexicographic key. It is right for all programs
  that leave a loop with `Pop For`. After the `Goto` above it leaves the handler of
  the abandoned loop registered even behind the end of the new one. *Rejected* for
  that; the cost of K is 0 to 4 cycles in a `SetErr` and 20 in a removal.

**The records.** A new library that the compiler embeds, as gosublib, keeps one record
of 32 bytes per handler: P, d, the record before and the one behind it, the handler's
address, the message of the error it took, and with checking the heads of the lists
of Gosubs and of loops. One runtime serves both modes, so without checking the
two heads are unused. `topsp` holds P of the newest record and `topdepth` its d, so
that a Return and a removal with nothing to do need one or two comparisons.

In front of the first record stands a sentinel with P = $FFFFFFFF and d = -1, which
belongs to no call: every search from the top ends there without a test for the end.
The record behind the newest one is where the next handler goes. Eight records form
a block, but only the allocation knows it. The first eight are part of the runtime,
so eight handlers at a time need no allocation. Further blocks come from `AllocMem`,
256 bytes each: at this size memlib's planned object pool would pass the request on
to exec anyway. They are linked behind the last record and stay allocated until the
program ends.

Every removal removes first while P < A7, then while P <= A7+K and the depth is at
least d. The first step finds something only behind an assembler `RTS` or jump. P
never grows from an older record to a newer one, since `SetErr` removes P < A7 before
it adds, so the first record that stays ends the search.

- Block ends and `Pop` get code only where the block, or a block inside it, has
  a `SetErr`; it may stand behind the `Pop` in the source (D4).
- **Goto** gets code if it leaves such a block. A `For` that no `Pop For` has
  removed counts as not left, and neither do the blocks around it. That holds in
  both modes, also for a loop that keeps nothing on the stack without checking;
  its handler then stays, but always on a valid stack. A `Goto`
  inside the same block, for another attempt, removes nothing. In `SHAPESMAKER`
  the `Goto here2` of the handler ends the handler of the `If`.
- **Behind Pop Gosub**, up to the next jump, label or `SetErr` or the end of that
  block, a `Goto` and a `Pop` of a block that keeps nothing on the stack get no
  removal. The records of the call are gone already, and the removal would hit
  those of the caller. Block ends keep theirs.

A further block is needed only when `SetErr` has removed nothing. If there is no
memory for it, `SetErr` raises "Out of Memory!" and has changed nothing. The
handler registered so far takes it.

The runtime's init empties the records and sets `topsp`, since a program can run
again from the editor without being loaded again.

Built in `libs/seterrlib` (library 64010, `$D800` `recset`, `$D801` `recclr`):

- `SetErr` passes d in D0, A7+K in A1 and the handler's address in A0. As a
  statement of its own it may change these three; the original's changes D0 and A0.
  Every other statement keeps all registers, since D0 can hold the value of a
  `Select` or a result there: d and K are pushed as one long. The arguments do not
  stand behind the `jsr`, since a debugger may run a library call through with a
  replaced return address (call-frames.md).
- A removal compares before it saves registers: when P of the newest record is above
  A7+K, it returns. `recdrop` does the same for a Return (D3).
- The test for the system stack (D7) stands inline in front of every change.
- **The test in front of the call.** Where a block ends in which no `SetErr` of its own
  stands, only one in a block inside it, there is no handler to remove as a rule.
  There the call of `recclr` is skipped when `topdepth` < d and A7 <= `topsp`:

  ```
          cmpi.w  #d,topdepth
          bge.s   1f
          cmpa.l  topsp,a7
          bls.s   2f
  1:      the call of recclr, 14 bytes
  2:
  ```

  It needs no K. The search of `recclr` ends at the first handler of the running call
  with a smaller depth, and the first comparison says that the newest one has a
  smaller depth. The second leaves the handlers of calls that have ended to `recclr`.
  So the call is skipped only when it would change nothing.
  - *Where* (`errscope_expects`): one rule for every removal, whatever statement it
    belongs to: no `SetErr` stands in front of it in one of the open blocks from the
    depth d on, unless a `Pop` has removed that block. This holds for the end of a
    block around the one with the `SetErr`, for a `Goto` behind the `Pop` of its
    block and for a `ClrErr` in a block without a `SetErr`, which gives a warning
    (D8). The end of a block with a `SetErr` of its own, the `Goto` out of it, its
    `Pop` and `ClrErr` find a handler as a rule, and there the test would cost 30
    cycles and 18 bytes for nothing. A `ClrErr` outside every block has no test
    either: no block is open there that could lack a `SetErr`.
  - *Address:* absolute, from `$D807` `rectop`, a token whose "routine" is the runtime's
    data. It holds in the main program and in both modes; a variable at A5 would save
    4 bytes and 8 cycles, but the runtime would need A5 then, also in the supervisor
    mode of an error and in a line of assembler that has changed it.
  - *Rejected:* the depth alone, 30 cycles less. A handler can stand registered with a
    stack pointer below A7: after an assembler `RTS`, or in a loop left by `Goto`
    without `Pop For` or entered in the middle. The removal that then is skipped has
    to remove it. In random programs of that kind 4 runs of 7.7 million programs
    reached another handler; with the second comparison none did, and the handlers
    registered were the same after every statement.
  - *Return* gets nothing from `topdepth`: its handlers are those of a call, whatever
    their depth, and its one comparison with `topsp` stays.
- The init gets checking or not and `sethook`'s address or 0 on the stack from
  `makeinits`.
- The first pass writes nothing for a `SetErr`: its code is used only if no
  `SetErr` counts.
- The refusal of `SetErr` in an EXC line (D7) came with it: the line has no first
  pass, so the handler's body would have run as part of the line.
- **Bytes:** `SetErr` 20, with K 22 (before: 18, with checking 68);
  `ClrErr` 12, inside a block 14 (before: 6); a block end and a `Pop` 14, with the
  test in front of the call 32. The library is 1848 bytes as a file; 1472 of them are
  code and data in the program, 304 data with the first block.
- **Behind Pop Gosub**, "the next jump" is a `Goto`, `Return` or `End` in the same
  block as the `Pop Gosub`, as for the marks of `Pop For` (`forblockend`): one in a
  deeper block is conditional, and the code behind that block is still behind the
  `Pop Gosub`. `errscope.gosubpopped` holds the state.
- **Goto** gets 14 or 32 bytes in front of its `jmp`, also behind the Pops of the same
  blocks, which have removed the handlers already: another SetErr can stand
  between them.
- **End SetErr and ErrFail** (D5) are `$D802` `recend` and `$D803` `recfail`.
  `recend` gets the arguments of `recset`: the handler's address, d of the `SetErr`
  and K at the statement. End SetErr and an `ErrFail` in a handler take 16 bytes,
  inside a block 18 (2 more when the handler begins more than 32 KB in front);
  `ErrFail` elsewhere takes 6, as before.
- Both first remove the records whose stack has gone (P < A7), as D2 does.
- If the handler's own record has no message, no error led there (a `Goto` into the
  handler), and the program goes on behind the statement.
- On the system stack both raise the last message and leave the records alone.
- **Forever** gets no removal: the program does not go on behind it.
- The first `Case`, `Default` or `End Select` removes in front of its comparison;
  the value of the `Select` is in D0 there, which `recclr` keeps.

### D3 The test in the Return

A record of the ending call has P at the slot of its return address or below;
those of outer calls have it above. At the Return nothing else is on the stack,
so one comparison is exact. At an error it would not be: another call can run at
the same height by then.

```
drop:   cmpa.l  topsp(pc),a7    ; A7 as the jmp or jsr has left it
        bcc.s   1f
        rts
1:      on the system stack (D7): rts
        remove from the top while P <= A7, A7 being that of the entry; rts
```

| Statement | Code in a program with the tests | Bytes more | Cycles more |
|---|---|---|---|
| Return, unchecked | `jmp drop` in place of the `rts` | 4 | 38 |
| Return, checked | a copy of `gosubret` that keeps A0 and ends in `drop` | 0 | 62 |
| Return behind `RunErrsOff` | as today, `jmp drop` in place of the `rts` | 4 | 38 |
| Pop Gosub, unchecked and behind `RunErrsOff` | as today, then `jsr drop` | 6 | 62 |
| Pop Gosub, checked | a copy of `gosubpop` that ends in `drop` | 0 | 36 |

The cycles are counted from the tables of the 68000 on the code as built, for a
call that has no handler left; the measured ones agree ("Measured costs"
below). The copies
belong to the new runtime, so gosublib and programs without `SetErr` do not
change. `gosubret` itself changes A0, as the original's `retchk`; the copy keeps
it, as D2 and the spec ask, for 36 of the 62 cycles. `drop` compares with A7 at its own entry: with A7 of the statement,
`Pop Gosub` would remove a live handler of the caller. The condition codes are
lost.

Built as `$D804` `recdrop`, `$D805` `recret` (the copy of `gosubret`) and `$D806`
`recpop` (that of `gosubpop`); `callremoves` (`stmts.c`) says where they are used:

- The bytes are those of the table.
- A Return and a Pop Gosub in a procedure keep today's code, gosublib's routines
  included, also in a program with the tests: no SetErr can stand there.
- A Return typed as an EXC line uses `recret` if the program has `seterrlib`, as D7
  says for `ClrErr`: a program with the tests need not contain gosublib, and the line
  would be refused with "Library not Available in Direct Mode". The line is never in
  a subroutine, so the check of `recret` fails as that of `gosubret` does.
  A `Next` in such a line still needs gosublib in the program, as in a program
  without a Return.
- `recdrop` clears the entry of the CD's errtraplib when the last record goes
  (`nohook`, as every removal does) and registers nothing when others stay.

*Rejected:* the test inline in every Return: 8 cycles faster, 10 bytes longer.
A test at the end of loops: it helps only the misuse named under "Limits".

### D4 Which programs, and the repeated pass

A `SetErr` counts only if it contains a statement or a label. An empty one
registers nothing. It emits the code of `ClrErr` in a program with a counting
`SetErr`, and nothing in one without. The latter is an intended change: today an
empty `SetErr` makes the program go on behind it after an error.

A program gets the tests of D3 if

- a counting `SetErr` stands behind a label of the main program, or
- a label stands in a loop behind a counting `SetErr` anywhere inside that loop. A loop
  (`For`, `While`, `Repeat`) jumps back without a label, so a call that enters the loop behind the
  `SetErr` can reach it.

Else no call can run a `SetErr`, and Return and Pop Gosub stay as they are.
Procedures need no tests.

All this is known only at the end of the source. A program with a counting
`SetErr` is therefore compiled again. The first pass leaves behind: the condition
above, for each block whether it has a `SetErr`, for each `SetErr` whether it is
empty, and for each `Goto` the depth to remove from. Blocks, `SetErr` and `Goto`
are numbered in the order of the source, which both passes share. The first pass
runs to its end, since it reports the warnings; the repeat comes before
`alloxadj`, which takes the sizes of the pass before. The data are cleared once
per compile, not per pass.

So a `Pop For` in front of the `SetErr` of its loop has its removal, and needs
no compile error.

Task 2.1 built this in `programs/blitz2/src/errscope.c` (the interface:
`errscope.h`). Found there:

- **A Goto up needs no data of the first pass.** Its blocks are still open at the
  Goto, so whether they get a `SetErr` further down is not known there, and
  noting it would take memory in every program. The repeated pass keeps the
  place of each label inside a block and judges the Goto itself.
- **A Goto down** is judged at its label: an open block that began in front of
  the Goto was open there too, so the numbers of the open blocks say how many
  stay. The first pass keeps this count per Goto, and only if a counting `SetErr`
  stands in front of the label: the blocks left have ended, so none of them can
  get one later. The `For` without `Pop For` and the `SetErr` of the block are
  looked at in the repeated pass, where the Goto's own blocks are open.
- **Memory:** nothing for a program without a counting `SetErr`, but 8 bytes in
  the reference of a Goto down inside a block (first pass, until its label) and 12
  in the node of each open block. The data are bits per block and `SetErr` and a
  word per Goto, in blocks of 136 bytes that exist only where a bit is set.
- **Checked** in every compile of the test runs (`BLITZ2_SIZECHECK`): both passes
  meet the same blocks, `SetErr`, labels and Goto at the same d and K, and a Goto
  finds at its label the count the first pass has kept. The special sources and
  their numbers: `tests/blitz2/errscope/`.
- **Statement** in "contains a statement or a label" is every statement that is
  not empty, also a directive such as `#c=1`.
- **Pop If, Pop While and Pop Repeat** are marked as Pop For and Pop Select are,
  so that several in a row belong to blocks from the inside out. The original
  accepts one without its block; it removes nothing.
- **`clrerrscope`** (D8) depends on a `SetErr` that can stand behind the `ClrErr`,
  while warnings are given in the first pass: it has to be given at the end of the
  block or of that pass, as `forleave` is.
- **Blocks that do not nest** (`For : If : Next : End If`) compile, as in the
  original. Behind the `Next` the `If` has a depth one lower than its records.

### D5 Taking and passing on an error

At an error A7 is the user stack pointer of the interrupted code. The newest
record with A7 <= P takes the error:

- **Found:** the records above it are dropped, it keeps the message, A4 becomes
  the root frame (without checking, which has none, the A4 the main program had
  at its start), the heads are those of the record, and the handler starts with
  A7 = P. The record stays, so an error inside the handler enters it again, as
  today.
- **None:** the error goes to the old trap handler with the place and the stack
  of the error, as without a `SetErr`. The records stay as they are.

**End SetErr** in the course of a handler, and **ErrFail** inside a handler,
remove the handlers of the block the `SetErr` stands in, as `ClrErr` there would,
and raise again the message of the record that has this handler's address among
the removed ones. If there is none, for example after a `ClrErr`, they raise the
last message. The handler is found by its place in the
source and not as "the one that took the last error": a handler can call a
subroutine that traps an error of its own. Then the last error is that other one,
and passing it on would enter the same handler again without end.

**ErrFail elsewhere** removes the newest record that holds a message, and those
above it, and raises that message; without such a record it raises the last
message. Every such `ErrFail` removes a record or finds none that has taken an
error, so it cannot enter the same handler without end. With no stored error
`ErrFail` and `End SetErr` do nothing, as `ErrFail` today.

These two rules were compared with a reference model over random programs with
recursion, handlers that call subroutines, `ClrErr` and `ErrFail` (658,000
programs, 248,000 of them with a handler entered): no difference. Two other
forms failed there: a pointer to the record that took the last error, and the
search for the handler's address among all records, which finds the record of
another call in a recursion ([review-3.md](review-3.md)).

An error passed on and not taken is reported at the place of the `End SetErr` or
`ErrFail`, as today for `ErrFail`.

**errtraplib.** The record must be chosen in `newtrap` before its `rte`, so that
an error without a live handler reaches the debugger unchanged. The port's
errtraplib gets a hook for it: a new routine `sethook` ($D206) stores the address
of the runtime's `choose`. `newtrap` calls `choose` in supervisor mode with the
message in D0; it finds the record from USP and returns in D1 where the program
goes on, or 0. With 0 the error takes the old way. The init of the runtime
registers `choose` once. Programs that link errtraplib without the runtime
(`ClrErr`, `ErrFail` or `Ern` alone) grow by 40 bytes, 48 as a file; others pay
nothing.

The CD's errtraplib loads the stack pointer stored by its own `seterr` and then
jumps. The runtime registers its entry there once at every `SetErr`. The entry
loads P of the newest record before it uses the stack, and with the tests of D3
the newest record is the right one. When the last record goes, the runtime calls
the library's `ClrErr`. It must not register again at a Return or block end: the
call would overwrite live stack. The runtime does `ErrFail` itself, since the
library's would bypass the outer handlers. Local memory is not freed there,
unless memlib is the port's.

The entry cannot test whether the newest record is live: the library has replaced
A7 and the place of the error before it jumps. A record that is not live (see
"Limits", for example after an assembler `RTS`) therefore takes an error of the
main program there, on reused stack, where the port's errtraplib finds the outer
handler.

**Which library.** The port's errtraplib and memlib carry a flag in the header,
bit 13 of the word at 12 (`LIBF_RECOVER`), which is 0 in the CD's and
AmiBlitz's. The compiler asks each of the two for its own flag, on the library
`findlib` gives, and passes the result to the init of the runtime. The place is
`makeinits` (`libcall.c`), the special cases in front of `makelibsub`. So one
runtime serves every set and every mixture. A token as the test is wrong twice:

- AmiBlitz's memlib has a $C007 of its own, an allocation routine.
- `looktoke` takes the first library whose range has the token, not the first
  with the number. With the CD's errtraplib in front of the port's, $D206 would
  bring in the second.

A program with runtime error checking, the CD's rundebuglib and the port's
errtraplib runs no handler, today as well: rundebuglib takes the CPU's vector,
errtraplib waits at `tc_TrapCode` (#1069). The runtime cannot change that.

Both sets have run on the 68000 and 68020, four mixtures on the 68020
([prototype-hook/hook.md](prototype-hook/hook.md)). The second point about tokens
is read from the code.

### D6 Memory

- **Local lists:** recovery frees every local list, newest first, before the
  handler, in user mode on the handler's stack; it reads nothing from the
  abandoned part. memlib gets an entry that frees down to a given list, here the
  global one; `memlib-object-allocator` expects a target chosen by the runtime.
  Each list is unlinked before its blocks are freed, so an error or a damaged
  block cannot start the release again from the same list. An error during the
  release starts the recovery anew with its own message; it goes on with the next
  list, and what was left of the interrupted list is lost.
- **Linking:** the release is no token but an entry of memlib's jump table
  `membase`, behind `globfree`: `release` at 16, A0 = the list to keep. The table's
  address is memlib's library variable. `makeinits` passes that variable to the
  init of the runtime if memlib is in the program and has the flag of D5, else 0.
  All libraries of the program are known by then (`fixjsrs` and `calcmaxs` have
  run), so the compiler only reads memlib's flags. The runtime itself must not
  name a token of memlib: tried as a control, one such reference linked memlib
  into a program without it and gave the procedure that used the runtime first a
  local list of its own (as in #1461). A program that has memlib only through
  strings1lib gets the release too (by the code; no case of its own).
- **Out of memory:** `err1` frees nothing if a live handler exists. It asks
  through a pointer the runtime sets, so errtraplib is not linked into every
  program: `setlive` at 20 of the same table, A0 = the runtime's `live`. With the CD's errtraplib `live` says yes for any
  record, since the newest takes the error there. Without a handler `err1` stays
  as it is. memlib's init clears the pointer.
- **Hidden lists:** the original's `globalloc` and `globfree` point `firstdata` at
  the global list during the call, so an error they raise misses the local lists
  ("Out of Memory!", "Unable to Free Memory"). In the port `firstdata` keeps the
  current list: both find the global one and hand it in a register to the shared
  part of `localloc` and `locfree`. Nothing has to be put back before an error, and
  a SetInt routine finds the right list at any moment (the prototype kept the hidden
  list in one long, which such a routine would have cleared).
- **Conflict, resolved:** `memlib-object-allocator` had planned `AllocObject` and `FreeObject` at
  16 and 20 of `membase`, the places of `release` and `setlive` here. Neither is
  built. This change comes first, so that one moved its entries to 24 and 28
  (task 6.4).
- memlib grew by 200 bytes in the prototype, in every program that links it.

Built in task 5.2 (`release` in memlib, `start` of seterrlib, `seterrargs`):

- `release` takes 0 as the list to keep for the global list. The runtime passes it,
  so it needs neither the address of the global list nor `setlive` for this.
- It is the last step but one of `start`: stack pointer, message, A4 and the heads
  are those of the handler before it, the string base and A3 follow. An error in it
  finds the record again, since A7 is just below P, and runs `start` from the
  beginning. The string work area is a block of the global list and stays.
- **Bytes:** memlib 34 (its file 32, with less padding),
  the start code of a program with a handler 4, without a memlib that has `release`
  2.
- **Mixtures**, run on the A1200 with the test of #1471 and `seterr-calls`: the CD's
  libraries with the port's memlib, and the port's with the CD's errtraplib, free the
  memory; the port's with the CD's memlib or AmiBlitz 3's keep it and pass
  `seterr-calls`. The CD's with the port's errtraplib, checked, run no handler (D5).
- **SetInt routines:** one that calls procedures and subroutines in the middle of
  the release leaves it intact (`seterr-release`, Kickstart 1.3 and 3.1), also when
  they have a local list. The list headers lie in buckets, so the routine's `newmem`
  takes the entry behind `firstdata`; `newmem` and `freelast` change `firstdata`,
  `bklast` and the entry in an order that leaves nothing in it at any moment (#1474),
  and `globalloc` and `globfree` leave `firstdata` alone (#1473).
  `memlib-headers-interrupt` calls such a procedure behind every instruction of the
  four. `release` only calls `freelast`.
- The header of the global list stays usable (#1071).

Built in task 5.3 (`globalloc`, `globfree`, `err1`, `setlive` in memlib, `live` in
seterrlib):

- `setlive` returns nothing: `release` knows the global list as 0.
- `live`, `choose` and the first step of a removal share the search (`find`). `live`
  sees a stack pointer some bytes below the one of the error. If it finds a record that
  the error itself no longer finds, the memory stays until the end of the program, which
  frees it.
- **Bytes:** the lists that stay in place took 44 from memlib (20 of them code),
  `setlive` and the question added 44 (36), so memlib has the size it had after task
  5.2: 1152 bytes as a file, 968 of them code. The order for interrupts (#1474) takes
  8 more.
- A program of the original compiler has no seterrlib. With the port's memlib it
  loses its global memory as before, and the header that stays (#1071) is what its
  handler goes on with.
- **Mixtures**, run on the A1200 with the tests of #1472, #1473 and #1471: the CD's
  libraries with the port's memlib, and the port's with the CD's errtraplib, keep the
  global memory and free the local one; with the CD's memlib it is as in the original.
  The CD's with the port's errtraplib, checked, run no handler (D5).
- A failing AllocMem makes exec 3.1 free its caches first, 24752 bytes in one session.
  The tests therefore let one fail before they measure.


### D7 Start of the handler, SetInt, direct mode

A Function abandoned while a statement is building a string, also one with a
numeric result, leaves the shared base slot shifted; nested calls add up. The
slot is the library variable of strings1lib. The program's start code stores the
address of the work buffer in it once, and every statement of the main program
finds that value there ([string-base.md](string-base.md)). Recovery writes this
start value into the slot and into A3. Compiled statements load A3 themselves;
it is set for inline assembler at the start of a handler. D0 still holds the
message at the first statement.

The runtime keeps the start value in one long and the slot's address in another, both
taken once at the start of the program, behind the init of strings1lib: the start code
passes the address (0 without strings1lib) as a third argument of seterrlib's init. That
is 6 bytes in the start code, 4 without strings1lib. Before, an error in the Function
called in `"abc"+f{}` left the slot 3 bytes too high, ten of them 30. *Rejected:* a copy
at every `SetErr`: one reached from a SetInt routine can run in the middle of a string
expression and would copy a shifted value. A program without strings1lib has no slot and
gets no restore. This is the handler's saved state that `string-memory-management` asks
for, as long as handlers belong to the main program.

`SetErr` between `SetInt` and `End SetInt` becomes a compile error. A SetInt
routine can still reach a `SetErr` through a Gosub. The records belong to the
interrupted program, so every operation of the runtime leaves them alone there.
It recognises the routine by A7 between `SysStkLower` and `SysStkUpper` of
ExecBase. Comparing with the program's stack is no test: on the emulated A1200
the system stack lies below it.

Task 1.3 measured the range ([setint.md](prototype-setint/setint.md)). It is the same
from the Shell, from the Workbench and in Blitz mode:

| Machine | SysStkLower | SysStkUpper | A7 in SetInt routines |
|---|---|---|---|
| Kickstart 1.3, 68000 and 68010 | 00CFE800 | 00D00000 | 00CFFE64-00CFFFB0 |
| Kickstart 2.04, 68000 | 00C00D08 | 00C02508 | 00C02368-00C024B2 |
| Kickstart 3.1, 68000 | 00C00DA0 | 00C025A0 | 00C023FA-00C0254A |
| Kickstart 3.1, 68020, 68030 and 68040 | 40000AA8 | 400022A8 | 400020FA-40002250 |

No routine used a master stack, and no A7 was equal to an end. The bounds of the
task are no test either: from the Shell of Kickstart 1.3 the program's A7 is outside
them.

While the program is in exec's `SuperState()`, interrupts run on its own stack, and
the range does not recognise the routine. The program's handlers stayed intact there
in all runs: the routine's `SetErr` adds a record, and its Return removes it. This is
a limit (below). *Rejected:* a flag counted by the start and the end of a SetInt
routine. It recognised these too, but every SetInt routine of an unchecked program
would pay for it, the debugger would have to take it back after an error, and it does
not see interrupt servers a program installs by hand, which the range does.

Every operation has the test before it changes something, a removal and `recdrop` only
when there is something to remove: on Kickstart 2.0 and later a routine's Return never
gets that far. The test `seterr-setint-calls` runs all operations in a vertical blank
routine while the program works with ten nested handlers, on Kickstart 1.3 and 3.1;
with the range test taken out it fails on both.

A `SetErr` typed as an EXC line in the debugger is refused with "Illegal direct
mode command", since its record would outlive the line. Such a line has no data of
a first pass: it is compiled with d = 0 and K = 0 and without a removal at a
`Goto`.

`ClrErr` and `ErrFail` in such a line use `recclr` and `recfail` if the running
program has `seterrlib` (its flag `LIBF_USED`), else errtraplib's routines as
before. With the CD's errtraplib, its `ClrErr` would take away the entry of the
runtime (D5), and the program's handlers would not run again. `ErrFail` passes the
error of the program on, as one in the program would. The tests type such lines in
the middle of a program: a line `-` in the script of the debugger module lets it
go on to its next `Stop`.

### D8 Warnings

- `clrerrscope`: a `ClrErr` in a block with no `SetErr` in that block, before or
  behind it: in a loop it can remove the handler of the pass before.
- `seterrreturn`: a `Return` outside blocks directly behind the `End SetErr` of
  a `SetErr` outside blocks. The handler ends before it can take an error. This
  is the helper of `FAST21.BB2`.

Built in `errscope.c` and `tokens2.c`:

- `clrerrscope` is decided at the end of the pass, since the `SetErr` can stand
  behind the `ClrErr`; it comes in the order of the lines with the late messages of
  the jumps. The `SetErr` counts for it also when it is empty.
- `seterrreturn` is given at the `Return`, and only behind a `SetErr` that contains
  something: an empty one is a `ClrErr`.
- The errors of D1 come in the first pass, behind those of the original at the same
  statement.

### Measured costs

On the cycle-exact A500 (68000, Kickstart 1.3, the machine of `tests/perf`), in
Blitz mode with interrupts off: 2000 passes for each value (100 to 300 for the
recoveries with procedures and the ninth handler), each timed with CIA-B timer
A at a varied phase, less the time of the same pass without the statement.
Repeated runs differ by up to 3 cycles. "Before" is commit 748cdaa4b. With
checking, the debugger's trap in front of each statement is taken off: 363
cycles, 433 in a program that has errtraplib, before this change too. The stack
is that of the program below A7 in front of the statement, for Return and Pop
Gosub in front of the Gosub (whose own 4 bytes, checked 8, are in it), for a
recovery below P; what the trap handlers use of the system stack is not in it.

| Statement | Bytes | Cycles, unchecked | Cycles, checked | Stack | Before: bytes, cycles unchecked / checked, stack |
|---|---|---|---|---|---|
| `SetErr`, no handler registered in the call | 20, with K 22 | 319 | 416 | 4 | 18 (checked 68), 108 / 192, 4 |
| the same, in a block with a handler of the call around it | the same | 413, in a `For` 417 | 509 | 8 | the same |
| `SetErr` that replaces one; the same with such a handler around it | the same | 449; 474, in a `For` 479 | 546; 570 | 8 | the same |
| End of a block without a `SetErr` of its own, no handler (with the test), with or without one around it | 32 | 60 | 60 | 0 | 0 |
| the same with a handler to remove | 32 | 451 | 451 | 20 | 0 |
| `ClrErr` outside every block, no handler | 12 | 137 | 137 | 12 | 6, 182 / 183, 24 |
| `ClrErr` or block end, one handler; the same with a handler of the call around it | 12, in a block and block end 14 | 417, in a block 421; 439, in a `For` 471 | 417, in a block 421; 439 | 20 | the same; block end 0 |
| `Goto` out of a block, its `jmp` included; each further handler | 14 | 433; 61 | 433; 60 | 20 | 0 |
| Return | 6 (checked 8) | 54 | 216 | 4, checked 16 | 2 (checked 8), 16 / 155, 4, checked 12 |
| Return, one handler; each further one | the same | 289; 40 | 451; 40 | 12, checked 16 | as above |
| Return behind `RunErrsOff` | 6 (checked 14) | 54 | 102 | 4, checked 8 | 2 (checked 10), 16 / 64, the same |
| Pop Gosub | 8 (checked 6) | 70 | 190 | 4, checked 16 | 2 (checked 6), 8 / 154, the same |
| Pop Gosub behind `RunErrsOff` | 8 (checked 14) | 70 | 98 | 4, checked 8 | 2 (checked 8), 8 / 36, the same |
| End SetErr or `ErrFail` in a handler, to the outer handler | 16, in a block 18 | 1842 | 1896 | 44 | - |
| `ErrFail` elsewhere, to the outer handler | 6 | 1774 | 1831 | 36 | - |
| Error to the handler, no procedure | - | 1180 | 1235 | 8 | 459 / 532, 0 |
| the same, 10 procedures without local memory | - | 1180 | 1235 | 8 | 459 / 532, 0 |
| the same, 1 procedure with a local string | - | 2337 | 2392 | 40 | 459 / 532, 0; keeps the memory |
| the same, 10 with a local string each | - | 13362 | 13416 | 40 | 459 / 532, 0; keeps the memory |

- **The tests of D3** cost what is counted there, within 2 cycles: Return 38 to 39
  (checked 61 to 64), Pop Gosub 62 to 63 (checked 35 to 37), behind `RunErrsOff` 37
  to 39 and 62 to 63. With checking the code as built takes more than its sketch
  (58 and 26): in `recret` A0 lies on the stack, so the own return address is moved
  with `4(sp)` and not with `(sp)+`, 4 cycles more, and `recpop` reaches `recdrop`
  with a `bra.s`, 10 cycles.
- **Stack of a checked Return:** 4 bytes more than `gosubret`, the saved A0.
- **Recovery:** 721 cycles more than before (checked 703) for the search of the
  record, the message, the empty release and the string base. A procedure without
  local memory costs nothing; one with a string (`a$="abc"`) costs 1157, each further
  one 1225, exec's `FreeMem` included. The time runs from the `move.l #message,d0` in
  front of the `trap #0`.
- **The ninth handler** costs what the others do when its block of records exists,
  since the blocks are linked like the records in them; the first time the call of
  exec's `AllocMem` is added. Neither was measured.
- **Size:** a program grows by 1570 bytes in memory with its first `SetErr` that
  contains something (1610 as a file, checked 1540 in memory): seterrlib, the code of
  the statement and what errtraplib grew by.
- **Programs without the tests** keep their Return, Pop Gosub and `Next`. For a
  program without a `SetErr` the compilers of both commits write the same bytes with
  the same libraries, in both modes (with checking except for the addresses of the
  source lines, which the debugger's traps carry). The cycles are the same at both
  commits too, also in a program whose only `SetErr` stands in front of all labels:
  `Return` 16, with checking 155, an empty `Next` 56.9 per pass, with checking and the
  debugger's trap 491 (561 with errtraplib).

### The rework

Task 7.1 rebuilt the runtime as D2 describes it, for fewer cycles on the 68000 and
with the same behaviour. The first version searched for a `SetErr` twice, counted
the records of a block, saved the registers before it compared and called a routine
for the test of the system stack.

| Statement (unchecked) | First version | Now |
|---|---|---|
| `SetErr`, new; replacing one | 730; 1063 | 319; 449 |
| block end, one handler; each further one | 805; 286 | 421; 61 |
| block end, no handler; the same with a handler around the block | 475; 511 | 60; 60 |
| Return, one handler; each further one | 593; 222 | 289; 40 |
| `End SetErr` to the outer handler; `ErrFail` elsewhere | 2084; 1835 | 1842; 1774 |
| Error to the handler | 1201 | 1180 |

It costs 272 bytes in a program with such a `SetErr`, 8 bytes in a record and 18 for each
test in front of a call. Without that test, which came last, a block end with no
handler took 140 cycles, inside a block with a handler 250; keeping `topdepth` costs
each `SetErr` and each removal 16.

**The same behaviour** was checked in two ways, both with random programs of nested
blocks, loops, Gosubs, Returns, handlers, `ErrFail`, `Pop` and `Goto`, and an error
raised at every point of each:

- *The rule*, on a model of the stack and the records: which handler starts, with
  which message, for the rule of the first version and for candidates.
- *The code*: both versions of seterrlib side by side in an interpreter of 68000
  code, with and without checking, with the hook and with the CD's errtraplib, with
  failing allocations, with interrupts whose routine has errors and handlers of its
  own at any instruction, with `On..Goto` and assembler jumps. Handler, message,
  stack pointer, list heads, registers, the answer to memlib and the memory freed
  were compared. 6.4 million programs in 25 million runs with 257 million errors,
  and with the test in front of every removal 2.9 million in 12 million runs: no
  difference. Five mutants of the new code, each with one test left out or wrong,
  were all found.

**The place of a handler.** Two rules simpler than that of D2 were compared with it.
For programs that leave every loop with `Pop For` and enter none in the middle there
was no difference. For the others there was:

- `SetErr` with K left out, the removals with it: 54 runs of 1.8 million programs
  without checking and 146 of 1.4 million with it reached another handler.
- P of the place of the block, A7 plus the bytes of the blocks inside it, in every
  statement: 69 and 460 runs of 1.3 million programs each.

The smallest program for the first, where `ErrFail` or `End SetErr` then finds the
handler that the first call has left:

```blitzbasic
  Goto again
  For i=1 To 1
.again
    SetErr
      ...
    End SetErr
    If a Then Gosub again
  Next
```

The A7+K of `SetErr` therefore stays, for 0 to 4 cycles. Handlers behind `On..Goto`
and assembler jumps stay registered exactly as long as in the first version.

### Limits

Documented, not repaired:

- A `Goto` out of a `For` without `Pop For` leaves the loop open: `ClrErr`,
  `SetErr` and block ends then can leave handlers from before the loop alone. If
  a `SetErr` runs there and the loop then goes on to its end, its handler stays
  and can start on reused stack. `Pop For` avoids both. (Without checking, a loop
  that keeps nothing on the stack has no such effect.)
- A subroutine with a `SetErr` that ends with an assembler `RTS` keeps its
  handler, as today, and it can start on reused stack. `ClrErr` in front of the
  `RTS` avoids it.
- `On..Goto` and assembler jumps out of a block leave its handler registered
  until the next `SetErr`, `ClrErr` or block end at the same or a lower depth, or
  the Return. So does a `Goto` behind `Pop Gosub` for the caller's blocks.
- Behind `Pop Gosub` the rest of the subroutine's text acts on the handlers of
  the caller: a block end, `ClrErr` or `SetErr` there can remove them. The `Goto`
  should follow at once.
- A `Goto` out of the part of a `Select` in front of its first `Case` leaves the
  value on the stack, as one out of a `For` does.
- A `Goto` or `Gosub` to a label inside a handler, without an error, can pass on
  an old message at the `End SetErr`. After `ClrErr` in a handler, a subroutine
  that traps an error of its own replaces the message.
- A handler that leaves with a `Goto` out of a `For` of its own, without
  `Pop For`, and then reaches its `End SetErr` can enter itself again.
- `ClrErr` as an EXC line does not remove the program's handler.
- The text of a subroutine should not stand inside a `For`: K then counts a loop
  the call does not have, and `ClrErr` can remove a handler of the caller.
- A program that continued behind `End SetErr` needs a `Goto` to a label there.
- A SetInt routine that reaches a `SetErr` through a Gosub while the main program is in
  `SuperState()` with eight or more handlers registered would call `AllocMem` in an
  interrupt (read from the code, not run).

### Installing the handler without a helper

```blitzbasic
SetErr
  Goto fatal_error
End SetErr
```

## Risks / Trade-offs

- [The rules are checked in models only] → Task 1.1 runs them as 68000 code
  first and stops the change if they fail.
- [The data of the first pass in D4 are in no model] → Task 2.1 dumps the numbers
  of both passes for all sources of the tests and compares them.
- [The model of D5 and its reference come from the same author] → Tests for each
  scenario, with recursion.
- [Programs that rely on a handler after its block or subroutine, or on going on
  behind `End SetErr`] → Named in `docs/blitz2/deviations.md` and on the site,
  with the alternatives.
- [Both passes must number blocks, `SetErr` and `Goto` alike] → The compile
  compares the counts at the end of the second pass; a difference is a compile
  error, not wrong code.
- [A block end reached without its code] → Tests for loops with no pass, one pass
  and several passes, and for every branch of `If` and `Select`.
- [memlib grows, and `memlib-object-allocator` has a limit of 4 KiB] → Measure
  the size and record it for that change.

## Inherited from the original

Measured with the CD's compiler and libraries, or read where noted
([probes.md](probes.md)). All hold with and without runtime error checking:

- a handler installed in a `For` runs after the loop has ended;
- a handler installed in a subroutine runs after its `Return`;
- an abandoned Function leaves the string base shifted. The port has one more
  place that does, the address code of a string assignment's left side (#1213),
  which is its own;
- the local memory of abandoned procedures stays allocated;
- "Out of Memory!" empties the global list although a handler takes it (read);
- `globalloc` and `globfree` leave `firstdata` on the global list when they raise
  an error (read).

Each gets its own issue and fix commit (`docs/development.md`, "Fixing an
original bug"); #1466 keeps the extension: [issues.md](issues.md).
