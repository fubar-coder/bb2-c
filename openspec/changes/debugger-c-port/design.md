# Design

## Context

See proposal.md, "Why". The spec of this change is `editor/debugger`.

### The protocol as it is (main `c8e17eab2`)

**Loading and start.** TED (the compiler linked into it) loads
`blitz2:defaultdbug` with `LoadSeg` at the first compile that runs a
program with the debugger (`programs/blitz2/src/main.c:602` `loaddbug`,
called from `compile.c:879`; spec `compiler/library-loading`, "defaultdbug
is loaded at the first compile that needs it"; missing: the program runs
without a debugger, silently). The seglist goes into the program as the
argument of `dhandlerlib`'s init (`libcall.c:969`, `pokel(dseg)`; the
program links `dhandlerlib` and `debuglib` when run from the editor).
`dhandlerlib`'s init (`libs/acidlibs/dhandlerlib.c:196`) copies a code
template, starts it as the process "Blitz ][ Debug Proc" with a stack of
4096 bytes (`:133`, `CreateProc`), and that process puts `ltable` into its
`tc_UserData` and calls `BADDR(seglist)+4`, the first byte of the
module's first hunk, as a subroutine (`:144-153`). When it returns, the
process ends (`taskdone`). The init waits with `WaitTOF` until the module
has called `l2` (`:164`, it records the handler table), then installs the
Ctrl-LAlt-C check (vertical blank, `dostop`). The finit (`:268`) calls
entry 5 of the handler table (`+20`, the module's cleanup), then waits for
`taskdone`.

**The services** `ltable` = `l0`..`l8` (`dhandlerlib.c:156`), each a JSR
into `debuglib` `$D500+n` (`libs/acidlibs/debuglib.c`):

| n | debuglib | in | out |
|---|---|---|---|
| 0 | donewmode | - | nothing |
| 1 | dostop | - | stop at the next statement, text "***** Interupted *****" |
| 2 | dosethandler (`:827`, `:851`) | a0 = handler table, d0 = pointer to the procedure flag word | d0 = old table, a0 = the trap registers (`trapregs`: d0-d7, a0-a7, then `trappc`.l, `trapcc`.w), a1 = the state block (`oldmode`.w, `flags`.l, ...), a2 = the editor's token list |
| 3 | dodetoke (`:882`) | a0 = tokenised line, a1 = destination | a0/a1 behind the 0; no length limit |
| 4 | doevaluate | a0 = expression | flag bit 4: at the next statement "Print "+expression in direct mode, output to the eval handler |
| 5 | doexecute | a0 = text | flag bit 3: the text in direct mode, output or error to the eval handler |
| 6 | doquit | - | flag bit 7: end the program |
| 7 | dofindoff (`:929`) | a0 = tokenised line, d0 = offset | d0 = column in the detokenised text |
| 8 | doskip | - | flag bit 2: skip the current statement (if its record has a distance) |

**The handler table** (dosethandler a0): state, super error, user error,
wait, eval, cleanup; entries 6 and 7 (docall, procedure) only when the
flag pointer and both entries are plausible (`#1266`, `:827`), else
defaults.

**When the handlers run.**
* The compiler writes before every statement of a program with runtime
  error checking `TRAP #1` and an 8-byte record: the long `b2thisitem`
  (the editor's line item: `next`.l, `prev`.l, `numchars`.b, the
  tokenised text from offset 9; `programs/blitz2/src/structs.h:486`),
  the word offset of the statement in the item, the word distance to the
  next record (`compile.c:1175` `debugstuff`; not in macros, not in
  direct mode; while an included file is compiled the item is the
  editor's `Include` line and the offset is not one in that line).
* `TRAP #1` (`debuglib.c:281`, supervisor mode, the program's task):
  registers into `trapregs`, `trappc` = the address of the record; the
  **state handler** is called with a0 = `trapregs` and must keep every
  register but a0/a1; Z set = go on, Z clear (or a flag set) = return to
  user mode into `handleflags`.
* `TRAP #0` (`:327`): runtime error; the text into `usertext`, flag bit 5,
  `handleflags`. `trappc` stays the record of the failing statement: RUN
  runs that statement again; `doskip` passes it. Code 3 is "End of
  Program" at the program's normal end.
* `handleflags` (`:581`, user mode, the program's task, after `amigamode`:
  the OS display back, Blitz interrupts off): per set flag the end, the
  **super**/**user** handler (a0 = text), evaluate/execute and then the
  **eval** handler (a0 = the output, at most 256 characters); then the
  **wait** handler; it loops while a flag is set, then `fixmode` and back
  into the program at `trappc+8`.
* Evaluate and execute compile through `TRAP #15` in the editor's direct
  mode (`glue_direct.c`; `stmts.c:2057` `directcompile`, which tokenises
  the plain text with `ed_tokone`, `:2089`); the module passes plain
  text. This is the run-time compile that EVALUATE needs: it exists and
  works with the port (the scripted module `tests/corpus/amiga/
  scriptdbug.c` and the tests `blitz2/directmode-*` use `doexecute`).
* The program task's `tc_UserData` is the editor's token list
  (`main.c:1079`), `debuglib` keeps it and returns it in a2.

### What `dhandler.bb2` does

Detokenised with `bbsrc detok`: the six handlers; the state handler keeps
a0 and tests a word `statego`; super/user handlers queue an event with
the text and stop; the wait handler, when printing is on, queues the
"dump code" event and busy-waits with `VWait` until the UI has printed,
then, when stopped, waits until STEP; the eval handler queues the result;
cleanup queues the end. The UI process: windows tiny (82x25, top right),
small (screen width x 57), big (x 113) on the front screen (reopened when
it changes); gadgets `END STOP RUN STEP TRACE << >> " SHOW ALL |SHOW
LEVEL" "EVALUATE|EXECUTE "` and a string gadget, left out when they do not
fit; the close gadget switches big/small/tiny; Esc ends the module
itself. Only END/STOP/RUN/STEP/TRACE act; the "dump code" event prints
nothing; `d_detoke` is never called. The build from it is 43456 bytes.

### What the original module does (studied, not shipped)

The CD's `BLITZ2/DEFAULTDBUG` (one code hunk of 29180 bytes) is a Blitz 2
program of the same frame (a5-relative globals, the same handler bodies).
Read from its code (objdump, this planning): it passes six handlers (no
procedure handler); its state handler stores `trappc` (`64(a0)`) into a
ring of 4096 bytes (1024 entries, index `AND #$0FFF`) before it tests the
go word; it calls `l1` once, `l2` once, `l3` (detoke) twice, `l4`
(evaluate), `l5` (execute), `l6` (quit), `l7` (findoff) once each and `l8`
(skip) twice. Its texts are not in the file as plain strings. The manual
(`archive/cd/ultimate-blitz-basic-2.1/BLITZ2_MANUAL`, "The Blitz
Debugger" to "Debugger Errors") names gadgets BRK, STP, SKP, TRC, RUN,
`<<`, `>>`, EXC, EVL and a "Level" toggle: SKP skips a command; `<<`/`>>`
walk the history ("a hollow arrow marks the current position", "AT END OF
BUFFER"); Level: "the debugger will not trace or single step through the
inside of For..Next loops ... It will also not trace the execution of any
procedures or subroutines called"; Escape or the close gadget return to
the editor; "by making the debugger window larger more of the program can
be viewed". Task 1.1 runs the module in the emulator and records what it
shows (screenshots) before the behaviour is fixed in code.

## Goals / Non-Goals

**Goals:**
- The behaviour of the spec with the protocol as it is, on Kickstart 1.3
  to 3.x, 68000 to 68060, 1 MB.
- Smaller than today's module (work disk ~135 blocks free).
- The logic testable on the host; the module testable in the emulator
  without pixel comparisons.

**Non-Goals:**
- A change of `debuglib`/`dhandlerlib` (e.g. a line number in the
  record): every result stays byte-identical.
- Byte or pixel identity with the CD's module; its code is not used.

## Decisions

### D1 A C program without C runtime, entry at hunk offset 0

`programs/defaultdbug/`: `add_executable` with the frame options of
`scriptdbug` (`-nostdlib -nostartfiles -ffreestanding -fno-builtin`,
`EDSTUB_COMPILE_OPTIONS`), libgcc allowed for arithmetic helpers only;
`hunkcheck start FILE 0:4efa` after every link (the entry `jmp` that
`dhandlerlib` calls) and `cmake/checklink-ks13.cmake` on its map (no
libnix20 member, no library base Kickstart 1.3 lacks); no `-fbaserel`:
the handlers run in the program's task with the program's a4/a5, so the
module's data are addressed absolutely (LoadSeg relocates them).
Alternatives: libnix13 (a startup the entry cannot use, size); building in
Blitz (the source frame stays, the gaps in BB2 code; the user asked for
a C port).

### D2 Two sides: handlers in the program's task, the UI in the module's process

The **state handler** is assembler (supervisor mode, on every statement,
must keep d0-d7/a2-a6): it stores `trappc` into the history ring (1024
longs, as the original), then returns "stop" when the stop word is set
and, with SHOW LEVEL, the saved a7 (`60(a0)`) is not below the level.
The other handlers are C behind small assembler stubs (as `scriptdbug`):
they write an event (kind, text pointer or copied text, `trappc`) into a
fixed queue under `Forbid`, `Signal` the UI process and, when stopped,
wait. The UI process `Wait`s on its window port and that signal (the
original polls with `VWait`).

### D3 The wait handler serves evaluate/execute while stopped

The wait handler of `dhandler.bb2` never returns while stopped, so a
request of EVALUATE (a flag) would wait for the next STEP. The C wait
handler returns when the flag byte of the state block (dosethandler a1,
`+2`) is non-zero; `handleflags` serves it, calls the eval handler and
the wait handler again, which waits on. While waiting it sleeps one
frame at a time (`WaitTOF`, as the original's `VWait`): a signal in the
program's task would need a signal bit of a task the module does not own.

### D4 Detokenising and the column in the module (core)

The module detokenises with its own routine on the token list
(dosethandler a2) into a bounded buffer, instead of `l3`/`l7`: `dodetoke`
has no length limit (a line of 255 bytes with tokens can expand beyond
any buffer the module has), and neither `dodetoke` nor `dofindoff` knows
the literal character pair `$90 cc` (spec `editor/literal-characters`),
which they turn into "?????" (a finding for an issue; not changed here).
The core shows `$90 cc` as `cc`, the umlaut codes 26-31 as ä ö ü Ä Ö Ü,
an unknown token as "?????" as `debuglib`, and gives the column of the
statement's offset. The window shows the part of a long line that holds
the statement.

### D5 The history

The ring holds the record addresses (`trappc`) of the last 1024
statements, written by the state handler (the original's size). A
record names its line item and offset, so a history entry shows its line
and the lines around it as the current one does. `<<`/`>>` move a view
index; the stop resets it. `<<` at the oldest kept entry and `>>` at the
current statement leave the index and show "AT END OF BUFFER" (the
answer "Zu 3: Wie empfohlen": the original's end and the manual's), with
a DisplayBeep as the original at `<<`.

### D6 OVR (step over) by the stack pointer

The original has no level (task 1.1). The user decided (2026-12-14) on two
step gadgets instead of a SHOW ALL/SHOW LEVEL toggle: STP steps into (as
the original), OVR steps over ("Ja, dein Vorschlag ist besser.", to the
proposal STP = step into, OVR = step over, three-letter labels); TRC
traces into. OVR sets the level to the program's a7 at the stop; the state
handler lets every statement with a lower a7 run without a stop; STP, TRC,
RUN and every stop with a message set the level to 0. `Select` pushes its
value on the stack (`tokens1.c` `doselect`), so OVR at a `Select` line
also runs its cases without a stop (named in `docs/defaultdbug/README.md`).
How it works:

The level is the program's a7 at the stop where OVR is pressed; the
state handler lets a statement with a lower a7 run without a stop. `For` pushes its index, limit and step on
the stack (`tokens2.c:1200-1206`), `Gosub` and a procedure call push a
return address, `While`/`Repeat` push nothing: exactly the manual's list.
The original passes no procedure handler, so it cannot use `TRAP #4/#5`;
the stack is the evidence-backed reading (E2). Alternative: the
procedure handler (h7) only: misses For..Next and Gosub.

### D7 The text model, the window and its drawing

One window "Blitz Debugger" as the original's (the user, 2026-12-14:
"Vielleicht auch die Bezeichnungen wie im Original - mit veränderlicher
Fenstergröße? Ich finde das große Fenster etwas unhandlich."; replaces
Q2 (a)'s three sizes and `dhandler.bb2`'s labels): the gadget row BRK
STP OVR SKP TRC RUN `<<` `>>` EXC EVL (IDs 1 to 10 in this order; OVR by
the decision of D6), below it
the text area and the message line; drag bar, depth, size and close
gadget. The title stays "Blitz Debugger" (the release checks and
`dhandler.bb2` find it by that name; the original's is "Blitz 2 DBUG").
It opens at the program's start as the gadget row only, centred at the
top of the front screen as the original, and grows to one source line
and the message line at the first output; the size gadget makes it
taller (more source lines, centred on the shown statement: answer "Zu 2:
(b)") or wider. The close gadget and Esc end the program (`doquit`), as
the original (the coordinator's reading of the user's answer, to be
confirmed by the user). EVL and EXC open a second small window
"Evaluate..."/"Execute..." with an active string gadget, as the original;
Return queues the request (`l4`/`l5`), the close gadget or Esc of that
window cancels. At a runtime error or a supervisor error: DisplayBeep,
`ScreenToFront` of the window's screen, `ActivateWindow` (answer "Zu 5:
Wie empfohlen"). The lines are taken from the editor's line list (the
item's `prev`/`next`, NULL at its ends, `programs/ted/src/core/fileio.c`).

The help in the title ("(a), Titelzeile"): the window has
`WFLG_REPORTMOUSE` and `IDCMP_MOUSEMOVE`/`IDCMP_INACTIVEWINDOW` (both
Kickstart 1.3); a mouse move is tested against the gadget boxes
(`dbg_hit`), and only when the gadget under the pointer changes the title
is set with `SetWindowTitles` to a static string of the core's table
`dbg_title` ("Blitz Debugger - OVR: step over procedures, Gosub and
loops"); off the gadgets or inactive: "Blitz Debugger". The test drivers
find the window by the title or the title followed by " - ".

The window has a text model (rows of characters, the marks), drawn with
`Text()` in topaz 8 (ROM) and readable by the test drivers through the
window's `UserData` (a structure with a magic word and the rows; no file
writes, no test switch in the module). Plain Intuition gadgets
(`struct Gadget`, `StringInfo`, toggles by `GFLG_SELECTED`), no
GadTools (Kickstart 1.3); disabled gadgets by `GFLG_DISABLED` and
`OffGadget`. Sizes from the screen's title bar height and topaz 8
instead of fixed pixels (TED's screen font can be taller).

### D8 Tests

* Host (snitch, C++20, `programs/defaultdbug/tests/host/`, also with
  `-DHOST_SANITIZE=ON`): detokenising (tokens, `$90 cc`, umlauts, unknown
  tokens, the bound), the column, the history (wrap at 1024, `<<` at the
  oldest entry, `>>` "AT END OF BUFFER"), the level test, the layout of a
  long line.
* Emulator, through TED with `teddrive` on the A1200 (the user,
  2026-12-13, recorded with the release checks: "Die übrigen
  Emulator-Tests verwenden weiterhin `teddrive`."): `tests/debugger/`,
  one session per program: Stop shows the line with its context; STP
  twice; SKP; runtime error shows the line; `<<` `<<` `>>` and "AT END OF
  BUFFER" at both ends; EVL `i`, EXC `i=5` then EVL; TRC then BRK; the
  close gadget returns to the idle editor; OVR over a Gosub and a For
  loop. The window is found by its
  title on any screen (TED's `openio` brings the Workbench screen to the
  front while a program runs: `teddrive` `win`, `wgad`, ...). Each has a
  broken twin (a wrong expected text) as the checks of the build
  require.
* Kickstart 1.3: `release_start_a500` and `release_start_a1200`
  (`memdrv`) read the debugger window's text at the runtime error and
  check the line `a(i)=1`; the window is then closed with its close
  gadget (a memdrv step; the gadget with ID 1 is BRK now, no longer END).

### D9 The release stages the C program; `dhandler.bb2` stays a compile test

`cmake/release.cmake` stages `programs/defaultdbug`'s result as
`defaultdbug`. `cmake/release/defaultdbug.cmake` becomes the test
`dhandler_bb2_compile` (label `release`): the port's `blitz2-compiler`
still compiles the GPL source (volamos, else the emulator) and the result
is an executable; it is no longer shipped.

### D10 `first-release` is revised (order)

`first-release` names the build from `dhandler.bb2` in its proposal
("What Changes"), design (Q1, the floppy table, the non-goal "A new help
viewer, a C translation of the debugger, new examples"), tasks 2.5, 4.6,
5.2 ("no debugger source for the original") and its spec deltas
`tooling/release-packages` ("The work disk": "`defaultdbug` built from
`archive/sources/dhandler-2.10/`"; the fetched-inputs requirement's
parenthesis) and `testing/release-checks`. Files both changes edit:
`cmake/release.cmake`, `cmake/release/defaultdbug.cmake`,
`tests/release/emulator.cmake`, `tests/release/CMakeLists.txt`,
`tests/memory/memdrv.c`, `TODO.md`, `docs/structure.md`. Proposed order:
this change is implemented and merged before `first-release` task 6.1;
then `first-release` is revised with `openspec-update-change` (Q5).

### D11 Size and memory

The C module is estimated at 8 to 14 KB (scriptdbug, 1.9 KB, has the
frame; the UI, core and texts add the rest) against 43456 bytes of the
compiled `dhandler.bb2`: the work disk gains about 60 blocks; the 1 MB
A500 keeps about 30 KB more free at a debugged run (no Blitz runtime in
the module). Data: history 4 KB, text model under 2 KB. Task 2.6 records
the measured size here and in `first-release`'s floppy table.

Measured (task 2.6, 2026-12-14): `defaultdbug` is 11916 bytes (26 blocks
on the OFS work disk) against 44132 bytes of `dhandler.bb2`'s build; the
work disk has 190 blocks free (123 with `dhandler.bb2`'s module). BSS:
the ring 4 KB, the text model about 4 KB (24 rows of 164 bytes), the
event queue 1.4 KB.

The UI process's stack (task 2.5, measured once with a probe build in the
scratchpad: the stack below the entry filled with a pattern, the used part
shown in the message line; 4096 bytes, 84 of them used above the entry):
on the A1200 (Kickstart 3.1) through a stop, STP, `<<`, `>>`, EVL and EXC
with their window, a taller window, the help in the title, TRC, BRK and
RUN into a runtime error 2240 bytes below the entry, 1772 bytes left; on
the A500 (Kickstart 1.3) through a stop, STP, SKP, OVR, `<<` and RUN into
a runtime error 1256 bytes, 2756 left (memdrv cannot fill the EVL
window). More than 1 KB is left on both.

### D12 Not a fix of an original bug

The original product had these functions; `dhandler.bb2` is an incomplete
source the original did not ship as its module. No issue with
`BUG(orig)`, no bug-orig test, no fix-overview entry (CLAUDE.md rule 4
does not apply). The differences to `dhandler.bb2` and to the manual are
listed in `docs/defaultdbug/README.md`.

## Plan and Monitor choices of the planner

(Ratings by `catalog.md`; for the coordinator-decisions file.)

* D1 no C runtime, libgcc helpers allowed, checklink-ks13 on the link.
  Point: the frame does not start on 1.3 or needs a libnix part — L1 / I2 / E2 (scriptdbug runs the same frame) → Monitor.
* D2 state handler in assembler, ring write per statement. Point: the
  added cost per statement of a debugged program (about 10 instructions
  in supervisor mode beside a TRAP that costs more; programs with runtime
  error checking are development builds, D-056) — L2 / I1 / E2 → Monitor.
* D3 wait handler polls with `WaitTOF` and returns on a set flag. Point:
  a request is not served because `handleflags` does not call the wait
  handler again as read — L1 / I2 / E2 (`debuglib.c:581-630`) → Monitor.
* D4 own detokeniser instead of `l3`/`l7`. Point: the token names differ
  from `debuglib`'s — L1 / I2 / E2 (same list, same "?????") → Monitor.
* D6 SHOW LEVEL by the stack pointer. Point: the original does it
  otherwise and the user notices — L2 / I2 / E2 (the manual's list
  matches; task 1.1 checks the CD module; a difference found there goes
  to the user as a question) → Plan.
* D7 text model readable through `UserData`. Point: a driver reads a
  stale model while the module redraws — L1 / I1 / E2 (read under
  `Forbid`, the module writes under `Forbid`) → Monitor.
* D8 functional emulator tests with `teddrive` only on the A1200, the
  1.3 check in the release checks (by precedent, see "By precedent").
* D9 `dhandler.bb2` kept as a compile test. Point: the test costs a
  volamos run per test run — L2 / I1 / E2 → Monitor.
* Stack of the UI process (4096 bytes by `dhandlerlib`): task 2.5
  measures the low-water mark once in the emulator. Point: the stack is
  too small for Intuition on 1.3 — L1 / I2 / E2 (`dhandler.bb2` with the
  Blitz runtime ran in it) → Monitor.

## By precedent

* Kickstart 1.3 compatibility, the size budget, byte-identical results:
  CLAUDE.md rule 3, spec `editor/program-start` ("Kickstart 1.3 and
  later").
* A gadget without function shown disabled: "The debugger's dead buttons;
  menu glyph colours" (2026-12-13), quote "Dann würde ich die Buttons ohne
  Funktion stehen lassen aber deaktiviert anzeigen." — for a gadget that
  has no function in a situation (spec requirement "A gadget without a
  function is shown disabled"); superseded for the buttons that get a
  function (follow-up of the same entry).
* teddrive for the functional tests: round first-release, entry
  "first-release: the release checks drive TED with memdrv" (2026-12-13),
  quote "Die übrigen Emulator-Tests verwenden weiterhin `teddrive`." The
  brief of this planning asked for memdrv on 1.3 and 3.1 as well; the
  recorded answer is followed, the 1.3 check stays in the release checks
  (named in the report as a difference to the brief).

## Risks / Trade-offs

- [The program's own screen is in front at a stop; the program closes it
  while the module's window is on it] → as `dhandler.bb2` (spec "The
  window follows the front screen"); the window is reopened when the
  front screen changes; named in `docs/defaultdbug/README.md`.
- [A program in Blitz mode: the UI process cannot run while the program
  runs] → as the original; at a stop `handleflags` switches to Amiga mode
  first.
- [A program blocked in an OS wait (WaitEvent) runs no statement: STOP,
  EVALUATE wait until it does] → as the original; the window shows
  "waiting for the program".
- [The editor's line items are read while the program runs] → TED does
  not edit while a program runs (the stop requester); the items are read
  only at a stop or a trace step.
- [The CD module's study shows another behaviour than the manual] → task
  1.1 before the UI code; a difference goes to the user.
- [TRACE is slow: one frame per statement] → as the original; the module
  draws only the changed rows.

## Migration Plan

The release target switches to the C program in the same commit that
adds it (task 3.1). Rollback: the release target goes back to compiling
`dhandler.bb2` (the compile test keeps that path alive).

## Answers of the user (2026-12-14)

Recorded in the decisions repository, `rounds/first-release/decisions.md`,
entry "debugger-c-port: Q1-Q5; Install-Shell's drawer icon": Q1 "(a),
weil es so dokumentiert ist" (the history of executed statements); Q2
"(a)" (dhandler.bb2's gadgets plus SKIP, Esc = END, the close gadget
changes the size); Q3 "(a)" (the next statement at a Stop, << shows the
Stop); Q4 "(b)" (the Include line without a mark, with the note "(in an
included file)"); Q5 "(a)" (before first-release's task 6.1, then
first-release revised). The questions below are kept as the record of the
options.

## Findings of task 1.1 (2026-12-14)

`reports/original-module.md` (the CD's module run in the emulator, with
pictures):

* The CD has the module's source,
  `EXTRAS/LIBSDEV/ACIDLIBSRC/DEFAULTDBUG.BB2` (studied, not used); the
  proposal's "no source" is not right.
* The module's window opens on the front screen, which is the
  Workbench's while TED runs a program (TED's `openio` calls
  `WBenchToFront`); the tests find it by its title on any screen
  (`teddrive` `win`/`wgad`/..., task 2.7).
* Differences to this change's spec, sent to the coordinator before group
  2: the original's larger window shows the source lines around the shown
  statement, not the executed statements (Q1 was answered "(a), weil es
  so dokumentiert ist"); "At end of buffer" comes at the oldest end of the
  history (`<<`), `>>` past the stop's statement stays silent (the spec
  follows the manual); the original has no level toggle at all (D6); the
  original beeps, brings its screen to the front and activates its window
  at an error. The rest (Q2, Q3, EVALUATE/EXECUTE while stopped, SKIP)
  agrees with the decisions.
* `Select` pushes its value on the stack (`tokens1.c` `doselect`, with a
  check word in debug mode), so with SHOW LEVEL by the stack pointer (D6)
  a STEP at a `Select` line also runs the cases' statements without a
  stop, as for a `For` loop; to be named in `docs/defaultdbug/README.md`.

## Findings of the implementation (2026-12-14)

* `cmake/release/defaultdbug.cmake` is renamed `dhandler-compile.cmake`
  (it is the test `dhandler_bb2_compile` now, D9); its twin compiles the
  `.xtra` file as the source.
* Kickstart 1.3 sends no `NEWSIZE` for `SizeWindow`: the module draws again
  when the window's size has changed (the timer wakes it every 0.25 s).
* `_start` must be the first code of the link: `main.c` is compiled with
  `-fno-toplevel-reorder` and the assembler block comes before every
  function (without it GCC put `memset` at offset 0, which the
  `hunkcheck start` check catches).
* `cmake/checklink-ks13.cmake` accepts an ld map without the section
  "Archive member included" (ld writes none when no archive member is
  linked, as for this module), if it is an ld map.
* `memdrv` collects the replies of its messages before it sends (several
  gadget steps in a row ran out of its four message buffers).
* The window opens on the Workbench screen while TED runs a program
  (TED's `openio`): the test drivers find it by its title; the help in
  the title is accepted as "TITLE - ..." by both drivers.
* #1387: `MoveWindow` and `SizeWindow` are deferred, and the module
  asked for the missing height at every output until Intuition had
  carried out the first request. On Kickstart 1.3 (carried out only
  after several traced lines) TRC made the window grow far past the
  bottom of the screen; on 3.1 the window became 62 pixels high at a stop
  (two requests: three source lines) and 126 with TRC. The fix asks once
  and keeps the size asked for while it is pending (`dbg_grow_ask` in the
  core), at most the screen's height; the size asked for is three source
  lines and the message line (the 3.1 window at a stop, which
  `debugger_flow` and `debugger_include` read), not the one source line
  of D7.

## Answers after task 1.1 (2026-12-14)

Recorded in `rounds/first-release/decisions.md`, entry "debugger-c-port
after task 1.1; memmove; drawrun's attribute; severities":

* "Zu 1: (a)": the C port as planned, the original's behaviour as the
  model; no code taken from `DEFAULTDBUG.BB2`.
* "Zu 2: (b)": the window shows the source lines around the shown
  statement, as the original; the history is walked with `<<` `>>`
  (replaces Q1 (a)). D7, spec "The source lines around the shown
  statement".
* "Zu 3: Wie empfohlen": "AT END OF BUFFER" at both ends of the history
  (D5).
* "Zu 4: Bitte erläutern, was würde denn "SHOW LEVEL" bewirken?", then,
  to the proposal of two step gadgets STP (step into) and OVR (step over)
  with three-letter labels instead of a toggle: "Ja, dein Vorschlag ist
  besser." (D6; gadget row BRK STP OVR SKP TRC RUN `<<` `>>` EXC EVL).
* The help of a gadget when the pointer is over it: "(a), Titelzeile"
  (2026-12-14): in the window's title, no extra text row (D7).
* "Zu 5: Wie empfohlen": at an error a beep, the screen to the front, the
  window activated (D7).
* "Vielleicht auch die Bezeichnungen wie im Original - mit veränderlicher
  Fenstergröße? Ich finde das große Fenster etwas unhandlich.": the
  original's labels BRK STP SKP TRC RUN `<<` `>>` EXC EVL, one resizable
  window, EVL/EXC in a second small window; the close gadget ends the
  program as the original (the coordinator's reading; the user may still
  change it) (D7; replaces Q2 (a) where it differs).

## Open Questions (for the user, before task 2)

**Q1 The big window's content.** The brief asks for the current line and
its neighbours; the user's wish of 2026-12-13 puts "Zeile (mit Kontext,
vor und danach)" later; the manual: "by making the debugger window larger
more of the program can be viewed".
(a) the history: the last statements executed up to the current one (the
program flow; the manual's reading) — recommended;
(b) the neighbouring source lines from the editor's list;
(c) both, split.
Rating of (a): Point: the user wanted the source context now — L2 / I3 / E2 → Decide.

**Q2 The gadgets and keys.** (a) `dhandler.bb2`'s gadgets and labels plus
SKIP (the original module calls `doskip`; the manual's SKP; without it a
runtime error can only be ENDed, RUN repeats the failing statement); Esc
= END (the manual; `dhandler.bb2` ends only the module, which leaves the
handlers of an ended Blitz program installed); the close gadget switches
the size as `dhandler.bb2` — recommended; (b) the gadgets of
`dhandler.bb2` only, Esc and close gadget as there; (c) the manual's
abbreviations (BRK STP SKP TRC RUN << >> EXC EVL).
Rating of (a): Point: another set of gadgets or keys wanted — L2 / I3 / E3 (objdump: two calls of `l8`) → Decide.

**Q3 The line at a `Stop`.** With the port's `debuglib`, `Stop` stops
before the next statement; RUN goes on after it. (a) show the next
statement as current (`<<` shows the `Stop`) — recommended; (b) show the
`Stop` as current (the manual: "the arrow will be pointing to the STOP",
with a SKIP needed to go on, which the port's `debuglib` does not
need). Rating of (a): Point: the user expects the `Stop` line — L2 / I3 / E2 → Decide.

**Q4 Lines in included files.** The record names the editor's `Include`
line. (a) show it without a mark (spec) — recommended; (b) "(in an
included file)" beside it. Rating of (a): Point: misleading line — L2 /
I3 / E3 (`tokens1.c` `doinc2`, `compile.c:1201`) → Decide.

**Q5 Order with `first-release`** (D10). (a) this change before task 6.1
of `first-release`, then `first-release` revised — recommended; (b) the
release ships `dhandler.bb2`'s module and this change follows (against
the user's "vor dem Release"). Rating of (a): Point: the release waits
longer — L3 / I4 / E2 → Decide.

## Later work

The user's wish (2026-12-13): "Interessant wäre eigentlich mehr als nur
die Zeile, sondern auch Quelldateiname, Zeilennummer, Zeile (mit Kontext,
vor und danach), etc... aber das wäre eine Aufgabe für später." The
context lines are done by this change ("Zu 2: (b)"); what stays: the
record of `debugstuff` carries the line item and the offset in the line,
no line number and no file name. A line number can be counted in the
module from the item list (`prev` up to the list's head, cached per
stop); the file name of the editor's text needs a service of the editor
or a field the compiler writes; a line of an included file needs the
compiler to record the include and its line (a change of the record, and
so of every executable with runtime error checking: an intended result
change). The core keeps the record address per shown row (not only its
text), so these can be added without a new structure.
