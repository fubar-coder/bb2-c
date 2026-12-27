# Design

## Context

For, Next and Pop For today: `dofor`, `donext`, `donext2` in
`programs/blitz2/src/tokens2.c`, `popnext*` in `stmts.c`, the templates
`forcomp*` and `next*` in `main.c`. A loop pushes `fO` (runtime error checking
only), the counter's address, the end value and the step; the comparison and
Next read all of them from the stack and test the step's sign in every pass.

Constraints:

- COMPILE/RUN makes one pass over the source. What a For pushes must be known
  at the For; jumps to labels further down can be judged at the end of the
  compile only.
- The frames and the list of Gosubs: `docs/blitz2/call-frames.md`.
- A checked program must run with the CD's `acidlibs`, whose `nextchk`
  compares `fO`.

## Goals / Non-Goals

**Goals:** those of the user in proposal.md; no analysis of the program's
flow, which the compiler cannot afford on the A500.

**Non-Goals:** Select (#1441, U4); the debugger (#1430); a cleanup by the
compiler at a Goto.

## Decisions

### 1. Where the values are

| Value | Constant or simple | Otherwise |
|---|---|---|
| end value | in the comparison | copied to the stack |
| step | in the addition; fixes the direction of the comparison | copied to the stack; its sign is tested in every pass |
| counter | addressed at A5 or A4 | its address on the stack (U2) |

Compared:

- **Slots in the frame or hidden globals** need no stack, but a Gosub makes
  no frame, so a recursion through Gosub would overwrite the outer loop's
  end value. Saving the slots around each Gosub costs more than it gains.
- **The stack for everything**, as today, costs the constant loops their
  speed.

Whether the comparison moves to the end of the loop (one branch less per
pass) is decided by measurement on the A500 (task 2.3).

### 2. The list of open loops

Only with runtime error checking, in every section. The frame holds a second
head at `-8(a4)`; the local variables start 4 bytes lower.

```
  move.l -8(a4),-(a7)      the previous head
  move.l a7,-8(a4)         the new head
  <end value, step, address: S bytes, 0 to 12>
```

`Next` and `Pop For` test `a7 + S = -8(a4)`. The entry lies below the values
and not on top of them, so that the test also covers S: a Pop For that the
compiler counts for a loop of another size fails instead of leaving a wrong
stack. The end of the loop and Pop For remove S bytes and the entry.

What the test does not see: two loops of the same S. A jump between loops is
a compile error (decision 5), and a Pop For of a loop with the same S does
the right thing.

The check is a routine of gosublib, which the compiler embeds, since the
check has to work with the CD's `acidlibs` too. runerrlib's `nextchkw` and
`nextchkl` stay for programs of the original compiler.

**Return.** gosublib's check needs no change: an entry of a loop above the
Gosub's entry makes "the newest entry is on top" false.

### 3. The root frames

- **Main program**: the root frame gets the second head. `ctrlcend` in
  runerrlib finds the return address by the position of the frame's 0
  (`ostack + 8`); both offsets move by 4. This is the change of `acidlibs`.
- **SetInt**: `link a4,#-8`; `End SetInt` removes 12 bytes.
- **SetErr**: a third saved long for the second head.

### 4. Pop For

Each open loop of the source has a mark "removed". Pop For takes the innermost
loop without the mark and sets it. A block (If, Select, While, Repeat) keeps
the marks of its start and restores them at its end and at Else, Case and
Default; so does an unconditional Goto, Return or End.

This is no analysis of the flow: a block that goes on behind its Pop For,
followed by a second Pop For meant for the outer loop, is counted wrongly.
With equal sizes the result is right all the same, as in the original. With
different sizes the checked build raises an error, and the compiler warns
(`popforstay`) in every build. Accepted by the user.

A source with more Pop For in a row than loops was accepted by the original
and is refused now.

### 5. Jumps

Each label and each Goto gets its innermost open loop; a loop keeps its
enclosing one. With both known, the common enclosing loop says how many loops
the jump leaves and enters:

| Leaves | Enters | Result |
|---|---|---|
| 0 | 0 | nothing |
| 1 or more | 0 | `forleave`, unless Pop For removed them (U3) |
| 0 | 1 or more | `forenter` (U5) |
| 1 or more | 1 or more | error |

Backward jumps are judged at once, forward jumps at the end of the compile
with their line kept. The records exist only for jumps where either side is
in a loop. For a forward jump outside every loop this is known only at the
label, so the label's list of references is used; how is part of task 4.1,
with its memory measured.

The entering of a loop is a warning and not an error because jumping out and
back without Pop For works, in the original too.

### 6. Evidence

One-off scans of the CD's 615 detokenised sources, by the nesting in the
text, approximate (`decisions/tasks/1440-for-plan.md` and
`1440-for-plan-data/`): 1228 For, 836 with constant end and step; 1709 targets
of Goto and Gosub, none into a loop, none between loops; 32 Gotos out of a
loop; 24 Pop For, 2 lines with `Pop For:Pop For`, none in a subroutine inside
the loop.

Estimated, not measured: about 138 cycles per pass today for a Long loop
without checks, 58 to 70 for a constant one afterwards.

### 7. Findings of the work

**The root frame and `ctrlcend` (task 1.2).** The saved A4 of 0 is at
`ostack + 12`, the return address at `ostack + 16`. In the code of an
original compiler with the port's libraries, which has no frame, the long at
`ostack + 12` is an address the Shell keeps to get its own stack back:
`$00C07498` on Kickstart 1.3, `$00C33B54` on 2.04, `$4003A1EC` on 3.1 (read
in a program started by the Shell). So the 0 still tells the two apart; the
test is `frames-ctrlc`. The long at `ostack + 8` no longer does: with a
frame it is the head of the list of Gosubs.

**Places that need no change (task 1.2).** `clrloc` clears from a7 to a4;
debuglib's `direrr` and gosublib read `-4(a4)` only; the debugger and EVL
read the locals by the compiler's list of variables; errtraplib restores the
stack pointer only; the CD's `acidlibs` know nothing of the frame.

**debuglib in group 3 (open).** When a line of EVL or EXC ends with a
runtime error, `direrr` takes the Gosubs of the line out of the list at
`-4(a4)` of the stopped frame (#1445). A subroutine the line calls can have a
For loop open at that moment, so once loops make entries (task 3.1) the list
at `-8(a4)` needs the same; otherwise the program's next Next raises "Next
without For". debuglib is not in the proposal's Impact.

**Results of task 1.2:** [prev-intended-1.2.md](prev-intended-1.2.md).

## Risks / Trade-offs

- [Every checked executable changes, which hides an unintended change in the
  prev comparison] → the frame (task 1.2) is a commit of its own, before the
  loops; the unchecked executables must be identical there.
- [Sources that jumped between loops are refused] → none on the CD; an entry
  on the site with what to change.
- [Constant loops use 4 bytes of stack with checks and none without, so an
  invalid program can behave differently] → the checked build reports it.
- [Memory of the compiler for labels and jumps on the A500] → measured with
  `memory_a500`, whose margin is 256 bytes.
- [An executable of an older compiler of the port with a new runerrlib] →
  does not occur: the library is linked into the executable.

## Open Questions

- Whether OVR on a For runs through without extra work (U1), tested in task
  3.4. If it needs more, it may stop in the body; then the spec
  `editor/debugger` is amended.
