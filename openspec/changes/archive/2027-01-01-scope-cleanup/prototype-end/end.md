# Prototype: an error without a handler, and Ctrl-C (tasks 1.5 and 1.6)

Evidence for "An error without a handler" and "Ctrl-C" of [design.md](../design.md), run on the
emulated Amiga on 2026-12-31. It is not the implementation and no test of the build.

**Result:** the three cases of an error work as designed, with one word passed to the init of
seterrlib to tell them apart. Two ways to end a program by an error pass the `Defer`s by (findings 2
and 3). Ctrl-C can run the open `Defer`s without a change of runerrlib or exitslib: the compiler links
the calls of `ctrlcend` to a routine of seterrlib.

## Running it

[end.patch](end.patch) is made against commit fc0d82acb and changes `seterrlib.c`, `libcall.c` and `asmlibs.c`.

```
git apply openspec/changes/archive/2027-01-01-scope-cleanup/prototype-end/end.patch
cmake --preset amiga && cmake --build --preset amiga
cmake -DBUILD=build/amiga -DWORK=/tmp/end -P openspec/changes/archive/2027-01-01-scope-cleanup/prototype-end/run.cmake
```

`-DONLY=REGEX` selects runs. Each `NAME.bas.in` gets `defer.bas.in` in front, macros that stand for
the code the compiler would write; `NAME.toml` is its configuration for the BASIC test model.

What the patch adds to seterrlib: an entry of the kind `Defer` in the records (`recdefer`, `$D803`),
the end of a scope (`recrun`, `$D808`), Ctrl-C (`recctrlc`, `$D809`), and the way of an error (`choose`,
`final`, `start`). Left out: the `Defer` below the handler of its block, a ninth entry, the
removals of `recclr`, `recset` and `recdrop` (they drop a `Defer` without running it), the system
stack, and an errtraplib without `sethook`.

## An error without a handler

| Run | What it checks | Machines | Result |
|---|---|---|---|
| `reported` | with checking, no debugger: the `Defer`s run, then the requester shows the message of the error. An array subscript, "GURU! - Division by Zero", an error three calls deep (a Function in a string expression, its Gosub, a Statement with a For and a Select open; the `Defer`s read locals and change a global string), an error in a `Defer` (its message, the rest dropped), "Out of Memory!" (the global string is unchanged), "End of Program", and an error that a handler outside takes. No memory is left allocated | a1200, a600 (3.1) | 7 cases pass |
| `place` | a spy in place of the trap handler behind errtraplib, with `a4` and `a5` changed before the error: it is called once, behind the `Defer`s, with the address of the program's `TRAP #0`, the stack pointer of the error and its registers but D1, in both modes | a1200, a600 | passes |
| `unchecked` | without checking: the `Defer`s run, then "Software Failure", as in a program without a `Defer` | a1200 | 2 cases pass |
| `debugger` | the debugger with TED: below | a1200 | passes |
| `setint` | an error in a SetInt routine (finding 2) | a1200 | passes: the `Defer` does not run |
| `editor` | a run from the editor without `blitz2:defaultdbug` (finding 3) | a1200 | 2 cases pass |

**The way.** `choose` looks for a handler and passes over the `Defer`s. With none it keeps the
address of the `TRAP #0` (from the frame, less 2) and leads the program to `final`. That routine
saves D0 to A7, runs and removes the entries on the stack below the error, loads the registers and
jumps to the `TRAP #0`. The chain is empty now, so errtraplib passes the trap on.

**In the debugger** (`debugger.bas`, `debugger.drv`), with two `Defer`s open:

- the program stops at the statement of the error and no `Defer` has run;
- STP and RUN execute the statement again, with the same error, and still none has run;
- with the cause repaired by EXC a STP goes on behind the statement;
- SKP passes over the statement, RUN goes on;
- at the end of the block STP stops at the statement of the newer `Defer`, then at that of the older;
- at an error that a handler takes STP stops at the statement of the `Defer`, then in the handler;
- the close gadget at an error ends the program and no `Defer` runs (each would write a file).

**How the runtime tells the cases apart.** By what the compiler links (`compile.c:778-787`): with
checking debuglib for a run from the editor (`!makeexec`), rundebuglib for an executable. `seterrargs`
passes the init of seterrlib a word that says whether there is checking (`libcall.c:989`;
`seterrlib.c:196`). The patch adds the value 2 for a program with debuglib, so the code has the same size.
`choose` tests it only when it has found no handler and there is an entry. With it `choose` changes
nothing and returns 0. The other two cases need no test: both take the way above, and what stands
behind errtraplib is rundebuglib or exec (`errtraplib.c:236-240`).

## Ctrl-C

Print, NPrint, Edit and Edit$ call `ctrlcend` of runerrlib (`inputoutputlib.c:426`) with the stack, A4
and A5 of the place. `ctrlcend` puts its stub for the return code 20 in place of the program's return
address (`runerrlib.c:627-638`) and jumps to exitslib, which sets the stack pointer back to the
main program and goes to the end code.

| Way | For | Against |
|---|---|---|
| **1. The compiler links the calls of the token `$C321` (`ctrlcend`) to `recctrlc` of seterrlib** in a program with a `Defer`; it runs the chain and jumps to `ctrlcend`, whose address the init gets | the libraries stay byte for byte, only a relocated address in the program differs; stack, A4 and A5 are those of the Print; a second Ctrl-C comes to the same routine; the end by the debugger or behind a requester does not go through it | a special case in `fixjsrs` (`asmlibs.c:1450`) |
| 2. The same with `$C800` (exitslib), which `ctrlcend` jumps to | as 1 | debuglib and rundebuglib jump there too, so only runerrlib's jump may be changed; the return address is already replaced, so a second Ctrl-C in a `Defer` would keep the stub's own address and the program would never end |
| 3. The compiler passes exitslib's init another end address (`makeinits`, D0) | no library changes | the stack pointer is back at the main program: the locals of the open calls lie below it, where a task switch writes; the debugger's end comes there too; the second Ctrl-C as in 2 |
| 4. seterrlib's init changes the two longs in exitslib | no compiler change | as 3 without the stack, if every `Defer` writes the long too; depends on the layout of another library, also the CD's |
| 5. seterrlib's init writes a jump into the code of `ctrlcend` | stack as in 1 | code that changes itself needs the cache cleared, which Kickstart 1.3 has no call for; depends on the layout |
| 6. The return address of the program above the root frame | no change of a library | comes behind the finits: the libraries have ended |
| 7. The finit of seterrlib | no change | finits run from the lowest library number up (`findlolib`, `libcall.c:920`), so printlib and all user libraries have ended before 64010; comes at the debugger's end too; no stack |
| 8. An exec exception for the signal | no change | comes at any place, not at a Print; a program that waits for the signal itself would end |
| 9. A pointer in runerrlib that `ctrlcend` tests | simple | changes runerrlib, so every program with runtime error checking grows |

Only 1 was built. What stands against the others is read from the code.

`ctrlc` runs way 1 at an NPrint. Every case ends with "***Break" and, but for the last two,
with the return code 20, on the a1200, the a600 (both 3.1) and the a500 (1.3). All 10 cases pass on each.

| Case | What happens |
|---|---|
| `main_program` | two `Defer`s, the newest first |
| `procedures` | the place of `reported`: the locals are right, the global string too, and the program's BitMap still exists: the libraries have not ended |
| `in_a_defer` | Ctrl-C in a `Defer` at the end of a block: its statement ends there, the older ones run |
| `twice` | Ctrl-C again in a `Defer` that runs after Ctrl-C: the older ones run once |
| `after_an_error` | Ctrl-C in a `Defer` that runs after an error without a handler: the older ones run, no requester comes |
| `with_a_handler`, `only_a_handler` | the handler does not start |
| `in_a_handler` | the `Defer` of the handler and those around it run |
| `error_in_a_defer` | without a handler the requester comes and the return code is 0 |
| `error_and_handler` | the handler takes the error and the program goes on (finding 4) |

**Programs without a `Defer`.** 400 test sources without a `SetErr`, taken at random, were compiled on the host by
the compiler of the commit and by the patched one; about half do not compile on their own. Without runtime error checking 187 executables are
identical. With it 191 have the same size and differ only in the source addresses behind `TRAP #1` and
`TRAP #4` (`compile.c:1099`), all by 704 bytes: they are pointers into the memory of the compiler,
which is larger by the patch.
The prototype links way 1 in every program that has seterrlib; the real one asks the first pass
for a `Defer`, so a program with only a `SetErr` keeps `ctrlcend`.

## Findings

1. **The requester shows no place.** rundebuglib's `printerr` shows the message alone. The place is
   right where the trap handler gets it (`place`), but no user of an executable sees it.
2. **An error in a SetInt routine** does not come to the runtime: rundebuglib keeps it and
   goes to the requester from the `TRAP #1` of the next statement (`rundebuglib.c:176-180`). So the open
   `Defer`s do not run (`setint`). To run them would change rundebuglib.
3. **A run from the editor without the debugger module** links debuglib, whose default handler ends
   the program at an error without a message (`debuglib.c:148`). The `Defer`s do not run then
   (`editor`), as at the debugger's end; Ctrl-C runs them there.
4. **An error in a `Defer` that runs after Ctrl-C** goes to a handler that is still registered, and
   the program goes on although it printed "***Break". It follows from the same rule for `End`.
5. **Exits lie inside one another:** a deferred Statement has blocks of its own, and an `End` or Ctrl-C
   in it unwinds the whole chain. An error must drop the entries down to the place of the outermost
   exit, since it leaves them all; a place that lies below it is not enough, and one
   that the inner exit has already passed must not be looked for.
6. **D1** at the second `TRAP #0` is the result of the hook, not that of the error. The trap
   handlers behind errtraplib read only D0. The condition codes are lost.

## Not run

- The debugger with an error inside a deferred statement, with "Out of Memory!" and with Ctrl-C; its STP
  over a real `Defer` (the lines of the macros and of the assembler have no stop).
- The CD's libraries and mixtures; `Edit` and `Edit$`, which use the same call; Ctrl-C from the
  Shell's Break (the program signals itself); Blitz mode; a second run without loading again.
- An error without a handler on Kickstart 1.3; a 68040; real hardware; cycles.
