# scope-cleanup: the groundwork for the design (analysis)

A record of 2026-12-31, kept as it was written. The task numbers, line numbers and "Decided N" in it
are those of that day; where it differs from [design.md](design.md), the design holds.

Date: 2026-12-31. bb2-c `main` at 29856b4c2. Brief:
in the decisions repository. Read only; nothing was built or run in the
emulator. Every statement is marked **read** (from the code at the place named),
**measured** (a tool run of this analysis: a search or a decoded source) or **supposed**
(a conclusion or a proposal, not checked). Paths are relative to the bb2-c checkout;
`design` is `openspec/changes/archive/2027-01-01-scope-cleanup/design.md`, `archived design`
`openspec/changes/archive/2026-12-31-seterr-scope/design.md`. "Decided N" is point N of
the design's list.

## Summary

### Recommendations on the open questions

1. **Where the entries lie (design question 1):** records in seterrlib's stack of
   records, for handlers and `Defer`s alike, as the one mechanism; the fixed place in the
   frame only as a later fast path if the measurements ask for it. Reasons, all read
   from the code: the fixed place needs the records anyway for a recursion by `Gosub`
   (a Gosub makes no frame, `tokens2.c:187-197`), so it is the records plus an
   optimisation; an entry in a frame is read from dead stack after the documented
   `UNLK a4 : RTS` of an assembler procedure (`docs/blitz2/call-frames.md`, "The rule
   for A4"), a record is dropped safely by `P < A7` as today; the main program has no
   frame and would need a third kind of place. Against it: every `Defer` costs about
   what a `SetErr` costs (319 cycles to add, 421 to remove, archived design "Measured
   costs"), and a procedure that a SetInt routine calls cannot use the shared records
   without more design (point 1.6).
2. **One chain or two stacks:** one chain, with one rule that makes decided 13 and 18
   fall out of the order: *the handler of a block is always the newest entry of its
   block*. A `Defer` executed behind the `SetErr` of its block is linked in below that
   handler (two pointer writes, the head unchanged). Then every unwinding only takes
   entries from the top: at a block end the handler goes first, an error taken by the
   handler leaves the `Defer`s of the same block alone, and no handler is ever taken out
   of the middle (point 1.4). Two stacks give the same behaviour but need a merge loop
   by key in every exit and a second test in front of every removal.
3. **The order at an error (question 2):** `choose` only says whether a handler is live;
   `start` runs in user mode with the stack pointer of the error and unwinds there
   before it loads P. This works with the port's errtraplib as it is (point 4.1).
4. **An error without a handler (question 6):** unwind, then raise the error again *at
   its own place* (jump back to the `TRAP #0` with the registers of the error), so that
   the debugger and the requester still show the place. Supposed, not run (point 4.4).
5. **`err1`:** `live` of seterrlib answers "keep" also while the chain holds a `Defer`;
   memlib stays byte-identical. The memory is then freed by the end of the program, not
   by `err1` (point 4.5).
6. **The CD's libraries (question 5):** all normal exits work with every library set.
   With an errtraplib without `sethook` the stack pointer is already moved when
   seterrlib gets control, so the `Defer`s an error passes cannot run safely there
   (point 7).
7. **The token:** `Defer` takes no name from any source of the CD or of AmiBlitz3
   (measured). Its number must not be tnum+33 to tnum+40, which AmiBlitz3 uses
   (point 6).

### Where the code or another rule contradicts a decision

- **Decided 11/13 against the rule for `For`:** a `Goto` out of a `For` without `Pop For`
  counts as not leaving the loop (`errscope.c:346-351`, spec `compiler/error-handlers`,
  "Leaving a block ends its handler"). So the `Defer`s of such a loop body do not run at
  that `Goto`; they run at the next removal of the same or a lower depth, at the Return
  or at the end. Decided 13 says they run "when the handler leaves the loop with a Goto".
- **Decided 16 against the debugger:** the debugger gets an error without a handler "with
  its place and stack" (archived design D5). Running the `Defer`s first changes what it
  shows unless the error is raised again at its place (point 4.4). Without runtime error
  checking the error ends in "Software Failure" after the `Defer`s, and nothing more runs.
- **Decided 16, "the end of the source":** with runtime error checking the end of the
  source is the runtime error 3, "End of Program" (`compile.c:810-822`), so there the
  `Defer`s run on the error path, not on that of `End`.
- **Decided 19 is not complete by the code:** `ClrErr`, `ErrFail`, a second `Defer`,
  `Statement Return`/`Function Return`/`AsmExit`, labels, block statements, data and
  compile-time directives cannot stand in a `Defer` either (point 5.3).
- **Decided 19, SetInt:** on the system stack seterrlib changes nothing
  (`seterrlib.c:171-176`). A `Defer` reached there (through a Gosub, or in a procedure the
  routine calls) would register nothing and its statement would never run.
- **Decided 22 and the documented idiom:** `UNLK a4 : RTS` is the documented way to end
  an assembler procedure (`call-frames.md`, "The rule for A4"). With entries in the frame
  this is the case that can crash.
- **The proposal, "Programs that use none of it keep their code":** holds if memlib,
  errtraplib, gosublib and runerrlib are not touched. A new entry in memlib's jump table
  or a hook in runerrlib (Ctrl-C) would change nearly every executable.
- **`memlib-object-allocator`** has moved its two entries to 24 and 28 of `membase`
  (archived design D6). A further entry for this change would collide again.

### Questions only the user can answer

1. **A `Goto` out of a `For` without `Pop For`:** do the `Defer`s of the loop wait (the
   rule of the handlers) or run? *Recommendation:* keep the one rule; the warning
   `forleave` already names the place; say it in the documentation.
2. **A `Defer` reached on the system stack** (a procedure or a subroutine called from a
   SetInt routine). *Recommendation:* for the first version a documented limit: it
   registers nothing and its statement does not run; lifted together with the refusal in
   the routine itself (decided 19).
3. **An error without a handler in the debugger:** do the `Defer`s run before the debugger
   stops? *Recommendation:* yes, as decided 16 says, with the error raised again at its
   place; the documentation says that the state shown is the one after the cleanups.
4. **Ctrl-C** (the end through `ctrlcend`, `runerrlib.c:630-638`): as `End` or as the
   abort in the debugger? *Recommendation:* as the abort (no `Defer`s); the finits still
   run, and it costs no byte in programs without a `Defer`.
5. **The CD's errtraplib:** may an error there drop the `Defer`s it passes without running
   them? *Recommendation:* yes, as a MAY in "Handlers work with the original libraries",
   like the local memory the CD's memlib keeps.
6. **`On..Goto` out of a block** removes nothing today (a documented limit). With `Defer`
   that is a cleanup that runs late. *Recommendation:* keep the limit, add a warning when
   an `On..Goto` stands in a block that has a `Defer` or a `SetErr`.
7. **A one-line `If` as the deferred statement** (`Defer If f Then CloseFile 0`).
   *Recommendation:* refused in the first version (it opens a block); it comes with the
   block form of decided 20.
8. **`Pop For`, `Pop If`, `Pop While`, `Pop Repeat`, `Pop Select`:** by the structure a
   Pop ends its block, so its `Defer`s run at the Pop, in front of the statements between
   the Pop and the `Goto`. *Recommendation:* so, as for the handlers (`stmts.c:317-324`).
9. **The token number** (for the coordinator rather than the user): the first number
   AmiBlitz3 does not use is tnum+41 (220).

### Not established

- No cycle or byte counts: only the plan (point 9). The estimates of the design
  (449 and about 740 cycles for a pass) are unchecked.
- `BUI6/FRONTENDV1.0/BLITZSOURCE.LZX` on the CD was not unpacked (no LZX tool here); the
  four LHA archives were.
- Which tests besides `seterr-blocks` (`next_pass`) rely on the handler of an earlier
  pass: the search is a heuristic and does not see a `SetErr` inside a macro (point 2.5).
- That exec saves a task's context on its user stack (the reason in point 7) is from
  knowledge of exec, not from a run.
- The sources of the cost measurements of seterr-scope (task 6.2) are not in the
  repository; the plan names the method of the archived design instead.
- Whether a library of the CD or of a third party raises an error with A5 changed
  (point 4.2).

---

## 1. The place of the entries

### 1.1 When the size of the frame is known

- **Read.** The entry code of a procedure is 16 bytes of `nop` written at its start
  (`tokens2.c:380`, `pokecode2(nops8, nopsf)`) and patched at `End Statement`/`End
  Function`: `endstate` sets `p->linksize = locvaroff & ~3` (`tokens2.c:545`) and calls
  `procfixer` (`:574`), which writes `link a4,#n` and `jsr clrloc` into those bytes
  (`:460-473`, `linkput` `:446-457`). So the frame's size is open until the body is
  compiled. A local variable takes its place by lowering `locvaroff` when it is first
  met (`parse.c:1554-1562`, `:1517-1519`); a `Defer` can take a place the same way.
- **Read.** `clrloc` clears everything between the stack pointer and A4 at the entry
  (`libs/acidlibs/clrlib.c:38-42`), so a fixed entry starts as "not registered".
- **Read.** The main program's variables lie at A5; `varoff` counts up from `$8000`
  (`compile.c:751`, `parse.c:1521-1522`), and the size goes to varslib's init only in
  `makeinits`, behind the pass (`libcall.c:889-896`, `:1056-1057`). The block is cleared
  (`libs/acidlibs/varslib.c:38`, `MEMF_CLEAR`) and allocated anew when a program runs
  again from the editor.
- With runtime error checking every procedure has a frame, without it only one with
  parameters or locals (`tokens2.c:363-367`; `call-frames.md`, "The frame of a
  procedure"). A fixed place makes a frame for every procedure with a `Defer`.

### 1.2 Does the address give the frame?

- **Supposed, from the layout:** for an entry at a fixed place in a procedure's frame,
  yes: A4 is the entry's address plus a constant the compiler knows, and the generated
  routine can add it itself. For an entry in the main program's variables, no: its
  address is A5-relative; A4 there is the root frame with checking (`rootframe`, `libcall.c:945-953`),
  which seterrlib keeps as `ROOT` (`seterrlib.c:194`), and without checking the main
  program does not use A4. For a further entry of a recursion, no.
- So a record that serves every case stores A4 (4 bytes, one `move`). A record of
  seterrlib has 32 bytes (`seterrlib.c:66-76`); a `Defer` needs P, d, the two links, the
  routine and A4, 22 bytes, and none of message and list heads, so the size can stay.

### 1.3 A recursion by `Gosub`

- **Read.** A Gosub is `jsr label`, with checking two `move.l` for the list in front of
  it (`tokens2.c:187-197`); no frame, no `link`. All calls of a subroutine inside one
  procedure call, or inside the main program, share every fixed place.
- **Supposed.** The test "taken by an outer call" is that of `recset`: with P the stack
  pointer kept in the entry, `P > A7+K` is a call around the running one, `A7 <= P <=
  A7+K` the running one (`seterrlib.c:34-38`, `:311-314`, `:357-372`). K is
  `errscope_keep()` at the statement (`errscope.c:398-408`).
- The further entry cannot lie on the processor stack: the return address of the Gosub
  and the values of the open `For` loops must stay on top (`tokens2.c:1238`,
  `errscope_bytes`). It needs memory of its own, that is seterrlib's `grow`
  (`seterrlib.c:289-309`): blocks of eight records from `AllocMem`, kept until the end.
  Without memory `grow` raises "Out of Memory!" with nothing changed (`:303-308`), which
  is decided 24.
- "Reached again in the same call" (decided 14) is one comparison at the fixed place, but
  in the recursion a search for the routine's address among the entries of the running
  call, as `recend` finds its handler (`seterrlib.c:433-443`).
- So the design's proposal has three kinds of place (frame, main variables, record) and
  two tests for "reached again". The records alone have one of each.

### 1.4 One chain

The operations the code has today, all "remove from the top down to a place"
(archived design D2; `seterrlib.c:39-45`): `recclr` to (running call, depth d),
`recdrop` to an address (`P <= A7`, `:500-523`), `choose` to the handler that takes an
error (`:526-538`). With `Defer`s in the same stack each of them *runs* an entry of the
kind cleanup where it now drops a handler. What each exit needs:

| Exit | Today (read) | One chain (supposed) |
|---|---|---|
| end of a block, Pop, Goto out | `recclear(d)`: `pea`, `jsr recclr`, `addq` (`stmts.c:284-301`) | the same call; the routine runs the cleanups it meets |
| Return, Pop Gosub | `recret`/`recpop`/`recdrop` (`tokens2.c:283-308`, `stmts.c:244-262`) | the same; all registers saved around a cleanup that runs (1.5) |
| end of a procedure | nothing | one call at the place where `eos_` jumps (`tokens2.c:524-526`), down to the address A4 |
| `End`, end of the source | nothing | one call in front of `jsr endjmp` (`tokens2.c:1040-1048`) and in front of `endop` (`compile.c:829-830`), down to the sentinel |
| error | `choose`, then `start` | `start` unwinds down to the handler's record, then as today |

**The handler below `Defer`s.** `A`, `SetErr H`, `B` in one block give the order A, H, B
in time. Taken from the top, B would run while H is registered (against decided 18),
and H would have to be taken out from between A and B. Three ways:

- *search and unlink:* walk the entries of the block from the top with the pointer of
  the one before; a walk at every block end that has a handler;
- *mark:* the walk stays, the record is only marked dead and skipped later; `find` must
  skip it too;
- *keep the handler on top of its block (recommended):* when a `Defer` is executed and
  the newest entry is the handler of the same call and depth, the new entry is linked
  below it: `new.prev = top.prev`, then `top.prev = new`. The head does not change, the
  entry is complete before it is linked, so an interrupt between the two writes sees a
  valid chain. Then:
  - the end of a block takes the handler first, then B and A: decided 18;
  - an error that H takes runs what lies above H, which is everything of blocks and
    calls inside its block, and leaves A and B: decided 13;
  - a second `SetErr` replaces the newest entry of the block: decided 18, as `recset`
    does today;
  - a Return, a `Goto` out of several blocks and an error take the blocks from the
    inside out, in each the handler first: the design's "one after the other".
  The stack stays ordered by the key (P falling, then d rising), which `recclr` and the
  test in front of its call rely on (`seterrlib.c:39-45`, `stmts.c:286-298`).

Consequences for the other statements (supposed):

- `SetErr` today removes every record of the running call from depth d on, then adds
  (`seterrlib.c:357-367`). It must now remove (and run) only what is deeper than d, and
  replace a handler of depth d that is the newest entry; the `Defer`s of its own block
  stay. `ClrErr` the same without the add.
- `Defer` first unwinds what is deeper than d in the running call (left-overs of an
  `On..Goto` or an assembler jump), then tests "reached again", then adds.
- `recend` removes the handler of its block and raises the error again (`:423-454`); the
  `Defer`s of that block then lie above the outer handler and run on the error path.

### 1.5 Two stacks with the same key

- **Supposed.** The key (P, d) orders both stacks alike, and at an equal key the handler
  comes first, so a merge gives the behaviour of one chain. Which `Defer`s an error
  passes can be told from the keys: an entry e runs for a handler h when `P_e < P_h`, or
  `P_e = P_h` and `d_e > d_h` (a block inside that keeps nothing on the stack).
- Every exit then walks two stacks in step: remove the handlers down to the depth of the
  newest `Defer` in range, run it, repeat, then remove the handlers down to d. The test
  in front of a removal (`stmts.c:286-298`, 18 bytes, 60 cycles) has to look at both
  tops, or the runtime keeps a second pair "smaller P, greater d of both".
- seterrlib's code for the handlers stays, but `recset` and `recclr` no longer remove
  "everything from d on", and every routine gets the second stack: the rebuild is not
  smaller than for one chain.

### 1.6 Interrupts and procedures of a SetInt routine

- **Read.** Every routine of seterrlib leaves the records alone when the stack pointer
  lies in the system stack (`UNLESS_SYSTEM`, `seterrlib.c:171-176`; `recset` `:314-318`,
  `:336-338`). A `SetErr` there registers nothing.
- **Read.** `store` writes P, the record's address and d of the newest record in three
  moves (`:330-333`), `settop` likewise (`:259-263`). A routine that used the records
  from an interrupt between these writes would take the same free record
  (`NEXT` of the newest, `:319-320`).
- **Supposed.** Entries in the frame are safe there: each call owns its memory and only
  the head is shared, written last. Records are safe only if the head is the one write
  that counts, the cached P and d are written behind it and restored by the interrupted
  side, and code on the system stack skips the record that may be half filled and never
  calls `AllocMem`. That is a piece of design of its own. Without it, a `Defer` on the
  system stack does nothing (question 2 for the user).

### 1.7 A stale entry (decided 22)

- **Read.** Every removal first drops the records whose `P < A7`, and can do so because P
  never grows from an older record to a newer one (archived design D2; `find`,
  `seterrlib.c:279-286`). The records lie in the library's data and in `AllocMem`
  blocks, so reading a stale one is harmless.
- **Supposed.** An entry in a frame that an assembler `UNLK a4 : RTS` has left lies below
  the stack pointer; the next call or a task switch overwrites it, and the chain's next
  link is then read from it. Its address tells that it is dead only for a frame entry,
  not for one of the main program, whose address is no stack address. Records have no
  such case; a stale `Defer` record is dropped without running, as decided 22 says.

## 2. What can be shared with `SetErr`

### 2.1 Shared as it is (read)

- The blocks, their numbers, depth d and K: `errscope_open`/`_branch`/`_close`
  (`errscope.c:208-256`), `errscope_depth` (`:386-396`), `errscope_keep` (`:398-408`).
  They are kept in procedures too: every block statement calls them whatever `procmode`
  is (`tokens1.c:1197`, `tokens2.c:1806`, `stmts.c:450`).
- The marks: `held` (a block or one inside it has an entry, `errscope.c:176-178`),
  `scope.seterr` (an entry stands in the block itself, `:268-269`, for
  `errscope_expects` `:426-437`), `popped` (`tokens2.c:1194-1198`), `gosubpopped`.
- The removals at block ends, Pop and Goto: `scopeclear` (`stmts.c:307-313`), `popscope`
  (`:317-324`), `dogoto` (`tokens2.c:201-217`) with `errscope_goto` (`errscope.c:330-357`).
- The second pass: `errscope.again` (`compile.c:222-223`, `errscope.c:146`). A `Defer`
  always counts, so every program with one is compiled once more. It is needed for the
  same reasons: a `Return`, a `Pop` or a `Goto` to a label further down can stand in
  front of the `Defer` in the source.

### 2.2 What is missing for procedures (read)

`SetErr` is refused in procedures (`stmts.c:706-707`, "SetErr not allowed in
Procedures"), and four places rely on it:

- `errscope_label(!procmode)` (`compile.c:1367`, `:1375`): only a label of the main
  program makes `tests` (`errscope.c:313-320`);
- `gotoref` keeps no data for a `Goto` in a procedure (`tokens2.c:1425`);
- `callremoves` gives a procedure gosublib's Return and Pop Gosub (`stmts.c:233-236`);
- `start` sets A4 to the root frame and frees every local list (`seterrlib.c:565`,
  `:571-574`): right only while handlers stand in the main program.

For a `Defer` in a procedure the first three get the procedure's own condition (a bit
for each procedure, or one flag for the program, which then costs every Return 38
cycles), and the fourth does not apply, since a `Defer` is not a handler. New: the end of
the procedure unwinds. `Statement Return`, `Function Return`, `AsmExit` (`eos_`,
`tokens2.c:229-244`) and `End Statement`/`End Function` all reach the place that
`endstate` patches (`:524-526`), in front of `freelast` (`:538-540`) and `UNLK`
(`:551-553`): one call there, emitted only in a procedure that has a `Defer`, which is
known at that place without the first pass. Blocks cannot be open across the start of a
procedure (`errchx`, `compile.c:918-944`), so d starts at 0 in it.

- **Read.** `ClrErr` in a procedure is `recclear(d)` (`stmts.c:626-634`) and finds
  nothing because the main program's P lie above A7+K. With `Defer` records of the
  procedure in the chain it would meet them; it must act on handlers only (1.4).

### 2.3 Where the end of a pass goes (read)

| Loop | Code today | The removal today | The end of a pass |
|---|---|---|---|
| `For` | `donext2`: check, `forload`, `foradd`, compare, branch back to `toppc` (`tokens2.c:1761-1778`) | behind the branch, `scopeclear` (`:1780`) | at the start of `donext2`, in front of `forload`/`foradd`, so in front of the change of the variable (decided 11) |
| `While` | `doendif2(kind 1)`: `bra` back to `startpc`, the condition (`tokens2.c:964-977`) | `freetheifz`, at the branch target (`:1025-1027`) | in `doendif2` in front of that `bra` |
| `Repeat`..`Until` | `dountil`: `doif(c)` compiles the condition, branch back (`tokens1.c:1271-1301`) | `unlinkrep(TRUE)` (`:1244-1254`) | at the start of `dountil`, in front of `doif` |
| `Repeat`..`Forever` | `doforever`: `bra` back (`tokens1.c:1257-1268`) | none (`unlinkrep(FALSE)`) | in front of the `bra` |

- A `For` whose body never runs jumps from its start to the comparison (`fordist(f->brapc
  - 2, …)`, `tokens2.c:1769`), so it passes no removal; a `While` whose condition fails
  at once passes none either. Nothing is registered then, and the removal behind the
  loop is no longer needed for these three loops. It stays for `If` and `Select`
  (`tokens1.c:310-311`, `:1375-1376`, `:1415-1416`, `:1443-1444`).
- The scope of the `While` is opened behind its condition (`tokens1.c:1197`), so the
  condition is outside the pass in the first test as well: decided 23 holds as written.
- The value of a `Select` is in D0 at its first `Case`, where its first part ends
  (archived design D2); a cleanup that runs there must not change it (5.2).
- There is no `Continue` or `Exit` in the token list (`toklist.h`), so a pass ends only
  at these places, by a `Goto`, a `Pop`, a Return or an error.

### 2.4 Programs of the CD that rely on the handler of an earlier pass

- **Measured** (the two sources decoded with `tests/data/ted-tokens.txt`): the only
  handlers of the CD inside a block are `EXAMPLES/TOOLS/SHAPESMAKER.BB:83, 123, 130` and
  `EXAMPLES/TOOLS/INTUITOOLS.BB:929`. All four stand in an `If` (`If f$` at 81, `If msh`
  at 122, `If msp` at 129; `If text$` at 925 inside `Case 100` of a `Select` in a
  `Repeat`). The innermost block decides, so none of them has a loop body as its scope.
- **Read** (`openspec/changes/archive/2026-12-31-seterr-scope/affected-tests.md`, "The
  CD"): the other 41 of the 45 handlers stand outside every block.
- So no source of the CD changes its behaviour with the pass as the scope; their
  executables change only if the code of a `SetErr` changes.

### 2.5 Tests and texts

- **Read.** `tests/blitz2/seterr-blocks.test.bas:493-506`, case `next_pass`, asserts
  today's rule (the handler of the first pass takes the error of the second); its result
  turns round. It is the spec scenario "The next pass".
- **Read.** `passes_1000` (`:508-520`) and `seterr-records.test.bas:177-190` (`again`)
  install the same `SetErr` in 1000 passes and expect the outer handler behind the loop:
  they keep their result, and now each pass adds and removes instead of replacing.
- **Measured** (a throw-away script that tracks the blocks of text sources; it does not
  see a `SetErr` written by a macro such as `!inner{}`): a `SetErr` directly in a loop
  body stands in 25 test sources, among them `seterr-goto` (5 places), `seterr-passon`
  (9), `seterr-records` (2), `seterr-setint`, `seterr-setint-calls`,
  `seterr-passon-reported`, `bug-orig/compiler/compiler-seterr-for-ended`,
  `compiler-seterr-gosub-loop.test/child.bas`, `compiler-cli/oom_seterr.bas`,
  `warn_handler.bas`, the sources of `tests/blitz2/errscope/` and `seterr-errors.test/`.
  All get other code; which of them change their result was not established.
- The site: `site/src/content/docs/docs/compared-with-original/compiled-programs.md`
  (around 246-268), `extensions.md` (around 458-501) and `language/program-flow.md`
  (around 522, 681) show a `SetErr` in a loop.

## 3. All exits

| Exit | Where (read) | What unwinds there (supposed unless marked) |
|---|---|---|
| end of `If`, `Else`, `Case`, `Default`, `End Select` | `scopeclear` at `tokens1.c:311`, `:1376`, `:1416`, `:1444`, `tokens2.c:1026` | as today, to (call, d) |
| `Next`, `Wend`, `Until`, `Forever` | 2.3 | the end of the pass, to (call, d of the loop) |
| `Goto` out of a block | `tokens2.c:207-213` | to (call, d of the outermost block left); a `For` without `Pop For` is not left (`errscope.c:346-351`) |
| `On..Goto`, an assembler jump | `doongo`, `tokens2.c:127-180`: no removal | nothing (a limit today; question 6) |
| `Pop For/If/While/Repeat/Select` | `popscope`, `stmts.c:317-324`, `:371`, `:406`, `:431` | to (call, d of the block), at the Pop |
| Return | `doreturn`, `tokens2.c:283-308`: `recret` or `jmp recdrop` | to the address A7; the registers kept (spec scenario "A result in the registers") |
| `Pop Gosub` | `popreturn`, `stmts.c:244-262` | the same |
| `End Statement`, `End Function`, `Statement Return`, `Function Return`, `AsmExit` | one place, `tokens2.c:524-526` | to the address A4, in front of `freelast` and `UNLK`; the result kept (5.2) |
| assembler `RTS` | not seen by the compiler | nothing (decided 22) |
| `End` | `doend`, `tokens2.c:1040-1048`: `jsr endjmp`; exitslib's `quit` loads the stack pointer of the start and jumps to `endop` (`libs/acidlibs/exitslib.c:55-59`) | everything, in the statement itself, in front of `jsr endjmp`: behind it the stack is gone |
| end of the source, unchecked | falls into `endop` (`compile.c:829-830`) | everything, in front of `endop`; only entries of the main program outside every block can be left there |
| end of the source, checked | `eopcode`: `moveq #3,d0 : trap #0` (`compile.c:810-822`) | the error path |
| error, a handler takes it | `choose`, `start` (`seterrlib.c:526-538`, `:559-583`) | `start`, down to the handler's record, in front of `move.l (a0),sp` (4.1) |
| error, no handler | errtraplib `insuper`/`chain` to the old trap handler (`errtraplib.c:236-240`): debuglib, rundebuglib's `printerr` (`rundebuglib.c:240-256`), or exec | everything, then the error again (4.4) |
| abort in the debugger | debuglib calls `endjmp` itself (`debuglib.c:621-639`) | nothing: it does not pass the `End` statement (decided 16 holds without code) |
| Ctrl-C | `ctrlcend` jumps to `endjmp` (`runerrlib.c:630-638`) | nothing unless runerrlib gets a hook (question 4) |
| a run again from the editor | `recinit` empties the records (`seterrlib.c:192-229`) | nothing to do |

`End` inside a deferred statement would work: the head moves before an entry runs, so
the unwinding of `End` goes on with the rest (supposed).

## 4. The error path

### 4.1 Unwinding before the stack pointer goes back

- **Read.** The port's errtraplib asks the hook in supervisor mode and returns with
  `rte` to the address the hook gives (`errtraplib.c:213-231`). The user stack pointer is
  not touched, so `start` begins in user mode with A7 at the place of the error and
  every register of the error except D1 (`:215`, the hook's result) and D0, the message.
- **Read.** `start` loads the stack pointer in its second instruction pair
  (`seterrlib.c:560-562`), then message, A4, list heads, `release`, string base.
- **Read.** `choose` already drops the records above the one it finds (`settop`,
  `:533`). With cleanups in the chain it must change nothing: it runs in supervisor mode
  and cannot run them.
- **Supposed.** The new order in `start`: keep the message; while the newest entry is
  not the handler's record, take it off and run it; then as today from `move.l (a0),sp`
  on. `release` stays behind the cleanups, since they read local strings and arrays of
  the calls that are left (the design, question 4).

### 4.2 A4, A5 and library calls while a deferred statement runs

- **Read.** A statement uses A5 for the global variables and the library bases and A4
  for locals, with checking also for the lists (`-4(a4)`, `-8(a4)`). `start` sets A4 to
  the root frame and does not load A5 (`seterrlib.c:559-583`); the handlers of today rely
  on A5 as the error left it.
- **Read.** The port's libraries are compiled with `-ffixed-a3 -ffixed-a4 -ffixed-a5`
  (`cmake/BlitzLibrary.cmake:147`), so an error raised in their C code has A4 and A5 of
  the call. The compiler saves A4 around a command with a parameter in A4
  (`call-frames.md`, "Libraries").
- **Read.** debuglib and rundebuglib set A5 back themselves before they go on
  (`rundebuglib.c:244`, `debuglib.c:621`), which says that an error can come with
  another A5.
- **Supposed.** The entry keeps A4 of its `Defer` (1.2), and the runtime loads it before
  the routine. For A5 the init can keep the value once (`recinit` runs with the
  program's A5) and the unwinding load it: 4 bytes of data, one move. Whether a library
  of the CD raises an error with A5 changed was not established.
- **Supposed.** Library calls in the deferred statement are in the same position as those
  of a handler today: the library that raised the error was left in the middle. New is
  only the depth: the statement runs below the error, so it needs stack there, where a
  handler runs at P.
- **Read.** A `Gosub` in the deferred statement works with the lists as they are at the
  error: it pushes on the head of its frame and its Return checks the entry on top
  (`call-frames.md`, "The list of active Gosubs"). Its `recdrop` removes entries with
  `P <= A7`, and all entries still in the chain lie above.

### 4.3 The string work area

- **Read.** A statement loads A3 from the base slot when it first needs the work area
  (`makesbase`, `eval.c:4765-4780`); the slot is the library variable of strings1lib. A
  Function called in a string expression moves the slot to the end of the string built
  so far and puts it back after the call (`procenter`/`procresult`, `eval.c:5245-5296`).
  After an error the slot stays moved (`string-base.md` of the archived change).
- **Supposed.** A deferred statement that runs with the moved slot builds its strings
  behind the abandoned part: every value the slot can have points into the buffer
  (`pusha32` is `move.l a3,x(a5)`, `main.c:244`). So the cleanups can run before `start`
  puts the slot back (`seterrlib.c:577-582`), and nothing has to be saved for them. The
  buffer left is shorter by what was abandoned.
- **Read.** The string of a `Select` is no part of the work area: it is a block of the
  global list, its address on the stack (`selfree`, `stmts.c:376-381`).
- **Read, a case that needs code:** a string Function returns with its result in the work
  area in front of A3 and the length on the stack (`getstlen`, `tokens2.c:546-549`;
  `procresult` takes back one byte, `eval.c:5287-5289`). A cleanup at the end of the
  procedure that builds a string would start at the slot and overwrite the result. The
  call there needs the three instructions of a call in a string expression around it:
  the slot pushed, A3 as the slot, the slot popped (`pusha3`, `pusha32`, `pulla3`,
  `main.c:243-245`), and A3 kept.

### 4.4 An error without a handler

- **Read.** `choose` returns 0 when only the sentinel is left (`seterrlib.c:530-532`), and
  errtraplib then passes the trap on with the frame of the error (`errtraplib.c:236-240`).
- **Supposed.** With cleanups in the chain `choose` returns an entry of the runtime that
  unwinds everything in user mode and then gives the error to the old handler. Two ways:
  - raise it inside the runtime: the debugger and the requester then show a place in
    seterrlib;
  - *recommended:* `choose` keeps the return address of the trap, which lies on the
    supervisor stack at a fixed distance when it is called (the status word and the
    address follow the hook's return address; the same on the 68000 and the 68010 and
    later), the entry keeps the registers of the error, and after the cleanups it loads
    them and jumps to that address less 2, the `TRAP #0` itself. The chain is empty
    then, `choose` returns 0, and the old handler gets the error with its place and
    stack. D1 is the one register that is not the error's (`errtraplib.c:214-215`); the
    old handlers read only D0 (`errtraplib.c:201-205`). An error in a cleanup replaces
    the kept state, so the last error is the one reported (decided 15).
- A program with a `Defer` and no `SetErr` needs seterrlib and through it errtraplib:
  `recinit` calls errtraplib's token (`seterrlib.c:228`), so the link is there already.
  errtraplib makes itself the task's trap handler in its init (`errtraplib.c:124-133`).
- **Read.** Without runtime error checking nothing stands behind errtraplib but exec:
  "Software Failure" (`call-frames.md`, "When no handler takes an error"). The cleanups
  run before it; the program does not end.

### 4.5 `err1` of memlib

- **Read.** `err1` asks the routine that seterrlib has set (`memlive`) and frees every
  block of every list when the answer is 0 (`memlib.c:172-200`); `live` answers by
  looking for a handler above the caller's stack pointer (`seterrlib.c:541-557`).
- **Supposed.** `live` answers "keep" also when the chain holds a cleanup. That is a
  change in seterrlib only. What `err1` would have freed is then freed by memlib's finit
  at the end of the program (`codefinit_c`, `memlib.c:141-146`), which every end reaches
  except "Software Failure". To free it right after the cleanups, the runtime would
  need a new entry of `membase` for the freeing part of `err1`; 16 to 28 are taken or
  planned (archived design D6), and memlib would change in every program.
- **Read.** With the CD's memlib nobody sets `memlive`; `err1` frees everything, the
  string work area included (`memlib.c:148-156`). A deferred statement that runs after
  "Out of Memory!" there works on freed memory, as a handler does today.

### 4.6 The local lists while cleanups run

- **Read.** A global string is assigned through `globalloc` (`astring`,
  `tokens2.c:2022`, `tokens1.c:483`; `libs/acidlibs/strings2lib.c:32-33`), a local one
  through `localloc` into the newest list. `Dim` always uses `localloc`
  (`libs/acidlibs/arrayslib.c:92`, `:194`).
- **Supposed.** While the cleanups of an outer call run on the error path or at `End`,
  memlib's newest list is still that of the innermost procedure left. A `Dim` in a
  deferred statement of the main program would put a global array into that list, and
  `release` frees it right after. Until `call-memory-cleanup` makes the list an entry of
  the chain, `Dim` should be refused in a `Defer`, or the limit named.

### 4.7 An error in a `Defer`

- **Supposed, from the code of `find`:** during the unwinding A7 is below that of the
  first error, so `choose` finds the same handler again (`seterrlib.c:279-286`), and
  `start` goes on with the rest of the chain and the new message. The entry that failed
  was taken off before it ran. This is decided 15 without nested code.
- At the normal end of a block the handler of the block has gone first (1.4), so the
  error goes to the handler outside, and the other cleanups of the block lie above that
  one and run: decided 18.

## 5. The routine of a `Defer`

### 5.1 How the compiler can write it (supposed, after the model of `doseterr`)

- `doseterr` writes the arguments, `jsr recset`, a `jmp` whose target `End SetErr`
  patches, and the handler behind it (`stmts.c:722-742`, `:670-676`). A `Defer` is the
  same with an `rts` at the end of the body.
- One statement: `dothen` shows the way, it puts the source back and lets the statement
  loop compile the next statement of the line (`tokens2.c:122-127`, `doline`
  `compile.c:980-999`). The loop then needs one place behind `dostatement` that closes
  an open `Defer` (`rts`, patch the `jmp`).
- With the debugger each statement gets its trap (`debugstuff`, `compile.c:1254`), so
  the deferred statement has a line of its own when it runs.
- Refused where `SetErr` is, for the same reasons: in a line of direct mode
  (`stmts.c:704-705`: the record would outlive the line) and between `SetInt` and
  `End SetInt` (`:710-711`, decided 19).
- The first pass can compile the body as it stands; its code is never the final one,
  since a program with a `Defer` is compiled again.

### 5.2 Frame, registers, string work area

- A4 from the entry, A5 as kept by the init (4.2); A3 is loaded by the statement (4.3).
- **Read.** `recclr`, `recdrop`, `recret` and `recpop` keep every register (`seterrlib.c:
  46-48`), because D0 can hold the value of a `Select` at its first `Case`, and a Return
  must keep what assembler has put into registers (spec, "A result in the registers").
  A deferred statement changes any register. So the runtime saves D0-D7/A0-A6 once
  around the cleanups of one unwinding, only when there is one to run (about 260 cycles
  by the tables of the 68000, supposed).
- The end of a procedure: D0 is the result and is kept by the same save; the string
  result needs the three instructions of 4.3.

### 5.3 Statements that cannot stand there (read, beyond decided 19)

| Statement | Why |
|---|---|
| `If`, `While`, `For`, `Repeat`, `Select` and their ends, `Else`, `Case`, `Default` | they open or end a block; a one-line `If` is closed only at the end of the line (`compile.c:1000-1014`). One check covers all: the open blocks and `errscope.blocks` are the same before and behind the body |
| a label | a `Goto` or `Gosub` could enter the routine |
| `Statement Return`, `Function Return`, `AsmExit` | `eos_` jumps to the end of the procedure (`tokens2.c:229-244`) out of the routine |
| `Defer` | an entry added while its scope is being unwound |
| `ClrErr`, `ErrFail`, `End SetErr` | they find their place by A7 of the statement (`seterrlib.c:377-380`), which is another one inside the routine; `ClrErr` would do nothing |
| `On..Goto` | as `Goto` |
| `Statement`, `Function`, `NEWTYPE`, `Macro`, `SetInt` | definitions and blocks |
| `Dc`, `Ds`, `Dcb`, `Even`, `IncBin`, `Data` | data in the code of the routine |
| `INCLUDE`, `XINCLUDE`, `CNIF`/`CSIF`/`CELSE`/`CEND`, `DEFTYPE`, `SHARED`, `USEPATH`, `Runerrson`/`Runerrsoff`, `WBStartup`, `NoCli`, `CloseEd` | they act when compiled, not when the statement runs |
| `BLITZ`, `AMIGA`, `QAMIGA` | the compiler follows the mode through the text (`blitzmode`, `compile.c:836-837`); a switch that runs later would not be followed |
| `Dim` | 4.6, until the lists are entries |

A list of what is allowed is shorter and safer than this one: an assignment, a call of
a procedure, a library command, `Gosub`, `On..Gosub`, `Free`, `Use`, `Exchange`,
`MouseWait`, `VWait`, `Read`, `Restore`, `ClrInt`, `End`, and assembler at the
programmer's risk. Proposed.

Further facts (supposed):

- **Blitz and Amiga mode.** The deferred statement is compiled for the mode at the
  `Defer`. It runs in the mode the program is in then: after `BLITZ` inside the block, or
  at an error raised in Blitz mode, an Amiga mode command runs in Blitz mode. Handlers
  have the same limit today. For the normal exits the compiler could refuse a block that
  ends in another mode than a `Defer` in it was compiled in.
- **A macro** that expands to several statements defers only the first.
- A subroutine called from the deferred statement that leaves with `Pop Gosub : Goto`
  is not detected, as the Gosub out of a SetInt routine.
- The currently used objects (`Use`) are, like the variables, those of the moment the
  statement runs (decided 10 names only the variables).

## 6. `Defer` as a new token

- **Read.** A word becomes a token when it stands at the start of a word, matches without
  regard to case, and is not followed by a letter or `_`; a word behind `_`, `.` or `\`
  is not tried, nor is anything in a string or behind `;` (`programs/ted/src/core/
  tokit.c:74-176`, `alpha` `:225-232`). So `defer`, `DEFER`, `Defer1` (a digit may
  follow) and `#defer` would become the token; `.defer`, `\defer`, `defer_x`, `deferred`
  and `#DEFERREFRESH` would not. A source saved tokenised keeps its names as text and is
  not tokenised again when loaded, so an old tokenised source with such a name still
  compiles; only text sources and lines typed anew are touched.
- **Measured.** `grep -a -i defer` over all 4311 files of
  `archive/cd/ultimate-blitz-basic-2.1`, tokenised sources included (names are text in
  them): six files. `AMIGALIBS.RES` (three copies) and
  `EXTRAS/LIBSDEV/AMIGAINCLUDES/INTUITION/INTUITION.BB2` have the constant
  `DEFERREFRESH`, which is no token by the rule above; `INTUITION.BB2` and
  `DEVICES/NARRATOR.BB2` have the word in comments; `BUI8/BLITZBENCH/C/ASSIGN` is the
  AmigaDOS command. No variable, label, procedure, constant or library command is named
  `Defer`.
- **Measured.** The four LHA archives of the CD (`INTERNET/GMODPLAY`, `MANUAL_SOURCE`,
  `SHAPECREATORECS`, `TRITONBLITZ`), unpacked: no hit. `BUI6/FRONTENDV1.0/
  BLITZSOURCE.LZX` was not unpacked.
- **Measured.** The sources of the AmiBlitz3 checkout (`*.bb2`, `*.ab3`, `*.bb`, `*.ab2`):
  the word in two comments only. `tests/` and `site/src` of bb2-c: none.
  `tests/data/ted-tokens.txt` (1821 tokens of the port's libraries): none.
- **Read.** The compiler's own tokens end at tnum+32, `Runerrsoff` (`toklist.h`, last
  entry; `tokcode.h:32`, `:58`), and must stay below `$100` (`tokcode.h:59`). AmiBlitz3
  has eight more behind it, `USELASTPATH` to `OPTIMIZE` (`AmiBlitz3/Docs/Compiler-Spec/
  verification/results/round2/tokens.txt:210-218`, numbers 1/84 to 1/91), that is tnum+33
  to tnum+40. `Defer` would be the first token the port adds to the compiler's own; at
  tnum+33 a tokenised source would show `USELASTPATH` in AmiBlitz3 and the reverse.
  tnum+41 (220) is the first number free in both.
- **Read.** To add: an entry in `toklist.h` (with the help text), `NATOKENS` and the
  table `atokens` (`compile.h:65`, `compile.c:79-122`), the assertions of `tokcode.h`.
  The original TED and compiler show an unknown token as `?????`.

## 7. The libraries of the CD

- **Read.** The compiler embeds seterrlib and gosublib with compilerlib
  (`seterrlib.c:1-6`), so the chain, the block ends, Return, Pop, the end of a procedure
  and `End` work with every library set.
- **errtraplib without `sethook`.** **Read:** seterrlib registers `start` with the
  library's `seterr` (`seterrlib.c:345-350`); at an error the library loads the stack
  pointer it kept at that `seterr` and jumps (`ercont`, `errtraplib.c:232-235`, the same
  in the original). `start` therefore begins with A7 at the place of the last
  registration, not of the error, and the newest record takes the error whatever its
  call (`MODE`, `seterrlib.c:148`, `:548-551`). **Supposed:** the frames of the calls the
  error left lie below that A7; exec saves the context of a task on its user stack at a
  task switch, so they can be overwritten before a cleanup reads them. A registration
  with a lower stack pointer does not help: it would have to lie below every frame, and
  then the cleanups have no stack. So there the `Defer`s an error passes cannot run
  safely; they can only be taken off (question 5). An error without a handler does not
  reach seterrlib at all there (`errtraplib.c:224-227`, `nohook`).
- **memlib without `release` and `setlive`** (the CD's, AmiBlitz3's): the local lists of
  abandoned procedures stay, as today (spec, "Handlers work with the original
  libraries"); "Out of Memory!" frees everything before a cleanup runs (4.5).
- **The CD's rundebuglib with the port's errtraplib:** no handler runs in a checked
  program (archived design D5); no cleanup would either on the error path.
- The flags are there: `LIBF_RECOVER` in the headers of the port's errtraplib and memlib
  (`errtraplib.c:39`, `memlib.c:61-62`), read in `seterrargs` (`libcall.c:965-989`).

## 8. Where the design does not fit the code

Beyond the contradictions of the summary:

- **"One test and one removal at a Return, a Goto, a Pop and the end of a block"** (the
  design, "One chain or two stacks") holds for one chain only with the handler kept on
  top of its block (1.4); otherwise each such exit also searches the block.
- **"The head of the chain is one long … beside `topsp`".** seterrlib has three cached
  values for the newest record, P, the address and d, which the inline test in front of a
  removal and the first comparison of `recdrop` read (`seterrlib.c:142-144`,
  `stmts.c:286-298`). A chain with entries outside the records needs the same three, and
  for interrupts the order of their writes matters (1.6).
- **"Each call of a recursive procedure has its own" fixed place** is right for
  procedures; the same sentence does not hold inside one procedure call that recurses by
  `Gosub` (1.3). The design says so, but the search for "reached again" there is not in
  it.
- **"`seterrlib` starts a handler at one place, which already frees the local lists"**:
  it does so with the stack pointer already set back (4.1), and it frees *all* local
  lists because handlers stand in the main program. With cleanups in procedures nothing
  changes for that, since a `Defer` is no handler; it changes with `SetErr` in
  procedures, which is not part of this change.
- **The estimate "449 cycles today" for a pass** is the measured value of a `SetErr` that
  replaces one (archived design, "Measured costs"); "about 740" adds the measured 319
  and 421 of an add and a removal with one handler. Both are without a cleanup in the
  loop and without the new code.
- **The structure (D-060).** Named in one sentence: a stack of entries ordered by
  (call, depth), with the handler as the newest entry of its block; "add" and "unwind to
  a place" are the two operations, and the place is one of (call, depth), an address, the
  handler's record, the sentinel. The special cases that are left are three: the handler
  that stays when it takes an error, the string result of a Function, and the system
  stack.

## 9. A plan for the measurements

Method as in the archived design, "Measured costs": the cycle-exact A500 of
`tests/perf` (68000, Kickstart 1.3), Blitz mode with interrupts off, 2000 passes for each
value, CIA-B timer A at a varied phase, less the same pass without the statement; with
checking the debugger's trap taken off (363 cycles, 433 with errtraplib). The programs
of that measurement are not in the repository and have to be written again. Bytes from
the executables, stack from A7 in front of the statement.

Two prototypes of the runtime are enough, both hand-written 68000 code linked as a
library, with the calls written in inline assembler as the compiler would emit them:
**R**, records in seterrlib's stack with a kind and the handler kept on top; **F**, the
same with the fixed place as the fast path. The compiler is not changed for it.

| Nr | What | Variants |
|---|---|---|
| 1 | a `Defer` and the end of its block (`If`), the deferred statement empty and `CloseFile 0`-like (one library call) | R; F at the fixed place; F with a further entry; each unchecked and checked |
| 2 | the same `Defer` reached again (decided 14) | R with 1 and with 3 entries in the block; F |
| 3 | a `For` with a `Defer` in its body, per pass | R; F; against the loop without it |
| 4 | a loop with a `SetErr` in its body, per pass | today's code (replace: 449 expected); one chain; with a `Defer` behind the `SetErr` (the link below the handler) |
| 5 | a Return in a program with a `Defer` a subroutine can reach | no entry (the 38 cycles of the test); one cleanup; each further one; with the save of the registers |
| 6 | the end of a procedure with a `Defer` | no entry registered; one; a string Function |
| 7 | an error that passes 0, 1 and 5 `Defer`s to a handler | R; F; against today's 1180 |
| 8 | an error without a handler, 1 `Defer`, raised again at its place | cycles are of little weight; that the debugger and the requester show the place |
| 9 | block end with the test in front of the call, nothing to remove | must stay 60 |
| 10 | size | seterrlib as a file and in a program; a program with one `Defer` and no `SetErr`; the frame bytes of F for each `Defer` |

To check beside the numbers:

- a program without `Defer` and `SetErr`: byte-identical to the previous commit, both
  modes (`corpus`, `prev`);
- memlib, errtraplib, gosublib and runerrlib unchanged as files;
- the rule of 1.4 on a model first, as the archived design did for its rules: random
  programs of blocks, loops, Gosubs, handlers and `Defer`s with an error at every point,
  compared with a reference that follows the decisions 13, 14, 15 and 18 literally;
- one run each on Kickstart 1.3 and 3.1 of a cleanup with a library call at an error
  raised inside a library, inside a Function called in a string expression, and three
  procedures deep, to confirm 4.1 to 4.3.

What decides between R and F: rows 1 and 3. If a pass with a `Defer` costs with R about
what a pass with a `SetErr` costs after this change (row 4), the two statements have one
price and F is not needed; if F is several times cheaper there, it is the fast path for
procedures and the main program, with R underneath.
