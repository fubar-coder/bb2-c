# Prototype of the records, Return and Pop Gosub (task 1.1)

Evidence for D2, D3 and the choice of the record in D5 of
[design.md](../design.md), run on the emulated Amiga on 2026-12-30. It is not
the implementation and no test of the build.

**Result:** in every case the right handler started with the A7, A4 and list
heads of its `SetErr`, and every Return reached the statement behind its Gosub.
One case the task names fails with the design as written: a checked Return that
is a copy of `gosubret` changes A0 (open point 1). With a copy that keeps A0 all
cases pass.

## Running it

It needs a finished build of the preset `amiga` and the emulator data.

```
cmake -DBUILD=build/amiga -DWORK=/tmp/seterr -P openspec/changes/archive/2026-12-31-seterr-scope/prototype/run.cmake
```

The script writes one test source per mode and CPU to `WORK`, runs them one
after the other with `corpusrun case` and leaves the reports there (`NAME.log`).
`-DONLY=REGEX` selects runs, `-DGENERATE=ON` only writes the sources.

| File | Content |
|---|---|
| `runtime.bas.in` | the records, `SetErr`, the removal, `drop`, the trap handler |
| `checked.bas.in` | the copies of `gosubret` and `gosubpop`, and the one that keeps A0 |
| `cases.bas.in` | the macros, the checks and the cases |
| `registers.bas.in`, `mixed.bas.in` | the register cases; Gosub and Return on different sides of `RunErrsOff` |

## Results

68000: machine a600 (Kickstart 3.1). 68040: machine a1200 set to a 68040, no
JIT. The case `cpu` checks `AttnFlags`. "Checked" is runtime error checking.

| Case | Unchecked 68000 / 68040 | Checked 68000 / 68040 | `RunErrsOff` 68000 / 68040 |
|---|---|---|---|
| `nested`: nested Gosubs, handlers left by Goto and by Return | pass / pass | pass / pass | pass / pass |
| `reused_address`: another Gosub at the same stack address | pass / pass | pass / pass | pass / pass |
| `same_gosub`: the second call fails before its SetErr | pass / pass | pass / pass | pass / pass |
| `on_gosub`, also without a matching label | pass / pass | pass / pass | pass / pass |
| `recursion` to depth 20, twice, an error in 19 calls each time | pass / pass | pass / pass | pass / pass |
| `pop_gosub` and Goto | pass / pass | pass / pass | pass / pass |
| `pop_gosub_nested`: one into the caller, whose handler lives; two | pass / pass | pass / pass | pass / pass |
| `for_in_sub`: a handler in a For of the subroutine, K 8, checked 12 | pass / pass | pass / pass | pass / pass |
| `for_pop`: the same with Pop For, then Pop Gosub | pass / pass | pass / pass | pass / pass |
| `for_record_left`: Return removes a record with P below its slot | pass / pass | pass / pass | pass / pass |
| `for_in_caller`: the handler of the caller's For outlives the calls | pass / pass | pass / pass | pass / pass |
| `no_handler`: the old trap handler gets the error, its A7 and place | pass / pass | pass / pass | pass / pass |
| `registers_seterr`: SetErr, also with a new block; ClrErr; block end | pass / pass | pass / pass | pass / pass |
| `registers_return` | pass / pass | **A0 changed / A0 changed** | pass / pass |
| `registers_return` with the copy that keeps A0 | - | pass / pass | - |
| `registers_pop_gosub` | pass / pass | pass / pass | pass / pass |
| `mixed_sections`: Gosub and Return on different sides | - | pass / pass | pass / pass |

All other cases were run with the copy that keeps A0 too and passed. In the mode
`checked` the script expects exactly A0 to change, so it ends without an error.

What a case checks: the way through the program (a text), that the announced
handler starts, at its first instruction A7, A4, the message and with checking
both heads against those kept at its `SetErr`, the same values behind each
Gosub of a call that goes on, and the stack and the lists at the end.

### Control

The runs `*control-*` use today's Return and Pop Gosub; the rest is the same.
All twelve cases that depend on them fail there, in each mode and on both CPUs:
the handler of an ended call starts. In `recursion` it starts with the stack of
the ended call 20 instead of call 19; in `no_handler` it takes an error that
belongs to the old trap handler. The script expects these failures, by the
number of the wrong handler.

## Differences from the code of the compiler

The compiler's own are Gosub, On..Gosub, For, Next, Pop For, the frames, and
Pop Gosub where the design keeps it. The rest is inline assembler:

- **d and K are written by hand** at each `SetErr` and block end. `for_in_sub`
  measures K. How the compiler finds them is a matter of tasks 2.1 and 3.2.
- **The arguments** of `SetErr` and of the removal are pushed on the stack. The
  runtime takes them off again to get the A7 of the statement.
- **The removal at the end of a loop** runs at the end of the last pass and not
  behind the test of `Next`. The loop's values are still on the stack in both
  places, so A7, d and K are the same.
- **The runtime is part of the program**, not an embedded library, and is
  started and ended by calls. The branches in `drop` are words, not bytes.
- **Errors** are a `TRAP #0` in a procedure with an open loop, as a library
  raises them. In `no_handler` the trap stands in the subroutine.
- **The trap handler** takes the place of `newtrap`; errtraplib is not linked.
- `for_record_left` leaves out the removal in front of `Pop For` on purpose.
  With the removals of D2 no way was found to a Return with such a record.

None of these changes what `drop` compares: the A7 at its entry comes from the
instructions in the table of D3, and P from the statement's A7.

## Open points

All four are settled in design.md: the copy of `gosubret` keeps A0 (D3), the
blocks are linked in both directions (D2), and points 3 and 4 are as in the
prototype (D5).

1. **D3 and D2 contradict each other in A0.** D2: "Every operation keeps all
   registers". D3 makes the checked Return a copy of `gosubret`, which changes
   A0. The scenario "A result in the registers" of the spec then fails with
   checking:

   ```blitzbasic
   Gosub s
   PutReg a0,x.l        ; the address of a stack slot, not $1234
   End
   .s
   SetErr
     End
   End SetErr
   MOVE.l #$1234,a0
   Return
   ```

   `drop` keeps A0; only the copied part changes it, as `gosubret` does today.
   `p_gosubretk` in `checked.bas.in` saves A0 as `gosubpop` does: 8 bytes more in
   the runtime and, by the 68000 tables, 32 cycles more per checked Return (58
   instead of 26 more than today). The other way is to except A0 in D2 and the
   spec.
2. **The blocks of D2 need a link forward too.** "Each block points to the one
   before it" and "They stay allocated until the program ends" do not suffice:
   once the records are back in the first block, nothing leads to the second.
   The prototype keeps both links, and the second recursion allocates nothing.
3. **D5, "A4 becomes the root frame", without checking:** there is no root frame
   then. The prototype loads the A4 the main program had at the start.
4. **D5 does not say what becomes of the records if none is live.** The
   prototype leaves them as they are.

## Not run

- A failing `AllocMem` in `SetErr`: the code is there, no case reaches it.
- The branch for the system stack (D7): the test runs in every operation, but
  never inside a SetInt routine (task 1.3).
- `End SetErr`, `ErrFail`, the CD's errtraplib, the release of local memory, the
  string area (tasks 1.2 and 1.5).
- `Goto` out of a block, blocks other than For, d and K from the compiler.
- Kickstart 1.3 and 2.04, a run from the editor, real hardware, cycles.
