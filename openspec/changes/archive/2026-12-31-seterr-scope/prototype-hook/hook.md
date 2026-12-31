# Prototype of the hook, the CD's errtraplib and memlib's release (task 1.2)

Evidence for D5 and D6 of [design.md](../design.md), run on the emulated Amiga on
2026-12-30. It is not the implementation and no test of the build.

**Result:** all five parts work with the port's libraries, with the CD's and
with mixtures of both. One runtime library serves all sets; the compiler tells
it at its init which entries exist. One mixture has no working SetErr at all,
today's neither (see "Findings", 1).

## Running it

The compiler and the libraries need [hook.patch](hook.patch), made against
commit 748cdaa4b. It adds the runtime as the embedded library `seterrlib`
(64010, `$D800`-`$D804`) and changes errtraplib, memlib and `makeinits`.

```
git apply openspec/changes/archive/2026-12-31-seterr-scope/prototype-hook/hook.patch
cmake --preset amiga && cmake --build --preset amiga
cmake -DBUILD=build/amiga -DWORK=/tmp/hook -P openspec/changes/archive/2026-12-31-seterr-scope/prototype-hook/run.cmake
```

It needs the CD, AmiBlitz 3's `AcidLibs` (`archive/bernd`), the emulator data and
volamos. The runs go one after the other; `-DONLY=REGEX` selects some,
`-DGENERATE=ON` only writes the sources.

| File | Content |
|---|---|
| `library.bas.in` | the names the cases of task 1.1 call, here ways into `seterrlib`; FreeMem and AllocMem watched through SetFunction |
| `memory.bas.in` | cases for every set |
| `port-memlib.bas.in` | cases that need the port's memlib |
| `nomem.bas.in`, `nomem.test.bas.in` | a program without memlib: handlers outside, in a loop and in a subroutine |
| `oom.bas.in` | an error of memlib without a live handler |
| `today.bas.in` | the SetErr of today in the mixture without a handler |

The cases of task 1.1 (`../prototype/cases.bas.in`) run unchanged, but for reads
of the runtime's data. They now go through the embedded library and the real
errtraplib. SetErr, block ends and Return are still inline assembler with depth
and K by hand.

## Results

68000: a600. 68020: a1200. All with Kickstart 3.1. "Checked" is runtime error
checking, "RunErrsOff" the same with everything behind that directive.

| Libraries | Test | Unchecked | Checked | RunErrsOff |
|---|---|---|---|---|
| the port's, 68000 and 68020 | cases | 24 pass | 25 pass | 25 pass |
| the CD's, 68000 and 68020 | cases | 19 pass | 20 pass | 20 pass |
| both, 68000 and 68020 | program without memlib | pass | pass | - |
| the port's, 68000 and 68020 | "Out of Memory!", "Unable to Free Memory" without a live handler | - | pass | - |
| CD's with the port's memlib, 68020 | cases; without memlib | pass | pass | - |
| CD's with the port's errtraplib, 68020 | cases; without memlib | pass | no handler runs, as today | - |
| port's with the CD's errtraplib, 68020 | cases; without memlib | pass | pass | - |
| port's with AmiBlitz 3's memlib, 68020 | cases; without memlib | pass | pass | - |

The error without a live handler also passed in both mixtures with the port's
memlib. The new cases:

| Case | What it checks |
|---|---|
| `library_entry` | the CD's errtraplib has a handler as long as there is a record, and none after the last; the port's never has one |
| `newest_not_live` | an error in the main program behind a subroutine that kept its record: the port's starts the outer handler, the CD's the stale one |
| `release` | an error 11 calls deep: 22 blocks freed before the first statement of the handler, one list left, no block freed while a list still had it; with another memlib none freed |
| `release_error` | an error raised inside the third FreeMem of the release: the handler starts once, one list left |
| `release_100` | 100 such errors: the free memory after the last is that after the second |
| `memlib_errors` | `localloc`, `globalloc`, `globfree` and `newmem`'s bucket fail 4 or more calls deep: message, one list, the global string and later calls are right |
| `first_use_in_procedure` | the procedure that uses the runtime first gets no local list |
| `linked_block_seen` | the check of `release` reports a block a list still has |

**Control:** with one reference to `$C005` in the runtime, the program without
memlib had it (3632 instead of 2612 bytes) and `first_use_in_procedure` found
two lists.

**The tests of the build** that touch SetErr and memlib (15 tests) passed with
the changed libraries.

## Answers

1. **Hook of the port's errtraplib.** `sethook` (`$D206`), A0 = the runtime's
   `choose`. `newtrap` calls it for a TRAP #0 of user mode. It gets D0 = message
   and USP, returns D1 = the address to go on at or 0, and keeps the rest. With 0
   the code goes on as today: `no_handler` finds place, A7, trap number and
   message as they were. The init of the runtime registers it. A program that
   links errtraplib without the runtime grows by 60 bytes, and an error there
   takes 26 cycles more (68000 tables, not measured). A program without
   errtraplib pays nothing.
2. **The CD's errtraplib.** `recset` ends with the library's `seterr`, D0 =
   `cdentry`; the removal of the last record calls its `clrerr`. The A7 it stores
   lies below P of every record, so only abandoned stack is below it until
   `cdentry` loads P. For and Gosub follow the rules: `for_in_caller`,
   `for_in_sub`, `nested` and the others of task 1.1 pass. If the newest record is
   not live, its handler starts all the same, with A7 = P on reused stack. The
   entry cannot know better, since the library has replaced A7 and the place.
3. **Telling the sets apart.** A flag in the header of each library, bit 13 of the
   word at 12, tested in `makeinits` (`programs/blitz2/src/libcall.c`,
   `seterrargs` in the patch) on what `findlib` gives, for errtraplib and memlib
   apart. A token does not do: AmiBlitz's memlib has a `$C007` with another
   meaning, and a token is looked up in the first library whose range has it, not
   in the first with the number.
4. **The release.** An entry of memlib's jump table, whose address is memlib's
   library variable. `makeinits` hands the variable over if memlib is used, when
   all libraries are known. Nothing refers to memlib, so it is not linked and no
   procedure is marked. A list is taken out of `firstdata` first; `release` shows
   it for each of the 22 blocks.
5. **`err1`.** The init gives memlib the address of `live` through the same table.
   `err1` asks it and frees nothing if it says yes. errtraplib is not referenced.
   `globalloc` and `globfree` keep the hidden list in one long, and the error
   restores it.

Sizes: memlib 200 bytes more, in every program that links it. `globalloc` takes
48 cycles more (68000 tables, not measured), `localloc`, `newmem` and `freelast`
none.

## Findings

1. **The CD's libraries with the port's errtraplib, checked:** no handler runs.
   The CD's rundebuglib takes the CPU's vector of TRAP #0, the port's errtraplib
   waits at `tc_TrapCode` (#1069). `today.bas.in` shows the same with the SetErr
   of today. The runtime cannot repair it.
2. **An error during the release** replaces the message, and the rest of the
   interrupted list is lost: no list has it any more, so the end of the program
   does not free it either.
3. **The hidden list in one long** is not safe against a SetInt routine that
   calls `globalloc` inside an interrupted `globalloc`: the inner call clears it.
   The implementation can keep it on the stack instead.
4. **Task 2.3** compares programs with `ClrErr` or `ErrFail` with the prev build.
   It holds with the same libraries. After tasks 4.3 and 5.2 errtraplib and memlib
   themselves have changed, so those programs are intended changes.

## Not run

- `End SetErr` and `ErrFail`; blocks and jumps other than those of task 1.1.
- The string area (D7) and errors inside a SetInt routine; the branch for the
  system stack is in the code, no case reaches it.
- A program whose only use of memlib is strings1lib's. The compiler makes no
  difference there.
- A run from the editor, a second run without loading again.
- Kickstart 1.3 and 2.04, Blitz mode, real hardware, cycles.
- The library tests of the build (`libs_emulator`) with the changed libraries:
  stopped after 10 minutes without a result, on a loaded machine.
- The changed libraries with the original compilers. blitz2 1.95 tests only bits
  14 and 15 of the header word (read in `blitz2.s`).
