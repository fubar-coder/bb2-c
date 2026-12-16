# Design

## Context

See proposal.md, "Why". State on 12011592b:

- The library calls 19 `ed_*` services at about 60 places. Eight requesters:
  `optreq`, `argreq`, `calcreq`, `typereq` (`data.c`), `optreq2` (layout in
  `data.c`, loop in `stmts.c runerropts`), `verreq`, `nomemreq` (`main.c`),
  `stopreq` (`compile.c`).
- The option gadgets are the option storage. The code generator reads
  `optreqga9/10/15/16.Flags` and `optreq2ga1/3/4.Flags` directly
  (`asmlibs.c`, `compile.c`, `stmts.c`, `eval.c`, `libcall.c`, `parse.c`),
  the buffer sizes are macros on `optreqsg1..6.LongInt` (`data.h`).
  `.xtra` stores these words raw (`optspnts`, `data.c`).
- STOP/PANIC: the library installs an exec exception on the signal of the
  requester window's UserPort (`openstopreq`, `stopcode_c`); `chkrealstop`
  then asks the editor for the gadget.
- "Not Enough Object Memory" is asked in the middle of `compile()`; the
  answer "make smallest" (`alloxadj`) uses the sizes the pass just measured.
- The TED scripts drive only the items 0, 2 and 8 of the COMPILER menu. No
  TED script drives the options, NEWTYPES, calculator, CLI argument,
  resident or debug module items.
- `ted` uses 52,752 of the 65,534 bytes of its a4 area. The UI data moves
  within `ted`, so the sum should hardly change; `blitz2-compiler` gets
  smaller.

## Goals / Non-Goals

**Goals:**
- `programs/blitz2` without Intuition, checked by the build.
- The calls of `b2api.h` and `b2host.h` take and return plain data: no
  Intuition types, no symbols read across.
- Every step leaves all results byte-identical and can be merged alone.

**Non-Goals:**
- A function table between compiler and host, compiler instances (#1277).
- A clean abort at PANIC (#24) or any other change of how a program runs.

## Decisions

### D1 Options: one structure with the raw words
`struct b2options` (`b2api.h`) holds the fields in `.xtra` order: the
version and icon bytes, fourteen switch words, six buffer sizes, the
residents, the executable's name, the CLI argument. A switch stays the
16-bit word with bit 7 (`B2OPT_ON`) as "selected", with today's initial
gadget flags as defaults. TED copies a word to its gadget's `Flags` when
the requester opens and back when it closes.
*Why:* `.xtra` files contain these words, so clean booleans would lose the
other bits and change saved files. *Rejected:* `shared/xtra`'s structure
as storage; it normalises values and serves three formats.

### D2 Changes take effect through a call
TED edits a copy and hands it over with `b2_setoptions(h, &opts, what)`;
`what` names changed buffer sizes and residents, and the call does what
`optsdone` does today (`makeiallox`, `makemacbuff`, `loadres`, in this
order). CANCEL drops the copy, which replaces `optsnap`. The library
maximums have calls of their own and, as today, take effect at once and
are not restored by CANCEL.

A host reads the options with `b2_options(h)`. The structure also holds the
pointer to a loaded resident, because the `.xtra` file stores it;
`b2_setoptions` ignores the host's value and keeps the compiler's own. Out
of memory is the returned status.

### D3 One call per action instead of `b2_menu`
`b2_compile(h, source, purpose)`, `b2_program` (D10), `b2_writeexe(name)`,
`b2_writeresident(name)`, `b2_reloadlibs`, `b2_eval(line, &value)`, and read access to the types (first, next, find by
name, fields). Each returns a `B2STATUS`, and an error line where there is
one. The menu texts and `menuadds` move to TED, which keeps the item
numbers. The headless editor maps the item numbers of its `menu=` jobs to
the calls, so job lists and logs stay as they are.

`b2_writeexe` compiles and writes: "make smallest" is set around both. So
it also takes the source, as `b2_menu` does. `b2_hasresident` says whether
CREATE RESIDENT has anything to write, so that the host does not ask for a
name in vain.

As built in 9.1: `b2_compile(h, first, numlines, columns, &stop, &debugger,
&menuret)` is the compile for running only, so there is no `purpose`;
`b2_writeexe` has the other one. TED's menu is `compui/compmenu.c`
(`compmenus`, `compmenu`); `extmenu` keeps what it does with the line and the
out of memory alert. `edstub_menu` (`shared/edstub/direct.c`) maps the item
numbers for `tedstub-c`, `blitz2-compiler` calls `edstub_writeexe`. The line
"run: busy" of the `api` job is `b2_directbegin` now, the first call of a RUN
that the compiler can refuse. PRINT TOKENS (`menu3`), never built, is gone.

### D4 What the compiler still calls in the host
Bound by the linker as today:

| Call | Kind | Replaces |
|---|---|---|
| message (kind, text, detail, line) | event | `ed_error`, `msg_errpos`, `msg_warning` |
| phase (loading, pass begins, compile ended) | event | `ed_sleepon`, `ed_pointeron`, opening and closing `stopreq` for a compile |
| progress (bar, column) | event | `ed_progress` |
| stop confirmed? | request | `ed_getinput2` in `chkrealstop` |
| buffers too small: enlarge, fit, give up | request | `nomemreq` |
| tokenise a line | request | `ed_tokone` (direct mode) |
| includes (`inc_*`), warning sets (`msg_warnsets`) | request | unchanged |

The events are named `host_message`, `host_phase` and `host_progress`, as the
build check (D9) refuses `ed_` names. The number of a warning is the low
byte of the message's kind. "Compile ended" comes at the end of each pass
and of the work with files (`B2PHASE_END`), and at an error before its
message, also when no STOP window is open: a host closes the window only if
it is open. Out of memory is no message; `blitz2-compiler` takes the place
of the error at this event, while the includes are still open.

As built in 10.1: the requests are named like the events: `host_tokenise`,
`host_warnsets` (was `msg_warnsets`), `host_incopen`, `host_incread`,
`host_incline` and `host_incdone` (were `inc_*`), all declared in `b2host.h`.
The includes are unchanged in what they do: they pass the compiler's node
(`struct include`), and `blitz2-compiler` (`compargs.c`, `cliinc.c`) still
reads its fields and ends a compile with `err`; it is the only host that
includes the compiler's own headers for that. What only the original
compilers read of an editor (intuition.library, the window's width and port,
the entries that do nothing) is in `shared/edstub/comdata.c`; the headless
editor no longer opens intuition.library for the port's compiler.

The screen and console services (`ed_screenclose`, `ed_screenopen2`,
`ed_openio`, `ed_closeio`, `ActivateWindow`) need no successor: only running
a program used them (D10). The events are calls, not messages to a port: compiler and editor run in
one task. Messages stay immediate instead of a list at the end, because
the editor shows a warning while the compile waits, and that stays.

### D5 STOP belongs to the host
The host gives each compile call a pointer to a stop variable
(`const volatile WORD *stop`; NULL: this compile cannot be stopped), after
the model of .NET's CancellationToken: the host owns and sets it, the
compiler can only read it. The compiler
tests it before every statement, only reads it and keeps no flag of its own.
When it is not 0, the compiler asks the host whether it was the gadget
("stop confirmed?"): the exception fires at every message of the window. At
a false alarm the host clears the variable and the compile goes on.

TED opens the STOP window at the phase event and installs the exception on
its port; the handler sets TED's variable and calls nothing in the compiler.
During a run the same exception sets the runner's own variable and wakes its
`Wait` (D10); the compiler is not involved. The headless editor installs the
same exception for its `PANIC` jobs.
*Why a pointer:* nothing of the compiler is called from an exception, there
is no global flag to share, and each instance has its own (#1277).
*Rejected:* a call `b2_stop(h)`; asking the host before every statement,
which is a window port poll per statement.

The host clears the variable before it polls its window, and polls until the
port is empty, so that a click is not lost. The variable is also cleared when
the window opens for a pass: as before, a STOP after the last statement of
the first pass does not stop the second. The exception is
`shared/progrun/stopexc.h`, used by TED and the headless editor; a compile
of the headless programs gets NULL.

### D6 The buffers question stays inside the compile
A request in the middle of `compile()`, not a status and a second call.
*Why:* "make smallest" needs the sizes of the pass that just ended, and the
order of passes and allocations stays exactly today's.

### D7 The order at the start stays
The tests that make an allocation fail by size and count depend on the
order. TED copies the arrow images (`optreqprep`, #8) directly before
`b2_create`, where they are the first allocation today; the version
requester opens directly before `b2_load`. The headless programs lose the
arrow images. The test of #8 (`compiler-optreqprep-allocmem`) runs in such
a program, so the port's check of #8 moves to a TED script.

The host switches the mouse pointer back to the normal one and waits for the
OK of its version requester between `b2_load` and `b2_ready`; `b2_ready` no
longer does either. The headless programs show no version requester, so the
two lines about it at the start of their logs are gone.

### D8 Where the code goes in TED
`programs/ted/src/compui/`: one file per dialog with its layout and loop,
`compmenu.c` for the menu. The layouts are moved unchanged, with their
`blitz2.s:NNN` references. Text formatting that only a dialog needs (the
NEWTYPES list, the calculator's number bases) moves along.

### D9 The build check
After the library is built, its symbols are listed with the toolchain's
`nm`; a reference to `IntuitionBase` or `GfxBase`, or to an `ed_` service,
stops the build. A test runs the check on an object that has one.

As built in 10.1: `cmake/check-core-ui.cmake`, a POST_BUILD of `blitz2_core`
(and of the library with the size check). With link-time optimisation the
members are slim objects, whose symbols the plain `nm` does not see ("plugin
needed to handle lto object"); the toolchain's `gcc-nm` reads them with the
linker plugin, for the glue compiled without it as well. The check refuses a
listing without them. It sees references to the library bases, which the
NDK's inline calls use; a base of another name that a source would open
itself is not found.

### D10 Running the program belongs to the host
`b2_program(h, &prog)` fills a structure: start address, length, entry
address and the flags `CloseEd` and `NoCli`; it returns FALSE when there is
no valid program (`anyerrs`, which a replaced buffer sets too). Start and
entry are the same address today; both are there so that no host relies on
it. The host adds what it knows itself: stack size, CLI argument (from the
options), current directory, and the token list for `debuglib`
(`tc_UserData`).

`menu10` and `runtheprog` move to `shared/progrun/`: `CreateProc`, the
TRAP #15 vector and its restoring, the register setup, the wait for the
end, `RemTask` at PANIC, the cache flush, the signal bit. TED and the
headless editor of the tests link it and supply window and console.
`blitz2-compiler` never runs a program and does not link it.

As built in 8.3: `progrun_open(stack)`, `progrun_run(h)`, `progrun_close()`
(`progrun.h`); the hosts implement `run_show`, `run_panic`, `run_hide`,
`run_openio` and `run_closeio`, bound by the linker. The runner installs the
exception on the port `run_show` returns, with a variable of its own.
`b2_create` takes no stack size any more.

*Why shared:* the `run=` jobs of the tests must run programs the same way
as TED. The fixes #25, #42, #338, #1069 and the marker of #24 move along.

The buffer still belongs to the compiler. The host must not compile or
hand over options while the program runs; in TED that holds because the
editor waits, and the compiler refuses it (D11).

### D11 Direct mode: the trap in the host, the compile as a service
The stub `directtrap`/`directdo` (`glue_direct.c`) moves to
`shared/progrun/`. It reads the 18-byte block behind `trap #15`, whose
layout `debuglib` fixes, and calls

- `b2_directbegin(h)` before the program starts and `b2_directend(h)` after
  it: the place for the code behind the program, no locals, the idle part
  of the compiler's stack lent (#1268), error exit and stack limit saved
  and restored, also after PANIC in the middle of a line;
- `b2_direct(h, &req)` per line: line, locals, globals, Blitz mode and the
  address the code returns to; result: code address or error text.

The program's task calls `b2_direct`; the service chooses the stack, as
`directdo_c` does today. Running the returned code is the stub's work.

`b2_directbegin` marks the instance as running, `b2_directend` ends that,
also after PANIC. In between, every call that changes the state of the
compile or its buffers returns `B2_BUSY` and does nothing: compile,
options, library maximums, `.xtra` load, reload of the libraries,
`b2_eval`. Outside of it `b2_direct` returns an error text.
`b2_directbegin` fails when there is no valid program.
*Why:* direct mode needs the symbols, types and object buffer of exactly
the program that runs.

As built in 8.2: the line is a `struct b2direct` (`b2api.h`). Until 8.3
`glue_direct.c` holds the trap with its variables and the instance
(`directb2`); it includes only `b2api.h` and `glue.h` and moves as it is.
`b2_directbegin` takes the caller's stack pointer: the host calls it in
the function that waits for the program and uses at most
`B2DIRECT_WAITSTACK` bytes below it until `b2_directend`. The validity of
the program is `anyerrs`, as before for RUN, with the gap of #1420. The
frames between the trap and the compile of a line take 44 bytes more of the
program's stack than before, 72 when the line is compiled on it.

The test of PANIC in direct mode (8.1) raises the trap without the
debugger: with it the program behind a PANIC crashes, in the original too,
because `dhandlerlib`'s interrupt server, whose code lies in the object
buffer, stays in the system's list (#24).

### D12 The debug module belongs to the runner
Loading `blitz2:defaultdbug` and LOAD DEBUG MODULE move to the host, with
the message "Can't LoadSeg debug module!". The generated code holds the
address of the variable with the module's segment (`dseg`, read by
`dhandlerlib`), so the host passes that address with the compile. It loads
the module before the first compile that runs a program with the debugger;
today that happens inside the first pass.

As built in 8.4: the premise above is wrong. The generated code holds the
content of `dseg`, the BPTR of the module (`blitz2.s:11196`
`move.l dseg,d1`), in the original too, not the address of the variable. The
host passes the address with the compile (`b2_menu`), the compiler writes
the BPTR it finds there. So a module loaded with LOAD DEBUG MODULE is used
from the next compile on; RUN without one would call the module that is
unloaded, as in the original. `b2_ready` had nothing left to do and is gone.
The module is now loaded before the first pass opens the STOP window, not
behind it; the compile's own allocations keep their order. A LOAD
DEBUG MODULE that fails set `anyerrs`, so RUN did nothing until the next
compile; the runner keeps that with a flag of its own (`dbugerr`), `b2_program`
does not know of it.

## Risks / Trade-offs

- [Dialogs without tests change unnoticed] → Group 1 adds scripts for each
  of them first; their dumps are compared with the `prev` build.
- [`.xtra` files change through lost flag bits] → D1; a test loads and
  saves a file whose words have other bits set.
- [STOP/PANIC: the exception runs between any two instructions] → the
  handlers only set a flag and signal, as `stopcode_c` does; they move as
  a step of their own.
- [PANIC in the middle of a direct mode line leaves compiler state behind]
  → `b2_directend` restores it in the waiting task, as `menu10` does today;
  a test covers it.
- [The debug module is loaded slightly earlier, D12] → the memory test and
  the debugger tests run in that group.
- [The compiler reads options during a compile, TED changes them] → TED
  hands them over only between two calls of the compiler.
- [A new allocation order breaks the tests with `inject`] → D7; these tests
  run in every group that touches the start or the compile.
- [Reading options through a structure changes code size and speed] →
  the a4 check and the sizes of `ted` and `blitz2-compiler` are reported
  per group.

## Migration Plan

Ten task groups, each with commits of its own and byte-identical results;
between the groups some dialogs are in TED and some in the compiler, and
both work. A group can be reverted alone as long as no later one is merged.
