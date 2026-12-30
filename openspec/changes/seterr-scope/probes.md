# The probes of #1466 on the original and on the port (task 1.4)

Measured 2026-12-30 at 0f9af068d with the builds in `build/amiga` (built
2026-12-29 10:05; the commits since then change only tests, perf budgets and
OpenSpec texts). Emulated A1200, one session per configuration and mode.

## Setup

Configurations (compiler, deflibs, acidlibs):

| Tag | Compiler | Libraries |
| --- | --- | --- |
| `cd210` | `archive/cd/ultimate-blitz-basic-2.1/BLITZ2/BLITZ2` (2.10) | the CD's `DEFLIBS`, `ACIDLIBS` |
| `ref195` | `build/amiga/programs/blitz2/ref/blitz2` (1.95 from `blitz2.s`) | the CD's |
| `port` | `build/amiga/blitz2/blitz2` | the CD's |
| `clib` | `build/amiga/blitz2/blitz2` | `build/amiga/blitz2/deflibs`, `acidlibs` |

"Original" below is `cd210`; `ref195` gave the same output for every unchanged
probe in both modes (and executables of the same size), `port` the same output
as `clib` except for addresses.

Each source is tokenised and run through a pass file of `corpusrun`:

```
build/amiga/host/ted-tools/tedsrc/tedsrc tok build/amiga/tests/bug-orig/tokens.txt NAME.bas NAME.bb2
build/amiga/host/corpus-runner/corpusrun pass FILE.pass --observe TAG --to OUTDIR
```

The pass file (`MODE` is `on` or `off`; `--observe` runs only `TAG`, the first
configuration is only there because a pass needs two):

```
work=WORKDIR
report=REPORT
runtime_errors=MODE
timeout=120
parallel=1
publish=NAME
run_dir=PUBDIR
ted=build/amiga/tests/corpus/amiga/tedstub
launcher=build/amiga/tests/corpus/amiga/reqtrap
rcput=build/amiga/tests/corpus/amiga/rcput
defaultdbug=archive/cd/ultimate-blitz-basic-2.1/BLITZ2/DEFAULTDBUG
config=dummy|ref|CD/BLITZ2|CD/DEFLIBS|CD/ACIDLIBS
config=TAG|output|COMPILER|DEFLIBS|ACIDLIBS
source=NAME.bb2
```

(all paths absolute). `OUTDIR/NAME.out` is the program's output; with
`publish=` and `run_dir=` the executables stay in `PUBDIR/NAME/TAG/vol/out/`.
No run timed out; none had to be repeated.

## Sources

The three probes of the issue compile unchanged with the original in both
modes. Two need a remark:

* **For.** The original's `For` always pushes three longs: the address of the
  index, the limit and the step, the step on top (`blitz2.s:14267-14305`; with
  checking the word `fO` first, `blitz2.s:14221`, `:14251`). The issue's
  probe reads `(a7)`, which is the step there (1 in both loops), so it prints
  "1, 1" and shows nothing. The adapted probe reads all three longs:

```blitzbasic
DEFTYPE .l
n=1:m=2
MOVE.l a7,d0 : PutReg d0,spbase
For i=1 To n
  MOVE.l a7,d0 : PutReg d0,spbefore
  MOVE.l (a7),d0 : PutReg d0,old0
  MOVE.l 4(a7),d0 : PutReg d0,old4
  MOVE.l 8(a7),d0 : PutReg d0,old8
  SetErr
    MOVE.l a7,d0 : PutReg d0,sphandler
    MOVE.l (a7),d0 : PutReg d0,new0
    MOVE.l 4(a7),d0 : PutReg d0,new4
    MOVE.l 8(a7),d0 : PutReg d0,new8
    ClrErr
    NPrint "install ",spbefore-spbase
    NPrint "handler ",sphandler-spbase
    NPrint "0(a7) before ",old0," handler ",new0
    NPrint "4(a7) before ",old4," handler ",new4
    NPrint "8(a7) same ",old8=new8," is i ",old8=&i," is j ",new8=&j
    End
  End SetErr
Next
For j=1 To m
Next
MOVE.l #0,d0 : TRAP #0
End
```

* **Gosub.** With checking the original pushes the word `gS` before the `jsr`
  (`blitz2.s:13362`, `:13429-13436`), so the subroutine starts 6 bytes below
  the baseline, with the return address on top and the word above it. `(a7)`
  is still the return address: the probe is valid unchanged.

The string probe is the issue's, in its four variants (`"abc"`, `"abcdef"`, no
prefix, `failtext{0}`).

A fourth program, for the local memory of an abandoned procedure (AvailMem
of exec, offset -216, total free memory):

```blitzbasic
DEFTYPE .l
Statement leak{n}
  u$=String$("x",5000)
  k.l=Len(u$)+n
  MOVE.l #0,d0 : TRAP #0
End Statement
Statement ok{n}
  u$=String$("x",5000)
  k.l=Len(u$)+n
End Statement
ok{1}
MOVE.l a6,-(a7) : MOVE.l 4,a6 : MOVEQ #0,d1 : JSR -216(a6) : MOVE.l (a7)+,a6 : PutReg d0,m0
ok{1}
MOVE.l a6,-(a7) : MOVE.l 4,a6 : MOVEQ #0,d1 : JSR -216(a6) : MOVE.l (a7)+,a6 : PutReg d0,m1
SetErr
  ClrErr
  MOVE.l a6,-(a7) : MOVE.l 4,a6 : MOVEQ #0,d1 : JSR -216(a6) : MOVE.l (a7)+,a6 : PutReg d0,m2
  ok{1}
  MOVE.l a6,-(a7) : MOVE.l 4,a6 : MOVEQ #0,d1 : JSR -216(a6) : MOVE.l (a7)+,a6 : PutReg d0,m3
  NPrint "less free after a normal call ",m0-m1
  NPrint "less free in the handler ",m0-m2
  NPrint "less free after a call in the handler ",m0-m3
  End
End SetErr
leak{1}
End
```

## Results

"unchecked" is without runtime error checking, "checked" with it. Addresses
are given as what they are, not as numbers.

### For (adapted probe; the last column is the issue's unchanged probe)

| | install = handler SP, from the baseline | limit slot before / in the handler | index address | issue's probe, `(a7)` before / handler |
| --- | --- | --- | --- | --- |
| original, unchecked | -12 | `4(a7)`: 1 / 2 | `8(a7)`: `&i` / `&j` | 1 / 1 (the step) |
| original, checked | -14 | `4(a7)`: 1 / 2 | `8(a7)`: `&i` / `&j` | 1 / 1 |
| port, unchecked | -4 | `(a7)`: 1 / 2 | not on the stack | 1 / 2 |
| port, checked | -8 | `(a7)`: 1 / 2 | not on the stack | 1 / 2 |

### Gosub (unchanged probe)

| | install = handler SP | `(a7)` in the handler | "return addr kept" | "other call reused slot" |
| --- | --- | --- | --- | --- |
| original, unchecked | -4 | the second call's return address | 0 | -1 |
| original, checked | -6 | the second call's return address | 0 | -1 |
| port, unchecked | -4 | the second call's return address | 0 | -1 |
| port, checked | -8 | a third value (first call + $38C in the executable; neither return address) | 0 | 0 |

### String work area (unchanged probe, prints `q-p`)

| | `"abc"+failtext{1}` | `"abcdef"+failtext{1}` | `failtext{1}` | `"abc"+failtext{0}` |
| --- | --- | --- | --- | --- |
| original, unchecked | 3 | 6 | 0 | 0 |
| original, checked | 3 | 6 | 0 | 0 |
| port, unchecked | 3 | 6 | 0 | 0 |
| port, checked | 3 | 6 | 0 | 0 |

More variants and the values of the slot itself: `string-base.md`.

### Local memory of an abandoned procedure (fourth program)

| | after a normal call | in the handler | after another call in the handler |
| --- | --- | --- | --- |
| original, both modes | 0 | 5032 | 5032 |
| port (`clib`), both modes | 0 | 5024 | 5024 |

## Classification

| Symptom | Unchecked | Checked | Evidence |
| --- | --- | --- | --- |
| A handler installed in a `For` runs after the loop has ended, on the stack of the ended loop | inherited | inherited | the original enters the handler at -12 / -14 with the limit and index address of the *second* loop in the frame; errtraplib keeps one PC and one SP and nothing removes them (`archive/aminet/amibl2src/bblibsrc/errtraplib`, detokenised `build/amiga/bblibsrc/errtraplib:60-61`, `:68-74`) |
| A handler installed in a subroutine runs after its `Return`, on the frame of a later Gosub | inherited | inherited | the original enters the handler at -4 / -6 with the second call's return address on top |
| A procedure abandoned inside a string expression leaves the string base shifted | inherited | inherited | same values as the port in all four variants; the code is the original's (`blitz2.s:10538-10545`, `:10590-10602`) |

What is the port's own in these three is only the form: the size of the `For`
frame (4 bytes unchecked for this loop, the list entry with checking), the
8-byte Gosub frame with checking, and with checking the contents of the reused
Gosub slot (neither return address; where the value comes from was not
examined). One further place where the string base stays shifted is the
port's own in both modes: `string-base.md`, "The port's own place".

The three memory questions:

| Question | Result | Read | Run |
| --- | --- | --- | --- |
| "Out of Memory!" in `err1` empties the global list although a handler takes the error | inherited. The original's `err1` is `BSR codefinit` and then the trap (`build/amiga/bblibsrc/memlib:130`); `codefinit` frees every list from `firstdata` on with its header (`:63`, `:117-128`), the global one included, whether or not errtraplib has a handler. The port keeps the header of the global list (#1071) and still frees its blocks (`libs/acidlibs/memlib.c:147-171`) | yes | no |
| The local memory of abandoned procedures stays allocated after a caught error | inherited. errtraplib's `ercont` loads the stored SP and jumps (`build/amiga/bblibsrc/errtraplib:73-74`); nothing calls `freelast`, `firstdata` stays on the abandoned list, and the next procedure's `newmem` links in front of it (`memlib:107-115`). The lists go at the end of the program (`codefinit`, `memlib:63`) | yes | yes: 5032 bytes (original) and 5024 (port) stay after the handler has started and after another call; a normal call leaves 0. That they are freed at the end was read, not measured |
| `globalloc` and `globfree` leave `firstdata` on the global list when they raise an error | inherited. Both save `firstdata` on the stack, set it to the global list (`findglob`, `memlib:68-69`), call `localloc` / `locfree` and restore it behind the call (`memlib:71-79`); `err1` (`:86`, `:130`) and `err2` (`:104-105`) trap inside the call. In the original `err1` then frees only the global list and leaves `firstdata` 0, so the local lists are never freed, not even at the end; after `err2` they are hidden behind the global list in the same way. The port's `globalloc` / `globfree` have the same frame (`libs/acidlibs/memlib.c:370-397`), and its `err1` says so (`:136-139`) | yes | no |

Existing issues (`gh issue list --state all --search`, the terms `SetErr`,
`firstdata`, `globalloc`, `globfree`, `"Out of Memory" SetErr`, `local memory
error handler`, `errtraplib`, `memlib in:title`, `abandoned`): none of the three
has an issue of its own. Nearest: #1071 (closed, fixed: the null list after a
caught "Out of Memory!"; it kept the header, not the blocks), #215 (closed: a
returning memory-error trap), #956 (closed: where the messages lie), #1462 and
#1463 (open: brexxlib and rithreadlib under out of memory). #1466 names all
three in one paragraph.

## Not examined

* Kickstart 1.3 and the 68000 machines: all runs are on the emulated A1200.
* What the fourth program shows with `Dim a.l(5000)` in place of the local
  string: every call of the procedure, also one that returns normally, left
  20016 bytes less free, on the original and on the port in both modes
  (measured once each, before the program was changed to the string). Whether
  that is known behaviour of a local `Dim` was not looked into; #1458 is about
  another effect.
