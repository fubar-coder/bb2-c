# Round 8, participant O: form Gr

**Verdict: holds with changes.** The tests in the Return and at Pop Gosub ("the tests") end the
handlers of a call exactly, with and without runtime error checking. Four sentences around them do
not hold: how a SetInt routine is recognised (2.1), when a program gets the tests (2.2), what
counts as a block in a Select (2.3), and D5's second registration with the CD's errtraplib (2.4).
Each fix is small, and none makes the Return longer. With them, 32.5 million simulated runs with
539 million errors show no handler on a wrong stack and no Return to a wrong place.

Marks: **[S]** simulated here, **[R]** read in the code, **[M]** register dump of an earlier
emulator run, **[I]** inferred. Cycles are from the 68000 tables, not measured. Terms:

- *slot*: the address where the return address of the running call lies.
- *K*: the bytes that the blocks open in the source keep on the stack at a place, without those a
  Pop has removed. A For keeps its values, with checking 4 more for the old head; a Select in
  front of its first Case keeps 4 or 8.

## 1. The form as it should be written down

```
drop        cmpa.l topsp(pc),a7 / bcc.s 1f / rts     ; A7 as the jmp or jsr has left it
        1:  A7 on the system stack (a SetInt routine): rts
            remove from the top while P <= A7, A7 being that of drop's entry; rts
Return      today's code with `jmp drop` in place of the rts (or the inline test before it)
Pop Gosub   today's code, then `jsr drop`
SetErr d    remove from the top while P < A7; then while P <= A7+K and depth >= d; add the record
ClrErr d, end of a block, Pop    the same without adding
Error       the newest record with A7 <= P; with the CD's errtraplib the newest record
```

All of them keep the registers. Whatever removes the record that took the last error clears
ErrFail's pointer. In a SetInt routine SetErr, ClrErr, ErrFail, Pop and block ends leave the
records alone. In the compiler:

- A program has the tests if a SetErr stands behind a label, or a label stands in a loop behind a
  SetErr of that loop. Only labels of the main program count.
- The part of a Select in front of its first Case or Default is a block.
- The pass is repeated once if a Return or Pop Gosub was compiled before that condition was met,
  or if a SetErr stands in a block behind a Pop of that block. In the second case every Pop of
  the program removes.
- Behind Pop Gosub, up to the next jump, label or SetErr or the end of that block, a Pop of a
  block that keeps nothing on the stack emits nothing, as today.

## 2. What does not hold

### 2.1 SetInt: "A7 is above the base" [M, S]

On the emulated A1200 the system stack lies **below** the program's: USP=4000B010, ISP=400022A8
(`~/.local/share/bb2-c-work/g8-8.1-8.2-failures-2026-12-16/program-start-run-a1200/timeout.txt`;
two more dumps with USP=4000309C). A SetInt routine then counts as the program, and its SetErr
changes the records of the program it interrupts:

```blitzbasic
SetErr : Goto fail : End SetErr       ; the interrupt comes inside this SetErr
...
.work : SetErr : Goto f2 : End SetErr : Return
SetInt 5 : Gosub work : End SetInt    ; a record with fields of both handlers, or a lost one
```

With the system stack below and this test, 4314 of 684,868 runs went wrong without checking (476
mixed records) and 19,816 of 444,584 with it (4451 mixed, 105 wrong stacks). Recognised exactly: 0
of 639,100 and 0 of 392,048. With the system stack above, both ways give 0.

Fix: compare A7 with `SysStkLower` and `SysStkUpper` of ExecBase (offsets 58 and 54), D7's own
candidate, in the slow part of `drop`. That the range holds on Kickstart 1.3 and in Blitz mode is
[I]; task 1.3 has to measure it. The base at the program's start is then not needed at all.

### 2.2 "Behind the first label" misses a loop [S]

While and Repeat jump back without a label, so a call entered behind the SetErr reaches it:

```blitzbasic
Repeat
  SetErr : Goto fail : End SetErr     ; no label in front of it
  .work
  If done : Return : EndIf
Until finished
Gosub work                            ; its second pass registers a handler
<error in a library command>          ; that handler starts on reused stack, both modes
```

Dense search with the brief's condition: 48 wrong stacks in 5.7 million runs without checking, 3
in 2.5 million with it. With the condition of section 1: 0 in 6.2 and in 3.0 million. The fix is a
few lines in the compiler and costs other programs nothing.

There is no Goto here, so it is not one of the exempt cases as worded. The fix covers the first of
them too: a Goto can reach a "SetErr in front of the first label" only through such a loop, since a
label in front of the SetErr switches the tests on. If this is exempt as well, see section 6, line 1.

### 2.3 The part of a Select in front of its first Case [R, S]

```blitzbasic
Select x
  SetErr : Goto fail : End SetErr     ; x lies on the stack here
  Case 1 : ...
End Select
<error in a library command>          ; that handler starts on reused stack, both modes
```

`selbefore` (`compile.c`:1200-1222) pushes the value as soon as a statement stands there; a string
Select keeps its pointer. D1 names only the branches as blocks. With this part as a block, whose
removal stands in front of the place where the value leaves the stack, it is right.

### 2.4 CD's errtraplib: no second registration [R, I]

D5 registers again "for the newest record when records go" (`design.md`:218-220). `seterr` stores
its caller's stack pointer (`errtraplib.c`:143-147), so A7 would have to be raised to that
record's P, and the `jsr` would write to P-4: at a Return the return address it is about to use,
at a block end a value of a loop. One registration at each SetErr is enough, since the library uses
the place only to start the runtime's entry, which loads P itself. The entry does not know A7 of
the error and takes the newest record; with the tests that is right, in all of 2.3 million runs [S].

## 3. Where a handler does not end exactly, never on a wrong stack [S]

| Sequence | Effect | Remedy |
|---|---|---|
| `.sub : If x : SetErr.. : Pop Gosub : Pop If : Goto l2`, l2 in a caller's block with a SetErr | the caller's live handler goes: Pop If acts on the caller's records | last rule of section 1; the subroutine's records went at the Pop Gosub, so nothing is missed. Block ends keep their removal, else wrong stacks. `Pop If : Pop Gosub` is right anyway |
| a subroutine whose text stands inside a For, with ClrErr or a second SetErr | K counts a loop the call does not have: the caller's live handler goes | a line in the documentation. K stored in the record solves only part (28 instead of 58 differences in 0.4 million runs) |
| `While a : SetErr.. : Goto out : Wend : .out`, also Repeat, If, Select | the program works, but the ended handler stays until the next SetErr, ClrErr or block end at the same or a lower depth, or the Return | as the spec says (lines 36-40), but it misses the goal: 2235 of 491,408 runs unchecked, 2908 of 543,316 checked. See 8.4 |

## 4. Answers

**1. Sequences.** Broken: section 2. Inexact: section 3. Held in both modes [S]: recursion,
On..Gosub, several Pop Gosub, Pop Gosub in a For, handlers that Return, Goto, Gosub, Pop Gosub or
ErrFail, RunErrsOff sections, an exception in front of any instruction, an interrupt at any step of
the runtime, blocks of 2, 3 and 8 records, failed allocations. The form cannot send a Return astray,
since it never writes to the program's stack.

**2. The condition.** Right except for 2.2. If the only SetErr stands in front of the first label,
ClrErr and block ends in a subroutine are safe: the main program's records lie above A7+K [S] (but
for a subroutine inside the text of a For, section 3).
Procedures need no tests: SetErr is refused there (`stmts.c`:554), and a jump between a procedure
and the main program is "Bad Reference" (`eval.c`:4914, `compile.c`:1369) [R].

**3. Assembler.** A subroutine with a SetErr that ends with RTS keeps its record, as today. A later
error in a library command can start it on a wrong stack [S]; the next Return, SetErr, ClrErr or
block end removes it. Remedy: ClrErr in front of the RTS. JSR or BSR with a Return works like a Gosub
without checking; with checking it is "Return without Gosub", as today.

**4. "The loop is still open".** True for loops with values on the stack; then both modes agree
(158,874 of 158,874 runs). Two exceptions, both safe: without checking, a loop that keeps nothing
there (constant limits, simple counter) leaves no trace, so ClrErr removes the handler in front of
it. And in both modes when the loops open in the source keep at least as many bytes as the left one:
`For : SetErr.. : For : Goto l : Next : .l : ClrErr : Next`. The test behind a For end is not needed
after the exemption; it would cost 14 bytes and 32 cycles for each loop exit.

**5. SetErr behind a Pop For.** Removal through the repeated pass. The compile error
(`design.md`:101-107, spec lines 108-119) refuses a correct program: `For : If x : Pop For : Goto out
: EndIf : SetErr.. : Next : .out`. With neither, its handler starts on a wrong stack [S]. One flag for
all Pops is enough: in 4.7 million runs it lost no live handler and only ended earlier what a Goto
had left behind. A block counts as having a SetErr from the SetErr on, not from the End SetErr, since
a Pop For can stand in the handler.

**6. The repeated pass.** Sound [R]: the flags only rise, `dopass` starts afresh as for `l_retry`
(`compile.c`:215), and the text is the same, so one repeat is enough. The first pass must run to its
end, since only it reports warnings (line 753); the repeat comes before `alloxadj` (line 220), which
takes the sizes of the pass before; the flags are reset per compile (near line 199), not in `dopass`.
A third trigger follows from the "must": ClrErr and ErrFail in a program without SetErr compile as
today, so one in front of the first SetErr needs the repeat too [I].

**7. CD, SetInt, debugger.** See 2.4 and 2.1; the compile error for a SetErr in a SetInt routine stays.
Return addresses stay real, so Step Out (#1430) needs nothing. An error in an EXC or EVL line goes to
the program's live handler, as today. A SetErr typed as an EXC line would leave a record of that line:
`doseterr` has no `dirmode` test and needs "Illegal direct mode command" [R, I].

**8. Branches and cost.** Bytes / cycles without a record to remove:

| | A7 at the test | today | inline test | `drop` compares |
|---|---|---|---|---|
| Return, unchecked | slot | 2 / 16 | 16 / 46 | 6 / 54 |
| Return, checked | slot+4 | 8 / 154 | 22 / 184 | 12 / 192; as a copy of gosubret 8 / 180 |
| Return, RunErrsOff | slot+4 | 10 / 64 | 24 / 94 | 14 / 102 |
| Pop Gosub, unchecked | slot+4 | 2 / 8 | 16 / 40 | 8 / 70 |
| Pop Gosub, checked | slot+8 | 6 / 154 | 20 / 186 | 12 / 216; as a copy of gosubpop 6 / 180 |
| Pop Gosub, RunErrsOff | slot+8 | 8 / 36 | 22 / 68 | 14 / 98 |

Own records have P <= slot, outer ones P >= slot+4 (checked: slot+8). The unchecked Return needs `bcc`
(P <= A7). With checking P never equals A7 there, so `bcc` is right too, and the brief's second branch
form is not needed. At Pop Gosub P equals A7 for the caller's record. `drop` must therefore compare
with A7 at **its own entry**, behind the `jsr`; with A7 of the test the caller's live handler goes:
`SetErr.. : Gosub a : End : .a : Pop Gosub : Goto b : .b : <error>` finds none.

## 5. Simplifications

1. **No inline test:** `drop` compares itself, and Return ends with `jmp drop` in both modes. 10 bytes
   less for each Return than with the inline test, 8 cycles more. The compiler can emit it: a library
   address is a plain long with a relocation (`libcall.c`:1347-1349).
2. **With checking, no extra byte:** copies of `gosubret` and `gosubpop` that end in `drop`, called in
   place of the originals; 26 cycles more, where the inline test takes 30. They belong in the new
   runtime, so gosublib and programs without SetErr stay as they are.
3. No test behind Next, Pop For or Select; no base stored at the program's start.
4. One flag for all Pops; the compile error and its text go. One registration with the CD's library.
5. Records of 12 bytes without and 20 with checking, instead of 28 (D2).
6. D3, the changed Pop Gosub, tasks 1.1 and 3.3 and the requirement "A SetErr whose call cannot be
   found" go. A program with Pop Gosub and no SetErr stays unchanged too.

## 6. Lines for the documentation

- (Only without the fix of 2.2) A Goto or Gosub from a subroutine back into a loop with a SetErr in
  front of the first label: the handler stays registered after the Return, and a later error in a
  library command or subroutine can start it on reused stack.
- A SetErr reached by a Goto out of a For without Pop For, whose loop then goes on: the handler stays
  registered when the loop ends, and a later error in a library command or subroutine can start it on
  reused stack, until a SetErr, ClrErr, block end or Return removes it. Remedy: Pop For.
- After a Goto out of a For without Pop For the loop counts as open: ClrErr, SetErr and block ends can
  then leave handlers registered in front of it alone.
- A subroutine with a SetErr ends with Return or Pop Gosub. In front of an assembler RTS: ClrErr.
- In a program with handlers in subroutines Return does not keep the condition codes. With checking it
  never did (`gosublib.c`:33-34).
- The text of a subroutine should not stand inside a For.
- ClrErr as an EXC line of the debugger no longer removes the program's handler [I].

## 7. The simulation

`sim.h` compiles random programs as the port does (values of For and Select, the three forms of
Gosub, Return and Pop, two passes) and runs them on a stack of real addresses. The runtime of the form
works in single steps with a possible interrupt between any two. Errors come at the level of the
statement or 4 to 40 bytes deeper. A violation is a handler on a stack place given up since its SetErr, a
record with mixed fields, a wrong return address, or another handler than the reference has.

**S**: structured programs, against exact block instances. **L**: all correct jumps, against the depth
rule with exact calls. **G**: also Goto out of and into a For, only for the "must"; not counted are the
second exempt case and runs in which a Next takes another loop's values, wrong today too.

| Runs, unchecked / checked, all without a violation | S | L | G |
|---|---|---|---|
| section 1's rules, 3 records a block, 10% failed allocations (L only for the "must") | 1,439,544 / 1,568,728 | 690,128 / 717,452 | 480,036 / 489,404 |
| the same, dense search over 5 to 10 statements, 2 records a block | | 4.8 / 4.2 million | 9.8 / 8.4 million |
| as row 1, but only Pops of blocks with a SetErr remove | 1,961,288 / 2,135,360 | 1,283,576 / 1,318,116 | 1,422,904 / 1,409,992 |
| the brief's branches and condition | 1,873,244 / 2,115,436 | 1,246,196 / 1,339,456 | 1,392,748 / 1,471,760 |
| exception in front of any instruction | 624,176 / 625,180 | 401,532 / 378,944 | 464,220 / 426,512 |

Violations with one rule left out, unchecked / checked, 0.37 to 0.65 million runs each: no test in the
Return 11,384 / 9,862; P < A7 at the Return 11,001 / 0; no test at Pop Gosub 329 / 282; `drop` with A7
of the test 662 / 2,563; ErrFail's pointer not cleared 591 / 719; no removal at a Pop in front of its
block's SetErr 127 / 155; "own" without K 54 / 125. Only the first step of SetErr, ClrErr and block
ends (P < A7) made no difference; keep it for subroutines that end with an assembler RTS.

Not modelled: real 68000 code, D6's memory, the string base, direct mode; library frames only by their
depth. Replay: `./drv try "PROGRAM" option=value ..`, notation at the parser in `drv.cpp`. Logs: `rec-*`,
`tinyrec-*`, `final-a`, `final-b`, `popall`, `goto`, `goto-nopg`, `isr-below-checked`, `tinyknown2`, `need2`, `asm`.

## 8. To decide

1. 2.2: the loop in the condition (proposed), or a line in the documentation?
2. Question 5: the repeated pass (proposed) in place of the compile error the user had confirmed?
3. The inline test as in the brief, or `jmp drop` and the two copies (proposed)? Both test in the Return.
4. Shall a correct Goto out of If, While, Repeat or Select end the handlers of the blocks it leaves? With
   the repeated pass the compiler knows the label's blocks and can remove at the Goto. Then the goal is met
   exactly in programs without Pop Gosub (0 differences in 916,280 runs); behind a Pop Gosub a few remain
   (73 and 85 instead of 2235 and 2908) [S]. It repeats the pass more often, and On..Goto cannot do it [I].
5. The user should know that the scenario "A result in the flags" (spec lines 94-96) goes.

Texts of the change to adapt: design D1, D2, D3, D5, D7; spec lines 67-71, 94-119, 209-213; proposal
25-30, 41-42, 51-52, 79-87; tasks 1.1, 1.3, 1.7, 2.6, 3.2, 3.3, 3.7, 5.1, 5.2. The sequences of sections 2
and 3 are good tests. `/tmp/seterr-debate/r7/` is gone (reboot on 2026-12-29), so F's findings are taken
from the brief and the simulation is new. This directory is on the same tmpfs.
