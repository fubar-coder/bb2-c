# Design

## Context

Today (`doselect`, `docase`, `dodefault`, `doendsel` in
`programs/blitz2/src/tokens1.c`, `popselect` in `stmts.c`): Select pushes `sE`
(runtime error checking only) and the value, each Case compares with `(a7)`,
End Select and Pop Select remove both. A string is a copy in memory of its
own, its address on the stack.

Constraints:

- COMPILE/RUN makes one pass: at Select the compiler does not know its Cases,
  at Default not whether a Case follows.
- A program must run with the CD's `acidlibs`; `casestrcomp` reads the
  Select's string address from the stack.
- With runtime error checking a trap stands in front of every statement, also
  of a Case. d0 and d1 keep their values over the trap, also when the
  debugger stops there (tested, section "Findings of the work"); a failed
  comparison branches behind the trap of the next Case.

## Goals / Non-Goals

**Goals:** nothing on the stack in a body; the values and the order of
evaluation of today.

**Non-Goals:** a jump table; direct string comparisons
(`string-direct-paths`); the debugger (#1430); a warning for a
repeated Case (#1452).

## Decisions

### 1. How long the value lives

A Case is reached only by the failed comparison of the Case before it, and a
match ends the search. So the value lives from Select to the match, and only
the Case expressions run in between.

A label in front of a Case belongs to the body before it: the branch to the
end lies behind the label. A jump there leaves the Select (tried 2026-12-27).

Two places need the value longer: code between Select and the first Case
(decision 4) and a Case behind Default (decision 5).

### 2. Numbers

The value stays in d0, a 48.16 value in d0/d1.

- A constant Case: `cmpi #k,d0`; for a Word 8 cycles where today's load and
  comparison take 16 (counted, not measured).
- Any other Case is evaluated like the right operand of `value=case`: with d0
  in use, so that the evaluator saves it around calls.
- Where the types differ, a copy of the value is converted, never d0 itself,
  since the next Case needs it. The rules of #1238, #1302, #1321 and #1358 stay.

Compared: **the stack until the match** keeps today's comparisons but costs
an instruction in every body and a memory access per Case; **a slot in the
frame or a hidden global** is overwritten by a recursion through a Gosub in
the code of decision 4.

If the evaluator cannot keep d0 for some Case expression (task 1.3), that Case
alone pushes d0 before the evaluation and takes it back behind the comparison.

### 3. Strings

The text is copied into memory of its own and its address (4 bytes) is on the
stack, as today, while the search runs. The address is removed and the memory
freed where the search ends: in front of the body of a match, at Default, and
behind the last Case when nothing matches. For the last one the body before
gets a branch over the freeing code.

Compared: **a hidden string variable** saves the allocation per Select and
all freeing, but is not safe with a Gosub recursion through the code of
decision 4 (the user's objection) and keeps the last string allocated.

The price is the freeing code in each body; measured in task 3.2.

### 4. Code between Select and the first Case

An example of the CD (`cursor off` in a terminal program):

```
Select b
  WBox x*8,y*8,x*8+8,y*8+7,0
  Case 10
```

It runs whatever matches, and changes to the variables no longer matter.
When the first statement behind Select is not Case, Default or End Select,
the compiler pushes the number and takes it back at that Case, Default or End
Select. Pop Select removes it (a string as well).

The push belongs to the Select: it stands in front of the statement's trap
record and of a label. Otherwise SKP over the statement, or a jump back to
the label, would leave the stack wrong. Empty lines, comments and directives
are no statements here.

A Case inside an If of that code would be skipped with the value still on the
stack; that is the reason for P5. The compiler knows the block depth
(`forblockend`, #1440).

### 5. Case behind Default

Today the Default body has no branch to the end, so the program goes on with
the comparisons: both bodies run. The original's source does the same
(`fillbra`, `blitz2.s:13099`). At Default the compiler cannot know that the
value is still needed, and decision 1 of the proposal excludes keeping it.

Compared: **a branch to the end behind Default** would make the Case dead
code without a word. The error `Case behind Default` says what to change.

The documentation shows both ways to share the Default body. Closest to the
old meaning, a Select inside Default (`x` saved before if the body changes it
or the expression has side effects):

```
Select x
  Case 1 : NPrint "one"
  Default
    NPrint "default"
    Select x
      Case 2 : NPrint "two"
    End Select
End Select
```

Or the shared part as a Statement, called by both:

```
Statement deflt{} : NPrint "default" : End Statement
Select x
  Case 1  : NPrint "one"
  Case 2  : deflt{} : NPrint "two"
  Default : deflt{}
End Select
```

Both printed the same as the old form for x = 1 to 3 (2026-12-27).

### 6. Empty and repeated Cases stay

`Case 2 : Case 2` and `Case 2 : Case 3` compile today and stay allowed. The
first match runs its own body, here an empty one, and goes to End Select; no
body is shared as in C, and `Case 1,2` is a syntax error. The site says so.

### 7. The runtime check goes

What "End Select/Case/Default without Select" found, a stack that does not fit
the Select, cannot happen in a body any more.

### 8. Evidence

One-off scans of 640 detokenised sources of the CD, by the text, approximate,
duplicates possible: 192 Select, 23 of them with a string; 189 with constant
Cases only; 36 Pop Select; one with code in front of the first Case; no Case
behind Default, no repeated Case, no Case in an inner block.

### 9. Findings of the work

**Does the evaluator keep d0 (task 1.3)?** Yes, for every kind of operand; but
a Case that needs all of d0 to d7 needs the fallback of decision 2.

*Run:* the test `select-operand` compares a left operand of each type (Byte,
Word, Long, Quick, Float in d0, a 48.16 value in d0/d1) with 55 kinds of right
operand, once equal and once not: library functions, Functions (one with a
Select of its own), an OS call, elements of arrays, lists and pointers, string
functions and comparisons, `Used` and `Addr`, whole-number, Quick, 48.16 and
Float operations with their library routines, MOD, shifts, bit operations,
`^`. It passes with the CD's and the C libraries, without and with runtime
error checking, and with the overflow check. The statement traps are covered
below.

*Only read* (`programs/blitz2/src/eval.c`): that no other node writes below its
result register. Variables, constants and addresses write D(regat) only;
calls save what lies below it (`savereg`, `savem`: libraries, procedures, OS,
Float and 48.16 routines); array indexes, `Used` and the overflow check save
d0 themselves; the runtime checks are thunks that keep d0 and d1.

Exceptions:

| Case expression | Where | Fallback of decision 2 |
|---|---|---|
| One that needs all of d0 to d7 (beside a 48.16 value: more than six of them): "Expression too Complex" as a right operand, compiles as a Case today, e.g. `Select w : Case c1+(c2+(c3+(c4+(c5+(c6+c7*c8)))))` or `Select q*n : Case h*c1+(h*c2+(h*c3+h*c4))` (run: `select-operand`, `deep_cases`; both forms compiled) | `conmemerr` in the typing pass (`exprtree_pre`, `p5reg`, `p5shift`, `p5check`) | **needed** |
| `Ern` as a node (`doern`, `errnumemit`) puts its result in d0 whatever the register | `eval.c:3359`, `eval.c:3368` | no: the token has no name in the token list, no source reaches it (read) |

The fallback cannot be chosen from the kind of the expression: the compiler
finds out that the registers do not suffice while it builds the expression.
Two more places assume register 0 for a Case today (read): `selwidecase` ends
in `internalerr` with another register, and `p5caseconst` recognises only
loads of d0 as a constant.

**The statement trap, EVL and EXC (task 1.3).** They keep d0 and d1.

*Run:* `select-operand`, `statement_registers` (a value in d0 and in d1 over the
trap of a `Goto`, the program compiled with checks and run without the debugger)
and `debugger_select` (stopped between two statements with known values in d0
and d1, and at the first Case of a Select of a Long, a 48.16 value and a
string: EVL, EXC of an assignment and of a `Gosub` with a Select of its own,
STP). *Only read:* `_mytrap1` of debuglib and rundebuglib; the CD's module and
the CD's debuglib were not run with a stop. With the CD's debuglib a call in EVL
or EXC overwrites the saved registers (#1444, fixed in the port).

A trap lies only between the value and the first Case: a failed comparison
branches behind the trap of the next Case (`debugger_select`: STP from the first
Case goes to the body of the second). So the debugger does not stop at a later
Case.

**Pop Select twice.** Two `Pop Select` in a row for two nested Selects both take
the size of the inner value, in the original as well: a7 is wrong if the types
differ in size, and with checks the program stops (bug-orig test
`compiler-popselect-twice`). In a body the change removes the cause, since Pop
Select does nothing there.

**Select before the change (task 1.2).** Cycles of one Select with empty
bodies and five Cases, the empty For loop subtracted, the largest of six runs of
`perf_bselect` and `perf_bselectchk`. All of them are measured on the
cycle-exact A500 (68000, Kickstart 1.3, Blitz mode), none is estimated. A 48.16
value includes its computation (`q*n`), a checked value the traps of Select
and of the first Case.

| Value | Cases | first matches | last matches | none | checked: first | last | none |
|---|---|---|---|---|---|---|---|
| Byte | constant | 86 | 224 | 219 | 1353 | 1757 | 1376 |
| Byte | variable | 106 | 261 | 259 | 1374 | 1792 | 1424 |
| Word | constant | 74 | 161 | 167 | 1334 | 1697 | 1318 |
| Word | variable | 78 | 189 | 187 | 1344 | 1717 | 1338 |
| Long | constant | 84 | 227 | 225 | 1359 | 1752 | 1383 |
| Long | variable | 97 | 247 | 245 | 1352 | 1783 | 1393 |
| Quick | constant | 85 | 227 | 225 | 1373 | 1752 | 1383 |
| Quick | variable | 96 | 247 | 245 | 1352 | 1772 | 1404 |
| Float | constant | 92 | 227 | 225 | 1359 | 1752 | 1383 |
| Float | variable | 89 | 247 | 253 | 1352 | 1772 | 1404 |
| 48.16 | constant | 408 | 569 | 562 | 1701 | 2134 | 1749 |
| 48.16 | variable | 447 | 749 | 730 | 1737 | 2293 | 1906 |
| String | constant | 5019 | 9146 | 9145 | 6273 | 10660 | 10282 |
| String | variable | 5066 | 9413 | 9411 | 6329 | 10956 | 10572 |

| Other form | Unchecked | Checked |
|---|---|---|
| a Long, only a Default | 44 | 1300 |
| a Long, `n=1` in front of the first Case, which matches | 109 | 1745 |
| a Word, five Long variables, the last matches | 266 | 1788 |
| a Word, the Cases `w1+w2`, `w2*w3`, `al(n)`, the last matches | 295 | 1741 |
| a Long, one Case, left by Pop Select and Goto | 94 | 1726 |

**Bytes before the change (task 1.2).** Counted in the size of the executables:
eleven copies less one, divided by ten; a relocation is included, so is the
debug record of a statement with checks. A Case is one more Case in a Select,
its body's statement subtracted.

| Value | Select, End Select | constant Case | variable Case | checked: Select, End Select | constant Case | variable Case |
|---|---|---|---|---|---|---|
| Byte | 14 | 18 | 20 | 48 | 38 | 40 |
| Word | 8 | 14 | 14 | 42 | 34 | 34 |
| Long | 8 | 16 | 14 | 42 | 36 | 34 |
| Quick | 8 | 16 | 14 | 42 | 36 | 34 |
| Float | 8 | 16 | 14 | 42 | 36 | 34 |
| 48.16 (`q*n`, its computation included) | 28 | 20 | 28 | 68 | 42 | 48 |
| String (a constant of five characters) | 80 | 60 | 58 | 116 | 80 | 78 |

A Default costs 4 bytes (checked 24); a statement in front of the first Case
costs nothing beyond itself.

## Risks / Trade-offs

- [A Case expression that destroys d0 gives wrong branches without an error]
  → task 1.1 covers every pair of types and every kind of call as a Case,
  before the code changes.
- [A program that forgets Pop Select works here and fails with the original
  compiler] → named in the documentation.
- [SKP over the Select statement itself: the Cases compare with a random
  value] → as today without the check; for #1430.
- [A jump from outside into the code in front of the first Case leaves the
  stack wrong and is no longer reported] → documented; none known on the CD.
- [Freeing code in each body makes string Selects longer] → measured.
