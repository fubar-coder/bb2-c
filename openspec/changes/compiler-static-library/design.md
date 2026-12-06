# Design

## Context

Motivation and the user's decisions: proposal.md, "Why". The facts of
today's coupling: decisions repository, `tasks/architecture-analysis.md`
(analysed at 6d78d4c1b), `docs/architecture.md` 2-3. Measured for this
design (build/amiga of 2026-12-05 23:50, the blitz2 core compiled once
more without LTO into a scratch directory for the symbol sizes; nothing
in the repository built):

| Fact | Figure | Source |
|---|---|---|
| a4 area (data + bss) of `blitz2` | 38,276 bytes (data 21,908, bss 16,368) | `m68k-amigaos-size`, `blitz2.map` |
| a4 area of `ted` | 27,544 bytes (data 24,848, bss 2,696) | `ted.map` |
| together | 65,820 > 65,534 that a 16-bit a4 offset reaches | |
| a4 area of `blitz2-ab3` | 51,924 bytes; with `ted` 79,468 | `m68k-amigaos-size` |
| read-only data | already in the code hunk: with `-fbaserel` gcc puts `const` objects and string literals into `.text` (`*(.rodata*)` of the map is empty; a test file: `const` table and literal in `.text`) | scratch compile |
| largest a4 objects of the compiler | `arena` (exprtree.c, bss) 7,728; `tokimg` (main.c) 5,652, its last node written by `fixlibs`; `compilerlibs` (asmlibs.c) 3,360, written (links); `foldnotes` 1,024; `optssave` 984; `operators` (eval.c) 832; `p5stk` 768; `objects` 548, patched in place | `nm -S` of the non-LTO objects |
| largest a4 objects of TED | `shared/filereq/filereq_core.c` 11,744 data; `data.c` 10,232 (requesters, menus, fonts' tables) | `ted.map` |
| `__far` of the toolchain | uninitialised `__far` data goes to a hunk of its own (`.bssfar`, absolute addressing) and links; initialised `__far` data is refused by the assembler (`attempt to store non-zero value in section .bssfar`) | scratch compiles |
| global symbols defined by both sides | 20: `callregs`, `IntuitionBase`, `progfile`, `undobuffer`, `menu1`, `menu4`, `pointeron`, `sleepon`, `returncode`, `us`, `wbmess`, `defname`, `donew`, `doread`, `findtoke`, `firstitem`, `numlines`, `thisitem`, `flash`, `tokeerr` | `nm -g` of the objects |
| editor services | 17 through `comdata` (about 62 call sites), callbacks `menu`, `loadxtra`, `savextra`; `stopcode` is an Exec exception, not `comdata` | analysis, `main.c` 732-910, `ted/src/glue.c` |

The coordinator's analyst measures the build without `-fbaserel` and
classifies the data areas (read-only, zero buffers, initialised
writable): `tasks/baserel-data-analysis.md` of the decisions repository.
Group 1 depends on that report (D2).

What every structure must keep (analysis, "What couples compiler and
editor"): the token list `edstruct+0` with the libraries' name blocks
appended; TED's line storage read in place by `nextline`; the program
run from the object buffer and RUN without a compile; direct mode
(`trap #15`) and the calculator with the last compile's symbols; the
compiler's requesters as option storage; STOP/PANIC as an Exec
exception of the process. All of these hold when the compiler is linked
into TED: it is still one process with one memory of the compiler, as
today; only the way of the calls changes.

## Goals / Non-Goals

**Goals:**
- The structure of the user's decision with every result byte-identical
  at every merged step and every test green at every step.
- One code path per service: a direct C call; no register thunk between
  editor and compiler.
- The original compilers stay testable through `tedstub` on the
  original interface (decision "plan first", rule (2)).

**Non-Goals:**
- A `.library`, a second process, messages between editor and compiler.
- Several compiles at once. `b2api.h` takes an opaque handle (D1), but
  one instance at a time; the compiler's globals stay globals. Moving
  them into the context (B-full of the analysis) is meta issue #1277,
  after 2.10-c1 (entry "2026-12-06 Compiler instances: handle API and TED
  as master now, context later").
- The full separation of the compiler from the UI (the requesters,
  errors as a returned list, options as data, the COMPILER menu in TED,
  progress without UI): meta issue #1278, after 2.10-c1 (D-040). Of
  D-040 this change does out of memory as a returned status (D1).
- Memory savings; the criterion's levers are elsewhere (analysis,
  "Memory").
- AB3 mode in the release.

## Decisions

### D1. The boundary: two C headers, link-time binding

The headers as built in group 2 (below and "Findings") are revised by
task 4.6 for two decisions of 2026-12-06 (decisions repository,
`rounds/first-release/decisions.md`): "Compiler instances: handle API
and TED as master now, context later", which supersedes the lifecycle
part of "compiler-static-library: the split of begin()" (ed_init/ed_exit
inside b2_start/b2_end), and D-040 ("The compiler library has no UI; out
of memory is a returned status"). The revised interface is "D1a" below;
the text up to it is the interface of groups 2-3.

The compiler library (`programs/blitz2/`, today's `blitz2_core` sources)
gets two headers:

- `b2api.h`, called by the host program: `b2_start` / `b2_end` (today's
  `begin()` without the editor's load and main loop, split where the
  original calls TED: before and after the main loop), `b2_menu(item,
  firstline, numlines)` (today's `menu_c`, d6/a5/d7 as arguments, the
  result `menuret`), `b2_loadxtra(fh)`, `b2_savextra(fh)`, the token
  list, the menu texts and the four separator characters (today
  `edstruct`), later `b2_helptext` (acidlibs-on-demand D6), and the
  stack helper of D4.
- `b2host.h`, implemented by the host program: the 17 services as C
  functions with C arguments (`openreq`, `closereq`, `getinput`,
  `getinput2`, `error`, `ezfreq`, `refgads`, `actgad`, `tokone`,
  `tokall`, `detokallz`, `openio`, `closeio`, `pointeron`, `sleepon`,
  `screenclose`, `screenopen2`, `progress`, `nomem`) and the data
  (`combitmap`, screen, window, requester window, colours).

Each host links one implementation: TED (its services), `blitz2-compiler`
and `blitz2-ab3` (the headless services of `ab3cli`'s frame), `tedstub-c`
(the job logic of `tedstub`). Binding at link time, no function table:
LTO sees both sides; the `'TEDp'`/`'TEDm'` negotiation goes, every
service is always there (the out-of-memory and requester-failure paths
of #369/#1008 and the progress call of #980 become the only paths).

Alternative: a function-pointer table filled at start (a C `comdata`).
Rejected: it keeps a run-time interface nobody needs and hides the calls
from LTO. Rating (planning agent's choice):
`Point: link-time binding of the host services — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

### D1a. The handle API, the host as master, out of memory as a status (task 4.6)

The rules are the user's (entry "Compiler instances: handle API and TED
as master now, context later"; D-040); quoted there, not repeated here.
What follows is how the current code (branch `csl-group4`, after
6990a4c90 and 620d881eb) gets there; the names are the planning agent's
proposal (Plan), the implementer may adjust a name, not the order.

Today: `b2_start(stack, debugger)` (main.c) runs blitz2.s begin up to
the editor's main loop and calls the host's `ed_init` in it (where
blitz2.s loads `blitz2:ted`, after the macro buffer, before the version
requester); the program calls the host's `ed_main(file)`; `b2_end()`
cleans up from the stage reached (`startstage`) and calls the host's
`ed_exit` at fail3. Every host has the three: TED (`programs/ted/src/
main.c`: `ed_init` = `outside`, `ed_main` = `.tomain` with the teardown,
`ed_exit` empty), the headless editor (`shared/edstub/direct.c`), and
the masters are `progmain.c` (`ted`, `tedstub-c`: `blitz2main`) and
`climain.c` (`blitz2-compiler`, `blitz2-ab3`).

**`b2api.h`, revised.** An opaque handle `struct b2 *`; every call of an
instance takes it:

| Call | What it does (blitz2.s begin, main.c today) |
|---|---|
| `struct b2 *b2_create(ULONG stack)` | the token count, `makeasmtab`, `optreqprep`, `mathffp.library`, the constant buffer, the macro buffer (stages fail0-fail2a); `stackfuck`; NULL when it fails or when an instance exists |
| `B2STATUS b2_load(struct b2 *)` | after the host's init: the version requester (`ed_openreq`), `sleepon`, `makelibs`, `loadlibs`, `makeiallox`; returns `B2_NOMEM` where `nomemshow` is today (the start goes on, #369/#1008) |
| `void b2_ready(struct b2 *, BOOL debugger)` | `pointeron`, the wait for the version requester's cancel, the panic signal, `defaultdbug` (FALSE: `blitz2-compiler`) |
| `B2STATUS b2_menu(struct b2 *, UWORD item, struct editem *first, UWORD numlines, UWORD *menuret)` | today's `b2_menu`; `menuret` by pointer; `B2_NOMEM` where `nomemshow` is today |
| `B2STATUS b2_loadxtra(struct b2 *, BPTR fh)` | today's; `B2_NOMEM` where `nomemshow` is today (#336, #1176) |
| `void b2_savextra(struct b2 *, BPTR fh)` | today's (no out of memory notice there today) |
| `struct token *b2_toklist(struct b2 *)` | today's (the list grows by the instance's libraries) |
| `WORD b2_destroy(struct b2 *)` | today's `b2_end` without `ed_exit`: from the stage reached (the signal, `defaultdbug`, `freeemup`, `freeres`, `freelibs`, then `freeallox`, the macro buffer, the constant buffer, `mathffp`, `optreqdone`, `flushlibs`); returns the compiler's return code |

`B2STATUS`: `B2_OK`, `B2_NOMEM`. Outside an instance: `b2_runonstack`
(D5; runs before `b2_create`, it sets up the process's stack, no
instance), `b2_menus` and `b2_chars` (constant data, the same for every
instance; no call). The split of the start into `b2_load` and
`b2_ready` is where out of memory is reported today (`nomemshow` in
`b2_start`, before the version requester's wait): the host's alert
comes at the same moment as today (D4).

**One instance at a time:** the instance is a static object of the
library (`b2_create` allocates nothing), so the allocations of the start
are the same in number and order as today and the TED tests that inject
failures by size and count hit the same allocation (D4).
`Point: static instance, no allocation for the handle — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

**`b2host.h`, revised:** `ed_init`, `ed_exit`, `ed_main`,
`ed_hasnomem` and `ed_nomem` go. Init, main loop and teardown are the
host's own functions, called by its `main` (TED: today's `ed_init` as
`outside`, `ed_main` as `.tomain`, made static or renamed; the headless
editor: `edstub_open`/`edstub_init`, `edstub_run`, `edstub_close` called
by `climain.c` and `tedstub-c`'s main). The other services stay until
#1278.

**Out of memory (D-040).** Where the compiler shows out of memory today
(grep `ed_nomem`, `ed_hasnomem`, `nomemshow` on the branch):

- `parse.c` `err()`: with `msg == nomemtext` it sets `nomempending =
  ed_hasnomem()` and calls `ed_error` only when nothing is pending (the
  headless editor: the error requester at once, TED: nothing, the alert
  later). Callers: `nomemerr` (compile.c:193, tokens2.c:547, stmts.c:220,
  eval.c:2349).
- `nomemnote` (no UI, sets the pending flag): asmlibs.c:1457/1622/1654,
  stmts.c:759/775/840, main.c:1150.
- `parse.c` `nomemshow()`: `ed_nomem` (TED: `doalert`, host.c:168) or
  `ed_error(nomemtext)` (headless). Called at main.c:502 (`b2_start`),
  main.c:776 (`b2_menu`), data.c:1513 (`b2_loadxtra`).

Revised: `err()` with `nomemtext` shows nothing and makes the status
pending; the compile ends through `err`'s frame and cleanup as today;
the three `nomemshow` sites return `B2_NOMEM` instead (and clear the
flag). The hosts: TED calls `doalert` on `B2_NOMEM` (the alert "Not
enough memory for operation!", as today, at the same moment); the
headless driver (`clirun.c`) reports "Out of Memory" through the path
of a compile error (`errpending`, printed with the file and the line,
`menuret`/the position of `ext_errpos`), at the start as a set-up error
(`cli_report`, no line: there is no source line) as today;
`tedstub-c`'s job logic writes the log line it writes today
(`ERROR`/`XTRAERR ... Out of Memory`).
`Point: the headless hosts write today's text from the status — L2 Possible / I1 Low / E2 Reasoned → Monitor`
(a log line that moves in a `tedstub-c` log is a test expectation,
named in the commit; no executable changes.)

Results that could change: none of rule 3 (out of memory writes no
executable; TED's files unchanged). Tests whose expectations must stay
as they are and are run by task 4.6: `ted-outmem-blitz2-init` and
`ted-outmem-blitz2-init-verreq` (#1008), `ted-outmem-in-blitz2-call`
(#369), `compiler-newallox-fallback` (#32), `compiler-macrobuff-nomem`
and `compiler-macrobuff-nomem-limit` (#336/#1176, "XTRAERR Out of
Memory"), the `compiler-macrobuff-*` tests of #336. TED's own out of
memory (`outmem`, #1009, #1007) is TED's, not the compiler's, and is
not touched by this; its scripts are task 4.3 (decision "The TED-alone
bug-orig scripts under TED as master").

### D2. The a4 area: two options, chosen with the analyst's report

TED + compiler in one program need one a4 area of at most 65,534 bytes;
65,820 are used today (Context), 79,468 with AB3's data (D9). Options:

- (A) keep `-fbaserel`: data that is never written made `const` (it then
  goes to the code hunk by itself, Context), large zero buffers out of
  the a4 area (allocated at the start of the session with the other
  buffers of `b2_start`, or uninitialised `__far`, which this toolchain
  links into a hunk of its own), large initialised writable images
  (`tokimg`, `compilerlibs`, `objects`) left in place or copied at start.
  Candidates by size: `arena` 7,728, TED's file requester 11,744 (part of
  it buffers), `foldnotes` 1,024, `optssave` 984, `operators` 832 (if
  read-only), `p5stk` 768.
- (B) the compiler library without `-fbaserel` and with `-ffixed-a4`
  (its code never touches TED's a4, so every call between them stays a
  plain call); TED keeps `-fbaserel`. Costs code size (absolute 32-bit
  addresses and relocations) and thus memory on the A500; the analyst
  measures how much.

Either way a build check is added in group 1, while the programs are
still two: the sum of the a4 areas of `blitz2` and `ted` (and of
`blitz2-ab3` and `ted` if Q7 (b)) stays below the limit minus a reserve
(proposal: 4 KB), with its test on broken input. The linker refuses a
too large a4 area in any case; the check catches growth before group 4.

Choice (planning agent's, provisional, Plan): (A), because (B) costs
code size against the memory criterion and (A) moves memory without
growing it. Revisit when `tasks/baserel-data-analysis.md` is there; if
(A) cannot reach the limit with the reserve, or (B) costs less than
about 2 KB of code, (B). If the report shows that the choice changes
the free memory on the A500 by more than a few KB, it touches the
recorded criterion ("Memory: criterion ...", rule (1)) and is the
user's.
`Point: a4 option (A) — L2 Possible / I2 Medium / E1 Assumption → Plan`
(E1: the report of the analyst raises it; no own measurement here, as
the coordinator asked.)

### D3. The library: a real static archive

`blitz2_core` (an object library today) becomes a static library
(`add_library(... STATIC)`) built with the toolchain's `gcc-ar` so that
its members keep their LTO data; the programs link it with
`--whole-archive` (the glue's entry stubs and the exit-list entry
`mystackexit` are referenced only from assembler or a linker set, which
an archive would drop). The extension points (`ext.h`) stay link-time:
`ext_bb2.c` is linked by `ted`, `blitz2-compiler` and `tedstub-c`, the
`ab3*.c` modules by `blitz2-ab3`. Reason: the user's words ("Static
Library", entry of 2026-12-06), taken as written.
`Point: STATIC archive with gcc-ar and whole-archive — L2 Possible / I2 Medium / E2 Reasoned → Plan`

### D4. The start of `ted`

`ted` is linked like `blitz2` today: libnix13 startup (`main`,
Workbench message, bss cleared, `DOSBase`), libgcc in front of libnix20
(`checklink-ks13.cmake`), LTO, `-fbaserel` (D2). TED's own start
(`glue_start.c`: `bsr edstart` at +0, `outside` at +4, `_bssclear`) and
the hunk checks of the start go; `edstart`'s argument handling is
replaced by today's `blitz2main` (CLI argument, Workbench project icon,
the stack read from the tool's `.info`, `progfile`), which moves from
`main.c` into a function of the library that `ted` calls.

The order of the start stays the original's (`begin`, `blitz2.s:1353`):
the stack (D5), `blitz2main`, the compiler's first allocations
(`optreqprep`, `mathffp.library`, `constpcat`, the macro buffer), TED's
init (today `outside`: screen, window, fonts), the version requester,
`makelibs`, `loadlibs`, `makeiallox`, "OKEE DOKEE", the panic signal,
`LoadSeg(blitz2:defaultdbug)`, TED's main loop with `progfile`, then
the cleanup in the original order. Reason: the TED tests inject
allocation failures by size and count (`TEDAB:tools/inject
allocfail=...`), and the same order keeps them hitting the same
allocation. IntuitionBase: one, TED's (today `comdata+44`).
`Point: the original start order kept — L2 Possible / I2 Medium / E2 Reasoned → Plan`

With TED as master (task 4.6, D1a) the order stays the original's
(checked against `blitz2.s` begin, `archive/sources/blitz2-1.95/
blitz2.s` from `jsr allocmem` of the macro buffer to `fail0`): TED's
`main` (on `b2_runonstack`, with `blitz2main`'s arguments and stack)
calls

1. `b2_create(stack)`: up to the macro buffer (blitz2.s up to `move.l
   d0,macrobufff`); NULL: the program ends with -1 (fail0-fail2);
2. TED's init (`outside`, today's `ed_init`; where blitz2.s `LoadSeg`s
   `blitz2:ted` and calls `8(a2)`); failed: `b2_destroy` (fail3 ->
   fail2a), return code -1;
3. `b2_load(h)`: `clr returncode`, the version requester, `sleepon`,
   `makelibs`, `loadlibs`, `makeiallox`; on `B2_NOMEM` TED's alert;
4. `b2_ready(h, TRUE)`: `pointeron`, `.vloop`, the panic signal,
   `defaultdbug`;
5. TED's main loop with `progfile` and TED's teardown (today's
   `ed_main`: blitz2.s `jsr (a1)`, the teardown is the end of TED's
   main);
6. `b2_destroy(h)`: `.skip` to `fail0` (the editor's `UnLoadSeg` at fail3
   has no counterpart).

The return code: TED's failure code when the editor fails (-1 as the
#357 fix defines), the compiler's otherwise (`b2_destroy`), as the entry
"The TED-alone bug-orig scripts under TED as master", (A), decides.
`blitz2-compiler`, `blitz2-ab3` and `tedstub-c` run the same sequence
with the headless editor's open/init/run/close in place of TED's.
`Point: the original order kept with TED as master (steps 1-6) — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

The 20 symbols defined on both sides (Context) are renamed on the
compiler side where both are globals of their own (`progfile`,
`undobuffer`, `firstitem`, ...), shared where they are the same thing
(`callregs`, `IntuitionBase`).
`Point: symbol clashes — L4 Certain / I1 Low / E3 Proven → Plan`

### D5. The stack

Today `blitz2`'s `main` allocates 48 KB (`COMPILERSTACK`) when the start
stack is smaller and runs everything, editor included, on it
(`stackcall`, `main.c:722`); the stack handed to compiled programs
(`stackfuck`) stays the start's. In the new structure `ted`'s `main` does
exactly this (the code moves into the library as `b2_runonstack`, used
by `ted`, `blitz2-compiler`, `blitz2-ab3`, `tedstub-c`). The launcher
runs `ted` on the launcher's process stack (D6), so `ted` sees the same
start stack as `blitz2` does today: the CLI's `cli_DefaultStack`, or the
process stack the Workbench gave from `blitz2.info`; `blitz2main` reads
the stack of the tool's icon by its name (`wa[0].wa_Name`), which is
still `blitz2`. #1267 (stack check against the task's bounds) and #1268
(direct mode on the idle part of the compiler's stack, "below the SP the
waiting compiler task recorded") hold unchanged: the compiler still
waits in `menu10` in the editor's process on that stack while the
program runs in its own process.

### D6. The launcher `blitz2`

A C program without libnix (`-nostartfiles -nostdlib`, its own entry
like `ab3cli`'s frame, one small assembler thunk in a `glue` file): it
opens `dos.library`, picks the program (D7), `LoadSeg`s it from
`Blitz2:`, calls its first hunk in its own process with the CLI
registers (d0/a0 = the argument line, unchanged; the stack size at
4(sp); `cli_Module` set while it runs), `UnLoadSeg`s it and returns its
return code. From the Workbench it does not touch the Workbench message:
the started program's libnix startup finds it at `pr_MsgPort` as if it
had been started itself, and replies it at its end; the launcher then
only calls `UnLoadSeg` (no `Wait`, so the `Forbid` of the reply holds
until the process ends). That is how the Kickstart 1.3 CLI runs a
command, and what `reqtrap` already does on 1.x (`tests/corpus/amiga/
reqtrap.c`: "loaded with LoadSeg and called in this process like the
1.3 CLI calls a command"). Size: a few hundred bytes (`hunkcheck` and a
size limit in the build, with broken input).

Alternatives: `Execute()` (on 1.3 needs `C:Run` and an output handle,
loses the Workbench project argument and the icon's stack), `CreateProc`
+ wait for an end message (a second process: the shell would wait on a
signal, the program's `Exit` and the Workbench message would need
forwarding: more code and more cases), `SystemTags`/`RunCommand`
(Kickstart 2.0 only). Whether loading into the same process counts as
one of the "Tricksereien" the user excluded is Q3.

### D7. Which program the launcher runs

From the Workbench: always `Blitz2:ted`. From the CLI: `Blitz2:ted`,
except when the first argument begins with `-`: then
`Blitz2:blitz2-compiler` with the same argument line. BB2 2.10's `blitz2`
takes at most a file name, so no 2.10 command line changes its meaning;
a file name beginning with `-` would have to be written as `./-name` or
quoted (named in the ReadMe). Q4.

### D8. `blitz2-compiler` and `blitz2-ab3`: one headless host

`ab3cli` already runs the compiler without a screen in BB2 mode: the
`edstub` frame (the services answered without a window), TED's core
(`fileio`, `tokit`: a source loaded and tokenised as TED does), `xtra`,
the job of `shared/ab3job` (decisions: architecture analysis, way 0+).
Today it is a second program that `blitz2-ab3` `LoadSeg`s through
`comdata`. The frame's services become an implementation of `b2host.h`
(`shared/edstub/` keeps the `comdata` binding for `tedstub` and the
original compilers, D10); `ab3cli`'s `main.c`/`hooks.c` become the
driver of a command-line run. Linked:

- `blitz2-compiler` = library + `ext_bb2.c` + headless host + driver;
  the command line of `shared/ab3job` without `-mode` (Q4); no
  `defaultdbug` load (only CREATE EXECUTABLE).
- `blitz2-ab3` = library + `ab3*.c` + the same host + driver;
  `PROGDIR:ab3cli` goes; its command line and results are unchanged
  (`ab3_cli`, `ab3_cli_prev`, the `tests/ab3` model cells, the oracle
  preset untouched).

With task 4.6 the driver (`climain.c`) is the master of the instance
(D1a, D4 steps 1-6, the headless editor's open/init/run/close in place
of `ed_init`/`ed_main`/`ed_exit`) and reports out of memory from the
returned status (D-040).

### D9. AB3 mode in the editor

`blitz2-ab3` without `-s` starts the editor today through `comdata`, a
requirement of `ab3-compat/command-line` ("The editor start stays
unchanged"). Without `comdata` it needs an editor with the AB3 compiler
linked in. Q7: (b) recommended, a second link of TED's objects with the
library and the AB3 modules as `ted-ab3`, which `blitz2-ab3` without
`-s` runs as the launcher runs `ted` (no spec change; costs a target and
the a4 area 79,468 → D2 must cover it).

### D10. Tests

- **Port cells** (cells `port` of the BASIC test model, corpus 339,
  `bug_orig` 2,941, `blitz2_*` about 1,950, `libs_emulator`, site
  examples, `compiler_prev` and the other prev comparisons): today
  `blitz2` with `blitz2:ted` = `tedstub`. New test-only program
  `tedstub-c` = library + `ext_bb2.c` + `tedstub`'s job logic as the
  host (job list, log lines, `defaults=`, `resident=`, `menu=`, `run=`,
  `bitmap=`, `progress=` kept; `progress=off` has no effect any more and
  is accepted). The runners start `tedstub-c JOBLIST` instead of
  `blitz2 JOBLIST`; expected data and logs unchanged. `tedstub.c` is
  split into the job logic (shared) and the binding (the `edstub` frame
  for the original compilers, the direct host for `tedstub-c`).
  Planning agent's choice: a test-only program rather than a job mode in
  the shipped `blitz2-compiler` (the job features are test machinery and
  would grow a shipped program).
  `Point: tedstub-c as a test-only program — L2 Possible / I2 Medium / E2 Reasoned → Plan`
- **Original cells** (`orig195`, `orig210`, `ref`, `orig-clib`, the
  recorded originals): unchanged, `tedstub` on the original interface.
- **The prev comparison across the switch**: the prev build of the
  commit before a group still has the old form. The runners pick the
  form by what the compiler directory holds (`tedstub-c` there: the new
  form; else `blitz2` + `tedstub`), so the comparison of the switching
  commit runs the old form for prev and the new one for the current
  build and must find every executable identical: the switch is checked
  by the comparison itself (rule 3).
  `Point: runners take both forms by the build directory — L2 Possible / I2 Medium / E2 Reasoned → Plan`
- **`ted_ab`**: the combinations C5 and Rc go (decision "plan first",
  rule (2)); R5 (original TED + blitz2 2.10, `originals`), Cc (TED-C with
  its compiler) and Pc (prev) stay; pairs `R5-Cc` and `Cc-Pc`. The five
  scripts with `@fixed-orig` pairs (`#1018 R5-C5 Rc-Cc` twice, `#376
  R5-C5 Rc-Cc`, `#980 R5-Rc Rc-Cc` twice) become `@fixed-orig #N R5-Cc`
  where the fix shows between original and TED-C, and lose the line where
  it showed only against the crossed combinations (#980: R5 and Cc are
  the same, the line goes); `ted_ab_lint` and the runner know only the
  remaining pairs; `PREV_INTENDED` keeps `ted_ab:CASE[:Cc-Pc]`.
- **TED bug-orig tests** (41, all fixed): `bug_orig_ID` (Cc) stays,
  `bug_orig_record_ID` (R5 against `ID.orig`) stays,
  `bug_orig_ID_originals` (C5 with the CD's libraries) goes, and the form
  `@fixed-orig #N Cc` (three scripts) loses its meaning (Q6).
- **Scripts that start TED alone** (`; @command ... blitz2:ted`, 22 in
  `tests/bug-orig/ted` and `tests/ted-ab`): in the port `ted` is the full
  program (version requester, libraries). They start `blitz2:blitz2`
  instead in both R5 and Cc, their allocation sizes are checked against
  the new start (D4), and their `ID.orig` recorded again from R5
  (`bug-orig-record`, needs the CD) where the full start changes the
  original's observation. Their expectations (the correct behaviour)
  stay.
  `Point: TED-alone scripts moved to the full start — L3 Likely / I2 Medium / E3 Proven → Plan`
  Group 4 found eleven scripts and the three `ted-wb-*` scripts that
  cannot keep this plan ("Findings", group 4); the user decided them in
  the entry "2026-12-06 The TED-alone bug-orig scripts under TED as
  master", (A) to (D), which task 4.3 carries.
- **`teddrive`, the release start tests**: they start `Blitz2:blitz2
  FILE`, now the launcher: unchanged scripts; the program runs in the
  same process, so `teddrive`'s window and task detection is
  unaffected. (`memdrv`, named here before, does not exist: the memory
  measurement of task 5.1 is made by hand.)
- **Host tests and checks**: the `blitz2` checks (`checklink-ks13`,
  `checkcore`, `toklist json --check`) move to the programs that link
  the library; TED's checks (`checklink.cmake` "no arithmetic helpers",
  the start layout) are replaced by `checklink-ks13` (TED now has libnix
  and opens what the compiler opens); `refcheck labels` and `refcheck
  data` (`ted_sym`) stay on the new `ted`.

### D11. Steps and byte identity

Every group is merged on its own, changes no result and leaves every
test green; the prev comparison of each group's last commit against the
commit before the group is its check (rule 3). The order puts the
test-harness switch (group 3) before TED's switch (group 4), so each is
compared against a prev build in which the other side is unchanged.

| Group | What | Programs that change | Effort |
|---|---|---|---|
| 1 | a4 area made to fit (D2), the budget check | `blitz2`, `ted`, `blitz2-ab3` | 1 task |
| 2 | static library, `b2api.h`/`b2host.h`, `main.c` split, symbol renames; `comdata` is the host implementation of `blitz2` and `blitz2-ab3` (D1, D3) | `blitz2`, `blitz2-ab3` | 2 tasks |
| 3 | headless host: `blitz2-compiler`, `blitz2-ab3` with `ab3cli` merged, `tedstub-c`; the port cells moved (D8, D10) | `blitz2-ab3`, new `blitz2-compiler`, `tedstub-c`; `ab3cli` removed | 3 tasks |
| 4 | `ted` with the library as the started program, the launcher, `comdata` removed from TED and the library, `ted_ab` C5/Rc and the TED scripts (D4-D7, D10), `ted-ab3` if Q7 (b); the handle API with the host as master and out of memory as a status (D1a, task 4.6) | `ted`, `blitz2`, `blitz2-compiler`, `blitz2-ab3`, `tedstub-c` | 3-4 tasks + 4.6 |
| 5 | integration: clean rebuild, `all`, `bug-orig`, `originals`, memory measurement, docs check | none | 1 task |

Effort: 10-11 implementer tasks, one after another (each group needs the
previous one), and four full acceptance runs (after groups 2, 3, 4 and
5; D-026: once per batch before a push; the batches are the groups
here because each changes every compiled result's path). Estimate
(E1): the size of the ab3-mode and acidlibs-on-demand groups so far, one
to two implementer runs per task plus the coordinator's checks.

### D12. Memory on the 1 MB A500 (derived)

Baseline: way 0 with acidlibs-on-demand, as projected by the analysis
(after start and load about 266 KB free, lowest point of the compile
about 30-35 KB, after CREATE EXECUTABLE about 113-118 KB; original 253 /
fits / 141).

| Item | Effect (KB) | Evidence |
|---|---|---|
| `comdata` code gone: TED's register adaptors and `callregs`, the compiler's `ed_*` wrappers and marker code | about -1.5 to -3 | E1 (guess from the sources' size) |
| TED under LTO with the compiler | about -2 to -5 | E1 (blitz2's LTO gain was 14.3 KB on 196 KB) |
| one program instead of two: one seglist, one libnix | below -0.5 | E2 |
| the launcher resident while TED runs | about +0.5 to +1 | E2 (D6: a few hundred bytes, plus its seglist) |
| option (A) of D2: buffers move from the data hunk to the heap or a bss hunk | 0 | E2 |
| option (B) of D2: code growth of absolute addressing | + the analyst's figure | report pending |
| `blitz2-compiler` | 0 (not loaded in an editor session) | E2 |

Result with (A): free memory about equal to way 0 (between about 1 KB
less and about 7 KB more), so the criterion ("at least as much free
memory as BB2 2.10", rule (1) of "Memory: criterion ...") is neither
reached nor missed by this change; its levers stay acidlibs-on-demand
and the library rounds. One new point: the code hunk of `ted` is one
block of about 185 KB (today 140 + 46 in two hunks); `LoadSeg` needs it
in one piece. On a 1 MB A500 after boot the largest free block is far
larger (E2: 512 KB slow memory, nearly free); group 5 measures it
(the largest free block, by hand: task 5.1).

### D13. Floppy layout (derived)

OFS DD floppy: 1,758 usable blocks of 488 data bytes; a file needs a
header block and one extension block per 72 data blocks beyond the
first 72. Figures: `ted` with the compiler about 248,000 bytes (today
170,996 + 77,132), launcher about 1,500, `acidlibs` 282,652, `deflibs`
55,824, `defaultdbug` about 32,800, icons 779, `LICENSE` 35,149,
`RUNTIME-LIBRARY-EXCEPTION` 1,805, ReadMe and the two scripts about
19,000:

| Contents | Blocks | Free |
|---|---|---|
| first-release's set with the three programs, without `blitz2-compiler` | about 1,425 | about 330 blocks (about 160 KB) |
| the same plus `blitz2-compiler` (about 195,000 bytes: `blitz2` + the headless loader of `ab3cli`, E1) | about 1,831 | does not fit (about 73 blocks short) |

The programs take about as many blocks as today's `blitz2` + `ted` (522
against 518). `blitz2-compiler` on the ADF does not fit unless something
else leaves it (Q5).

### D14. Other changes and running work (the order is the user's, Q1)

Files that this change and another open change both edit:

- `acidlibs-on-demand` (groups 2-7 stopped): `programs/blitz2/src/
  asmlibs.c`, `main.c` (`loadlibs`, `begin`), `programs/ted/src/mouse.c`
  (help), `shared/edstub/` (the option that turns the help entry off),
  `docs/ted/comdata.md`, `docs/architecture.md` 3.1/3.2. Its D6 (help
  call as a `comdata` entry, tasks 4.1-4.2) becomes `b2_helptext` of
  `b2api.h` called by TED's `help`; task 4.2's check "ted_ab_originals
  R5-Rc of 27-help unchanged" loses Rc. Groups 2, 3 and 6 are inside the
  compiler and independent of the boundary, but edit `asmlibs.c` and
  `main.c` that group 2 here splits.
- `first-release`: tasks 2.2 (inputs: `blitz2`, `ted`; plus
  `blitz2-compiler` per Q5), 2.3 (ReadMe: three programs, the command
  line), 2.6 (`$VER:` in three programs), 3.1 (file lists), 4.1-4.6
  (start through the launcher: scripts unchanged), 5.3 (the site page
  says "the release has no command-line compiler": no longer true);
  design D7 (contents), "Risks" (the floppy).
- `console-break-option`, `blitz-coverage`: `programs/blitz2/src/
  ab3main.c`, `ext.h`, `ext_bb2.c`, `main.h`, `shared/ab3job/` (group 3
  moves `ab3main.c`'s frame and merges `ab3cli`).
- `coverage-ted-libs`: `programs/ted/CMakeLists.txt`, TED's quit path
  and linker script (group 4 changes TED's start and link).
- `compiler-function-optimizer`: `programs/blitz2/src/main.c` (`menu1`;
  group 2 moves the menu callbacks), `ted_ab` cases (group 4 removes C5
  and Rc).
- `buffer-access-annotations`: `shared/edstub/` headers (group 3 splits
  the frame into services and binding).
- In progress: #1267 (stack check), #1268 (direct mode on the compiler
  stack), #1270 (empty direct-mode line): `main.c`, `stmts.c`,
  `glue_direct.c`, `exprtree.c`. Group 1 and group 2 start after these
  are merged.

## Risks / Trade-offs

- [The a4 area cannot be made to fit with option (A) and the reserve]
  → option (B) of D2; the build check of group 1 shows the margin before
  group 4 depends on it.
- [LTO across TED and the compiler changes behaviour that depended on
  separate programs (inline assembler, register stubs, `a4` loads in
  exec entries: `stopcode`, `directtrap`, the VBlank server)] → the exec
  entries keep `GLUE_LOAD_A4` (one a4 now) and stay outside LTO like
  `glue*.c` today; group 4's full run with `ted_ab`, the direct-mode
  tests of #1268/#1270 and STOP/PANIC (`run=...|PANIC` jobs).
- [The launcher on the Workbench: the program's libnix replies the
  Workbench message, the Workbench unloads the launcher's seglist; the
  launcher must not `Wait` after the call] → D6 (only `UnLoadSeg` and
  return); release start tests from the Workbench on the A500 (1.3) and
  the A1200 (3.1), `first-release` 4.2.
- [A TED test that injects an allocation failure hits another
  allocation after the new start] → D4 (original order kept, also with
  TED as master: steps 1-6; the instance allocates nothing, D1a); group 4
  runs every TED bug-orig test and `ted_ab`; a moved allocation is
  re-targeted in its script, not hidden.
- [The prev comparison cannot run across the switch] → D10 (both forms
  by the build directory), checked on the switching commits.
- [`ted` started alone is now the full program] → the experience of 2.10
  (`blitz2` starts the editor) holds; starting `ted` alone (2.10: the
  editor without the compiler) now gives BB2 with the compiler. Named in
  the ReadMe; it follows from the user's decision (TED with the compiler
  linked in).
- [A one-drive A500: one file more to load at start (the launcher)] →
  under 1 s (E1: 1.5 KB at about 10 KB/s).
- [The work delays acidlibs-on-demand and the release] → Q1.

## Migration Plan

Groups 1 to 5 in order, each merged and checked on its own (D11). A
group that fails its prev comparison is not merged. Rollback: revert the
group's commits; no file format, no result and no saved file changes, so
no user data depends on a group.

## Questions for the user (Decide)

Answered by the user on 2026-12-06 (rounds/first-release, entries
"compiler-static-library: Q1, Q3, Q5, Q7" and "... Q4, Q6"): Q1 (a),
Q3 (a), Q4 (a), Q5 (a), Q6 (a), Q7 (a). D2: option (A), keep -fbaserel
and move data (after tasks/baserel-data-analysis.md; zero-initialised
buffers of 256 bytes or more as `__far` bss first). The options are kept
below for the reasoning.

Planning agent's recommendations; the coordinator brings them to the
user with the open-questions file of the round.

**Q1. Timing and order with acidlibs-on-demand and first-release.**
(a) before 2.10-c1: this change first (groups 1-5), then
acidlibs-on-demand groups 2-7 with D6 as a direct call, then the
packaging of first-release on the three programs; (b) after 2.10-c1:
acidlibs-on-demand and first-release on today's structure, this change
after the release (D6 built as a `comdata` entry and redone, the
packaging and start tests adapted again, c1's users install a different
set of files with c2); (c) interleaved: acidlibs-on-demand groups 2, 3,
6 now (inside the compiler), then this change, then group 4 and
first-release. Recommendation (a): no work is done twice, the release
ships the structure the user wants; it delays the release by the 10-11
tasks of D11.
`Point: order (a) — L2 Possible / I4 High / E2 Reasoned → Decide`

**Q2.** (none: D2 is a Plan choice that waits for the analyst's report;
it becomes a question only in the case D2 names.)

**Q3. The launcher's mechanism.** "Keine Tricksereien": does loading the
program into the launcher's process count as a trick? (a) `LoadSeg` +
call in the launcher's process, as the 1.3 CLI and `reqtrap` do (D6;
recommended: Kickstart 1.3, Workbench argument and the icon's stack kept,
the smallest launcher); (b) a second process (`CreateProc`) and a wait
for its end (more code; the Workbench message and the stack must be
handed over); (c) `Execute`/`SystemTags` (needs `C:Run` on 1.3, loses
the Workbench argument; Kickstart 2.0 for `SystemTags`).
`Point: launcher (a) — L2 Possible / I3 Observable / E2 Reasoned → Decide`
(step 2 as well: whether the recorded quote covers the mechanism is a
reading of it.)

**Q4. The command line of `blitz2-compiler` and the launcher's rule.**
(a) `blitz2-ab3`'s syntax without `-mode` (`-s/-source`, `-e/-exe`,
`-r`, `-w`, `-werr`, `-h`), the launcher passes a line whose first
argument begins with `-` to it (recommended: one syntax for both
command-line compilers, documented in `ab3-compat/command-line`, and no
2.10 command line changes its meaning); (b) positional `SOURCE EXE`
(shorter; a second syntax beside `blitz2-ab3`'s; the launcher cannot
tell `blitz2 a b` from a 2.10 start with a name containing blanks); (c)
the launcher never runs the compiler, `blitz2-compiler` is only started
by name.
`Point: syntax (a) — L2 Possible / I3 Observable / E2 Reasoned → Decide`

**Q5. `blitz2-compiler` on the ADF?** (a) in the LHA only (recommended:
it does not fit on the ADF with first-release's set, D13; the floppy user
compiles from the editor as in 2.10); (b) a second ADF with
`blitz2-compiler` (one more package, its checks); (c) on the ADF instead
of `defaultdbug` (Q1 of first-release put the debugger module on the
disk: not recommended).
`Point: LHA only — L2 Possible / I3 Observable / E2 Reasoned → Decide`

**Q6. The TED bug-orig tests' C5 runs.** The decision removes the crossed
pairings of `ted_ab`; the TED bug-orig tests use the same C5 in
`bug_orig_ID_originals` (41 tests) and in the form `@fixed-orig #N Cc`
(three). (a) remove them the same way: R5 against `ID.orig`
(`bug_orig_record_ID`) and Cc stay, a future open TED bug runs on Cc
(recommended: TED-C cannot run under blitz2 2.10 any more, and the R5
record keeps the original's side); (b) keep a C5 by keeping TED's old
entry as test-only code (contradicts "comdata removed").
`Point: (a) — L1 Unlikely / I2 Medium / E2 Reasoned → Decide`
(step 2: the decision was given for `ted_ab`; extending it is the user's.)

**Q7. AB3 mode in the editor.** `ab3-compat/command-line` requires
`blitz2-ab3` without `-s` to start the editor like `blitz2`. (a) drop it:
`blitz2-ab3` is a command-line compiler only, the requirement is removed
(no AB3 mode in TED; no test drives it today); (b) `ted-ab3` (TED with
the library and the AB3 modules), run by `blitz2-ab3` without `-s` as the
launcher runs `ted` (recommended: the requirement holds, one more target
outside the release; the a4 area of 79,468 bytes must then fit, D2); (c)
keep `comdata` for `blitz2-ab3` only (contradicts the decision).
`Point: (b) — L2 Possible / I4 High / E2 Reasoned → Decide`
With (a), a delta removing the requirement is added to this change.

## Contradictions (rule 2, named, not resolved)

- `ab3-compat/command-line`, "The editor start stays unchanged", against
  "comdata removed": Q7.
- `compiler/compile-progress` requires TED-C to keep the original
  interface for the original compiler and the marker negotiation; the
  decision removes both: the spec delta removes them (follows the
  decision).
- `first-release` task 5.3 and its design say the release has no
  command-line compiler; the decision ships three programs.
- `acidlibs-on-demand` D6 and tasks 4.1-4.2 (a `comdata` entry) against
  "comdata removed": redesigned there as a direct call (D14).
- The TED bug-orig tests' C5 runs are outside the case of the `ted_ab`
  decision: Q6.
- `testing/test-model`'s Purpose names "C5 in `originals`" for TED's
  fixed tests: a Purpose is not changed by a delta; the archive step
  edits it (tasks.md, "Workflow follow-up").

## Findings of the implementation

Group 1 (task 1.1, D2 option (A)), measured on 841e9cfc6:

- Step 1 alone suffices: `FAR_BSS` (`__far`) on the zero-initialised
  buffers of 256 bytes or more (blitz2: `arena`, `foldnotes`, `optssave`,
  `p5stk`, `resbuff`, `asmpnts`, `xpathname`, `p5mk`, `namebuff`,
  `varcode`, `varcode2`, `pendrelocs`; ted: `scdata`, `litbuffmark`)
  takes the a4 areas (`___data_size` of the maps) from blitz2 38,284 +
  ted 27,544 = 65,828 to 25,476 + 26,808 = 52,284 bytes (limit with the
  reserve 61,438); blitz2-ab3 51,932 to 39,124. No `const` and no far
  data was needed; `tokimg`, `compilerlibs`, `fq` stay in the area.
- `varcode`/`varcode2` occupy nothing in the LTO link (LTO drops them;
  their symbols land in `.text`); the move is kept for the non-LTO
  builds. The analysis' non-LTO sum 13,324 is 12,812 in the LTO link.
- gcc (AmigaDev 16.2-rc27) warns "ignoring attributes applied to 'struct
  Screen' after definition" for `__far` on an object of an already
  defined struct type, and still places and addresses it far; `scdata`
  switches off `-Wattributes` around its two declarations (a possible
  toolchain report).
- The check (`cmake/check-a4-area.cmake`) runs after the link of `ted`,
  which now depends on `blitz2` and relinks after every link of it
  (LINK_DEPENDS on the program), so it always sees both current maps;
  `blitz2-ab3` is checked alone. TED's `checkdata.tsv` lists none of the
  moved symbols: unchanged.
- One result changed: `tests/blitz2/expr-limits` `minus64.bas` (64 times
  `-(`) ends with "Precedence Stack Overflow" (the original's message)
  instead of "Expression too Complex": its stack need was 40 bytes above
  the bound of the stack check (29,192 against 29,152, main.c
  COMPILERSTACK) and is below it with the smaller frames of this build.
  The case sits on the bound and will flip again with groups 2-4; named
  with `PREV_INTENDED=blitz2_expr_limits_prev:expr-limits/minus64.bas`.

Group 2 (task 2.1, D3, D5), measured on 30b323aa8:

- `begin()` is split as D1 describes (before and after the editor's main
  loop), and the editor's load stays in the program as task 2.1 says:
  `b2_start` does everything up to the main loop and calls the host's
  `ed_init` where blitz2.s loads `blitz2:ted` (after the macro buffer,
  before the version requester); `b2_end` releases from where
  `b2_start` came (a stage instead of the goto ladder) and calls the
  host's `ed_exit` where blitz2.s unloads the editor (fail3). So the
  order of the start (D4) and of the cleanup stays the original's for
  every host; TED (group 4) implements `ed_init` with its init and
  `ed_exit` empty. The program calls the editor's main loop between
  `b2_start` and `b2_end` (`ed_main`). The literal reading of task 2.1
  (`b2_start` only up to the load) would leave the version requester,
  `makelibs` ... `defaultdbug` to each host; not taken (the user's choice
  of 2026-12-06, rounds/first-release/decisions.md). Its lifecycle part
  (`ed_init`/`ed_exit` inside `b2_start`/`b2_end`) is superseded by the
  entry "Compiler instances: handle API and TED as master now, context
  later"; task 4.6 replaces it (D1a, D4).
- `b2_runonstack(fn, arg, fromcli)`: `fromcli` replaces main's `argc`
  (the CLI stack or the Workbench process's). `blitz2main` and `main`
  are in `src/progmain.c`, linked by `blitz2` and `blitz2-ab3`.
- The toolchain file's platform defines no `WHOLE_ARCHIVE` feature of
  `$<LINK_LIBRARY>`; `programs/blitz2/CMakeLists.txt` defines GNU ld's.
  `CMAKE_AR` is already the toolchain's `gcc-ar`.
- a4 areas: blitz2 25,476 -> 25,480, blitz2-ab3 39,124 -> 39,128; the
  prev comparison (`_prev`, `ab3_cli_N`, 727 tests) identical, also
  `blitz2_expr_limits_prev` (minus64 unchanged).

Group 2 (task 2.2, D1, D4):

- `b2api.h`: `b2_runonstack`, `b2_start`, `b2_end`, `b2_menu(item,
  first, numlines)` (returns menuret), `b2_loadxtra(fh)`,
  `b2_savextra(fh)`, `b2_toklist()`, `b2_menus`, `b2_chars`.
  `b2host.h`: `ed_init`, `ed_exit`, `ed_main(file)` (the session; the
  program calls `ed_main`), the data `IntuitionBase`, `ed_screen`,
  `ed_window`, `ed_reqwindow`, and the services (`ed_openreq` ...
  `ed_pointeron`, `ed_sleepon`, `ed_progress`, `ed_nomem`). Not given:
  `combitmap` and the bitmap row size (not used since #980), colours
  (the compiler reads none).
- `src/comhost.c` (blitz2, blitz2-ab3; `-fno-lto` like the glue, for its
  entry stubs) holds `edstruct`, `REGSTUB(menu/loadxtra/savextra)`, the
  `CD_*` offsets and the `callregs` wrappers. The marks of TED-C's
  additions stay a matter of this host while C5 and Rc exist: it asks
  for failing requesters in `ed_init`, `ed_progress` does nothing
  without 'TEDp'. `ed_hasnomem` stays in `b2host.h` (parse.c chooses
  TED's alert or the error requester by it) until the comdata host
  goes (group 4: always TRUE).
- The 20 symbols: `IntuitionBase` is the host's (defined in
  `comhost.c`, the library uses it); `callregs` stays the library's
  (`glue.c`), TED's copy goes in group 4; `progfile` and `wbmess` are
  static in `progmain.c`; `pointeron`/`sleepon` are the services
  `ed_pointeron`/`ed_sleepon`; the other 14 are renamed on the compiler
  side with the prefix `b2` (`b2undobuffer`, `b2menu1`, `b2menu4`,
  `b2returncode`, `b2us`, `b2defname`, `b2donew`, `b2doread`,
  `b2findtoke`, `b2firstitem`, `b2numlines`, `b2thisitem`, `b2flash`,
  `b2tokeerr`; comments naming the blitz2.s labels unchanged). Checked
  with `nm` of the non-LTO objects: of the 20 only `callregs` and
  `IntuitionBase` are defined.
- Programs: blitz2 text 141,436 -> 141,840 (+404, the wrappers no
  longer inlined by LTO), blitz2-ab3 162,028 -> 162,376; a4 areas
  25,480 (blitz2, unchanged) and 39,128 -> 39,136 (blitz2-ab3).
  Prev comparison (`_prev`, `ab3_cli_N`), `ted_ab` and
  `ted_ab_originals` (C5 and Rc included) identical.

Group 3 (task 3.3, D10), measured on 8a84c2eb8 with the prev build of
30b323aa8 (the old form):

- `shared/edstub` is split into the services (`services.c`: b2host.h
  without a screen, the log, the racing stripe) and two bindings:
  `comdata.c` + `start.c` (the load file `blitz2:ted`, for `tedstub` with
  the original compilers and TED's oracle) and `direct.c` (`ed_init`,
  `ed_main`, `ed_exit` of b2host.h and the compiler's calls through
  b2api.h; an abort leaves the job by `longjmp` where the comdata binding
  drops the stack). `tedstub.c` is the job logic on either binding
  (`edstub_menu`, `edstub_loadxtra`, `edstub_savextra`,
  `edstub_tokens`); `tedstub-c` = `progmain.c` + library + `ext_bb2.c` +
  the services + `direct.c` + `tedstub.c`, built next to `blitz2`.
- Not in D10, needed: `tedstub-ab3` (the same with the AB3 modules), next
  to `blitz2-ab3`. `ab3_bb2_equivalence(_runerr)` compiles every source
  through `blitz2-ab3` + `tedstub`; once `blitz2-ab3` has no comdata host
  (task 3.1) that needs a direct form of `blitz2-ab3` too.
- The form is chosen in `corpusrun` (`corpus_direct`): `tedstub-c`
  (`tedstub-ab3`) next to the configuration's `blitz2` (`blitz2-ab3`) and
  `tedstub` as `ted=` -> that program is staged as `blitz2:blitz2` and no
  `blitz2:ted`. Staged under the name `blitz2` so that the scripts
  (`wrap=`, `inject`, `wbrun` with `blitz2:blitz2.info`, the stack from
  the tool's icon by `wa[0].wa_Name`) stay as they are; the command is
  `tedstub-c JOBLIST` under that name. All runners go through it (the
  model's cells, the corpus passes, `libs_emulator`, the site examples,
  `compiler_prev`, `corpus_cd*` through `corpusrun cd`).
- A pass that removes `blitz2:ted` keeps the old form:
  `compiler-wbexit-returncode` (#22) makes the start fail by removing the
  editor, which the direct form does not load. Group 4 (the launcher)
  has to give that test another way to fail the start.
- `progress=off` has no effect in `tedstub-c` (D10): the job j000 of
  `compiler-racing-stripe-wide` (#980), before `progress=on`, now gets the
  progress calls too; its port expectation for j000 is that of j001 (the
  original's deviation unchanged).
- `ed_hasnomem` of the headless services is FALSE (the comdata frame has
  no 'TEDm'), so out of memory stays the compiler's error requester as
  in the old form.
- Prev comparison: `ctest --preset emulator` (2,989 tests, the `_prev`
  ones among them) all passed with the prev build of the old form; no
  `PREV_INTENDED`.

Group 3 (task 3.1, D8):

- `ab3cli`'s `main.c`/`hooks.c` are the run of a command line in
  `programs/blitz2/src/`: `clirun.c` (the job: loading, options, compile,
  console, return code), `clihooks.c` (TED's core without a screen),
  `climain.c` (`main`: the program's `cli_args`, the stack, `b2_start`,
  `ed_main`, `b2_end`), `clijob.c` (the job and the console warnings of
  `-w`/`-werr`, also in `tedstub-ab3`); `tedcore` is linked in front of
  libnix13. The parts only AB3 mode has (AmiBlitz3's tokeniser for a
  text main source and text includes, the options of the embedded
  header, the note on an `.xtra` in AmiBlitz3's format) are in
  `ab3cli.c` behind new points of `ext.h` (`ext_cliload`,
  `ext_clioptions`, `ext_clitokfile`, `ext_clidone`; `ext_bb2.c`:
  TED's way). The job's `tokfile` is a C function pointer now (no
  register call). `ext_cmdline`, `ext_editor`, `ext_editorarg` are gone
  (`progmain.c` has no command line, `comhost.c` loads `blitz2:ted`
  only); `PROGDIR:ab3cli`, the target and `cmake/baserel-nostart.ld`
  are gone; `bug_port_963_ab3cli` (lsclear of ab3cli, #963) has no
  subject any more and goes, the checker and its self tests stay.
- `blitz2-ab3` without options (and from the Workbench) has no editor
  to start: it prints "no source given (-s)" and the usage, return code
  20 (Q7 (a)). The requirement "The editor start stays unchanged" of
  `ab3-compat/command-line` is removed only by task 4.4 (a); until then
  it is not met. The usage's last line ("Without options blitz2-ab3
  starts the editor like blitz2.") is left as it is: changing it changes
  the console output of the case `warn_unknown` against the prev build
  (`ab3_cli_prev`), which this group may not; it goes with 4.4.
- The console output of every `ab3_cli` case is the same as prev's; the
  only text changed is the message of a start that fails before the run
  ("the compiler did not start", without `PROGDIR:ab3cli`), which no
  case reaches.

Group 3 (task 3.2, D8, Q4 (a)):

- `blitz2-compiler` = `climain.c` + the run + `compargs.c` (its command
  line: `ab3args_parse_bb2`, the usage `ab3args_usage_bb2`; `-mode` is
  refused as AmiBlitz3's other options are; every argument error prints
  the message and the usage) + `clijob.c` + `ext_bb2.c` + shared/xtra
  (for `-r`) + the headless editor. The warnings of the console
  (`ext_warnsets`, `ext_warning`) are its own (`compargs.c`), so
  `ext_bb2.c`'s two editor ones moved to `ext_bb2ed.c` (blitz2,
  tedstub-c). No `defaultdbug`: `b2_start(stack, debugger)` got the
  argument (FALSE for blitz2-compiler; blitz2-ab3 keeps loading it).
- A warning or error inside an include is printed at the main source's
  line until task 4.7 (blitz2-ab3 places it in the include by AB3 mode's line count,
  `ab3inc.c`, which blitz2-compiler does not link).
- Tests (`tests/blitz2/compiler-cli/`, `blitz2_compiler_cli`, label
  emulator): one session, the spec's scenarios, the executables of the
  command line against `tedstub-c`'s CREATE EXECUTABLE (a tokenised
  source with its `.xtra`; an ASCII source with `-r` against its tedsrc
  tokenisation with `runerr=off`; `-r` against an `.xtra` without
  runtime error checking, the same source without `-r` differs); each
  error case has a twin with the input without the error
  (`blitz2_compiler_cli_broken_*`), and so has the comparison.

Group 4 (tasks 4.1-4.5):

- `ted` is linked by `blitz2_program` (programs/blitz2/CMakeLists.txt) like
  the compiler programs: `progmain.c`, `ext_bb2.c`, `ext_bb2ed.c`, TED's
  objects (`tedobj`, without link-time optimisation: the glue's
  assembler, and the data that `refcheck data` checks by name on
  `ted.sym`), `tedcore` whole, the library whole, libnix13 and libgcc.
  `blitz2_program` got the option `SYMBOLS` for `ted.sym` (the same link
  with its symbol table, without the checks). The header search path of
  TED's objects has `programs/blitz2/src` last (both directories have
  `main.h`, `glue.h`, `structs.h`, `data.h`).
- TED's start: `ed_init` is `outside` (ted.s:24) without `dosopen`
  (libnix's), `ed_main` is `.tomain` with the teardown, `ed_exit` empty
  (blitz2.s fail3 unloads the editor; TED's teardown is the end of
  `ed_main` or of a failed `ed_init`). The fail chain is one function
  (`tedend`, from the stage reached) shared by both. `b2_start` never
  fails after `ed_init` succeeded, so `ed_main` always follows a
  successful `ed_init`. The core variables `loadxtra`, `savextra`,
  `menurout` hold the addresses of `b2_loadxtra`, `b2_savextra`,
  `b2_menu` (they mark that there is a compiler; core/loadsave.c tests
  them), `cleanup` is 0 (blitz2's edstruct has none). `extalloc`
  (comdata+88) and `callregs` are gone from TED; `doclean` does nothing.
- The services (`programs/ted/src/host.c`): what TED's register entries
  returned to blitz2-c; a requester window that cannot be opened is the
  alert and FALSE (#1008: blitz2-c always announced `reqfail`), the error
  requester the alert. `ed_hasnomem` stays in b2host.h (TRUE for TED,
  FALSE for the headless editor): without it the headless editor would
  report out of memory through `ed_nomem` after the cleanup instead of
  `ed_error` at once, and its logs would change (the case
  `compiler-macrobuff-nomem` expects "XTRAERR Out of Memory"). Only the
  comdata host of the library (`comhost.c`) goes.
- Programs (text/data/bss): `ted` 45,692/26,808/740 -> 184,276/51,908/
  13,552 (the compiler 141,800/25,484/12,812 was `blitz2`); the a4 area
  52,292 (blitz2 + ted) -> 51,908. TED's own objects are not under LTO
  (D12 counted 2-5 KB from it): a possible follow-up, it needs
  `refcheck data` on symbols LTO may rename or drop.
- The launcher (task 4.2) is 692 bytes (code 524, bss 12); its checks
  after every link: `hunkcheck start` (0:2f2f0004, the entry's first
  instruction), `layout code,bss`, `stored`, and `cmake/check-size.cmake`
  (1,024 bytes), each with a test on `ted` as broken input. What read
  the compiler's token list from `blitz2` (bbsrc tokens, tedsrc detok
  --blitz2) reads `blitz2-compiler` (the same list). The keyword check
  runs after the link of `blitz2-compiler`.
- `compiler-wbexit-returncode` (#22) makes the start fail by
  `inject openlibfail=mathffp.library` (the first open of the start in
  every compiler); corpusrun has no old form for port compilers any more.
- The TED scripts that started TED alone (task 4.3): nine start
  `blitz2:blitz2` with R5's observation unchanged (no ID.orig recorded
  again, no filter re-targeted). Eleven cannot keep their expectation
  under the full program and stay open (a decision for the user):
  #354 and #362 need tokenise off (under blitz2 TED tokenises; the
  options requester can switch it off), #1006, #361 and #1009
  (fileopen2-outmem-freed) save tokenised text, #1009
  (fileopen2-outmem-end), #1007, #370 (two) expect TED's return code -1,
  which the program does not return (the compiler's b2_end decides, as
  blitz2 2.10 ignored TED's), #359 and #357 do not show the original's
  bug under blitz2 2.10 (R5). The three ted-wb-* scripts copy
  blitz2:ted and start it by wbrun: in the port that is the full program.
- `blitz2-ab3`'s usage ends with "blitz2-ab3 only compiles; the editor
  is started with blitz2." (task 4.4, Q7 (a)):
  `PREV_INTENDED=ab3_cli_prev:warn_unknown`.

After group 4's report (decisions of 2026-12-06: "Compiler instances:
handle API and TED as master now, context later", "The TED-alone
bug-orig scripts under TED as master", D-040):

- `b2api.h`/`b2host.h` as built (groups 2-4, above) are revised by task
  4.6 (D1a): the handle, the host as master, `ed_init`, `ed_exit`,
  `ed_main`, `ed_hasnomem` and `ed_nomem` gone, out of memory returned
  as `B2_NOMEM`. The two `ed_hasnomem` notes above (group 2, task 2.2;
  group 4, the services) describe the state before 4.6: the headless
  editor keeps its error text by writing it from the status, not by
  `ed_hasnomem`.
- The eleven scripts and the three `ted-wb-*` scripts of task 4.3 follow
  the decisions (A) to (D) of "The TED-alone bug-orig scripts under TED
  as master"; the return code of (A) is set by the master's sequence
  (D4) in task 4.6.

Group 4 (task 4.6, D1a, D4), on 45bd17c34 (commit 3917d4654):

- `b2api.h` as D1a: `b2_create(stack)`, `b2_load`, `b2_ready(debugger)`,
  `b2_destroy`, `b2_menu(h, item, first, numlines, &menuret)`,
  `b2_loadxtra(h, fh)` (status), `b2_savextra(h, fh)`, `b2_toklist(h)`;
  `B2STATUS` is `B2_OK`/`B2_NOMEM`. The instance is a static `struct b2`
  in main.c (the stage reached, the version requester's flag); a failed
  `b2_create` releases what it got itself (the same cleanup as
  `b2_destroy`, `b2_release`) and returns NULL. `b2host.h` lost `ed_init`,
  `ed_exit`, `ed_main`, `ed_hasnomem`, `ed_nomem`; `nm` of
  `libblitz2_core.a`: none of them referenced.
- The master: `progmain.c` keeps `main` and `blitz2main` (the arguments,
  the stack) and calls the host's `prog_session(stack, file)` (new header
  `progmain.h`): TED's in `programs/ted/src/main.c` (D4 steps 1-6, TED's
  init `outside` and `.tomain` static there; the handle in `tedb2` for
  the COMPILER menu and the .xtra callbacks), the headless editor's in
  `shared/edstub/direct.c` (`edstub_session`, also called by `climain.c`).
  The return code of `ted`: `returncode ? returncode : b2_destroy's`
  (decision "The TED-alone bug-orig scripts under TED as master", (A)).
- Out of memory: `err` with `nomemtext` only makes the status pending;
  `nomemshow` is `nomemstatus` (returns and clears it). TED calls
  `doalert` on `B2_NOMEM` after `b2_load`, `b2_menu` (extmenu) and
  `b2_loadxtra` (glue.c), at the moments of before. The headless binding
  (`direct.c`) turns `B2_NOMEM` into `ed_error("Out of Memory")`, so the
  programs' error hooks (clirun.c: during a menu item the error with the
  line of menuret, else a set-up error; tedstub: `ERROR`/`XTRAERR`) write
  what they wrote before; no log line moved in the tests run. The text
  comes later than before for an `err(nomemtext)` (after the compile's
  cleanup instead of inside `err`); the hooks only keep it during a menu
  item, so no output changes.
- Order: the headless editor's frame is closed before `b2_destroy`
  (before: `ed_exit` between `freelibs` and `freeallox`); TED's teardown
  was already before the cleanup (its `ed_exit` was empty).
- The new `blitz2_compiler_cli` case `oom` (and `_broken_oom`) runs
  `blitz2-compiler` under inject (`allocfail=211-211/1`: the text of a
  macro of the tokenised include `oominc.bb2`; a macro of the main source
  is not copied, and TED lines are at most 128 characters, so the macro
  has two lines): "oom.bas:6: Out of Memory", inject's `rc=10`, no
  executable. The line is the `Include`'s (blitz2-compiler places a
  message inside an include at the main source's line; the enhancement
  issue of "#1217 and #1176 inside F rows; include lines of
  blitz2-compiler", (2)). `compiler-cli.cmake` got the fourth field WRAP
  of a case (`@INJECT@`), not used by the twin.

Group 4 (task 4.3, D10; decision "The TED-alone bug-orig scripts under
TED as master", (A) to (D)):

- The crossed combinations, the pairs and the five `@fixed-orig` lines
  were done before (9a9850ceb), the nine scripts that keep R5's
  observation too (fb255653c); what 4.3 still had were the eleven and the
  three `ted-wb-*` scripts.
- (A): with the return code of task 4.6 the five scripts pass with their
  expectations under `blitz2:blitz2` (the version requester answered
  first); re-derived: `ted-outmem-memstack-zero` "13 allocations left,
  872 bytes" (was 2, 302 under TED alone). The 11 beyond the two of every
  run are the COMPILER menu (30 bytes and 10 items of 54), which the out
  of memory path of the start file in `.tomain` (the frame `loadjb`) does
  not free (`endfree` frees it on the other ways out); under TED alone it
  was the 30-byte menu alone, counted in the old figure. A port defect of
  the #370 fix (#1279: fixed afterwards, `endfree` on that path; the
  figure is 2 allocations, 302 bytes again). `ted-screenopen2-ignored`
  keeps "2 allocations left, 302 bytes" (now 10 and 292 bytes).
  `ted-screenopen2-label-blitz2` (#1007, already under blitz2) expected
  `rc=0` (blitz2 2.10 ignored TED's code); by (A) the program returns
  TED's -1: its expectation is `rc=-1`.
- (B): teddrive has no click; its new command `toggle ID` flips a toggle
  gadget's `GFLG_SELECTED` and sends the GADGETUP (lint and
  `test_tedab` know it). Loaded with tokenise on, tokit clears bit 7 of
  the text, so #354 and #362 start without a file, switch Tokenise off in
  DEFAULTS and then Open the file; their expectations are unchanged.
- (C): the saved files are expected as TED saves them tokenised: lines
  ending in a 0 byte (`a\0`, `ab\0`, `q\0`).
- (D): #359's script and `ID.orig` are removed (the row in
  `docs/ted/deviations.md` says the case is not reachable in the port).
  #387, #388, #389 copy `blitz2:blitz2` (in R5 the CD's blitz2 2.10,
  which loads the original TED) into `work/` and start it by wbrun, with
  `blitz2.info`; #388 stays without a project (its bug needs none, a
  project hides it) - a reading of "with the project" named in the
  report. The script is the same in both combinations: R5's comparison
  is the original TED under the original blitz2.
- `ID.orig` recorded again (`bug-orig-record`, two agreeing runs each),
  where R5's observation changed under `blitz2:blitz2`:
  `ted-fail-returncode-lost` (OK -> CRASH: blitz2 2.10 jumps through
  what TED's failed start left), `ted-fileopen2-outmem-end` and
  `ted-wb-info-progfile` (the failing step two later: the version
  requester), `ted-freeupa5-allocnull-dangling` (TIMEOUT -> OK with the
  empty file saved), `ted-outmem-memstack-zero` (the re-derived figure in
  the problem line), `ted-wb-info-shortread` (the icon's name).
  `ted-freeonly-allocnull-dangling`'s compare run once observed HALT
  instead of OK; the recording (two runs) and the next compare run gave
  OK: its file is unchanged.

Group 4 (task 4.7, #1276, #1281; decisions "#1217 and #1176 inside F
rows; include lines of blitz2-compiler" (2) and "#1276: text includes,
the shared module, a task of compiler-static-library"):

- `programs/blitz2/src/cliinc.c` (linked by `blitz2-compiler`): the
  table of the open includes and `ext_readinc`, `ext_incline`,
  `ext_incdone`, `ext_errpos` of `ab3inc.c`, with `clijob` in place of
  `ab3job`; `cli_incopen`, `cli_inctext`, `cli_incplace` (`clirun.h`).
  `compargs.c` has `ext_incopen` (the slot; text by the contents,
  `xtra_detect` of the first `INCLEN` bytes: anything but TED's
  tokenised form and BB22 is tokenised through the job's `tokfile`) and
  places a warning with `cli_incplace`. `ext_bb2.c`'s five empty include
  points moved to `ext_bb2ed.c` (TED, `tedstub-c`), which already held
  the editor's two warning points; no new file, no CMake change for the
  editor programs.
- `ab3inc.c` on the module (decision "Task 4.7: ab3inc.c on the shared
  module; extension marks", (1), which takes precedence over
  ab3-switch-off D1's "no accessor in `ab3inc.c`" for this point): its
  copy of the counting went; its `ext_incopen` calls `cli_incopen` and
  `cli_inctext`, `ab3_incplace` and `ab3_incheaderline` call
  `cli_incplace` and `cli_incheaderline` (the header lines of AB3 mode,
  `hdr`, are kept in `cliinc.c`'s table); `cliinc` is in
  `BLITZ2_AB3_SOURCES`. Checked: `blitz2-ab3` and `tedstub-ab3` build
  with `-DBLITZ2_AB3=ON` without warnings (no AB3 tests run, AB3 mode is
  out of build). The five include points stay real points of `ext.h`.
- Out of memory inside an include gets the include's place through
  `ext_errpos` (D1a): the case `oom` now shows `oominc.bb2:4: Out of
  Memory` (the `End Macro` line of the include) instead of the
  `Include` line `oom.bas:6`; its expectation changed with the commit.
- Tests (`blitz2_compiler_cli`, each with its twin
  `blitz2_compiler_cli_broken_NAME`, the twin compiling `ok.bas`):
  `incerr`, `incwarn` (`-r`), `incnest` (the error in the inner
  include), `incnest_out` (the error in the outer include after the
  inner one ended; the inner one's warning first), `inctext_err`,
  `inctext_warn` (`-r`; SAME `inctext_warn=incwarn`: a text include
  compiles to the executable of the same file tokenised; without `-r`
  the executables differ by the debugger's line addresses).
  The harness has no `ID.test.toml`: the key `extension = 1276` /
  `1281` of the task and the original's behaviour (its declared
  deviation) are written in each source's header and in `cases.txt`,
  no marker for fix-scope (decision "Task 4.7: ab3inc.c on the shared
  module; extension marks", (2)).
- The cases ab3-switch-off group 1 left open: `warn-datafrac-inc`
  (model) is covered by `incwarn` (tokenised) and `inctext_warn` (text,
  as the model's include); `inctext_bb2` (cli) by `inctext_err` and
  `inctext_warn` for the text include itself - its AmiBlitz3 embedded
  header in the include is AB3 data and not covered (`blitz2-compiler`
  reads such a header as comment lines, no header-line count);
  `incother_bb2` (cli, a tokenised include with AmiBlitz3's `.xtra`) is
  not covered: `blitz2-compiler` does not judge the mode of a tokenised
  include, as the editor does not (the decision's C2: no AB3 check).
- Programs that change: `blitz2-compiler` (new code; `blitz2-ab3` and
  `tedstub-ab3` with AB3 on, the code moved), `ted` and
  `tedstub-c` (the points moved from `ext_bb2.c` to `ext_bb2ed.c`, same
  code). No result of rule 3 changes.
