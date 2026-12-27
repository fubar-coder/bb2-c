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
  of a Case. debuglib's trap saves and restores all registers
  (`_mytrap1` in `libs/acidlibs/debuglib.c`; read, not yet tested).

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
