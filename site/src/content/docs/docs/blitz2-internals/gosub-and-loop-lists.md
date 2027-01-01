---
title: The lists of Gosubs and For loops
description: How a program with runtime error checking keeps track of its
  active Gosubs and open For loops, drawn step by step, with the way into the
  source.
sidebar:
  order: 7
---

A program compiled with runtime error checking keeps two linked lists while
it runs: one of the `Gosub`s that have not returned yet, and one of the `For`
loops that have not ended yet. This page explains how the lists are built,
follows them through a small program, and then shows where to find each step in
the source.

You should know what a stack is and be able to read a few lines of 68000
assembler. What the statements themselves do is on the page
[Program flow](/docs/language/program-flow/#labels-goto-and-gosub).

## Why the lists exist

`Gosub` and `For` leave something on the stack: a `Gosub` the address to
return to, a loop its end value and perhaps more. `Return` and `Next` rely on
finding it there. If a program jumps to a subroutine with `Goto`, its `Return`
takes whatever lies on the stack as an address and jumps there, and the program
usually crashes.

Runtime error checking has to notice that before it happens. Looking at the
stack alone is not enough, because any value on it may look like the right one
by chance. With the lists, the program knows where its newest `Gosub` and its
newest loop are. `Return` compares that place with the stack and reports
"Return without Gosub" if they do not fit; `Next` does the same and reports
"Next without For".

The lists have a second use: a debugger can follow them to find out from where
the current subroutine was called and which loops are running.

Only a program compiled with the option **Runtime Error Debugger** has the
lists. Without it, none of what follows is in the program: no lists, no checks
and no frame for the main program.

## The frame: where the lists begin

Each list begins with its *head*, a long word that holds the address of the
newest entry, or 0 when the list is empty. Both heads lie in a *frame*, a small
block on the stack that register a4 points to for as long as the code that owns
it runs.

The main program gets its frame when the program starts, and each `Statement`
and `Function` makes one on every call. This is the frame of a procedure. The
offsets are counted from a4:

| Address | Content |
|---|---|
| `a4+8` and above | String parameters, if there are any |
| `a4+4` | Return address of the call |
| **`a4`** | The caller's a4 |
| **`a4-4`** | **Head of the list of `Gosub`s** |
| **`a4-8`** | **Head of the list of loops** |
| `a4-12` and below | Local variables, including the other parameters |

The main program's frame has the same form, but there is no caller and there
are no local variables:

| Address | Content |
|---|---|
| `a4+4` | Return address to the program's caller, for example the Shell |
| **`a4`** | 0: there is no frame above this one |
| **`a4-4`** | **Head of the list of `Gosub`s** |
| **`a4-8`** | **Head of the list of loops** |

:::note[How to read the tables]
The 68000's stack grows towards lower addresses. All tables on this page show
high addresses at the top and low addresses at the bottom, so whatever is
pushed next appears **below** the last row. Register a7, the stack pointer,
always points to the last row.
:::

## What an entry is

An entry is a single long word on the stack. It holds the address of the entry
before it, or 0 if there is none. That is the whole link: the head leads to the
newest entry, that one to the one before, and so on until a 0.

What the entry belongs to lies directly below it, where it was pushed right
after the entry:

* Below the entry of a **`Gosub`** is the return address, always one long word.
* Below the entry of a **`For`** loop are the values that the loop needs in every
  pass and that are not part of its instructions, 0 to 12 bytes.

These are the values of a loop, in the order in which they are pushed:

| Value | On the stack when | Size |
|---|---|---|
| Address of the counter | the counter is an array element or a field behind a pointer | 4 bytes |
| End value | it is not a constant | 4 bytes, 2 for a Byte or Word counter |
| Step | it is not a constant | 4 bytes, 2 for a Byte or Word counter |

So `For x=1 To 2` has only its entry on the stack, and `For y=1 To n` its entry
and the value of `n`. The entry does not say how many bytes follow. The
compiler knows that from the source, and writes it into the code of `Next`.

Because the entries lie on the stack among the return addresses, nobody has to
allocate or free memory for them. They come and go with the subroutine or the
loop they belong to.

## A worked example

This program calls a subroutine that runs two nested loops, and calls a second
subroutine from the inner one:

```blitzbasic
DEFTYPE .l
n=2
Gosub outer
NPrint "end"
End

outer:
  For x=1 To 2
    For y=1 To n
      Gosub inner
    Next
  Next
  Return

inner:
  NPrint x," ",y
  Return
```

It prints:

```text
1 1
1 2
2 1
2 2
end
```

Now let us stop it at six places and look at the stack. An arrow means that the
cell holds that address: "→ `a4-12`" is the address of the cell `a4-12`. What is
new or changed since the step before is bold.

### Step 1: before the first Gosub

Both lists are empty, and the stack ends with the frame.

| Address | Content | Meaning |
|---|---|---|
| `a4` | 0 | no caller |
| `a4-4` | 0 | head: no `Gosub` |
| `a4-8` | 0 | head: no loop |

### Step 2: in the subroutine outer

`Gosub outer` pushed the old head, 0, and made the cell it landed in the new
head. The call then pushed the return address below it.

| Address | Content | Meaning |
|---|---|---|
| `a4` | 0 | no caller |
| `a4-4` | **→ `a4-12`** | head: `Gosub outer` |
| `a4-8` | 0 | head: no loop |
| **`a4-12`** | **0** | **entry of `Gosub outer`** |
| **`a4-16`** | **address** | **return to `NPrint "end"`** |

### Step 3: in both loops

Each `For` did the same with the other head. The loop over `x` found the head
at 0, so its entry holds 0. The loop over `y` found the entry of `x`, so its
entry leads there. The end value `n` is not a constant, so its value, 2, lies
below the entry of `y`.

| Address | Content | Meaning |
|---|---|---|
| `a4` | 0 | no caller |
| `a4-4` | → `a4-12` | head: `Gosub outer` |
| `a4-8` | **→ `a4-24`** | head: loop over `y` |
| `a4-12` | 0 | entry of `Gosub outer` |
| `a4-16` | address | return to `NPrint "end"` |
| **`a4-20`** | **0** | **entry of the loop over `x`** |
| **`a4-24`** | **→ `a4-20`** | **entry of the loop over `y`** |
| **`a4-28`** | **2** | **end value of `y`** |

### Step 4: in the subroutine inner

`Gosub inner` adds the second entry to the list of `Gosub`s. It leads to the
first one, past the loops that lie between them.

| Address | Content | Meaning |
|---|---|---|
| `a4` | 0 | no caller |
| `a4-4` | **→ `a4-32`** | head: `Gosub inner` |
| `a4-8` | → `a4-24` | head: loop over `y` |
| `a4-12` | 0 | entry of `Gosub outer` |
| `a4-16` | address | return to `NPrint "end"` |
| `a4-20` | 0 | entry of the loop over `x` |
| `a4-24` | → `a4-20` | entry of the loop over `y` |
| `a4-28` | 2 | end value of `y` |
| **`a4-32`** | **→ `a4-12`** | **entry of `Gosub inner`** |
| **`a4-36`** | **address** | **return to the `Next` of `y`** |

The entries of the two lists are mixed on the stack, in the order in which the
program made them. Each list still has its own thread through them:

```mermaid
flowchart TB
  subgraph L["Loops"]
    direction TB
    LH["head<br/>a4-8"] --> L2["loop over y<br/>a4-24"]
    L2 --> L1["loop over x<br/>a4-20"]
    L1 --> L0["0"]
  end
  subgraph G["Gosubs"]
    direction TB
    GH["head<br/>a4-4"] --> G2["Gosub inner<br/>a4-32"]
    G2 --> G1["Gosub outer<br/>a4-12"]
    G1 --> G0["0"]
  end
```

### Step 5: back from inner, and out of the loop over y

`Return` copied the content of the newest entry, → `a4-12`, back into the head
and removed the entry and the return address. That is the state of step 3
again. The loop over `y` then runs `Gosub inner` a second time. When it ends, it
leaves the stack in the same way: its end value goes, and its entry goes back
into the head.

| Address | Content | Meaning |
|---|---|---|
| `a4` | 0 | no caller |
| `a4-4` | **→ `a4-12`** | head: `Gosub outer` |
| `a4-8` | **→ `a4-20`** | head: loop over `x` |
| `a4-12` | 0 | entry of `Gosub outer` |
| `a4-16` | address | return to `NPrint "end"` |
| `a4-20` | 0 | entry of the loop over `x` |

The second pass of `x` starts the loop over `y` anew and makes the same entries
in the same places.

### Step 6: at NPrint "end"

The loop over `x` has ended and `outer` has returned. The stack is as it was in
step 1, and both lists are empty.

| Address | Content | Meaning |
|---|---|---|
| `a4` | 0 | no caller |
| `a4-4` | **0** | head: no `Gosub` |
| `a4-8` | **0** | head: no loop |

### See it for yourself

This version of the program prints both lists on the way, the newest entry
first. The statement `lists` takes the caller's a4 from its own frame, reads the
two heads there, and follows each list until it finds a 0:

```blitzbasic
DEFTYPE .l

Statement lists{}
  PutReg a4,me                 ; the frame of this statement
  frame=Peek.l(me)             ; the caller's a4
  Print "  Gosubs:"
  entry=Peek.l(frame-4)        ; the head
  While entry<>0
    Print " a4-",frame-entry
    entry=Peek.l(entry)        ; the entry before it
  Wend
  NPrint ""
  Print "  loops:"
  entry=Peek.l(frame-8)
  While entry<>0
    Print " a4-",frame-entry
    entry=Peek.l(entry)
  Wend
  NPrint ""
End Statement

n=2
NPrint "start" : lists{}
Gosub outer
NPrint "end" : lists{}
End

outer:
  NPrint "in outer" : lists{}
  For x=1 To 2
    For y=1 To n
      Gosub inner
    Next
    NPrint "behind y" : lists{}
  Next
  Return

inner:
  NPrint "in inner, ",x," ",y : lists{}
  Return
```

The output begins like this and shows steps 1, 2, 4 and 5:

```text
start
  Gosubs:
  loops:
in outer
  Gosubs: a4-12
  loops:
in inner, 1 1
  Gosubs: a4-32 a4-12
  loops: a4-24 a4-20
in inner, 1 2
  Gosubs: a4-32 a4-12
  loops: a4-24 a4-20
behind y
  Gosubs: a4-12
  loops: a4-20
```

:::caution
Compile this program with **Runtime Error Debugger** switched on. Without it
there are no lists, and the program reads from addresses that mean nothing.
:::

## The code the compiler writes

The listings show the code of a program with runtime error checking. They leave
out two things that have nothing to do with the lists: the check point in front
of every statement, and a check for enough stack space in front of a `Gosub` and
a `For`, which only a program run from the editor has.

Three short routines do the checking. The listings call them `gosubret`,
`gosubpop` and `nextchk`, as the source does. The compiler adds them to the
program when they are needed.

### Gosub and Return

`Gosub inner`:

```asm
  move.l  -4(a4),-(a7)    ; push the old head: this is the new entry
  move.l  a7,-4(a4)       ; the head is now the address of the entry
  jsr     inner           ; push the return address and go
```

An `On n Gosub` does the same, but only once it has found a label for the value
of `n`. If there is none, it changes neither the stack nor the list.

`Return`:

```asm
  jsr     gosubret        ; check, and take the entry out of the list
  rts                     ; go on behind the Gosub
```

And this is `gosubret`. When it starts, its own return address is on top of the
stack, the one of the `Gosub` lies 4 bytes above it, and the entry 8 bytes:

```asm
gosubret:
  lea     8(a7),a0        ; where the entry must be
  cmpa.l  -4(a4),a0       ; is the newest entry there?
  bne     returnerr       ; no: "Return without Gosub"
  move.l  (a0),-4(a4)     ; the head is the entry before it again
  move.l  4(a7),(a0)      ; move the Gosub's return address up one cell
  move.l  (a7)+,(a7)      ; and the own one behind it
  rts                     ; back to the rts of Return
```

The two moves at the end close the gap that the entry leaves, so that the `rts`
of `Return` finds the return address of the `Gosub` and nothing else.

### Pop Gosub

`Pop Gosub` forgets a `Gosub` without returning. It is one call:

```asm
  jsr     gosubpop        ; check, and remove entry and return address
```

`gosubpop` makes the same check as `gosubret`, puts the entry's content back
into the head and takes both long words off the stack. The program goes on with
the next statement.

### For and Next

This is `For y=1 To n` from the example, with 4 bytes of values on the stack:

```asm
                          ; y is already 1
  move.l  -8(a4),-(a7)    ; push the old head: this is the new entry
  move.l  n(a5),d0
  move.l  d0,-(a7)        ; push the end value
  lea     4(a7),a2        ; the entry lies above the 4 bytes of values
  move.l  a2,-8(a4)       ; the head is now the address of the entry
  bra     test            ; compare before the first pass
body:
```

The head changes last, when all values are on the stack. If the end value or the
step causes a runtime error, the list is still as it was before the `For`.

A loop without values, such as `For x=1 To 2`, needs no `lea`: its entry is on
top of the stack, and `move.l a7,-8(a4)` stores the address directly.

The `Next` that belongs to it:

```asm
  lea     4(a7),a2        ; where the entry of this loop must be
  jsr     nextchk         ; is it the newest one?
  addq.l  #1,y(a5)        ; add the step
test:
  move.l  (a7),d0         ; the end value
  cmp.l   y(a5),d0
  bge     body            ; not passed yet: another pass
  addq.w  #4,a7           ; the values off the stack
  move.l  (a7)+,-8(a4)    ; the entry off the stack, back into the head
```

The check itself is short, because the address is already in a2:

```asm
nextchk:
  cmpa.l  -8(a4),a2       ; is the newest entry there?
  bne     nexterr         ; no: "Next without For"
  rts
```

### Pop For

`Pop For` makes the same check and removes the loop. The number of bytes is
again that of the loop over `y`:

```asm
  move.l  a2,-(a7)        ; keep a2
  lea     8(a7),a2        ; 4 bytes of values, 4 bytes for a2
  jsr     nextchk
  movea.l (a7)+,a2
  addq.w  #4,a7           ; the values off the stack
  move.l  (a7)+,-8(a4)    ; the entry off the stack, back into the head
```

In the source of a program, the loop that a `Pop For` belongs to is the innermost
one around it, and for a second `Pop For` in the same block the next one
outwards.

## What the check finds, and what it misses

Both checks ask the same question: **is the newest entry of the list exactly
where this statement expects it?** The expected place is counted from the stack
pointer:

* `Return` and `Pop Gosub` expect it one cell above the return address on top of
  the stack: at `a7+4`.
* `Next` and `Pop For` expect it above the values of their loop: at `a7` plus
  the size of the values.

### A check that passes

Take the `Return` of `inner` in step 4. The stack pointer is `a4-36`, so the
entry must be at `a4-32`. The head of the `Gosub`s holds `a4-32`: they are equal,
and the program returns.

For the `Next` of `y`, in step 3, the stack pointer is `a4-28` and the loop has
4 bytes of values. The entry must be at `a4-24`, and the head of the loops holds
just that.

### Return without Gosub

This subroutine returns from inside its loop, without a `Pop For`:

```basic
Gosub find
NPrint "found ",i
End

find:
  For i=1 To 10
    If i=3 Then Return      ; "Return without Gosub"
  Next
  Return
```

The entry of the loop still lies on the stack when `Return` runs:

| Address | Content | Meaning |
|---|---|---|
| `a4-4` | → `a4-12` | head: `Gosub find` |
| `a4-8` | → `a4-20` | head: loop over `i` |
| `a4-12` | 0 | entry of `Gosub find` |
| `a4-16` | address | return to `NPrint` |
| `a4-20` | 0 | entry of the loop over `i` |

The stack pointer is `a4-20`, so `Return` expects its entry at `a4-16`. The head
says `a4-12`. They differ, and the program stops with the error. With
`Pop For : Return` the loop's entry is gone first, and the check passes.

The simpler mistake, reaching a subroutine with `Goto`, is found in the same
way: the head is 0, and no place on the stack has the address 0.

### Next without For

Here the inner loop is left with a `Goto` to the outer `Next`, again without a
`Pop For`:

```basic
n=3
For y=1 To 3
  For x=1 To n
    If x=2 Then Goto nextrow
  Next
nextrow:
  NPrint "row ",y
Next                        ; "Next without For"
```

| Address | Content | Meaning |
|---|---|---|
| `a4-4` | 0 | head: no `Gosub` |
| `a4-8` | → `a4-16` | head: loop over `x` |
| `a4-12` | 0 | entry of the loop over `y` |
| `a4-16` | → `a4-12` | entry of the loop over `x` |
| `a4-20` | 3 | end value of `x` |

The outer loop has no values on the stack, so its `Next` expects the entry at
the stack pointer itself, `a4-20`. The head says `a4-16`. The program prints
"row 1" and stops with the error.

### What the check cannot see

The check compares addresses. It does not know which loop or which `Gosub` an
entry was made for. Give both loops the same number of values, and `Next` does
not notice the mistake:

```basic
m=5 : n=2
For y=1 To m
  For x=1 To n
    Goto nextrow            ; Pop For is missing
  Next
nextrow:
  NPrint "row ",y
Next
```

The outer `Next` expects its entry above 4 bytes of values, and finds one there:
that of the inner loop. It then also takes the inner loop's end value, 2, for its
own. The program prints "row 1" and "row 2" and leaves the loop without the other
three rows, and `Next` reports nothing.

When the loops have no values, as in `For y=1 To 5` around `For x=1 To 2`, the
outer loop counts correctly, but one entry stays behind on the stack in every
pass.

Such leftovers show up only at the very end, and only if the program runs past
its last line instead of ending with `End`: it then stops with "Stack Error on
Exit - Unterminated Gosub or For?". That check compares the stack pointer with
its value at the start and does not use the lists.

For the same reason a `Return` always ends the newest `Gosub`. If a subroutine
is left with a `Goto` instead of `Pop Gosub` and `Goto`, the next `Return` goes
back to where that subroutine was called.

The compiler sees some of these mistakes earlier than the program does:
blitz2-compiler
[warns about a missing Pop For](/docs/how-blitz2-works/editor-and-compiler/#loop-warnings).

## Procedures, interrupts and error handlers

**Procedures and recursion.** Every call of a `Statement` or `Function` makes a
new frame with two empty heads. A procedure that calls itself from inside a
subroutine and a loop therefore starts with empty lists, while the lists of the
outer call stay as they are. A `Return` in a procedure without a `Gosub` of its
own is an error, even if the caller is in a subroutine. The way from one frame
to the next is the caller's a4 at the top of each frame, until the 0 of the main
program. `Statement Return` and `Function Return` may stand inside a subroutine
or a loop: they remove the whole frame, with everything below it.

**SetInt.** The code of an interrupt can run between any two instructions of
the program. It gets a frame of its own, with 0 as the caller's a4 and two empty
heads, and gives the old a4 back at its end. The program it interrupted never
notices that its a4 was away.

**SetErr.** An error may happen deep inside procedures, subroutines and loops,
but the handler goes on in the part of the program where `SetErr` stands. So every
[handler that is installed](/docs/language/error-handlers/) has a place in memory, in which
the `SetErr` stores the stack pointer and both heads. The error
goes to the newest handler whose subroutine or main program is still running. Before the
handler starts, the stack pointer and the heads get the stored values,
and a4 points to the frame of the main program again, the only one in which a
`SetErr` can stand. The entries that were made after the `SetErr` are out of
the lists then.

**Return in a program with SetErr or Defer.** A handler ends with its subroutine, and a
[`Defer`](/docs/language/defer/) runs at the end of it. If a `Gosub` can run a `SetErr`
or a `Defer`, `Return` calls a longer form of `gosubret`, and `Pop Gosub` one of `gosubpop`
where something can wait. They make the same check, then end the handlers and run the
`Defer`s of this call, and only then end the call. In every other program the code is the
one shown above. How the program finds what belongs to a call is on the page
[The handlers of SetErr](/docs/blitz2-internals/seterr-handlers/).

**For in a program with SetErr or Defer.** In such a program no loop is left without its
`Pop For`: the compiler
[adds a missing one](/docs/language/program-flow/#a-missing-pop-for) in front of a `Goto`.
So the two examples with `Goto nextrow` above do not go wrong there. `Next` and `Pop For`
also end the handler of the pass and run its `Defer`s, if the loop has any.

**RunErrsOff.** Between `RunErrsOff` and `RunErrsOn` the program still keeps
both lists, and every procedure still has its frame. Only the checks are
missing: `Return` and `Pop Gosub` take their entry out of the list with a few
instructions in place, and `Next` and `Pop For` do not call `nextchk`. That is
why a `Gosub` and its `Return`, or a `For` and its `Next`, may lie on different
sides of these directives.

**Assembler.** All of this depends on a4. Assembler that changes the register must
restore it before the next Basic statement
([Assembler and runtime error checking](/docs/language/inline-assembler/#assembler-and-runtime-error-checking)).

## Following it in the source

The compiler does not contain the listings above as text. It writes the machine
code word by word, and next to each such line stands the instruction as a
comment, for example `move.l -4(a4),-(a7)`. Most of the code for the lists stands
behind a test of `chklayout`, the variable that says whether the program is
compiled with runtime error checking.

Open the file and search for the name of the function:

| Step | Function | What to look for |
|---|---|---|
| Frame of the main program | [`rootframe` in libcall.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/libcall.c) | The three pushed cells that become a4 and the two heads |
| Frame of a procedure | [`dofunc2` in tokens2.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/tokens2.c) | `locvaroff`: the local variables begin below the heads |
| `Gosub` | [`dogosub` in tokens2.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/tokens2.c) | The two instructions in front of the call |
| `On n Gosub` | [`doongo` in tokens2.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/tokens2.c) | The choice of the code template `ongcode` |
| `Return` | [`doreturn` in tokens2.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/tokens2.c) | The checked form, and the short one for `RunErrsOff` |
| `Pop Gosub` | [`popreturn` in stmts.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/stmts.c) | The same two forms |
| `For` | [`dofor` in tokens2.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/tokens2.c) | The entry is pushed before the values, the head is set after them |
| Size of a loop's values | [`forsize` in tokens2.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/tokens2.c) | Which values are counted; `forentry` next to it computes the place of the entry |
| `Next` | [`donext2` in tokens2.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/tokens2.c) | The order: check, step, comparison, clean up (`donext` only finds the loop) |
| `Pop For` | [`popnext2` in stmts.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/stmts.c) | `popnext` makes the check, `popnext3` removes values and entry; `Next` uses both too |
| The checks | [`gosubret`, `gosubpop` and `nextchk` in gosublib.c](https://github.com/fubar-coder/bb2-c/blob/main/libs/gosublib/gosublib.c) | The assembler of this page, and the two error texts |
| `SetInt` | [`setint2` in stmts.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/stmts.c) | The frame with a4 set to 0 first |
| `SetErr` | [`doseterr` in stmts.c](https://github.com/fubar-coder/bb2-c/blob/main/programs/blitz2/src/stmts.c) | `handler+12` and `handler+16`: both heads are stored with the handler |
| A handler, and the longer checks | [`recset`, `recret`, `recpop` and `took` in seterrlib.c](https://github.com/fubar-coder/bb2-c/blob/main/libs/seterrlib/seterrlib.c) | The heads are stored, the longer forms of the checks, and the heads are put back |
| Error in a line typed into the debugger | [`direrr` in debuglib.c](https://github.com/fubar-coder/bb2-c/blob/main/libs/acidlibs/debuglib.c) | The loop that takes the line's own entries out of both lists |

Two test programs read the lists while they run, as the example above does, and
check them in many more situations:
[the test of the Gosub list](https://github.com/fubar-coder/bb2-c/blob/main/tests/blitz2/frames-gosub.test.bas)
and
[the test of the loop list](https://github.com/fubar-coder/bb2-c/blob/main/tests/blitz2/for-list.test.bas).
The reasons behind the design are in the developer notes on
[call frames](https://github.com/fubar-coder/bb2-c/blob/main/docs/blitz2/call-frames.md)
and
[For loops](https://github.com/fubar-coder/bb2-c/blob/main/docs/blitz2/for-loops.md).
