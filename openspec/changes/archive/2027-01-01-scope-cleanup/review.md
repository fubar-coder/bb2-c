# scope-cleanup: review before the implementation

A record of 2026-12-31, kept as it was written. The task numbers, line numbers and "Decided N" in it
are those of that day; where it differs from [design.md](design.md), the design holds.

Date: 2026-12-31. bb2-c `main` at 865976e06. Read only; nothing was built or run. Every
statement about the code is **read** at the place named; what is concluded and not run is
marked **supposed**. Paths are relative to the bb2-c checkout. `design`, `proposal`, `tasks`
are the files of `openspec/changes/archive/2027-01-01-scope-cleanup/`; `spec SC` is
`specs/compiler/scope-cleanup/spec.md`, `spec EH` the delta
`specs/compiler/error-handlers/spec.md`, `EH` the current
`openspec/specs/compiler/error-handlers/spec.md`. "Decided N" is point N of the design.

Severity: **B** blocks the start, **F** fix before the task named, **M** minor.
Kind: **text** can simply be corrected, **user** needs an answer of the user.

## Summary

| Nr | Sev. | Kind | Finding |
|---|---|---|---|
| B1 | B | user | A `Defer` that fails at a `Return` or `Pop Gosub` is taken by a handler of the call that is ending; with checking its frame is gone by then |
| B2 | B | user | A `Defer` that fails at `End`, the end of the source or Ctrl-C is taken by a registered handler, and the program does not end |
| B3 | B | text | `ErrFail` outside a handler and `End SetErr` with open `Defer`s are not defined; `recfail` as built would drop them |
| F1 | F 3.2 | user | `Free` stands in spec SC as a SHALL and in a scenario; it is a proposal without an answer |
| F2 | F 4.5 | user | Decided 24 (no memory: the statement does not run at once) is a reading |
| F3 | F 1.5, 5.4 | user | Decided 26 and "under the debugger nothing is unwound" are a reading of a counter-question |
| F4 | F 3.2 | text | A library function is a syntax error at the place of a statement today; the `Defer` needs a new path, not named |
| F5 | F 3.2 | text | A Function of the program gets the existing error, not `Not allowed in Defer` |
| F6 | F 2.3 | text | A loop with a `SetErr` or `Defer` only in an inner block: where its removal goes is not said; "pays nothing" does not hold either way |
| F7 | F 1.6, 7.1 | text | "Byte-identical without `Defer`" is a SHALL without the Ctrl-C exception that proposal and design name |
| F8 | F 5.4 | text | The debugger scenarios need `tests/debugger/` (teddrive), not the scripted module the task names |
| F9 | F 3.x, 4.5 | text | Order: 4.5 is verified with a handler (group 5); group 3 leaves a `Defer` that compiles and never runs |
| F10 | F 2.2 | text | No issue for `extension = N`, none for the changed rule of `SetErr` |
| F11 | F 2.2 | text | spec EH: the modified requirement still lets a loop's handler end "with the block"; "An empty SetErr" is not adapted |
| F12 | F 4.1, 5.1 | text | Behaviour the design has and the spec lacks: `ClrErr` and a second `SetErr` keep the `Defer`s, a `Defer` in a handler, the value of a `Select`, and others |
| F13 | F 1.3 | text | Costs (D-056): no values of today and the original; four costs not named |
| M1-M10 | M | text/user | see below |

## B: blocks the start

Task 1.2 writes a reference model "that follows the decisions literally". B1 to B3 are
cases the decisions do not cover, so the reference cannot be written before they are
settled.

### B1 A Defer that fails while its call ends

Place: design, "The structure" ("An unwinding that leaves several blocks, as a `Goto` or
`Return` does, ends them one after the other from the inside out: an error in a `Defer` of
the inner block goes to the handler of the outer one, which is still registered then");
tasks 4.3, 5.2. This sentence is the coordinator's: the user decided only the end of *one*
block (decided 18).

```
Gosub sub : End
sub:
  SetErr : NPrint "H" : Return : End SetErr     ; handler of the call, depth 0
  If ReadFile(0,"x")
    Defer Fail{}                                ; a Statement that raises an error
    Return                                      ; runs Fail, H is still registered
  EndIf
  Return
```

By the sentence, H takes the error of `Fail`: the handler of a call runs after the `Return`
of that call has begun. With runtime error checking the frame is gone by then (read):
`recret` takes the entry out of the list of Gosubs and moves the two return addresses
(`libs/seterrlib/seterrlib.c:490-499`) before it reaches `recdrop` (`:500`), where the
`Defer`s would run; `recpop` likewise (`:477-486`). `start` then loads P of H and the list
head kept in its record (`:562`, `:568`), which points at a slot that now holds a return
address. The `Return` in H corrupts the list or reports "Return without Gosub"
(supposed). Without checking the stack still fits at a `Return`; at a `Pop Gosub` the
handler would "return" behind the `Pop Gosub`.

Two ways out:

- (a) *the end of a call removes its handlers first* (recommended): at `Return` and
  `Pop Gosub` no handler of the ending call takes an error of its `Defer`s; it goes to the
  handler of the caller, and the other `Defer`s of the call still run (decided 15). This is
  decided 18 one level up, and it fits EH "A handler ends with its subroutine call". A
  `Goto` or `Pop` out of several blocks keeps the inside-out rule, the call goes on there.
  Supposed implementation: the runtime keeps a floor while it unwinds a call, and `choose`
  takes only a handler with P above it; no record is taken out of the middle.
- (b) the sentence stays; then `recret` and `recpop` must run the `Defer`s between their
  check and the change of the list and the stack, and the spec needs the scenario "the
  handler of the call runs, its `Return` returns once".

Text for (a), design decided 18, added: "A `Return` or `Pop Gosub` ends the call: no handler
of that call takes an error of the `Defer`s it runs." Spec SC, "An error in a deferred
statement", a scenario: "WHEN handler A is installed, a subroutine installs handler B,
executes a Defer whose statement fails, and returns THEN A runs once, and the Return is
not executed again."

### B2 A Defer that fails while the program ends

Place: design, decided 16 and "The end of the source"; spec SC, "The end of the program
runs the open Defers"; tasks 5.3, 5.5.

```
SetErr : NPrint "H" : Goto main : End SetErr    ; depth 0, main program
main:
If ReadFile(0,"x")
  Defer Fail{}
  End                                           ; Fail raises, H takes it, Goto main
EndIf
```

"The newest first" runs `Fail` while H is registered. H takes the error and goes on: the
program that executed `End` runs again. The same after Ctrl-C (the break is lost) and at
the end of the source, where in addition "End of Program" is itself a `TRAP #0`
(`programs/blitz2/src/compile.c:810-818`) that a handler still registered takes
(supposed; whether it does so today was not run).

Recommendation, the same rule as B1 (a): the end of the program removes all handlers
first; an error in a `Defer` there is an error without a handler, the other `Defer`s still
run, then it is reported. Text for decided 16: "At these ends no handler takes an error of
a `Defer`: the program ends." Spec scenario: "WHEN a handler is installed, the program
executes a Defer whose statement fails, and then `End` THEN the handler does not run, the
other Defers run, and the program ends with that error reported."

### B3 ErrFail and End SetErr with open Defers

Place: design, "Where the entries lie" (names `SetErr` and `ClrErr` only); spec SC has no
scenario; EH "ErrFail passes the error to the outer handler" and "End SetErr passes the
error on" are not modified.

- `End SetErr` and `ErrFail` in a handler: the handler is the newest entry of its block, so
  it goes and the error is raised; the `Defer`s of the block then lie above the outer
  handler and run on the error path. Right by "An error runs the Defers it leaves", but
  written nowhere but in the analysis (1.4).
- `ErrFail` elsewhere: `recfail` removes the newest record with a message "and those above
  it" (`seterrlib.c:462-472`). Those above can be `Defer`s:

  ```
  SetErr : Gosub fix : End SetErr       ; handler H has taken an error
  ...
  fix: Defer Unlock{} : ErrFail : Return
  ```

  `Unlock` lies above H. Dropped it never runs; run by `recfail` it runs before the error
  is raised, which under the debugger is against decided 26. And `recfail` knows "has taken
  an error" by the slot of the message (`:468-470`), which a `Defer` record uses otherwise
  or not at all: the record needs a kind.

Proposal for the design: "`ErrFail` outside a handler takes only the record of the handler
out of the chain, here also from the middle, and raises the error; what lies above it runs
as for every error. This is the one place where a handler is not the top entry when it
goes." And a scenario in spec SC for each of the two forms: "WHEN handler A is installed,
handler B of a block with a Defer takes an error and reaches its End SetErr THEN the
statement runs, then A, with the message of that error."

## F: fix before the task named

### F1 `Free` is in the spec (task 3.2) - user

spec SC, "A Defer holds one call": "or `Free` with an object", and the scenario "Allowed
statements" with `Defer Free BitMap 0`. The design marks it as proposed (decided 19).
`Free` is a token of the compiler (`toklist.h:63`), so the compiler can tell it from the
library commands. Until the answer: take both places out of the spec or mark them.
Recommendation to the user: allow it, the site's example for a bitmap (task 6.2) needs it.

### F2 Decided 24 is a reading (task 4.5) - user

The answer said that "Out of Memory!" is an error like any other. That the statement
therefore does *not* run at once, and that "what it was to release is left to the
handler", is the coordinator's conclusion; the decisions file marks it so, the design does
not. The consequence to show:

```
For i=1 To 100 : Gosub open : Next
open: If ReadFile(i,"f"+Str$(i)) : Defer CloseFile i : ... : EndIf : Return
```

In the recursion variant, the file of the call whose `Defer` got no record stays open
unless the handler closes it by hand. Recommendation: keep the reading (it is the rule of
`SetErr`, and running the statement at once would run it in the wrong order), confirm it.

### F3 Decided 26 is a reading of a counter-question (tasks 1.5, 5.4) - user

The answer to the recommendation "the `Defer`s run before the debugger stops" was a
question. The design derives three things from it: (1) the debugger stops with nothing
unwound; (2) the `Defer`s then never run on an error path, only when their blocks end;
(3) ending the program at that stop is an abort and runs none (decided 16). (2) and (3) go
beyond the answer: the same program closes its files after the requester without the
debugger and leaves them open with it. To be confirmed as a whole. The order the answer
names (the handler of the same level, then the `Defer`s) agrees with decided 13.

### F4 A library function as the deferred statement (task 3.2) - text

Read: at the place of a statement a library token that is no statement is "Syntax Error"
(`compile.c:1532-1533`); only an OS call (`sub[1] & 4`, `:1528-1531`) and a command pass.
So "a function of a library, whose result is dropped" needs code the compiler does not
have: evaluate as an expression and drop the result, for a string function with the work
area set and put back. The design and task 3.2 do not name it. To add to the design:
that this form exists only behind `Defer`, how a string result is dropped, and a scenario
with a numeric and a string function. The compiler can tell all classes apart at this
place (`handlechar`, `compile.c:1259-1289`: library token, name with `{`, token of the
compiler, anything else an assignment or label).

### F5 A Function of the program (task 3.2) - text

Read: a Function called as a statement is refused today with `illprocerr`
(`compile.c:1466-1467`). The scenario "Refused statements" asks for `Not allowed in Defer`.
Either the existing message is named for this case, or task 3.2 says that the `Defer` tests
first.

### F6 A loop with entries only in an inner block (task 2.3) - text

Read: a block gets a removal at its end when it or a block inside it has a `SetErr`
(`held`, `errscope.c:168-181`; `scopeclear`, `stmts.c:307-313`; for `Next`
`tokens2.c:1780`), with the test in front of the call where it has none of its own
(`stmts.c:284-298`, 60 cycles, 32 bytes). Task 2.3 moves "the removal" to the end of the
pass. For

```
While a
  If b : SetErr : ... : End SetErr : ... : EndIf
Wend
```

that is 60 cycles in every pass instead of once, against the design ("A loop without a
`SetErr` or `Defer` directly in its body pays nothing"), which holds for neither place:
such a loop pays 60 cycles at its exit today. Proposal: only a loop with a `SetErr` or
`Defer` directly in its body gets the removal at the end of the pass; a loop that only
holds one keeps today's removal at its exit, with its code unchanged. Then the design
sentence reads "pays what it pays today", and task 2.3 verifies "byte-identical apart from
seterrlib" for exactly these loops.

### F7 Byte-identical, and Ctrl-C (tasks 1.6, 7.1) - text

proposal ("except for what Ctrl-C needs in runerrlib") and design, "Costs", name an
exception. spec EH, "Programs without a handler are unchanged", has none: "the executables
are byte-identical". If task 1.6 finds no other way, the requirement is broken by design.
Read for 1.6: `ctrlcend` jumps to exitslib's `endjmp` (`libs/acidlibs/runerrlib.c:625-638`),
and `quit` loads the stack pointer of the start before it reaches the program's end code
(`libs/acidlibs/exitslib.c:55-59`). A hook in the end code alone would run the `Defer`s
with their frames below the stack pointer, where a task switch can overwrite them
(supposed); so the way without a change of runerrlib or exitslib is narrow. Proposal: task
1.6 ends with one of two results written into the spec, either the scenario as it is or
"except runerrlib, in programs with runtime error checking", and the user is asked before
the second (it changes nearly every checked executable).

### F8 The debugger scenarios (task 5.4) - text

Task 5.4 verifies "with the script of the debugger module". Read: the scripted module only
types direct-mode lines and lets the program go on (`tests/README.md:519-545`); it has no
step and no skip. STP, SKP, OVR and the text shown are tested in `tests/debugger/` with
teddrive scripts (`tests/README.md:2582-2650`, for instance `debugger_loops`). The two
scenarios of "The debugger goes through Defers in order" and task 1.5 need that form, on
the A1200 with the port's TED; the head of tasks.md says that all tests follow the BASIC
test model.

### F9 The order of the tasks - text

- 4.5 verifies with the scenario of "No memory for a Defer", in which a handler takes the
  error and the registered `Defer`s run: that is the unwinding of 5.2. Move 4.5 behind 5.2,
  or verify in 4.5 only that nothing is registered and nothing stays allocated.
- After group 3 a `Defer` compiles, registers nothing and never runs; 3.1 already adds the
  site's entry. The group is not closed in itself. Proposal: 3.2 keeps `Defer` a compile
  error ("not available") in everything but its own tests until 4.2, or groups 3 and 4 are
  one unit that is not handed over in between; the site's entry moves to 6.2.
- 4.3 does not name procedures: a `Return` and `Pop Gosub` in a procedure use gosublib's
  routines today (`callremoves`, `stmts.c:233-236`), and a `Goto` in a procedure keeps no
  data (analysis 2.2). Add "a subroutine inside a Statement" to 4.3 and its scenario to
  spec SC.

### F10 Issues (task 2.2 and the head of tasks.md) - text

A test sets `extension = N`, and N is an issue; the key also needs a declared deviation
(`tests/README.md:453-461`). No task opens the issue of `Defer`, none the one for the
changed rule of `SetErr` in loops, and `docs/blitz2/deviations.md` (2.4, 6.1) needs both
numbers. Add a task 1.0.

### F11 The delta of error-handlers (task 2.2) - text

- "A handler ends with its block" is modified but still says that a `SetErr` in a For,
  While or Repeat applies "until the innermost such block ends"; the added requirement
  says "until the end of the pass". Proposal for the first sentence: "A SetErr written
  inside an If or Select SHALL apply until the innermost such block ends; inside a For,
  While or Repeat see 'A handler in a loop ends with the pass'."
- "An empty SetErr is no handler": "A program whose SetErr blocks are all empty SHALL get
  no additional code in Gosub, Return and Pop Gosub" needs "and that has no Defer".
- "Programs without a handler are unchanged" says "as before this change"; in the merged
  spec "this change" is no longer seterr-scope. Name the comparison ("as a program compiled
  before the handlers had scopes" or simply "as the previous commit").
- The proposal lists as modified in `compiler/error-handlers` "cleanups run before a
  handler starts; an error in a `Defer`"; the delta has neither, both are in spec SC.
  Correct the proposal.
- The scenario "Pop For before the SetErr" of "Leaving a block ends its handler" stays
  true but no longer tests the Pop: in the second pass the handler of the first is gone
  anyway. Reword it to one pass with a `Goto` back.

### F12 Behaviour without a requirement or scenario (tasks 4.1, 5.1) - text

Each of these is in the design or follows from it and has no line in spec SC, so no test:

1. `ClrErr`, a second `SetErr` and an empty `SetErr` leave the `Defer`s of their block
   (design, "Where the entries lie"). Today the three and the end of a block compile to
   the same call `recclear(d)` (`stmts.c:632`, `:720`, `:307-313`); they become two
   operations of the runtime. Scenario: "WHEN a block executes a Defer, a SetErr and
   ClrErr and ends THEN the statement runs once, at the end of the block."
2. A `Defer` in the body of a handler: by D1 of seterr-scope the body belongs to the block
   of its `SetErr`, the newest entry is the handler itself, so the `Defer` is linked below
   it and runs at the end of that block. Consistent; say it and test it.
3. What a `Defer` does with entries of deeper blocks that an `On..Goto` left: the design
   says it for `SetErr` and `ClrErr` only. Proposal: the same ("removes and runs what lies
   deeper"), or the order by depth that the test in front of `recclr` relies on breaks.
4. "A For left without Pop For: its Defers wait": until when. By the key they run at the
   next `SetErr`, `ClrErr`, `Defer` or block end of the same call at a lower depth, not
   only at the `Return` (the abandoned loop's entries have P = A7 and a greater depth).
   Say so in the requirement.
5. "Running Defers keeps results" names the value of a `Select` and has no scenario for it
   (`Select x : Defer P{} : Case 1`, the value is in D0 at the first `Case`), none for a
   numeric Function result and none for `Pop Gosub`.
6. `Next i,j` (two ends of a pass in one statement; read: `donext` calls `donext2` for
   each, `tokens2.c:1730-1755`, so it follows), a loop without a pass, and an error raised
   by the `Next` itself (overflow of the counter with checking): it is outside the pass by
   decided 11 and 23.
7. An error in a `Defer` that runs at the end of a pass or at a `Pop`.
8. `End` and Ctrl-C while a deferred statement runs.

### F13 Costs (D-056; task 1.3) - text

The rule of `openspec/config.yaml` asks for the cost today and in the original. The design
has estimates only; the values exist in the archived design, "Measured costs": `SetErr`
319 cycles (original 108, checked 192), replacing one 449, the end of a block with one
handler 417 to 451, a `Return` 54 (original 16). Not named at all:

- the registers saved around the `Defer`s of one unwinding (about 260 cycles, analysis
  5.2), which every block end that runs one pays;
- the search for "reached again" in each `Defer`;
- the size of a program with a `Defer` and no `SetErr`: seterrlib (1472 bytes in the
  program) and errtraplib, which then is the task's trap handler;
- the second compile of every program with a `Defer`;
- which `Return`s of a procedure get the 38 cycles (a bit for each procedure or one flag,
  analysis 2.2).

## M: minor

- **M1 (text).** Decided 9, "A library command has none, so its `localloc` belongs to the
  calling procedure": the answer agreed for original or old libraries and asked for a way
  to tell them from the port's. The design states it for every library. It matters for
  `call-memory-cleanup`; mark it there.
- **M2 (user, small).** `On..Goto` out of a block: the answer left the behaviour as it is;
  the question had shown a new warning with it. The change has no warning. Ask whether it
  was meant; recommendation: no warning in this change, the limit in the documentation.
- **M3 (text).** spec SC, "Where a Defer is refused": "SHALL register nothing, SHALL not run
  its statement" for a `Defer` reached from a SetInt routine. While the program is in
  `SuperState()` the routine is not recognised (seterr-scope, "Limits"), and the `Defer`
  registers and runs. Keep only "SHALL leave the Defers of the interrupted program
  unchanged" as a SHALL; the rest is a documented limit (MAY).
- **M4 (text).** Decided 22, "runs no cleanups", against spec SC "MAY leave the Defers
  waiting or drop them". By the key a record left by an assembler `RTS` is dropped only if
  an operation of the runtime sees A7 above its P; if the stack has grown again first, it
  looks like an entry of the new call and runs at that call's end with that call's
  variables (supposed; the same limit as for a handler today). The spec is right, the
  design and the reason in "Where the entries lie" ("a record is dropped by P < A7") say
  too much. Task 6.1 should name "can run later, in another call".
- **M5 (text), leftovers.** design: "The head of the chain is one long ... beside `topsp`"
  (it is seterrlib's three cached values, `seterrlib.c:146-147`, and the order of their
  writes is the open point of analysis 1.6); the table of "The structure" still has "all
  locals of a call | generated for the procedure" while `local-variable-cleanup` prefers
  the table; open question 2 is answered by "At an error". `call-memory-cleanup`, open
  question 1, still expects the fixed place in the frame (task 7.3 covers it).
- **M6 (text or user).** `If x Then Defer CloseFile 0`: the block is the one-line `If`, so
  the statement runs at the end of the line, at once. A macro that expands to several
  statements defers the first only. Both follow from the rules; name them in 6.1, and
  consider a warning for the first.
- **M7 (text), limits missing in task 6.1.** An error in supervisor mode never reaches
  the runtime (`libs/acidlibs/errtraplib.c:207-212`: only a user mode `TRAP #0`), so no
  `Defer` runs. A CPU exception is a runtime error when runtime error checking is on, and
  the `Defer`s run; without it none runs. With the CD's memlib "Out of Memory!" frees everything
  before a `Defer` runs (analysis 4.5); the objects chosen with `Use` are those of the
  moment the statement runs. The refusal in a direct-mode line is in the spec and task 3.2
  but not in the design's list.
- **M8 (text).** Task 1.2: say where the model and its result are kept (the change, as the
  models of seterr-scope) and that it is no part of the build (rule 6 of CLAUDE.md).
- **M9 (text).** Task 3.1: the handlers of the compiler's tokens are indexed by the number
  (`compile.c:1511-1518`, `NATOKENS` in `compile.h:65`), and `toklist.h` chains its
  entries; number 220 leaves 212 to 219 free, which need entries that stay unknown tokens.
  Add "the numbers in between stay unknown in TED and the compiler" to the verification.
- **M10 (text).** Decided 13, last sentence, and the spec scenario "A For left without Pop
  For" agree; the scenario "The handler leaves the block" rightly uses a While. Keep it so
  when the texts are reworked: with a For it would need `Pop For`.

## The rule "the handler is the newest entry of its block", played through

Chain written newest first; H handlers, letters `Defer`s; d the depth.

| Case | Chain | Result | Decision |
|---|---|---|---|
| `Defer A : SetErr H : Defer B`, block ends | H, B, A | H goes, B, A run | 18, 14: right |
| the same, error in the block | H, B, A | H takes it, A and B wait | 13: right |
| `SetErr H1 : Defer A : SetErr H2` | H2, A | H1 replaced on top | 18: right |
| `Defer A : Defer B : Goto` back `: Defer A` | B, A | A found by its routine among the entries of the block | 14: right, costs a search |
| inner block: `Defer C : SetErr H3 : Defer D` inside the first case | H3, D, C, H, B, A | inner end: H3, D, C; error in D at that end goes to H | 15, 18: right |
| error in the inner block in front of its `SetErr` | C, H, B, A | H takes it, C runs first, A and B wait | 13: right |
| a `Defer` in the body of H | H, new, B, A | belongs to the block of H | consistent (F12.2) |
| H reaches `End SetErr`, outer handler O | B, A, O | error raised, B and A run, then O | right, not written (B3) |
| `ErrFail` in a subroutine of H with a `Defer` X | X, H, B, A | H must go from the middle | **not defined (B3)** |
| `Return` from an inner block, H of the call at depth 0 | C, H | C fails: H takes it while its call ends | **collision (B1)** |
| `End` with H of the main program | C, H | C fails: H takes it, the program goes on | **collision (B2)** |
| `SetErr H`, a For left by `Goto` without `Pop For`, then `Defer A` at the depth of H | A, H | A7 is lower than P of H, so H looks like a handler of an outer call: A lies above H and runs before H takes an error | against 13, but under the existing limit of such a `Goto` (seterr-scope, "Limits"); name it in 6.1 |

## Checked and found right

- Each of decided 1 to 8, 10 to 15, 17, 18, 20, 21, 23, 25, 27 and 28 says what the
  decisions file records, the later entries replacing the earlier ones; 17 and 18 were
  confirmed by the user in both readings. 16 adds "the end of the source" and Ctrl-C, the
  second answered explicitly.
- No quote of the user in the five files of the change.
- The pass as the scope fits the code: the scope of a `While` opens behind its condition,
  a `For` without a pass jumps to the comparison and passes no removal, `Until` and
  `Forever` have one place each (analysis 2.3; `tokens2.c:1758-1785` read again).
- EH "ClrErr acts on its own scope", "A handler outside blocks belongs to the running
  code", "SetInt routines do not touch handlers", "The handler starts with the message
  and a clean string area", "A SetErr inside a handler is refused" and the two
  requirements on blocks and handlers need no change; `ErrFail` in a later pass finds no
  record with a message and raises the last one, as its requirement says.
- An error in a `Defer` cannot loop: the entry leaves the chain before it runs, and the
  handler of the same block is gone or does not run that block's `Defer`s.
- A deferred `Statement` with a `Defer`, a `Gosub` or an `End` of its own works with the
  chain as designed: the head has moved, so its entries go on top of the rest (supposed).
- Only `TRAP #0` reaches the runtime, so "raise the error again at its place" as the
  address less 2 is sound for every runtime error (`errtraplib.c:207-231`).
- The compiler can tell a `Statement`, an OS call, a library command and `Free` from the
  rest where it compiles the statement (F4 for the one gap).
- AmiBlitz3 has tokens 1/84 to 1/91 behind `RunErrsOff` (its
  `Docs/Compiler-Spec/verification/results/round2/tokens.txt:211-218`), so the first free
  number is as the design says.
- A test with Ctrl-C and return code 20 exists (`tests/blitz2/frames-ctrlc.test.toml`), as
  do tests on Kickstart 1.3 and 3.1 and with a failing allocation.
- Every requirement has a task, with the gaps of F9, F10 and F12.

## Not checked

- Nothing was run: B1 and B2 are read from `seterrlib.c` and the design; whether a handler
  takes "End of Program" today is supposed.
- The estimates of cycles; whether records with a kind and the link below the handler fit
  the 32 bytes and the interrupt order of the three cached values (analysis 1.6).
- Whether TED's tokeniser and help need more than task 3.1 names.
- The site's pages that task 2.4 has to change, and which tests change their result
  (task 2.1 does that).
- `docs/development.md` was read only for the rules on tests and issues.

## Questions for the user

1. **The end of a call and of the program (B1, B2).** May a handler of the subroutine that
   is returning, or any handler at `End`, the end of the source or Ctrl-C, take an error of
   a `Defer` that runs there? Recommended: no; the handlers of what ends go first, as for
   a block, the error goes to the caller's handler or is reported, and the other `Defer`s
   still run.
2. **`Free` in a `Defer` (F1).** Recommended: allowed.
3. **No memory for a `Defer` (F2).** The statement does not run at once, and what it was to
   release is left to the handler. Recommended: confirm.
4. **The debugger (F3).** At an error without a handler it stops with nothing run; the
   `Defer`s then run only when their blocks end, and none runs when the program is ended at
   that stop. Recommended: confirm, with the difference to a run without the debugger
   named in the documentation.
5. **`On..Goto` (M2).** No warning in this change? Recommended: none.
6. **Ctrl-C (F7), only if task 1.6 finds no other way:** accept that runerrlib and with it
   the checked programs without a `Defer` change.
