# Design

## Context

See [proposal.md](proposal.md) for the reason. The chain is that of
[scope-cleanup](../archive/2027-01-01-scope-cleanup/design.md). This change replaces its
decision 15 in one point: the other `Defer`s of the block of a failed one run.

Today `leave` in `libs/seterrlib/seterrlib.c` goes through the chain twice at an error. The first walk passes the
missing routine of a failed entry on to the `Defer`s of the same block, the second runs what is left.

## Goals / Non-Goals

**Goals:** one rule for all entries above the handler; less code in the runtime.

**Non-Goals:** which handler takes the error; the order of the `Defer`s; the debugger, which
still unwinds nothing at an error; a way for the program to read an error that was replaced.

## The structure

The chain is a stack of entries with two operations: add an entry, and unwind down to an
entry that stays. An error is an unwinding down to the handler that takes it, or to the bottom.
The one special state is an entry whose statement has begun: it has 0 in place of its
routine and only goes. Nothing else tells entries apart.

## Decisions

### 1. An error unwinds in one walk

`leave` removes the entries of calls that have ended and then runs `unwind` down to the
handler. The first walk is dropped.

The remaining `Defer`s of the block always lie above the handler that takes the error: the
handler of a block goes before its `Defer`s run, so the taker stands further out. So
nothing is taken out of the middle, and no statement runs twice.

*Alternative:* keep dropping them. It needs the walk, and each new kind of entry would need
protection from it.

### 2. The last error wins

An error raised while the chain unwinds is an error like any other: the hook of the trap
handler chooses a handler and the walk goes on with the next entry. The new message
replaces the one before. This is what the runtime does already; it needs no storage.

*Alternative:* the first error wins. It needs one long for the message and a rule for
when it is cleared.

No entry of its own is needed to raise the error again. With a handler the message lies on
the stack while the `Defer`s run, without one its place is kept as well, and the error is raised there again.

### 3. Without a handler only D0 is kept

`final` saves D0 to A6 today. With runtime error checking the trap handler behind it reads only
the message in D0 and sets A5 itself (`libs/acidlibs/rundebuglib.c`, `mytrap0`, `printerr`). Without
checking the error goes to exec, which shows no register of the program. `unwind` keeps A4 by itself, as today.
With the debugger `final` does not run.

The place of the error and its stack pointer stay as they are. Only a tool from outside that
shows the registers at a trap sees a difference.

## Costs

On a 68000 without checking, in cycles. The original has no `Defer`.

| | Today | With this change |
|---|---|---|
| a `Defer`, the end of its block, a Return | 325, 471, 634 | unchanged |
| an error to its handler, past no `Defer` | 1104 | 1104 |
| the same past one and five `Defer`s | 1951; 3566 | 1825; 3112 |
| an error without a handler | not measured | about 240 less (counted) |
| seterrlib.obj | 2880 bytes | 2824 bytes |

The errors and the size are measured with
[perf-built.bas.in](../archive/2027-01-01-scope-cleanup/prototype/perf-built.bas.in), before and after the
change on the same machine; the call of the empty deferred `Statement` (36) is taken off for each `Defer`.
Every other value of that program is unchanged but for less than 1 cycle.
A `Defer` that fails alone takes 1810 to its handler instead of 1980. With runtime error checking: past no `Defer` 1158 as
before, past one 3963 instead of 4089, past five 13587 instead of 14043 (here with the calls and the traps of the statements).

One value has another meaning now: a `Defer` that fails with four others in its block. Without checking it takes 3239 instead
of 3928; with checking 11487 instead of 3984, since the four statements run now, each with its own traps, and were dropped before.

## Found while implementing

The results that differ from the build before the change (e6f4338ae) are in [prev-intended.txt](prev-intended.txt), one entry of
`PREV_INTENDED` a line: `seterrlib.obj` and programs with a `SetErr` or a `Defer`, each executable 56 bytes shorter.

More cases than task 1.1 names had the old rule as their expected result, and changed with it: in `defer-handled`
`defer_of_the_caller`, `end_of_a_block`, `end_of_a_function`, `while_it_unwinds` and `own_defers`, in `defer-end-handler` `at_end`, `in_a_procedure` and
`handler_ends`, in `defer-reported` `in_a_defer`, `at_end` and `outer_blocks`, in `defer-ctrlc` `error_in_a_defer` and `error_and_handler`,
`defer-source-end` (`handler`) and `defer-cdlibs` (`error_in_a_defer`, the side with the port's own libraries).

## Risks / Trade-offs

- [A `Defer` relies on one that has failed, and fails too] → it runs once and its error
  replaces the first. The page on `Defer` says so.
- [Each failing statement leaves its stack in use until the handler starts] → as today; the
  number is bounded by the entries of the chain.
