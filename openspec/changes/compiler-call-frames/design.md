# Design

## Context

Today, with runtime error checking (`debugga`):

- Gosub: `move.w #'gS',-(a7)`, `jsr`; Return: `jsr retchk` ($C305), which
  compares the word, drops 10 bytes and jumps (`libs/acidlibs/runerrlib.c`).
- A procedure gets `link a4,#-n`, `jsr clrloc` only when it has parameters or
  locals (`procfixer`, `endstate` in `programs/blitz2/src/tokens2.c`; room of
  16 bytes at its start).
- `RunErrsOff` clears `debugga`, so it changes the Gosub format too.
- The libraries' inits are a subroutine called by the first instruction
  (`makeinits`, highest library number first: varslib 65534, then runerrlib
  65500, ..., dhandlerlib 1); the finits run in reverse at `endop`.

Without runtime error checking nothing of this change applies.

## Decisions

### 1. A flag for the build

A new variable, set in `compile()` from the option where `debugga` is set and
not changed by the directives, decides the layout. `debugga` goes on deciding
the checks. Only the places of this change use the flag; Data, For and Select
keep `debugga` (#1438).

### 2. The frame of a procedure

`dofunc2` starts `locvaroff` at -4 instead of 0. The link size is then never
0, so `procfixer` and `endstate` emit LINK, `clrloc` and UNLK for every
procedure, and `clrloc` clears the head with the locals. No new code is
needed, and the 16 bytes suffice. The largest area of locals shrinks by 4.

Alternative: one list of all calls with its head relative to A5, LINK only
where there are locals. It would leave A4 free. Rejected by the user: no
structure in parallel to the frames.

### 3. The list of Gosubs

```
Gosub                              stack in the subroutine
  move.l -4(a4),-(a7)                (a7)  return address
  move.l a7,-4(a4)                  4(a7)  previous head   <- -4(a4)
  jsr    label
```

Four bytes more code than now and two more on the stack. On..Gosub does the
same in front of its `jsr (a0)`, behind the range tests.

Return stays a call of 6 bytes, as now; only the routine is another one:

```
  jsr    gosubret                    ; RunErrsOff: the entry without the check

gosubret:                            ; (a7) own return address, 4(a7) the
  lea    8(a7),a0                    ;   Gosub's, 8(a7) the previous head
  cmpa.l -4(a4),a0
  bne    error                       ; "Return without Gosub", trap #0
gosubret_nochk:
  move.l 8(a7),-4(a4)
  move.l 4(a7),8(a7)
  addq.l #8,a7
  rts
```

The entry without the check keeps a0, as the RTS of an unchecked Return did.

Pop Gosub calls a second routine with the same check, which takes the entry
away and goes on behind the call (6 bytes; 18 now).

The routines go into a small library of their own (`libs/gosublib`, library
64020, $D700-$D703) that is embedded in the
compiler, in the group of compilerlib (`compilerlibs`, `asmlibs.c`). So they
work with the CD's `acidlibs` too (the `port` cells of the tests,
`ted_ab_originals`), whose `retchk` knows only `gS`. Not in compilerlib
itself: a library is linked whole, and every program with a Return would get
the 48.16 routines. runerrlib's `retchk` stays for that contract, the port's
compiler no longer calls it.

Alternative: the check inline in every Return, 26 bytes instead of 6.
Rejected: it saves nothing but the one small library.

As now, the routine does not come back to the Return but goes on behind the
Gosub. A debugger that steps at Return (#1430) takes the return address from
the list (the long below the head) and stops there.

### 4. The root frame of the main program

`makeinits` emits it directly behind varslib's init, inside the init
subroutine, whose return address R is on top. Only A4 may be used, the
registers carry the start's values for later inits:

```
  move.l (a7),-(a7)        S     return address of the program
  move.l (a7),-(a7)        S-4   0   saved A4          <- a4
  clr.l  4(a7)             S-8   0   head of the list
  clr.l  8(a7)             S-12  R
  lea    8(a7),a4
```

This is the layout of `link a4,#-4` with A4 = 0. runerrlib (`ostack`) and
exitslib (`stack`) take the stack pointer in their inits, later, so `End` and
the check at the end fit by themselves. `endop` starts with `lea 4(a7),a4`
(End can come from any procedure) and the end gets `unlk a4` in front of
`moveq #0,d0: rts`.

`ctrlcend` (runerrlib, port only) finds the program's return address at
`ostack + 4`; with the frame it is at `ostack + 12`. The code of an original
compiler with the port's libraries has no frame, so `ctrlcend` looks for the
saved A4 of 0 at `ostack + 8`; without a frame that is the stack size the
Shell passes.

A debugger for the code of inits and finits is not part of this: dhandlerlib
starts last and ends first. The frame is there for #1430.

### 5. SetInt

The routine already saves A4 (`movem.l d2-d7/a2-a4,-(a7)`, `intstart0`).
Directly behind it, in front of `gosup`: `suba.l a4,a4`, `link a4,#-4`,
`clr.l -4(a4)`; at End SetInt `addq.l #8,a7` in front of the `movem` that
restores. Not `unlk a4`: when the rest of the routine is skipped after an
error in a procedure, A4 is still that procedure's.
`gosup`'s saved vectors stay on top as now. The frame depends on the build's
flag, `gosup` on `debugga` as now.

The saved A4 of 0 is the same mark as the main program's, so a debugger
cannot tell the two roots apart by it. That is a detail of this version, not
a requirement; it can change later.

### 6. SetErr

SetErr is allowed only in the main program (`doseterr`). It stores A4 and
`-4(a4)` in two longs that lie between its `jmp` and the handler; the handler
starts by loading them back. errtraplib stays as it is, since it is also
linked into programs without runtime error checking. The stack pointer it
restores and the two values belong to the same moment.

### 7. The rule for assembler

Documented in `docs/` and on the site's page on inline assembler. No warning
of the compiler: the usual code saves A4, changes it and restores it, and a
warning would hit that too. The debugger stops only at Basic statements;
an assembler line has no trap (`undodebug`).

## Evidence

CD "Ultimate Blitz Basic 2.1", 724 sources, 640 of them detokenised (84 have
tokens of unknown libraries), 623 distinct; a text search, not a compile:

- 379 procedures. 101 without parameters: none has an `RTS`, `UNLK a4` or
  `AsmExit`.
- 7 procedures begin with `UNLK a4` and end with `RTS`; all have parameters,
  so they have a frame today.
- Changes of A4 in the main part are in 15 files, mostly sources of
  libraries; the places looked at save and restore it.

Gosub and Return on different sides of RunErrsOff/RunErrsOn, run with the
compiler before this change (task 1.2, 2026-12-20; runtime error checking on,
the port's libraries, an executable on the A1200). The test is
`tests/blitz2/runerrs-calls.test.bas`:

| Case | Result |
|---|---|
| both checked (control) | right |
| Gosub or On..Gosub checked, Return unchecked | comes back behind the Gosub, but `gS` stays on the stack: a7 is 2 too low |
| Gosub checked, Pop Gosub unchecked | the same, a7 is 2 too low |
| Gosub or On..Gosub unchecked, Return checked | runtime error "Return without Gosub" |
| Gosub unchecked, Pop Gosub checked | the same error |
| Gosub checked, in it a Gosub unchecked, both Returns checked | the same error at the inner Return |
| a procedure without parameters and locals, defined checked or unchecked | no frame: A4 is the caller's |

Costs on the A500 (task 6.2, 2026-12-20; 68000 cycle exact, Blitz mode, 2000
calls each, the empty loop subtracted; an executable with runtime error
checking compiled by dd310e3a4 and by c9766c65b). The cycles and sizes hold
the trap every statement has with runtime error checking; every Gosub and
Return has one:

| | Cycles before | after | | Code before | after | Stack before | after |
|---|---|---|---|---|---|---|---|
| Gosub and Return | 861 | 947 | +85 | 20 + 16 | 24 + 16 | 6 | 8 |
| On..Gosub (one label) and Return | 953 | 1039 | +86 | 52 + 16 | 56 + 16 | 6 | 8 |
| Gosub, Pop Gosub and Goto | 1198 | 1352 | +154 | Pop Gosub 28 | 16 | | |
| a Statement without parameters and locals | 1714 | 1823 | +109 | | | 4 | 12 |
| a Statement with a parameter and a local | 2289 | 2317 | +28 | | | +4 for the head | |

## Risks / Trade-offs

- [A library command with a parameter in a4 (`Window` with BitMap#) leaves
  a4 changed: the next Gosub of the main program writes in front of the
  BitMap object] → the compiler bug is fixed (#1443, task 1.0).
- [A third-party library that changes a4 itself, as the original riapplib's
  `AddAppIcon` (a4 = 0; fixed in the port, #516)] → it breaks the libraries'
  rule to keep a4; only with runtime error checking; named in the docs. The same holds for
  rishapezlib's `CludgeAcid 1` before a `CludgeAcid 0` (a4 = 0).
- [Assembler with a changed A4 in the main program: Gosub writes a long to
  `-4(a4)`] → the rule is documented; only with runtime error checking.
- [The executables with runtime error checking all change, so the prev
  comparison cannot show an unintended change in them] → the outputs of the
  corpus, the bug-orig and the library tests stay the same; the executables
  without runtime error checking are compared strictly.
- [More stack and cycles in checked programs: a procedure without a frame so
  far gets 8 bytes of stack and LINK, `clrloc`, UNLK] → measured on the
  A500 (task 6.2), named in the commit.
- [`ted` grows] → `memory_a500`: the reference values are lowered in the
  commit, if needed, and named there.
- [A program with CD libraries whose init reads the stack relative to the
  program's entry] → none of the port's inits but runerrlib and exitslib
  reads the stack pointer. Task 3.4 (reading and disassembly, not run): no
  init, finit or object `free` routine of the port's libraries or of the 282
  library hunks on the CD uses a4 unsaved; only varslib (in front of the
  frame), runerrlib and exitslib use the stack relative to the entry, and
  all three fit. Not looked at: libraries inside packed archives on the CD.

## Open Questions

None for the user.
