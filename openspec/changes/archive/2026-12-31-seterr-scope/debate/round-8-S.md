# SetErr round 8, participant S: form Gr (the test in the Return)

## Verdict: holds with changes

For correct programs the test in the Return and behind Pop Gosub does what the goal
says: a handler ends with its call, at no cost to programs that need no test.
The form as written in the brief has five gaps (B1-B5). Four have small fixes; the
fifth (assembler RTS) needs a choice. None calls for another form.

Evidence classes used below: **read** (sources), **sim** (host model in `sim/`, no
emulator, nothing built), **inferred**. `/tmp/seterr-debate/r7/` does not exist on
this machine, so the form and F's findings were taken from the brief.

## Breaks

### B1. The only SetErr is in front of the first label, in a loop that holds a label (sim S6, both modes)

```
Repeat
  SetErr : NPrint "caught" : End SetErr ; no label in front of it: no tests
  n+1
  If n=2 Then Return        ; 2nd pass: ends the call made below
  If n=1 Then Gosub tail    ; into the loop body
  If n=2 Then Gosub fail    ; error: the handler of the ended call starts
.tail
Until n=3
```
`Until` runs the SetErr again inside the call, the Return keeps that record, and the
next call reuses its stack. **Wrong stack.**
Fix: emit the tests when a SetErr is behind the first label **or inside a
For/While/Repeat whose body holds a label** (two bits per open loop, known at its
end; the repeated pass uses them). No Goto is involved, so I did not put this under
the user's two cases. It is also the only route to user case (a): no Goto can
target a SetErr that has no label in front of it.

### B2. A subroutine with a SetErr that assembler ends with RTS (sim S4, both modes)

```
Gosub guarded
Gosub work          ; an error here starts guarded's handler on work's stack
End
.guarded  SetErr : ... : End SetErr
          RTS       ; assembler
.work     <runtime error> : Return
```
The record stays; the next call at that level or deeper makes `A7 <= P` true again.
Today's single handler does the same (no regression), but the "must" is not met.
Options:
* **(i), recommended:** SetErr also stores the long at P; a record is live only if
  `A7 <= P` and that long is unchanged. 4 bytes per record, one compare at the error,
  nothing in the program or the Return. Sim: S4 and S6 then take the right handler.
  A later call from the same site that runs no new SetErr still finds the record, on
  a call of the same subroutine. No false "dead": the compiled code only reads loop
  and Select values once pushed (read: `docs/blitz2/for-loops.md`, `eval.c:10282`).
  Limit (inferred): assembler that rewrites its own return address silently loses
  its handler. It does not replace the Return test (sim: with no tests, random
  programs still reach wrong stacks).
* (ii) documentation only: "a subroutine with a SetErr ends with Return".
* (iii) a test in front of inline RTS: changes assembler sizes and flags; rejected.

JSR/BSR with Return: without checking the Return test removes the record (safe);
with checking it is "Return without Gosub", as today.

### B3. "A7 above the base" recognizes a SetInt routine only by memory layout (inferred)

`SetInt 5 : Gosub tick : End SetInt`, with a SetErr (or ErrFail) in `tick`.
Interrupts run on the supervisor stack; nothing places it above the program's stack
(design D7 itself names the ExecBase system stack range). Where it lies below, the
SetErr pushes a record from the interrupt (races the program's list operations).
The brief's list of guarded entries also leaves out ErrFail; D7 has it.
Fix: "do nothing" if A7 is above the base **or** inside
`SysStkLower..SysStkUpper`, in drop, SetErr, ClrErr, block ends and ErrFail.
Exact alternative: in programs with a SetErr the compiler's SetInt entry and exit
count a byte that the runtime tests.

### B4. SetErr between Select and the first Case (sim S12, both modes)

```
Select x
  SetErr : ... : End SetErr ; the value is still pushed: P is below the outer level
  Case 1 : ...
End Select
Gosub fail                  ; x<>1: handler starts on the popped value's stack
```
D1 counts only "a branch of Select" as a block. Fix: the first
Case/Default/End Select ends this region (removal at that depth, next to the
`selpull`, `compile.c:1199`). **Wrong stack without it.**

### B5. Pop For in front of the SetErr: the compile error of D2 rejects a correct program

```
For i=1 To n                      ; n variable: values on the stack
  If i=2 Then Pop For : Goto out  ; a correct exit
  SetErr : ... : End SetErr       ; D2: compile error
  Gosub work
Next
```
The user wants a correct Goto with Pop For to work. Fix: no error; the repeated
pass emits the removal at that Pop For (sim S11: safe without any For-end test;
S9: without removal and test, wrong stack). Emit it for the other Pops too.

### Required in the implementation (each one breaks the model if done otherwise)

* drop removes "while P <= **its own** A7 at entry". That is right for `jmp` and
  `jsr` in every form. A drop that uses the caller's level behind an unchecked Pop
  Gosub removes a live outer handler (sim S5).
* The depth of records must not count `SetErr..End SetErr`; `fordepth()`
  (`tokens2.c:1131`) does (`inerr`). Else ClrErr in a handler keeps its own handler.
* Runtime init clears records and `topsp` (second run from the editor).
* drop and all it calls keep every register: `seterr` of errtraplib changes a0
  (`errtraplib.c:143`), and Returns carry results in registers.
* No new routines in gosublib: it is linked into checked programs without SetErr.

## For the documentation (user's cases, not breaks; wording for the form without B2 (i))

* (a) A SetErr in front of the first label that runs again after a Goto out of a
  subroutine registers its handler on the subroutine's stack: no Return ends it,
  and once that stack is popped and reused an error starts it on a wrong stack.
* (b) A handler registered after a Goto out of a For without Pop For keeps a stack
  pointer below the loop's values: if the loop goes on and ends, the handler stays,
  an error in a later subroutine starts it on reused stack, and it can keep older
  handlers from being removed at their block ends (random search).
* The same holds for a Goto out from between Select and the first Case.

## Questions

1. **Sequences.** B1-B5. Found safe (sim): recursion, Pop For with Pop Gosub,
   handler bodies that Return, Goto, Gosub or ErrFail. Safe by reading: On..Gosub
   (a Gosub when in range, `tokens2.c:69`), repeated Pop Gosub (each has its test),
   RunErrsOff (same stack layout, `stmts.c:217`, `tokens2.c:268`), "Return without
   Gosub" raised inside gosubret (test not yet reached, the sub's handler takes
   it). The test sequences raise no error; interrupts must not touch records (B3).
   Out of memory for a record block: D2's order is right (nothing changed yet).
   Niche, both modes (sim S13): a subroutine label *inside* a For body counts that
   loop's bytes as its own, so a ClrErr there removes the caller's in-loop handler.
2. **Condition.** "Behind the first label" misses B1. With only a top SetErr no
   test is needed: a ClrErr in a subroutine removes nothing (not its own call, by
   design, unlike the original), block ends there emit nothing. The same holds for
   **ClrErr in a Statement or Function: it never removes anything** (SetErr is
   forbidden there, `stmts.c:549`); document it and let D8's warning cover it. A
   Goto cannot reach the top SetErr itself (see B1). A name alone in a line counts
   as a label; that only adds tests.
3. See B2.
4. **"Without Pop For the loop is still open".** At errors: yes, both modes. At
   SetErr, ClrErr, block ends: only for loops that keep something on the stack. A
   loop with constant end/step and a simple counter keeps nothing without checking,
   so after a Goto out of it the handler from before it is removed by a ClrErr
   unchecked and kept checked (sim S8). "In both modes alike" is false there;
   document it. A loop going on after a jump back is safe in correct programs.
   **The test behind For ends is not needed**: it only serves user case (b)
   (sim S1; random search without it: no wrong stack in correct programs). Drop it
   and its Select twin (S2). Cost if kept: 14 bytes, about 30 cycles per loop exit.
   Keep "own = P <= A7 + bytes of the open blocks": plain "P <= A7" leaves a handler
   registered after a correct Goto out of an If in front of a loop (sim S10).
5. **Removal in the repeated pass**, not a compile error (B5).
6. **Repeated pass.** Code that differs and can stand before the SetErr: Return,
   Pop Gosub, Pop For, ClrErr, ErrFail, SetInt entry (if B3 counts). Simplest and
   sound: repeat for every program with a SetErr. `dopass()` already runs again for
   "smallest code" (`compile.c:216-223`), so a second run is safe (read). The new
   flags must survive the per-pass reset, the repeat comes before the smallest
   passes, warnings only in the first, direct-mode compiles read the flags.
7. **CD errtraplib** (read in the port's translation; not testable here): works as
   D5 with these points: the entry routine keeps d0 (message) and chooses the
   record itself; the trap's A7 is lost (`ercont`, `errtraplib.c:202`), so it takes
   the newest record; ErrFail is done by the runtime, the library's `errfail`
   restores the old handler and would bypass outer records (`errtraplib.c:70`).
   **SetInt:** B3. **Debugger:** Step Out needs nothing (no return address is
   replaced). A SetErr in an EXC line compiles only if the program has no variables
   (`procmode`, `stmts.c:2055-2057`): refuse it under `dirmode`, or remove records
   below `dira7` when the line ends, also in `direrr`. ClrErr typed there removes
   nothing (own-call rule).
8. **Branches, A7, cost** (68000 table values, not measured).
   Test: `cmpa.l topsp,a7`, branch if `A7 >= topsp`. A7 is the return slot without
   checking and slot+4 behind gosubret. A record with P = A7 cannot exist behind a
   checked Return (sim: 0 in 337,080 runs), so `bcc` serves both; the brief's extra
   "P < A7" branch is unnecessary. Behind Pop Gosub skip the `jsr` with `bls` (a
   live outer handler may sit exactly there; `bcc` is also right, only slower).

| Form | Today | New | Bytes | Cycles |
|---|---|---|---|---|
| Return, unchecked | `rts` (2) | `cmpa.l topsp,a7; bcc.s d; rts; d: jmp drop` (16) | +14 | +30 |
| Return, checked | `jsr gosubret; rts` (8) | test behind the jsr (22) | +14 | +30 |
| Return, RunErrsOff | 10 | 24 | +14 | +30 |
| Pop Gosub, unchecked | `addq.w #4,a7` (2) | `addq; cmpa.l; bls.s 1f; jsr drop; 1:` (16) | +14 | +32 |
| Pop Gosub, checked | `jsr gosubpop` (6) | 20 | +14 | +32 |
| Pop Gosub, RunErrsOff | 8 | 22 | +14 | +32 |

## Simpler or cheaper

* No tests behind For ends and Select pops (Q4).
* Repeat the pass for every program with a SetErr; no tracking (Q6).
* One drop, bounded by its own A7, and one condition for every form.
* Size: `jmp retdrop` (shared `cmpa.l topsp(pc),a7; bcc.s drop; rts`): +4 bytes per
  Return instead of +14, about +40 cycles instead of +30.
* With checking: copies of gosubret/gosubpop with the test inside, in the new
  runtime library: no extra bytes per site.
* `topsp` among the A5 globals: 2 bytes and 4 cycles less per site.
* ErrFail pointer: clear it when a push reuses that record's place and ignore it
  when above the top, instead of clearing on every removal path.

## F's findings, checked

* Exact at the Return: confirmed (no library frame at the test).
* ErrFail pointer: needed on **every** removal (block end, ClrErr, Pop Gosub, error
  unwinding), not only drop and SetErr; see the simpler rule above.
* RTS from assembler not seen: confirmed (B2).
* Flags lost: confirmed, also at Pop Gosub. gosubret/gosubpop lose them already
  (`gosublib.c`), so only unchecked programs that get tests change. Name it.
* The For-end test closes the SetErr-after-Goto case: confirmed (S1), case now exempt.

## Programs on the CD (read; 60 detokenised files mention SetErr)

* SetErr behind a label, so they get the tests: INTERNET.BB2, PICVIEW.BB2,
  FAST21.BB2, INTUITOOLS.BB, SHAPESMAKER.BB/.SRC, CRAZY8.2.3.BB, EXPL.EDITOR1.1.BB,
  the manual. The others are unchanged.
* B1 hits none of them (a SetErr in a loop with a label occurs only behind a label).
* FAST21: the helper's handler ends at its Return (D8 warns). INTUITOOLS: handler
  with `ClrErr`, `Pop Select:Pop Select`, `Goto` works. SHAPESMAKER: the SetErr in
  `If f$` now ends at that End If (block rule, a change to name).
* Assembler RTS (STARFIELD1/2) only in programs without tests; the SetInt routines
  seen (SNAKE_FRAC, CRAZY8, DUNGEON, MUSIC.PREFS) call no subroutine.

## To decide (coordinator, user)

1. B1: add the loop condition (recommended), or does the Goto ruling cover it?
2. B2: (i) compare the long at P, or (ii) documentation only. (i) puts 4 bytes back
   into the record that the chosen form had dropped.
3. B5: removal by the repeated pass instead of D2's compile error (recommended).
4. B3: stack range or SetInt counter.
5. design.md still has the old D3 (slot, cleanup routine, Pop Gosub `clr.l`) and
   needs the form Gr, B4 in D1/D2 and the lines above.

## Method and limits of the simulation

(The Python programs are not in the repository.)

`sim/model.py`: a small compiler and runtime for SetErr, ClrErr, ErrFail, blocks,
For/Select stack values, Gosub, Return and Pop, stack kept cell by cell; "wrong
stack" = what lies above P differs from the time of the SetErr. `scen*.py`: S1-S13.
`search.py`: random programs with Goto and Pop templates, both modes; with tests at
every Return and Pop Gosub, B4 and B5 fixed as above and the user's cases excluded:
no wrong stack (e.g. 34,533 unchecked and 22,227 checked programs without For-end
test; 41,669 and 33,094 with (i)); against
the block rule on structured programs: no mismatch (2,000-4,400 per variant).
Not covered: record blocks, memory, the CD library, debugger, interrupts, cycles.
