# Cvi fix B: is every string argument followed by a 0 byte?

perf-fastpaths task 3.5 (design decision 10). Verification only; nothing
in the repository was changed. State: main at 9b6516466, the build in
`build/amiga` of 2026-11-30 23:22 (newer than the last commit under
`programs/`, `libs/`), used read-only; runs with `corpusrun case` and an
environment file whose `work`/`run-dir` point into the scratchpad.

## Answer

No, not for every form. One form gives an empty string whose first byte
is not 0:

* **A string Function left through `End Function` without `Function
  Return`** (also a Function whose `Function Return` is skipped on one
  path, `If c Then Function Return "a"`). Length 0, but `s[0]` is what the
  work area held before. Fix B (`move.b (a0)+,d0 : beq.s rare`) would
  return those stale bytes where the port returns 0 today (#288).
  The cause is in the compiler and is the original's (blitz2.s 10572-10609
  and 13899); it also breaks concatenation and writes one byte in front of
  the string work area. I found no issue for it (searched the issues for
  "End Function" a3, "Function Return" string, and docs/, TODO.md): a new
  original bug, see "The form without terminator".

All other forms checked have the 0 behind the last character (table
below), in both compilers and with both library sets.

Two limits beyond that:

* The 0 is written by the compiler at a3, and a3 is where the library
  routine that built the string left it. B is therefore only as good as
  "a3 = start + length" of every string-returning routine. The port's
  libraries hold it (the ones that did not are fixed: #52, #161, #277,
  #424, #461, #465, #519, #618, #718, #743, #783, #784, #795,
  docs/libs/deviations.md:137-986). A library the port does not build (a
  third-party userlib, an original `.obj`) may not: the original
  rilesdebuglib `PeekMax$(adr,1)` returns length 1 with a second character
  at `s[1]` and a3 behind it (#718), so `Cvi(PeekMax$(adr,1))` would read
  that character under B. Fix A (the length from the stack) is right for
  these too.
* Cvl/Cvq share `cvbytes` but cannot use B: one terminator covers one
  missing byte, a 1-character string is `c,0,x,y` (measured: the bytes
  behind the 0 are stale, control case `lit_a_full` = $61005A5A).

## Recommendation

**Keep A only** as things are. B is correct only after the compiler bug
above is fixed (End Function of a string Function must leave a
terminated empty string), and even then it trades #288's guarantee for a
contract on every string-returning library, the port's and foreign ones,
for 18 cycles more than A (28 against 10, perf-group2-causes.md:121-128).
If the user wants B: first the issue and fix of the End Function bug
(changes the executables of every string Function, PREV_INTENDED), then B
with the probe below as its test; the foreign-library limit stays and
would be a declared deviation.

B does not reach AB3 mode at all: blitz2-ab3 with an `.ab3` source links
AmiBlitz3's own libraries (`Blitz3:BlitzLibs/...`), whose Cvi is the
original blind read (disassembly below). Only blitz2 and blitz2-ab3's BB2
mode link `libs/acidlibs/stringfunclib.c`.

## Why almost every form has the 0

One place writes it, for every form. A string expression that ends as a
value (an argument, an operand) ends in `evalexit`,
programs/blitz2/src/eval.c:1140-1142, which calls `sbtolong`
(eval.c:884-905): `pokewd(ceos[0])` = `clr.b (a3)+` (eval.c:41-44, :888),
then the start of the string into Dn (`move.l base(a5),d0`, or `move.l
4(sp),d0 : move.l (sp)+,(sp)` when the base was pushed inside another
string expression). a3 is the end of the string for every leaf:

| leaf | compiler | library routine, a3 afterwards |
|---|---|---|
| variable, array element, NewType field, parameter | `stvar` eval.c:5415-5427, template `stvarget2` main.c:360-366: length from -4 of the text, 0 and no copy when the variable has no memory | strings1lib `stringmode_c` strings1lib.c:60-64: copies `len` bytes, `*blitz_string = 0`, a3 on the 0 |
| literal | `litemit` eval.c:4871-4880 | the same copy |
| library function result | `libresult` eval.c:4625-4643 | the function: d0 = length, a3 = end (stringfunclib.c:36-42) |
| procedure result | `procresult` eval.c:5340-5359: `subq #1,a3` (`deca3`), because `Function Return` ended in `clr.b (a3)+` (`funcret` tokens2.c:233-245) | - |
| concatenation | the parts are appended at a3, no 0 between them | - |

So the argument is always a copy in the work area with its own 0; the
variable's memory and its terminator are never read by Cvi. The
assignment does rewrite the terminator anyway: `strcopy_c`
strings2lib.c:57-61 (`*d = 0` after the copy, also for length 0,
strings2lib.c:76-78), reached from `stringass` strings2lib.c:90-123 for
every assignment whether the memory is reused or not.

Executable bytes (port, BB2 mode; `keep/port-forms.dis`, the probe
program): all 78 calls of Cvi (`jsr $6f1a`) are preceded by `421b`:

    74x  421b       clr.b (a3)+
         202d 8008  move.l -32760(a5),d0
         45ef 0004  lea 4(sp),a2
         4eb9 ....  jsr Cvi
     4x  421b       clr.b (a3)+           (inside a string expression)
         202f 0004  move.l 4(sp),d0
         2e9f       move.l (sp)+,(sp)
         45ef 0004  lea 4(sp),a2
         4eb9 ....  jsr Cvi

AB3 mode (`keep/ab3-forms.dis`): all 78 calls (`jsr $728a`) likewise
(74 `421b : 202d 8008 : 45ef 0004 : jsr`, 4 with `202f 0004 : 2e9f`).
Its Cvi is `2040 2640 1018 e148 1010 4e75` (movea.l d0,a0 : movea.l d0,a3
: move.b (a0)+,d0 : lsl.w #8,d0 : move.b (a0),d0 : rts), AmiBlitz3's.

A variable without memory, from the same disassembly (the copy is
skipped, the 0 still written at the string base):

    7000 2f00 4a92 6700 000e   moveq #0,d0 : move.l d0,-(sp) : tst.l (a2) : beq.w +14
    2052 5948 2e98 4eb9 ....   movea.l (a2),a0 : subq #4,a0 : move.l (a0)+,(sp) : jsr copstring
    421b 202d 8008             clr.b (a3)+ : move.l base,d0

## Measured: the probe

`t/cviprobe.test.bas` (scratchpad). Before each call `dirty{}` fills the
first 60 bytes of the work area with "Z"; after `v=Cvi(X)` a3 is the
start of the argument (Cvi sets it), `MOVE.l (a3),d0 : PutReg d0,p` reads
its first four bytes. Controls: `Cvi("a")` p = $61005A5A, `Cvi("")`
$005A5A5A, `Cvi("ab")` $6162005A (exactly one 0, the rest stale).
"ok" = `s[len]` is 0 (1 character: p = $6100xxxx; empty: p = $00xxxxxx).

Cells: P = blitz2 + port libs; C = blitz2 + CD libs (its Cvi reads
blind, so `v` = c*256 is a second proof for 1-character strings, also
for the nested forms); A = blitz2-ab3, AB3 mode, AmiBlitz3's libs;
a fourth run, blitz2-ab3 in BB2 mode with the port libs
(`run-ab3bb.log`), gave exactly P's results and has no column.

| form | example | P | C | A | terminator from |
|---|---|---|---|---|---|
| literal | `"a"`, `""` | ok | ok | ok | copstring + ceos |
| variable | `a$`; empty `e$=""`; never assigned | ok | ok | ok | stvar; no memory: ceos alone |
| variable after a shorter assignment | `t$="WXYZWXYZ" : t$="a"`, `: u$=""` | ok | ok | ok | copy by header length |
| variable whose own 0 was overwritten | `Poke.b &k$+1,$EE` | ok | ok | ok | the copy's 0, not the variable's |
| array element | `sa$(1)`, shorter, never assigned | ok | ok | ok | stvar |
| NewType field | `r\s`, `ra(1)\s`, `*pr\s`, never assigned | ok | ok | ok | stvar |
| concatenation | `"a"+""`, `e$+a$`, `a$+e$`, `e$+""+nv$` | ok | ok | ok | ceos |
| Chr$ (inline), Chr$(0) | `Chr$(97)` | ok | ok | ok | ceos |
| Mid$ Left$ Right$ UnLeft$ UnRight$ | `Mid$("xay",2,1)`, `Left$("abc",0)`, `Mid$("abc",5,1)` | ok | ok | ok | function's a3 + ceos |
| StripLead$ StripTrail$ LSet$ RSet$ Centre$ String$ LCase$ UCase$ | incl. `String$("a",0)`, `StripLead$("   ",32)` | ok | ok | ok | same |
| Replace$ | to "a", empty find (#424), to "" | ok | ok | ok | same |
| Mki$ directly | `Mki$($6100)`: bytes 61 00 then the 0; `Mki$($6162)` | ok | ok | ok | mkistring a3 += 2, ceos |
| Mki$/Mkl$ cut | `Left$(Mki$($6162),1)` | ok | ok | ok | same |
| Str$ UStr$ | `Str$(7)` | ok | ok | ok | same |
| Peek$ Peeks$ (string from memory) | `Peek$(&a$)`, `Peeks$(&a$,1)`, `Peeks$(&a$,0)`, Peek$ of an empty string | ok | ok | ok | same |
| Function result | `Function Return "a"`, `""`, `x$`, `Mid$(x$,2,1)`; `fe{}+fa{}` | ok | ok | ok | funcret's ceos, deca3, ceos |
| **Function without Function Return** | `Function$ fn{} : End Function` | **no** | **no** | **no** | none: `s[0]` stale ($5A) |
| parameter in a Function / Statement | `inpar{"a"}`, `{a$}`, `{""}`, `{Mid$(...)}`, `stpar{"a",r}` | ok | ok | ok | stvar (local, a4) |
| Read from Data | `Read rd$` | ok | ok | ok | stvar |
| Edit$ from a file | `x$=Edit$(80)`, `Cvi(Edit$(80))`, empty line | ok | ok | ok | function's a3 + ceos |
| Inkey$ from a file | `Cvi(Inkey$)`, `x$=Inkey$(1)`, at the end of the file (empty) | ok | ok | ok | same |
| Fields/Get record | `MaxLen fl$=4 : Fields 0,fl$ : Get 0,1` | ok | ok | ok | stvar |
| nested in a string expression | `"abc"+Mki$(Cvi(a$)+1)`, with `Mid$`, `fa{}`, `e$` | code only (the same compiled code as C; the port's Cvi cannot show it) | ok, by value | ok, by value | ceos, base from the stack |

Not run: `Inkey$` without input in a CLI run is a runtime error (#193,
docs/libs/deviations.md:92; the run ends in "Software Failure" with the
port libs, the CD libs return one character); Inkey$ in Blitz mode
(BlitzKeys), Par$, the requester and device functions. They are library
function results, the same compiler path (libresult + ceos); their a3
rests on the library audit above, not on a run here.

Cell C detail: with the CD's Cvi every 1-character form returns c*256
(the 0 is there); every empty form except the one below returns $00xx
(`s[0]` = 0, `s[1]` stale), which B's rare path would handle.

## The form without terminator

`End Function` of a string Function writes only the length 0
(tokens2.c:1033-1036: `moveq #0,d0 : move.l d0,-(sp)`), no string. The
caller always takes back one byte for the 0 it expects from `Function
Return` (`deca3`, eval.c:5349-5350). Port executable, `v=Cvi(fn{})`
(`keep/port-forms.dis`, $21de):

    266d 8008   movea.l base,a3
    2f2d 8008   move.l base,-(sp)        pusha3
    2b4b 8008   move.l a3,base
    4eb9 ....   jsr fn                   moveq #0,d0 : move.l d0,-(sp) : move.l (sp)+,d0 : rts
    534b        subq.w #1,a3             a3 = base-1
    2b5f 8008   move.l (sp)+,base
    2f00        move.l d0,-(sp)
    421b        clr.b (a3)+              the 0 goes to base-1
    202d 8008   move.l base,d0           the string: base, length 0, s[0] stale
    45ef 0004   lea 4(sp),a2
    4eb9 ....   jsr Cvi

Measured (`m/mini.test.bas`, blitz2 with the port and with the CD libs,
the same results; in AB3 mode only the probe's `func_noreturn` was run,
p = $5A...):

* `Cvi(fn{})`: first bytes $5A5A5A5A; the CD's Cvi returns $5A5A, the
  port's 0 (length test). With a body that used a string
  (`zz$="0123456789"`): $30313233.
* `"abc"+fn{}+"d"` = "abd" + Chr$(0) (length 4), expected "abcd"; with
  the body above "abc0"; `fc{0}` with `If c Then Function Return "a"`:
  "abd" + Chr$(0).
* As the first string of a statement the `clr.b` hits the byte in front
  of the string work area (base-1): a write outside the buffer.

Proposed (coordinator's): severity and topic as for #940's neighbours
(compiler/Procedures, wrong result + memory); a fix would make End
Function leave a terminated empty string at the string base
(`geta3 : ceos` before the length), so `deca3` lands on the start.

## Files

The probe programs are kept in `reports/cvi-terminator/`:
`cviprobe.test.bas` (every argument form; run with `corpusrun case`,
`--side originals` for the CD's libraries, and with blitz2-ab3 in both
source modes) and `mini.test.bas` (End Function, Inkey$). The logs, the
executables and their disassemblies (`m68k-amigaos-objdump -b binary`)
were disposable and are not kept.
