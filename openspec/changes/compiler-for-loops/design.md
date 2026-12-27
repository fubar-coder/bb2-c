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
  <address, end value, step: S bytes, 0 to 12>
  lea S(a7),a2
  move.l a2,-8(a4)         the new head
```

The head is set when all values are on the stack (decision 7, "The head
changes last").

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

A Long loop without checks takes 125 to 127 cycles per pass today, 134 with a
negative step (measured, decision 7); 58 to 70 for a constant one afterwards
are estimated.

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

**The loops before the change (task 1.3).** Cycles per pass of a loop with an
empty body, the start and the end shared out over the passes (`tests/perf`,
programs `bfor` and `bforchk`; the largest of three runs, which differ by up
to 3 cycles). All of them are measured on the cycle-exact A500 (68000,
Kickstart 1.3, Blitz mode), none is estimated. With runtime error checking
the trap of `Next` is part of each pass.

| Loop | | Unchecked | Checked |
|---|---|---|---|
| `longcc` | For l.l=1 To 2000 : Next | 125 | 566 |
| `longcc2` | For l=1 To 4000 Step 2 | 127 | 567 |
| `longcn` | For l=2000 To 1 Step -1 | 134 | 575 |
| `longvc` | For l=1 To e (e a Long) | 126 | 566 |
| `longcv` | For l=1 To 2000 Step s (s a Long) | 126 | 565 |
| `longvv` | For l=1 To e Step s | 124 | 566 |
| `longvn` | For l=2000 To e Step -1 | 134 | 573 |
| `longcvn` | For l=2000 To 1 Step s (s=-1) | 134 | 576 |
| `wordcc` | For w.w=1 To 2000 | 104 | 542 |
| `wordcn` | For w=2000 To 1 Step -1 | 110 | 552 |
| `wordvc` | For w=1 To e | 104 | 543 |
| `wordvv` | For w=1 To e Step s | 102 | 542 |
| `bytecc` | For b.b=-120 To 119 (240 passes, eight loops) | 106 | 543 |
| `bytecn` | For b=119 To -120 Step -1 | 111 | 552 |
| `bytevv` | For b=-120 To e Step s | 105 | 542 |
| `quickcc` | For q.q=1 To 2000 | 127 | 565 |
| `quickcn` | For q=1000 To 0.5 Step -0.5 | 133 | 572 |
| `quickvv` | For q=1 To e Step s | 127 | 565 |
| `floatcc` | For f.f=1 To 2000 | 665 | 1100 |
| `floatcn` | For f=2000 To 1 Step -1 | 675 | 1115 |
| `floatvv` | For f=1 To e Step s | 644 | 1083 |
| `arrcc` | For al(k)=1 To 2000 (al a Long array) | 126 | 565 |
| `arrvv` | For al(k)=1 To e Step s | 126 | 564 |
| `arrwcc` | For aw(k)=1 To 2000 (aw a Word array) | 102 | 542 |
| `locallcc` | For l=1 To 2000, l a local of a Statement (its call included) | 126 | 566 |
| `locallvv` | For l=1 To e Step s, all three local (the call included) | 126 | 566 |
| `localwcc` | For w.w=1 To 2000, w a local (the call included) | 102 | 542 |
| `while` | While cnt<w2 : cnt+1 : Wend (the loop around the next five) | 116 | 860 |
| `nopasscc` | in the While: For l=2 To 1 : Next (no pass: the cost of the start and the end) | 294 | 1424 |
| `nopassvv` | in the While: For l=2 To e Step s : Next (no pass) | 312 | 1441 |
| `onecc` | in the While: For l=1 To 1 : Next (one pass) | 418 | 1986 |
| `popcc` | in the While: For l=1 To 2 : Pop For : Goto behind the Next | 310 | 2246 |
| `popvv` | in the While: For l=1 To e Step s : Pop For : Goto behind the Next | 324 | 2264 |

The start and the end of a loop alone (`nopasscc` less `while`): 178 cycles
unchecked, 564 checked; `popcc` less `while`: 194 and 1386 with the traps of
Pop For and Goto. The same code differs by up to 3 cycles with its place in
the program (`longcc`, `longvv`), so a gain below that is none. The type and
the direction decide today, not whether the values are constant.

**debuglib (task 3.5).** When a line of EVL or EXC ends with a
runtime error, `direrr` takes the Gosubs of the line out of the list at
`-4(a4)` of the stopped frame (#1445). A subroutine the line calls can have a
For loop open at that moment, so once loops make entries (task 3.1) the list
at `-8(a4)` needs the same; otherwise the program's next Next raises "Next
without For".

**Results of task 1.2:** [prev-intended-1.2.md](prev-intended-1.2.md).

**What is constant (task 2.1).** The typing pass says whether an evaluation
is one constant and with which value (`evalctype`, `evalcvalue` in `eval.h`);
For takes the code of the load back. The value does not come from the code,
which is not there in a pass without room for it. A constant that the
compiler leaves to the conversion at run time, one with a fraction or an
exponent outside the range of the counter's type (`For q.q=1 To 40000.5`),
is not known to it and goes on the stack like a variable. A whole number for
a Byte, Word or Long counter is always constant.

**The end of a Long loop (task 2.1).** The comparison is a `cmp` of the end
value with the counter in memory, exact over the whole range: `For
i=2147483645 To 2147483647` never ends, today and in the original. The
flags of the addition cannot take its place: with the overflow they say
"greater".

**The comparison behind the body (task 2.3).** Cycles per pass of the bench
`bfor` without runtime error checking, as in the table above (all measured on
the cycle-exact A500, the largest of three, three and seven runs): before,
with the comparison in front of the body (commit of 2.1 and 2.2) and behind
it. Behind it is faster for every loop that makes a pass, by 9 to 15 cycles
from the second pass on, and costs 8 to 10 cycles once when the loop makes no
pass or is left in the first one. It is taken.

| Loop | Before | In front | Behind |
|---|---|---|---|
| `longcc` | 125 | 73 | 58 |
| `longcc2` | 126 | 73 | 60 |
| `longcn` | 135 | 70 | 59 |
| `longvc` | 126 | 79 | 67 |
| `longcv` | 126 | 113 | 103 |
| `longvv` | 125 | 118 | 105 |
| `longvn` | 134 | 78 | 66 |
| `longcvn` | 134 | 111 | 96 |
| `wordcc` | 104 | 56 | 44 |
| `wordcn` | 110 | 54 | 44 |
| `wordvc` | 104 | 60 | 46 |
| `wordvv` | 102 | 97 | 85 |
| `bytecc` | 105 | 54 | 42 |
| `bytecn` | 111 | 56 | 44 |
| `bytevv` | 105 | 97 | 83 |
| `quickcc` | 126 | 62 | 52 |
| `quickcn` | 132 | 82 | 68 |
| `quickvv` | 126 | 117 | 104 |
| `floatcc` | 663 | 596 | 582 |
| `floatcn` | 676 | 606 | 597 |
| `floatvv` | 646 | 622 | 608 |
| `arrcc` | 126 | 76 | 64 |
| `arrvv` | 126 | 126 | 115 |
| `arrwcc` | 102 | 60 | 48 |
| `locallcc` | 126 | 72 | 58 |
| `locallvv` | 127 | 119 | 107 |
| `localwcc` | 102 | 54 | 44 |
| `while` | 116 | 116 | 115 |
| `nopasscc` | 295 | 179 | 188 |
| `nopassvv` | 313 | 277 | 287 |
| `onecc` | 421 | 249 | 243 |
| `popcc` | 309 | 192 | 201 |
| `popvv` | 328 | 293 | 303 |

The code of a loop with an empty body, its start value included, in bytes.
In front and behind are the same size; the branch back can be short when it
stands behind, 2 bytes less for a body up to about 110 bytes (counted here).

| Loop | Before | Behind |
|---|---|---|
| For l.l=1 To 2000 | 68 | 28 |
| For l=2000 To 1 Step -1 | 72 | 26 |
| For l=1 To 100 | 68 | 26 |
| For l=1 To e | 66 | 34 |
| For l=1 To 2000 Step s | 70 | 48 |
| For l=1 To e Step s | 68 | 52 |
| For w.w=1 To 2000 | 62 | 24 |
| For w=1 To e Step s | 64 | 50 |
| For q.q=1 To 2000 | 70 | 28 |
| For q=1000 To 0.5 Step -0.5 | 72 | 32 |
| For f.f=1 To 2000 | 92 | 56 |
| For f=1 To e Step s | 96 | 80 |
| For al(k)=1 To 2000 | 74 | 42 |
| For al(k)=1 To e Step s | 74 | 70 |

A step known at run time only could have two comparisons, one per direction,
in place of the exchange of the operands: about 8 cycles per pass less for 6
bytes more (counted, not measured). Not done: such steps are rare.

**The other benches (task 2.3).** They subtract the empty For loop, which
takes 60 cycles instead of 126. Ten lines came out higher and three lower by
that alone; with the loop counted in none is slower but `bgfx.line`, 4069
instead of 4027 cycles, where the wait for the blitter ends at another poll.
`tests/perf/budgets.txt` has each with its reason (at `bfor`); the loops of
`bmod` and `btrk` that run under an interrupt have new counts, so that they
run as long as before.

**The marks of Pop For (task 2.4).** A mark holds the depth of the block its
Pop For stands in (the number of open If, While, Repeat, Select and SetErr);
the end of a block or branch and an unconditional jump clear the marks of
that depth and deeper ones. So no block has to save the marks of its start.
SetErr is a block for this too, beyond the four of decision 4: its handler
runs on behind End SetErr. A loop's own body is none: `Next` ends the loop
with its mark.

**Results of task group 2:** [prev-intended-2.md](prev-intended-2.md).

**The loops with runtime error checking (task group 3).** Cycles per pass of
the bench `bforchk` on the cycle-exact A500, the largest of three runs before
and of seven after:

| Loop | Before | After |
|---|---|---|
| `longcc` | 566 | 503 |
| `longcc2` | 567 | 501 |
| `longcn` | 575 | 502 |
| `longvc` | 566 | 514 |
| `longcv` | 565 | 549 |
| `longvv` | 566 | 552 |
| `longvn` | 573 | 512 |
| `longcvn` | 576 | 544 |
| `wordcc` | 542 | 484 |
| `wordcn` | 552 | 485 |
| `wordvc` | 543 | 492 |
| `wordvv` | 542 | 530 |
| `bytecc` | 543 | 485 |
| `bytecn` | 552 | 486 |
| `bytevv` | 542 | 530 |
| `quickcc` | 565 | 492 |
| `quickcn` | 572 | 509 |
| `quickvv` | 565 | 551 |
| `floatcc` | 1100 | 1023 |
| `floatcn` | 1115 | 1032 |
| `floatvv` | 1083 | 1053 |
| `arrcc` | 565 | 510 |
| `arrvv` | 564 | 560 |
| `arrwcc` | 542 | 492 |
| `locallcc` | 566 | 502 |
| `locallvv` | 566 | 553 |
| `localwcc` | 542 | 486 |
| `while` | 860 | 861 |
| `nopasscc` | 1424 | 1368 |
| `nopassvv` | 1441 | 1477 |
| `onecc` | 1986 | 1867 |
| `popcc` | 2246 | 2227 |
| `popvv` | 2264 | 2333 |

Of the 502 cycles of a pass of `longcc` 376 are the statement trap of Next (75 %):
the program compiled with the check of Next left out takes 434, the loop
without runtime error checking 58. The check itself is 68 (`movea.l`, `jsr`,
`cmpa.l`, `rts`), about what `nextchkw` took. A pass gains 50 to 83 cycles where
end and step are constant or only the end is a variable, 16 and 32 with a
variable step, 4 to 30 where both are variables. The start and the end cost
more than before when both values are variables (`nopassvv` 36 cycles, `popvv`
69): the entry, its address and, for Pop For, saving A2; a loop of that kind
needs three to six passes to make up for it.

The bytes of the executable per loop with an empty body, the start value, the
trap records of For and Next and the relocation of the check included
(measured: eleven loops less one, divided by ten):

| Loop | Before | After |
|---|---|---|
| For l.l=1 To 2000 | 102 | 72 |
| For l=2000 To 1 Step -1 | 106 | 70 |
| For l=1 To e | 100 | 84 |
| For l=1 To 2000 Step s | 104 | 98 |
| For l=1 To e Step s | 102 | 102 |
| For w.w=1 To 2000 | 98 | 68 |
| For w=1 To e Step s | 100 | 100 |
| For q.q=1 To 2000 | 104 | 72 |
| For f.f=1 To 2000 | 126 | 100 |
| For f=1 To e Step s | 130 | 130 |
| For al(k)=1 To 2000 | 146 | 130 |
| For al(k)=1 To e Step s | 146 | 158 |
| For l=1 To 2000 : Pop For | 126 | 104 |

**Memory of the compiler after task group 3 (open).** `ted` is 274,828 bytes,
1856 more than at afe5d3e0b (1816 more text, 72 less data) and 512 less than
after task group 2. `memory_a500` still fails; three runs, the difference to
the reference values (the tolerance is 256):

| Source | Point | Difference |
|---|---|---|
| memsrc | loaded | -1296 to -1320 |
| memsrc | compiled | -848 |
| zombies | loaded | -1296 to -1344 |
| zombies | compiled | -56 to -104 |

The reference values are not lowered; task group 4 adds the records of the
jumps.

**Results of task group 3:** [prev-intended-3.md](prev-intended-3.md).

**The head changes last (task 3.1).** The entry is pushed behind the start
value (`dolet2`), and it becomes the head behind the last value. With the
head set at the push, a runtime error in the end value or the step would
leave it on a dead entry: the debugger keeps the program stopped at the For,
whose repetition (EXC that puts an index right, then RUN) starts with the
stack pointer from before the statement. It would push the head onto its own
address, an entry that leads to itself, and the Next of the loop around it
would raise "Next without For" (`debugger_loops` fails in that way). SetErr
restores the head anyway, and a Function that a value calls has a list of its
own. The price is a `lea` once per loop with S over 0.

**The registers of the check (task 3.1).** Next passes the entry's address in
A2, which every loop of the original loads; the check runs in front of
`forload`, so nothing of the loop is in a register yet. A0 and A1 stay free
for assembler in the body that keeps a pointer from pass to pass (`for-leave`,
case `registers`). Pop For of the original changes no register, so it saves A2
around the check.

**What the check sees now (task 3.1).** The original compares a word at a
distance that depends on the counter's type only, so any open loop of that
size passed. A program that leaves the inner loop with Goto and without Pop
For, or runs through two Pop For that the compiler counts for one loop, and
goes on into the outer loop gets "Next without For" when S differs
(`for-entry`); the original went on with the inner loop's end and step. That
is decision 2 of the design at work, not a new decision.

**gosublib is linked whole (task 3.1).** With the check in gosublib an
executable compiled with runtime error checking that has a Return or Pop Gosub
and no For grows by the new routine and its text too.

**Overflow checking (task 3.1).** With it, a constant end value or step that
does not fit a Byte or Word counter must raise "OverFlow Error" at the For.
Such a value is not taken as a constant (`forvalue`): it is pushed, and the
conversion runs as before. One that fits is constant.

**OVR (task 3.4, U1).** No extra work: the entry keeps the stack pointer of
the body below that of the For, also for a constant loop.

**How a jump is judged (task 4.1).** Not with a list of the loops, as decision 5
has it, but with two numbers per place: the count of the Fors so far and the
depth. A loop open now was open at an earlier place exactly when its number is
not above that count, so the later of jump and label tells how many loops
ended and began in between, without a closed loop. A forward jump is judged at
its label, where its reference is at hand, and only a message found there
waits for the end of the pass.

**The memory of the records (task 4.1).** Per reference to a label not defined
yet 4 bytes, but none in fact: 12 and 16 bytes are the same block of
`AllocMem`. Per label inside a loop 16 bytes, per On..Goto 16, per message
8, all freed at the end of the pass.

**The line of a message found late (task 4.1).** The errors found at the end
of a pass ("Label not Found", "For Without Next") put a kept line into
`linenumat`; the editor sets the cursor there. In an include that is the line
of the INCLUDE, and blitz2-compiler prints it, or with an include still open
the line read last. The spec `compiler/command-line-compiler` wants the
include's name and line, so the messages of this change keep the place with a
request to the host, `host_place`. "Label reference out of context" for a
forward reference inside an include uses the same reference and names its
line too now. "Label not Found" still names the INCLUDE.

**What is a block for `popforstay` (task 4.2).** The blocks of the marks (task
2.4), SetErr among them. Only an unconditional jump in the block itself takes
its marks back: a Pop For followed by an If whose branches both end in a
jump gives the warning although nothing goes on; a Pop For in the loop's own
body in front of its Next gives none.

**The CD (task 4.2).** [cd-warnings.md](cd-warnings.md): no source is refused,
no executable changes; five places give `forleave` when their source is
compiled with runtime error checking.

**Memory of the compiler after task 4.2 (open).** `ted` is 276,212 bytes, 1384
more than after task group 3 (1288 text, 12 data; the rest relocations): the
judging of the jumps, the warnings' texts, the list for the end of the pass.
`memory_a500` still fails; three runs, the difference to the reference values
(the tolerance is 256):

| Source | Point | Difference | After task group 3 |
|---|---|---|---|
| memsrc | loaded | -2616 | -1296 to -1320 |
| memsrc | compiled | -2144 | -848 |
| zombies | loaded | -2568 to -2592 | -1296 to -1344 |
| zombies | compiled | -1352 | -56 to -104 |

So the loss is the code's size; no record is left after the compile. The
reference values are not lowered.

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

None.
