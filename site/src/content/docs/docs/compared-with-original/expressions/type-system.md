---
title: Expression type system
description: How Blitz Basic 2 and the BB2 C port decide the type in which each
  operation of an expression is computed, with copyable programs that give the
  original's and the port's output - the order of the operands, whole numbers,
  Quicks beyond their range, constants with a point, the conversion to the
  destination, Mod, comparisons, Select, bit operators, shifts and the edge
  cases.
sidebar:
  order: 1
prev:
  link: /docs/compared-with-original/expressions/
  label: Expressions
next:
  link: /docs/compared-with-original/compiled-programs/
  label: Compiled programs
aliases:
  - /docs/compared-with-original/expression-types/
---

The same sum, written in another order, gives another result in Blitz
Basic 2, and a sum of two Words can come out negative:

```blitzbasic
q.q=1.5 : w.w=3 : v.w=4
NPrint w+v+q     ; original: 8         port: 8.5
NPrint q+w+v     ; original: 8.5       port: 8.5
w=20000 : v=20000
NPrint w+v       ; original: -25536    port: 40000
```

The original reads an expression from left to right and keeps one type,
the *type so far*, which starts with the type of the destination. In
`w+v+q` the two Words come first, their sum is a whole number, and the
Quick that follows is cut to 1. In `q+w+v` the Quick comes first, so the
whole sum is a Quick. And the sum of two Words stays a Word, which holds
at most 32767.

The BB2 C port takes the type of each operation from its two operands
alone, and computes it wide enough for its result. The destination only
receives the finished value. So the order in which you write the operands
does not change what a program computes, and neither does the variable
the result goes to, except in a few named places that keep the
original's results (below).

A Quick is the default type of a variable without a suffix: 16 bits for
the whole part and 16 bits for the fraction, from -32768 to 32767.99998.
The rules are explained in
[The type of an expression](/docs/language/expressions/#the-type-of-an-expression),
and how the compiler applies them in
[From source to executable](/docs/how-blitz2-works/compiling/#the-type-of-an-expression).
Each section below has a program to copy; its comments give the output
of the original, blitz2 1.95 built from its published source with the
libraries of the Blitz Basic 2 CD, recorded in an emulator, and the port's output, which the project's tests check. AB3
mode computes expressions in the same way as BB2 mode; AmiBlitz3 itself
keeps the original's rule.

## How the port chooses the type {#rule}

The port first reads the whole expression, then gives every operation a
type by its two operands:

```mermaid
%%{init: {"flowchart": {"wrappingWidth": 200}}}%%
flowchart TD
  F{{"A Float operand?"}} -- yes --> FL["Float"]
  F -- no --> Q{{"A Quick operand?"}}
  Q -- yes --> X["48.16: a Quick with<br/>a 48-bit whole part"]
  Q -- no --> W["Whole number,<br/>one step wider"]
  FL --> D["converted to the destination"]
  X --> D
  W --> D
```

Two whole numbers give a whole number one step wider than the wider of
them: two Bytes a Word, two Words a Long, and a Long stays a Long. A
Quick with a whole number or another Quick is computed in the *48.16*
format, a fixed-point number with a whole part of 48 bits and the
Quick's 16 bits of fraction, which holds any Long with a fraction; a
product or a quotient is cut down to 1/65536. An operation with a Float
is computed in Float. A division of two whole numbers is a whole number,
rounded towards zero.

The destination (a variable, a parameter, an array index) then converts
the value: rounded down to a whole number from a Quick or 48.16 value,
cut towards zero from a Float, and then wrapped to the bits of a Byte,
Word or Long. A Quick destination takes a whole value modulo 65536 as
its whole part, as the original does, rounds a 48.16 value down to
1/65536 and cuts a Float towards zero to 1/65536, keeping one beyond its
range at its largest or smallest value. The result of a `+`/`-` chain is the exception: under a Quick
destination it wraps around, as in the original
([The conversion to the destination](#conversion)). Where nothing
is wanted, as in `Print`, `NPrint` or `Str$`, a 48.16 value is passed as
a Quick when it fits one, as a Long when it is whole, and otherwise as a
Float.

**The exceptions.** Many programs of the original rely on the
destination in a few places, so the port keeps the original's results
there: a division of whole numbers keeps its fraction under a Quick or
Float destination (`x.q=1/16` is 0.0625) and beside a Quick
(`q+w/2`); under a Float destination the last operation with a Quick is
computed in Float; and under a Quick destination a right shift of a
whole number, as the whole expression or inside a `+`/`-` chain, is
computed with fraction bits (`x.q=1 LSR 7` is 1/128), and a left shift
of a Quick wraps around. The command-line compiler blitz2-compiler names each
such place with a warning on the console; the editor does not show these
warnings
([The exceptions and their warnings](/docs/how-blitz2-works/compiling/#the-exceptions-and-their-warnings)).

## The order of the operands {#order}

In the original the first operands set the type so far, so a Quick
further right is cut and a division of whole numbers changes with its
place.

```blitzbasic
q.q=1.5 : w.w=3 : v.w=4
NPrint 1+1+1+q                 ; original: 4      port: 4.5
NPrint w*v+q                   ; original: 13     port: 13.5
q=0.5
NPrint q+w/2                   ; original: 2      port: 2
NPrint w/2+q                   ; original: 1.5    port: 2
q=1.2
If w/2>q Then NPrint "w/2>q"   ; original: no line    port: w/2>q
```

In the original `1+1+1` and `w*v` are whole numbers that become a Long,
and a Quick after a Long is cut to 1. `w/2` is the whole-number division
(1) when it stands first and 1.5 when the Quick stands first. In the port
a division of whole numbers beside a Quick keeps its fraction in either
order, so `w/2` is 1.5 in all three lines.

A value that leaves the Quick range in the middle of a calculation keeps
its value in the port, whatever the order:

```blitzbasic
q.q=300 : q2.q=300 : r.q=0.25
x.q=q*q2*r : NPrint x          ; original: 6116     port: 22500
x.q=r*q*q2 : NPrint x          ; original: 22500    port: 22500
q=20000
NPrint q+20000                 ; original: -25536   port: 40000
```

`q*q2` is 90000, beyond a Quick. The original wraps it, the port keeps it
in the 48.16 format and multiplies on; only the final value is converted
to the Quick destination. A value beyond 48 bits of whole part would
wrap in the port too.

## Whole numbers {#whole-numbers}

The original computes whole numbers in the type so far, so two Words
added where no type is wanted give a Word that wraps. The port computes
the sum one step wider:

```blitzbasic
b.b=100 : c.b=100 : w.w=20000 : v.w=20000
NPrint b+c                     ; original: 200       port: 200
NPrint w+v                     ; original: -25536    port: 40000
NPrint 20000+20000             ; original: -25536    port: 40000
x.w=w+v : NPrint x             ; original: -25536    port: -25536
NPrint -8 LSR 1                ; original: 2147483644    port: 2147483644
```

A narrow destination still wraps the value: `x.w=w+v` is -25536 in both.
A whole constant takes the smallest type that holds it, and a minus in
front of it is the operator, one step wider: `-8` is a Word. A shift
takes a whole value as a Long, as the original did, so `-8 LSR 1` shifts
the 32 bits of $FFFFFFF8.

A calculation of whole numbers written in decimal, which the compiler
works out itself, is not held to the Long range: `NPrint 100000*100000`
prints 1E+10, where the original printed the wrapped Long 1410065408.
The same product of two Long variables is a Long and wraps in both. A
whole destination takes the low 32 bits of such a value, as in the
original, and blitz2-compiler names that with the warning `decwrap`
([A calculation of whole numbers beyond the Long range](/docs/compared-with-original/expressions/#decimal-calc-beyond-long)).

## A chain under a Long {#chains}

A Long destination makes the type so far Long from the start in the
original, so every Quick of the chain is cut to a whole number as soon as
it is read.

```blitzbasic
l.l=10 : q.q=1.5 : p.q=2.75 : f.f=0.5 : w.w=3 : v.w=4
r.l=l+q+p : NPrint r           ; original: 13    port: 14
r.l=(q+p)*l : NPrint r         ; original: 30    port: 42
r.l=l+q+f : NPrint r           ; original: 11    port: 12
r.l=f+q+l : NPrint r           ; original: 12    port: 12
x.w=w+v+q*2 : NPrint x         ; original: 9     port: 10
p=1.5
r=(l+q+p) AND 255 : NPrint r   ; original: 12    port: 13
r=(l+q+p) LSL 1 : NPrint r     ; original: 24    port: 26
r=Not (l+q+p) : NPrint r       ; original: -13   port: -14
```

The original computes `l+q+p` as 10+1+2 and `(q+p)*l` as (1+2)*10. A
Float raises the type so far to Float, so `f+q+l`, with the Float first,
keeps every fraction even in the original.

The port computes the chain in the 48.16 format and rounds down once,
when the result is stored: 10+1.5+2.75 is 14.25, stored as 14, and
(1.5+2.75)*10 is 42.5, stored as 42. A bit operator takes the chain
rounded down (13), and a shift shifts it with its fraction (13 shifted
left is 26). More single operations of a Quick in a Long computation,
such as `r.l=q*2` and `r.l=l/q`, are on
[A Quick in a Long computation](/docs/compared-with-original/expressions/#quick-long-arithmetic).

## A Quick beside a Long {#quick-and-long}

Where nothing is wanted, the original converts a Long that comes after a
Quick into a Quick, and a Quick holds only up to 32767.

```blitzbasic
q.q=1.5 : l.l=100000
NPrint q*l             ; original: 18928      port: 150000
NPrint q+l             ; original: -31070.5   port: 100001.5
NPrint Int(q)*100000   ; original: 100000     port: 100000
```

In the original 100000 wraps to -31072 as a Quick, and the product wraps
again. The port computes both in the 48.16 format. 150000 is whole and
is printed as a Long; 100001.5 does not fit a Quick and is printed as a
Float. `Int(q)` gives a whole number and keeps the original's result in
both.

## Constants with a point {#constants}

A number written with a point or an exponent, such as `2.0`, `0.07` or
`1e10`, is never a whole number in the port. It is a Quick when its
value is exact as a Quick (`0.5`, `2.0`, `180.0`) or when the other
operand of its operator is a Quick, and otherwise a Float. The original
read such a constant by the type so far, so `3/2.0` was a division of
whole numbers where no type is wanted:

```blitzbasic
NPrint 3/2.0                   ; original: 1    port: 1.5
NPrint 7/2.0+0.5               ; original: 3    port: 4
l.l=-3
r.l=l*0.5 : NPrint r           ; original: -1   port: -2
```

0.5 is exact as a Quick, so `l*0.5` is the Quick -1.5, and a Long
destination rounds it down to -2.

Comparisons are the exception. Compared with a single Byte, Word or Long
value, such as a variable, a whole number written with a point that fits
a Long is that whole number: `w=36864.0` is compared as `w=36864`,
`w<40000.0` as `w<40000`. A calculation on the other side, as in
`w+1<40000.0`, is compared as a Float
([A word compared with 32768 to 65535](/docs/compared-with-original/expressions/#word-compare)).

A constant that is a Float is the Float nearest to the value written,
whether it stands alone or in a calculation of constants: `f.f=1.3` and
`f.f=1.3+0` give the same Float. The original converted the number in
several steps, each rounded, so for some numbers, such as `1.3`, `2.6` or
`1E+17`, a lone constant came out one step above the nearest Float, in
the last of its 24 bits.

An example program of the Blitz Basic 2 CD computes a slightly different
value because of this rule. In WBSNAKE.BB2, an angle in a Word is
divided by `180.0`, which is exact as a Quick, so the
quotient is a Quick with its 16 bits of fraction, where the original
divided in Float:

```blitzbasic
a1.w=60 : r.f=1
t.f=(a1/180.0)*r : NPrint t    ; original: .3333333    port: .3333282
```

In CHECKS.BB2, the program adds `Joyx(1)*0.07` to a Quick: a Word times
0.07, which is not exact as a Quick and so a Float; the Float is cut
towards zero when it goes into the Quick, so the steps are the same as in
the original. Where the full precision matters, compute in Float: with `af.f=a1`, `(af/180)*r` gives
.3333333 in both.

## The conversion to the destination {#conversion}

The port converts a value to its destination only at the end, by one rule
per type. A whole destination rounds a Quick or 48.16 value down and cuts
a Float towards zero, then keeps the bits that fit. A Quick destination
keeps the low 16 bits of a whole value as its whole part, wraps the
result of a `+`/`-` chain around, and keeps any other 48.16 or Float
value beyond its range at its largest or smallest value:

```blitzbasic
r.l=-1.5 : NPrint r                    ; original: -1            port: -2
q.q=-3
r=q/2 : NPrint r                       ; original: -1            port: -2
f.f=1e10
r=f : NPrint r                         ; original: 2147483647    port: 1410065408
l.l=100000
z.q=l : NPrint Hex$(Peek.l(&z))        ; original: 86A00000      port: 86A00000
```

`-1.5` is exact as a Quick, so it is rounded down like a Quick variable;
the original cut it towards zero. A Float beyond
the Long range wraps around to its low 32 bits, as a Long calculation
does; the original stopped at the largest Long. Where the compiler sees
this at compile time, as in `r.l=1e10`, blitz2-compiler gives the warning
`longwrap`.

A Long of 100000 does not fit a Quick, and in both it wraps around to
-31072 ($86A00000), as a Word would. A product or a quotient beyond the
range is different: with `q=1.5`, `x.q=q*40000` is the largest Quick in
the port ($7FFFFFFF), where the original gave -25536 ($9C400000).
A Float is cut towards zero to 1/65536, as in the original: `x.q=f/10`
with `f.f=-144` is $FFF1999A, just above -14.4 (`NPrint` shows -14.4).

The result of a `+`/`-` chain, or of a minus sign, wraps around under a
Quick destination in both, as a Long sum wraps around. Only the result
wraps: a product inside the chain is computed exactly,
and a sum that goes on into a `*` or `/`, a comparison or a Float keeps
its value.

```blitzbasic
q1.q=30000 : q2.q=30000
x.q=q1+q2 : NPrint x           ; original: -5536    port: -5536
x=(q1+q2)/2 : NPrint x         ; original: -2768    port: 30000
q1=200 : q2=200
x=q1*q2 : NPrint x             ; original: -25536   port: 32768
x=q1*q2+0.5 : NPrint x         ; original: -25535.5 port: -25535.5
```

30000+30000 is 60000, which wraps to -5536 in a Quick. Divided by 2
before it is stored, the sum keeps its value in the port, so the
quotient is 30000. The product 40000 alone is kept at the largest Quick
(`NPrint` shows 32767.99998 rounded, as 32768); with 0.5 added, the sum
40000.5 wraps to -25535.5.

Where a constant loses bits in a Quick, blitz2-compiler gives the warning
`quickwrap`: for a number written with `$` or `%`, or a calculation with
one, that needs more than 16 bits (`fl.q=$10000` is 0), and for any other
one beyond -32768 to 32767 (`fl.q=40000` is -25536). `fl.q=$8000` is -32768 without a
warning, since the 16 bits are all there
([The exceptions and their warnings](/docs/how-blitz2-works/compiling/#the-exceptions-and-their-warnings)).

## `Mod` {#mod}

`Mod` in the port takes the sign of the divisor: `a Mod b` is a minus b
times the quotient a/b rounded down. The original gave a remainder with
other signs when the divisor is negative:

```blitzbasic
NPrint -7 Mod 3                ; original: 2     port: 2
NPrint 7 Mod -3                ; original: 1     port: -2
NPrint -7 Mod -3               ; original: -4    port: -1
```

In AB3 mode, a `Mod` of two whole numbers calls AmiBlitz3's library and
keeps its results, which are the original's (`7 Mod -3` is 1).

The original also computed `Mod` of these operands on their whole parts
and lost the fraction of the remainder. The port computes it exactly:

```blitzbasic
q.q=7.5 : f.f=2.5 : b.b=4
x.q=q Mod 2 : NPrint x         ; original: 1    port: 1.5
NPrint f Mod 1.5               ; original: 0    port: 1
NPrint b Mod 1.5               ; original: 0    port: 1
```

A Quick divisor below 1 stops the original's program:

```blitzbasic
q.q=7.75 : p.q=0.5
x.q=q Mod p : NPrint x         ; original: "Software Failure"    port: .25
```

A `Mod` of two constants is the same exact `Mod`; the compiler computes
it when it reads the line. The original took the whole parts of the
constants here (and its compiler stopped with a "Software Failure" for a
divisor such as `0.5`, whose whole part is 0):

```blitzbasic
NPrint 5.25 Mod 2              ; original: 1    port: 1.25
x.w=5.25 Mod 2 : NPrint x      ; original: 1    port: 1
NPrint -5.25 Mod 2             ; original: 1    port: .75
y.l=-5.25 Mod -2 : NPrint y    ; original: -3   port: -2
```

## Comparisons {#comparisons}

A comparison gives -1 (true) or 0 (false). In the original the type of
the destination also reached the left side, which was computed in that
type before the comparison was read.

```blitzbasic
q.q=1.25 : l3.l=100000000 : l1.l=40000
r.l=(q*2>2.4) : NPrint r                ; original: 0    port: -1
r.l=(q*2=2.5) : NPrint r                ; original: 0    port: -1
rf.f=(100000001>l3) : NPrint rf         ; original: 0    port: -1
rq.q=(l1+1>40000) : NPrint rq           ; original: 0    port: -1
w.w=20000 : v.w=20000 : c.w=0
rw.w=(w+v>c) : NPrint rw                ; original: 0    port: -1
If w+v>c Then NPrint "w+v>c"            ; original: no line    port: w+v>c
```

Under the Long destination the original cuts `q` to 1, so `q*2` is 2.
Under the Float destination it makes the Long constant a Float, which
holds only about seven digits, so 100000001 is not greater than
100000000. Under the Quick destination the Long sum keeps only 16 bits of
its whole part, and under the Word one the sum 40000 overflows.

The port computes each side by its own operands and compares the full
values of both sides. The destination only receives the -1 or 0. A
division of whole numbers on one side stays whole: with `ld.l=10`,
`ld/3>3.2` compares 3 with 3.2 and is false under every destination. The
original gave the same in an `If` and under a Long destination, but under
a Quick or Float destination it kept the fraction of the quotient and
gave -1 (true). A
comparison whose left side is a single variable, such as `r.l=(q>1)`, is
on
[A comparison with a Quick, or of large Longs](/docs/compared-with-original/expressions/#quick-compare).

## `Select` and `Case` {#select}

`Select` computes its value once and compares it with each `Case` in
turn. The port compares each `Case` exactly, as `If` does. The original
converted each `Case` to the type of the `Select` value first, so a Word
3 matched a `Case 3.5`:

```blitzbasic
w.w=3
Select w
  Case 3.5 : NPrint "Case 3.5"
  Default : NPrint "Default"
End Select
; original: Case 3.5    port: Default
```

In the original `If w=3.5` was false at the same time. A value beyond the
Quick range is compared with its full value as well:

```blitzbasic
q.q=1.5 : p.q=0.5 : l.l=100000
Select q*l+p
  Case 150000 : NPrint "Case 150000"
  Case 150000.5 : NPrint "Case 150000.5"
  Default : NPrint "Default"
End Select
; original and port: Case 150000.5
```

A whole `Case` that is a byte or word pattern is the exception, and
matches as in the original. Under a Byte `Select` a `Case` from 128 to
255, and under a Word `Select` a `Case` from 32768 to 65535, stands for
the byte or word it gives:

```blitzbasic
a.b=$90 : w.w=$9000
Select a
  Case $90 : NPrint "byte"
End Select
Select w
  Case $9000 : NPrint "word"
End Select
; original and port: byte, word
```

A number, a named constant, a calculation of constants and a whole number
written with a point all count. Every other `Case` is compared exactly:
`Case $FF90` and `Case 144.5` do not match the byte $90, `Case 36864.5`
does not match the word $9000, and `Case 65536` does not match a word
that holds 0. The original converted these to the byte or word as well
and matched them.

## Bit operators with a fraction {#bit-operators}

`AND`, `OR`, `EOR` and `NOT` work on whole numbers. Many programs use
Quick variables as whole numbers or as on/off flags with them, so the
port accepts an operand with a fraction on either side and takes its
whole part, rounded down: 1.5 counts as 1 and -1.5 as -2.

```blitzbasic
vb.b=3
rb.b=vb AND 1.5 : NPrint rb    ; original: 1     port: 1
rb=1.5 AND vb : NPrint rb      ; original: 1     port: 1
rb=NOT 1.5 : NPrint rb         ; original: -2    port: -2
vb=-3
rb=vb AND -1.5 : NPrint rb     ; original: -3    port: -4
rb=NOT -1.5 : NPrint rb        ; original: 0     port: 1
```

Under a Byte destination the original cut such a constant towards zero,
so -1.5 became -1. Under a Word, Long or Float type so far it made the
constant a Float and refused the operator:

```blitzbasic
vw.w=1000
rw.w=vw OR 1.5 : NPrint rw     ; original: "Illegal Operator for Type"    port: 1001
```

In the port a constant with a point that is a Float, because its value is
not exact as a Quick (such as `0.1`), is refused like a Float variable,
with "Illegal Operator for Type"; the original compiled some of these,
such as `rb.b=NOT 0.1`. Whole operands, and constants with a point that
are a Quick, compile under a Float destination in the port, the result
converted at the end: with `b.b=3`, `rf.f=b AND 1` is 1 and
`rf.f=NOT 1.5` is -2, where the original refused both.

Where the whole part of a constant is taken and a fraction is cut off,
as in `vb AND 1.5` or `NOT -1.5`, blitz2-compiler gives the warning
`constfrac` ("Fraction of a constant discarded"); a constant whose
fraction is 0, such as `vb AND 2.0`, gives none
([The exceptions and their warnings](/docs/how-blitz2-works/compiling/#the-exceptions-and-their-warnings)).

## Shifts {#shifts}

A whole number is shifted as a Long, as in the original: with `w.w=-1`,
`w LSR 12` is 1048575. A Quick stays a Quick and keeps its fraction
bits, where the original cut it to a whole number under a Long
destination:

```blitzbasic
q.q=1.5
r.l=q LSL 2 : NPrint r         ; original: 4         port: 6
q=20000
NPrint q LSL 1                 ; original: -25536    port: 40000
x.w=3 : h.q=2.5
NPrint x LSR h                 ; original: .75       port: 0
```

The count of a shift is a whole number of bits. A Quick variable counts
with its whole part, rounded down. In the original the Quick count made
the whole shift a Quick one, so the Word 3 was shifted as the Quick 3.0
and gave .75.

A constant written with a point as the count, such as `vb LSL 2.5`,
counts in the same way, as a Quick variable with its value would: with
`vb.b=3`, `vb LSL 2.5` is 12, and so is `vb LSL 2.0`. A calculation of
constants counts by its value, so `l ASR (3/2.0)` shifts by 1. Where a
fraction is cut off, blitz2-compiler gives the warning `constfrac`. The
original accepted such a count only in some places (2.5 under a Byte or
Quick type so far, 2.0 only under a Byte one) and shifted by the whole
part there, so where it compiled the line, the result is the same; under
a Word, Long or Float destination it refused the line
([A constant with a point as a shift count](/docs/compared-with-original/expressions/#shift-count-with-point)).
A count that is a Float, such as `vb LSL 0.1`, stays "Illegal Operator
for Type".

A constant with a point as the value that is shifted is taken as a Quick
of that value:

```blitzbasic
rb.b=1.5 LSL 2 : NPrint rb     ; original: 4    port: 6
```

The original cut the constant to 1 first; a Quick variable holding 1.5
is shifted with its fraction in both.

## Edge cases {#edge-cases}

**Division and `Mod` by 0.** With runtime error checking on, a division
or `Mod` by a variable that holds 0 stops the program with the error
"Division by Zero". Without it, the result depends on the type of the
operation. The port gives a value or stops where the original does, but
the value takes the sign of the dividend and fits its destination:

* A Long division (also of Bytes or Words whose result goes to a Long)
  gives the largest Long with the sign of the dividend: 2147483647, or
  -2147483647 for a negative dividend.
* A division computed with a Quick, or of whole numbers under a Quick
  destination, gives the largest value of the destination with the sign
  of the dividend: 32767.99998 or -32767.99998 for a Quick, 32767 or
  -32767 for a Word, 127 or -127 for a Byte, and 2147483647 or
  -2147483647 for a Long or where no type is wanted.
* A Long or Float `Mod` gives the dividend.
* Any other division of Bytes or Words, a Float division and a Byte,
  Word or Quick `Mod` stop the program with the system requester
  "Software Failure", as in the original.

```blitzbasic
l.l=-5 : z.l=0 : q.q=-1 : p.q=0 : w.w=0
r.l=l/z : NPrint r      ; original: 2147483647    port: -2147483647
y.q=q/p : NPrint Hex$(Peek.l(&y)) ; original: 7FFFFFFF  port: 80000001
v.w=q/p : NPrint v      ; original: 32767         port: -32767
```

In the original the Long and Quick divisions gave $7FFFFFFF, the largest
positive number, whatever the sign of the dividend, so a loop with such
a division as its step, as `For a.q=1 To 0 Step -1/w`, runs its body
once in the port and not at all in the original. A Word destination took
the largest Word (32767) from a division of two Quicks, but -1, the low
word of $7FFFFFFF, from a Long divided by a Quick, and so did a Byte
destination. A division or `Mod` by the constant 0 is the
compile error "Division by Zero"
([A division by a constant 0](/docs/compared-with-original/expressions/#division-by-zero)).

**A power.** `^` always works with Floats: both operands are converted
to Float with their own values.

```blitzbasic
l.l=100000 : n.q=2
rq.q=l^n : NPrint Hex$(Peek.l(&rq))   ; original: E5400000   port: 7FFFFFFF
```

1e10 is far beyond a Quick, and the port gives the largest Quick. The
original converted the base to a Quick first.

**"Expression too Complex".** A value in the 48.16 format takes two of
the processor's eight data registers. An expression that would need a
register beyond the eighth is the compile error "Expression too Complex",
as for the ninth register of
[An operator too deep in an expression](/docs/compared-with-original/expressions/#expression-too-complex).

```blitzbasic
q.q=1.5 : l.l=2 : c1.l=1 : c2.l=2 : e.l=3 : h.l=4 : i.l=5
r.l=c1+(c2+(e+(h+(i+(q*l*l))))) : NPrint r   ; original: 19   port: 21
```

The original cuts `q` to 1 and adds 4; the port adds 6. One more level
of brackets, with a sixth Long `j`,
`r.l=c1+(c2+(e+(h+(i+(j+(q*l*l))))))`, compiles in the original and is
"Expression too Complex" in the port. The port finds this only after it
has read the whole expression: if the same expression contains another
error further right, such as a string where a number belongs ("Type
Mismatch"), that error is reported first.

**Very deep expressions.** The port decides the types over the whole
expression only up to 64 levels of nesting. An expression nested deeper
is computed by the original's rule, from left to right with the type so
far.

**Speed.** Measured in cycles of an A500's 68000, most operations
of Quicks are as fast as in the original or faster: a product of two Quicks
takes about as long (420 against 434 cycles), a product with a whole
factor less (295 against 431), a quotient of two Quicks about half as
long (1884 against 3820) and `q Mod 16` much less (61 against 277). A
multiplication or division of Quicks calls a routine of the compiler's
own small library, which is linked into the program once. Only a `Mod`
of two Quicks with fractions is slower, about twice the original's time
(567 against 277 cycles): the port computes the exact remainder with the
fractions, where the original gave another value.

## Type system changes {#changes}

The fixes below change the type in which the compiler computes an
expression or compares its values, and so they can change the result of
a program that ran correctly with the original. They follow from one
rule, so the table on
[Important Fixes & Breaking Changes](/docs/compared-with-original/important-fixes/)
lists them as one entry, "Type System Changes". Each has its own entry
on [Expressions](/docs/compared-with-original/expressions/), with a program and the original's
and the port's results, and its own issue:

* The type of an operation comes from its own two operands, not from
  their order or from the destination
  ([The order of the operands](/docs/compared-with-original/expressions/#operand-order),
  issue [#1216](https://github.com/fubar-coder/bb2-c/issues/1216)).
* A Quick in a Long computation keeps its fraction
  ([A Quick in a Long computation](/docs/compared-with-original/expressions/#quick-long-arithmetic),
  issue [#1178](https://github.com/fubar-coder/bb2-c/issues/1178)).
* A comparison compares the full values of both sides, also with a
  Quick or of large Longs, and also when its left side is a calculation
  ([A comparison with a Quick, or of large Longs](/docs/compared-with-original/expressions/#quick-compare),
  issues [#1177](https://github.com/fubar-coder/bb2-c/issues/1177) and [#1183](https://github.com/fubar-coder/bb2-c/issues/1183)).
* A comparison as the right operand of an operator is converted to the
  type of the left operand
  ([A comparison as the right operand](/docs/compared-with-original/expressions/#float-bit-operator-comparison),
  issue [#1182](https://github.com/fubar-coder/bb2-c/issues/1182)).
* `NOT`, `AND`, `OR` and `EOR` take the whole part of a Quick
  ([`NOT`, `AND`, `OR` and `EOR` on a Quick](/docs/compared-with-original/expressions/#quick-bit-operators),
  issue [#1209](https://github.com/fubar-coder/bb2-c/issues/1209)).
* An array index after the first one is computed as a Long, with and
  without runtime error checking
  ([An array index after the first one](/docs/compared-with-original/expressions/#later-array-index),
  issue [#1179](https://github.com/fubar-coder/bb2-c/issues/1179)).
* A number with a point is never a whole number: `NPrint 3/2.0` prints
  1.5 ([Numbers and constants](/docs/compared-with-original/expressions/#numbers), issue [#1231](https://github.com/fubar-coder/bb2-c/issues/1231)).
* A constant with a fraction keeps it under a Byte destination
  ([A constant with a fraction under a Byte](/docs/compared-with-original/expressions/#byte-fraction-constant),
  issue [#1188](https://github.com/fubar-coder/bb2-c/issues/1188)) and before a whole-number `Mod`
  ([A fractional constant before a whole-number `Mod`](/docs/compared-with-original/expressions/#fraction-before-whole-mod),
  issue [#1227](https://github.com/fubar-coder/bb2-c/issues/1227)).
* `Select` compares each `Case` exactly, as `If` does
  ([Operations](/docs/compared-with-original/expressions/#expressions-and-statements),
  issue [#1238](https://github.com/fubar-coder/bb2-c/issues/1238)).
* In `=` and `<>`, a Byte matches a constant from 128 to 255 and a Word
  a constant from 32768 to 65535 when it holds that byte or word
  ([A byte compared with 128 to 255](/docs/compared-with-original/expressions/#byte-compare),
  issue [#978](https://github.com/fubar-coder/bb2-c/issues/978);
  [A word compared with 32768 to 65535](/docs/compared-with-original/expressions/#word-compare),
  issue [#1298](https://github.com/fubar-coder/bb2-c/issues/1298)).
* A Quick compared with a whole number beyond the Long range uses the
  number written
  ([A Quick compared with a whole number beyond the Long range](/docs/compared-with-original/expressions/#quick-compare-beyond-long),
  issue [#1318](https://github.com/fubar-coder/bb2-c/issues/1318)).
* A calculation of whole numbers written in decimal keeps its exact
  value beyond the Long range
  ([A calculation of whole numbers beyond the Long range](/docs/compared-with-original/expressions/#decimal-calc-beyond-long),
  issue [#1321](https://github.com/fubar-coder/bb2-c/issues/1321)).

## Developer documentation

The developer documentation of the rules, with the table of every
operation:
[Expression types](https://github.com/fubar-coder/bb2-c/blob/main/docs/blitz2/expression-types.md#the-destination-does-not-change-the-computation)
and
[Expression type tables](https://github.com/fubar-coder/bb2-c/blob/main/docs/blitz2/expression-type-tables.md).
