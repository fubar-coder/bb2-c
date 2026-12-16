---
title: Expressions
description: Fixed bugs of Blitz Basic 2 in the value of an expression -
  operators and numbers, comparisons, Quicks in Long computations, the order of
  the operands, conditions, constant calculations and expressions too deep for
  the registers.
sidebar:
  order: 3
prev:
  link: /docs/compared-with-original/language/
  label: Language
next:
  link: /docs/compared-with-original/expressions/type-system/
  label: Expression type system
aliases:
  - /docs/compared-with-original/new-errors/expressions/
anchorMoves:
  tilde-in-string: language
  for-string: language
  dcb-count: language
---

These bugs of the original compiler changed the value of an expression:
an operator that meant something else, a number that was refused, a
comparison or a calculation done in the wrong type, a condition that
tested the wrong value, and calculations of constants or of deep
expressions that crashed the compiler or took a wrong value. The first
sections show the ones an ordinary program can run into, each with a
short program. The other fixes follow in tables by topic.

How the port decides the type in which each operation of an expression
is computed, with programs that give the original's and the port's
results side by side, is described on the sub-page
[Expression type system](/docs/compared-with-original/expressions/type-system/),
and what these rules change in a program, theme by theme, on
[Type system changes](/docs/compared-with-original/expressions/type-system-changes/).
The table on [Important Fixes & Breaking Changes](/docs/compared-with-original/important-fixes/)
lists the fixed bugs of all these pages by what they can change in a program.

The outputs shown were recorded in an emulator. The original is Blitz
Basic 2 built from its published source, with the libraries of the Blitz
Basic 2 CD.

## Operators and numbers

### `=<` meant "not equal" {#less-or-equal}

Blitz Basic 2 has two spellings for each comparison that includes
equality: `<=` and `=<` for less-or-equal, `>=` and `=>` for
greater-or-equal. Every one of them worked except `=<`, which the
original compiled as "not equal", without any message.

**What happened**

```basic
a=1:b=2:NPrint a=<b
a=2:b=2:NPrint a=<b
a=3:b=2:NPrint a=<b
x.f=1.5:y.f=1.5:NPrint x=<y
NPrint 3=<2
For i=1 To 3
  If i=<2 Then NPrint "le ",i Else NPrint "gt ",i
Next
End
```

The original prints the results of `<>`: true (-1) where the two values
differ, false (0) where they are equal.

```text
-1
0
-1
0
-1
le 1
gt 2
le 3
```

**With the port**

`=<` is less-or-equal, as `<=`:

```text
-1
-1
0
-1
0
le 1
le 2
gt 3
```

**What to change**

Nothing, if `=<` was meant as less-or-equal: the program does what
its source says. A program that only worked because of the bug, with
`=<` where it needed "not equal", has to write `<>` there.

Issue: [The operator =< meant "not equal" (#9)](https://github.com/fubar-coder/bb2-c/issues/9).

### Numbers like `1.` and `1.0e5` {#float-literals}

Two ordinary ways of writing a float were refused by the original: a
number that ends in a decimal point, and an exponent after a fraction of
0.

**What happened**

```basic
a.f=1.
NPrint a
b.f=2.+1
NPrint b
End
```

The original stops at the first line with "Syntax Error".

```basic
a.f=1.0e5
NPrint a
b.f=2.00E3
NPrint b
End
```

The original stops at the first line with "Garbage at End of Line".

**With the port**

`1.` is the float 1 and `1.0e5` is 100000. The first program prints

```text
1
3
```

and the second

```text
100000
2000
```

Issues: [A number ending in a decimal point was a syntax error (#10)](https://github.com/fubar-coder/bb2-c/issues/10),
[An exponent after a fraction of 0 was ignored (#11)](https://github.com/fubar-coder/bb2-c/issues/11).

### A byte compared with 128 to 255 {#byte-compare}

A byte variable holds -128 to 127. Assigning `$90` (144) stores the byte
$90, which reads back as -112. The original then compared the variable
with the number 144 itself, so the comparison never matched.

**What happened**

```basic
a.b=$90
If a=$90 Then NPrint "equal" Else NPrint "not equal"
End
```

The original prints `not equal`. Only `If a=-112` matched.

**With the port**

In `=` and `<>` with a byte, a constant from 128 to 255 stands for the
byte it gives, as in the assignment. This holds for a number, a named
constant and a calculation of constants alike, so `If a=$80+$10` matches
as `If a=$90` does. The program prints `equal`, and
`If a=-112` still matches. The order comparisons stay as they were: `a<200`
is true for every byte. The same holds for a word and a constant from
32768 to 65535 ([A word compared with 32768 to 65535](#word-compare)).

Issue: [A byte variable compared with a constant from 128 to 255 never matches (#978)](https://github.com/fubar-coder/bb2-c/issues/978).

### A word compared with 32768 to 65535 {#word-compare}

A word variable holds -32768 to 32767. Assigning `$9000` (36864) stores
the word $9000, which reads back as -28672. The original then compared
the variable with the number 36864 itself, so the comparison never
matched, as for a byte.

**What happened**

```basic
w.w=$9000
If w=$9000 Then NPrint "equal" Else NPrint "not equal"
End
```

The original prints `not equal`. Only `If w=-28672` matched.

**With the port**

In `=` and `<>` with a word, a constant from 32768 to 65535 stands for
the word it gives, as in the assignment. This holds for a number, a named
constant, a calculation of constants (`If w=$8000+$1000`), a whole
number written with a point (`If w=36864.0`) and a calculation with a
point whose value is whole (`If w=36864.0+0`,
[A calculation with a point whose value is whole](#point-calc-whole-cmp))
alike. The program prints `equal`, and `If w=-28672` still matches. A value outside that range,
such as `36864.5` or `$19000`, never matches. The order comparisons stay
as they were: `w<40000` is true for every word.

A whole number written with a point that fits a Long is also the whole
number it stands for in every comparison with a single Byte, Word or Long
value, such as a variable or an array element: `w=36864.0` is compared as
`w=36864`, `w<40000.0` as `w<40000` and `l=100000.0` as `l=100000`. The
original compared such a number from 32768 up as a Float, which holds
only about seven digits, so `l=100000001.0` matched `l.l=100000000`. A
calculation on the other side, as in `w+1<40000.0`, is still compared as
a Float, and in a calculation such as `w+36864.0` the number keeps its
usual type
([Constants with a point](/docs/compared-with-original/expressions/type-system/#constants)).

Issue: [A word variable compared with a constant from 32768 to 65535 never matches (If w=$9000) (#1298)](https://github.com/fubar-coder/bb2-c/issues/1298).

### A comparison with a Quick, or of large Longs {#quick-compare}

The original compiler evaluated an expression in the type it was wanted
in: the type of the destination or parameter, or the type of the left
operand so far. It passed that type on to both operands of a
comparison. A Quick (a number with a fraction, from -32768 to
32767.99998) wanted as a Long lost its fraction before it was compared,
so `q>1` was false for `q=1.5` when the result went to a Long. A Long
compared with a Quick was converted to a Quick first and kept only its
low 16 bits, and so were two Longs in a Quick context. In a Float
context, such as a Float destination, two Longs were compared as Float
values, which hold only about seven digits, so Longs above 16777216 that
differ slightly compared as equal.

**What happened**

```blitzbasic
q.q=1.5 : l.l=1
r.l=(q>1) : NPrint r
r.l=(q=1) : NPrint r
If q>l Then NPrint "q>l"
If l<q Then NPrint "l<q"
l2.l=100000001 : l3.l=100000000
rf.f=(l2=l3) : NPrint rf
End
```

The original prints

```text
0
-1
q>l
-1
```

so it finds 1.5 equal to 1, `l<q` false although `q>l` is true, and
100000001 equal to 100000000.

**With the port**

The operands of a comparison are compared with their own values, and
only the result, -1 for true or 0 for false, takes the type of the
destination. A Long against a Quick is compared exactly, without a
conversion. The program prints

```text
-1
0
q>l
l<q
0
```

Comparisons with a Float operand, of two Quicks, of whole numbers in a
whole-number context and of strings give the same results as in the original.

The same holds for a left operand that is itself a calculation. The
original computed it in the type of the destination before it read the
comparison operator, so with `q=1.25`, `r.l=(q*2>2.4)` cut `q` to 1 and
gave 0. In the port each side of a comparison is computed by its own
operands, and the result is -1. A large Long constant on the left in a
Float context, as in `rf.f=(100000001>l3)`, is compared as a Long. More
examples, also for a Word sum and a division on the left, are in
[Expression type system](/docs/compared-with-original/expressions/type-system/#comparisons).

Issues: [A comparison with a Quick operand is done in Long when the context or the left operand is Long (#1177)](https://github.com/fubar-coder/bb2-c/issues/1177),
[A comparison with a compound left operand is done in the type of the context: a Quick inside it is cut (#1183)](https://github.com/fubar-coder/bb2-c/issues/1183).

### A Quick in a Long computation {#quick-long-arithmetic}

When the original computed in Long, because the destination or a
parameter is a Long or a Long operand stands to the left, a Quick that
came in kept the computation a Long one. It cut the Quick to
a whole number at once (rounded down, so 1.5 became 1 and -1.5 became
-2) and only then did the operation, so the fraction was lost before the
arithmetic: `r.l=q*2` gave 2 for `q=1.5`, and a division by a Quick
below 1 could become a division by 0.

**What happened**

```blitzbasic
q.q=1.5 : l.l=10
r.l=q*2 : NPrint r
r.l=l-q : NPrint r
r.l=l/q : NPrint r
r.l=-q*2 : NPrint r
NPrint q*100000
End
```

The original prints

```text
2
9
10
-2
100000
```

**With the port**

An operation with a Quick is computed with the fraction, in a format with
a 48-bit whole part that also holds 150000, and only the finished value
is converted to the Long destination, rounded down. The program prints

```text
3
8
6
-3
150000
```

A Quick without a fraction gives the same results as in the original.
A quotient is rounded down too, also a negative one: with `k.l=-10`,
`r.l=k/q` is -7, the value of -6.67 rounded down. The logic operators
(`AND`, `OR`, `EOR`, `Not`) take the Quick rounded down, as in the
original; a shift keeps its fraction, so `r.l=q LSL 2` is 6 (the
original: 4). A program that needs the original's result writes
`Int(q)`: `r.l=Int(q)*2` gives 2. A whole chain, such as `r.l=l+q+p`, is
computed with every fraction and rounded once, when it is stored; the
examples are in
[Expression type system](/docs/compared-with-original/expressions/type-system/#chains).

Issue: [Arithmetic with a Quick operand is done in Long when the context or the left operand is Long: the fraction is cut before the operation (#1178)](https://github.com/fubar-coder/bb2-c/issues/1178).

### The order of the operands {#operand-order}

The original computed an expression from left to right with one type, the
type so far, so the type of an operation depended on where its operands
stood and on what came before them. The same sum in another order could
give another result: with `q=1.5`, `NPrint 1+1+1+q` printed 4 and
`NPrint q+1+1+1` 4.5. With `l.l=10` and `p=2.75`, `r.l=l+q+p` gave 13,
because each Quick was cut before it was added. A `Mod` with a fraction
was computed on the whole parts: `x.q=q Mod 2` was 1 for `q=7.5`.

The port decides every operation by its own two operands, not by their
order or by the destination, which only receives the finished value; a
few named places keep the original's results
([How the port chooses the type](/docs/compared-with-original/expressions/type-system/#rule)).
Both orders give 4.5, a chain with a Quick under
a Long is computed exactly and rounded once (`r.l=l+q+p` is 14), and
`Mod` with a fraction is exact (1.5). Bit operators take the whole part of
a constant with a fraction, rounded down (`vb AND -1.5` is `vb AND -2`),
and so does a shift count written with a point
([A constant with a point as a shift count](#shift-count-with-point)).
The examples, with the original's results, the port's and the reasons,
are in
[Expression type system](/docs/compared-with-original/expressions/type-system/).

Issue: [The type of an operation depends on the order of its operands and its place in a chain (#1216)](https://github.com/fubar-coder/bb2-c/issues/1216).

#### A constant with a point as a shift count {#shift-count-with-point}

The count of `LSL`, `LSR`, `ASL` and `ASR` is a whole number of bits. The
original accepted a count written with a point only in some places: under
a Byte or Quick destination and in `NPrint`, where it shifted by the whole
part (with `vb.b=3`, `rb.b=vb LSL 2.5` is 12 and `NPrint vb LSL 1.5` 6).
Under a Word, Long or Float destination it refused the same count with
"Illegal Operator for Type", and so it did with a calculation of
constants that has a fraction, such as `l ASR (3/2.0)`.

The port takes such a count everywhere as a Quick variable with the same
value would be taken: by its whole part, rounded down. With `x.w=3`,
`x=x LSL 2.0` is 12, with `vb.b=3`, `rl.l=vb LSL 1.5` is 6, and with
`l.l=100000`, `r.l=l ASR (3/2.0)` shifts by 1 and gives 50000. Where the
original compiled the line, the result is the same. The same holds in
every array index and for the operand of `AND`, `OR`, `EOR`, `NOT`, `&`
and `|` and the bit number of `BitTst`, `BitSet`, `BitClr` and `BitChg`
(`5 BitSet 1.5` sets bit 1 and is 7).

Where a fraction is cut off this way, blitz2-compiler gives the warning
`constfrac` ("Fraction of a constant discarded"), since the fraction
written has no effect; a count such as `2.0`, with nothing to cut, gives
none
([The exceptions and their warnings](/docs/how-blitz2-works/compiling/#the-exceptions-and-their-warnings)).
A number with a point that is not exact as a Quick, such as `vb LSL 0.1`,
is a Float, and a Float count stays "Illegal Operator for Type", as a
Float variable does.

**What to change:** nothing. To silence the warning, write the count as
a whole number, such as `vb LSL 2`.

### `NOT`, `AND`, `OR` and `EOR` on a Quick {#quick-bit-operators}

A variable without a type suffix is a Quick, a number with 16 bits for
the whole part and 16 bits for the fraction. When an expression is
computed as a Quick, because a Quick or untyped variable is an operand or
the destination is a Quick, the original applied `NOT`, `AND`, `OR` and
`EOR` (also written `&` and `|`) to all 32 bits, the fraction included.
`NOT` turned the fraction 0 of a whole number into almost 1, so the
result was nearly 1 too high: the usual way to toggle a flag,
`flag=NOT flag`, left a flag that was true (-1) still true. `AND`, `OR`
and `EOR` combined the fractions of both operands.

**What happened**

```blitzbasic
h=True : h=NOT h : NPrint h
x=3 : q.q=NOT x : NPrint q
q=1.5 : p.q=2.5 : NPrint q OR p
End
```

The original prints

```text
.
-3.
3.5
```

The values behind the first two lines are .99998 ($0000FFFF) and
-3.00002 ($FFFCFFFF), which the libraries of the Blitz Basic 2 CD print
as `.` and `-3.`
([Quicks were printed with a stray point or one too low](/docs/compared-with-original/libraries/commands/printlib/#quick-print));
the third is 3.5 ($00038000).

**With the port**

A Quick operand of these operators is first made a whole number by
dropping its fraction, which rounds it down (1.5 becomes 1, -1.5 becomes
-2), and the result is a whole number. The program prints

```text
0
-4
3
```

`h=-1`, `h=True` and `h=(a=b)` toggle to 0 and back to -1, as with a
Word flag. Whole numbers give the same results with `AND`, `OR` and
`EOR` as in the original, so masks such as `x AND 6` are unchanged. The
shifts (`LSL`, `LSR`, `ASL`, `ASR`) keep the fraction of a Quick:
`x LSR 1` with `x=5` is 2.5. AmiBlitz3 keeps the original's results.

**What to check in your sources**

A flag toggled with `NOT` works in the port also when it is untyped and
was set to `True`, -1 or a comparison; a program that worked around the
bug, for example with `flag=On`, works in the port too. Look at `AND`, `OR`
and `EOR` on values that can have a fraction: in the port a condition
such as `If h OR g` is false for `h=0.5` and `g=0`, because 0.5 counts
as 0, and true for `h=-0.5`, which counts as -1. Where the fraction matters, compare instead:
`If h<>0 OR g<>0`. A constant with a fraction is taken the same way, in
every type
([Bit operators with a fraction](/docs/compared-with-original/expressions/type-system/#bit-operators)).

Issue: [NOT, AND, OR and EOR under a Quick type so far work on the 16.16 bits (#1209)](https://github.com/fubar-coder/bb2-c/issues/1209).

### `Mod` with a negative divisor {#mod-negative-divisor}

With a negative divisor, the original's `Mod` gave a wrong remainder
whenever the division did not come out even.

**What happened**

```blitzbasic
NPrint -7 Mod 3                ; original: 2     port: 2
NPrint 7 Mod -3                ; original: 1     port: -2
NPrint -7 Mod -3               ; original: -4    port: -1
End
```

The original added the divisor to every negative remainder. That is right
for a positive divisor; a negative one made the remainder of `-7 Mod -3`
larger than the divisor itself.

**With the port**

The result of `Mod` has the sign of the divisor and is always closer to 0
than the divisor. With a positive divisor the remainders of whole numbers
are the same as in the original: `x Mod 360` still brings a negative angle
into the range of 0 to 359.

**What to change**

Nothing, if the divisor is never negative. A program that takes `Mod` of a
negative divisor gets other results than with the original: check what it
does with them.

More about `Mod`: [Expression type system](/docs/compared-with-original/expressions/type-system/#mod).

Issue: [Mod with a negative divisor gives a remainder outside the divisor's range (#1197)](https://github.com/fubar-coder/bb2-c/issues/1197).

### A Float value as a condition {#float-condition}

`If`, `While` and `Until` accept any value as their condition: it is
true when the value is not 0. For a Float condition, such as `If f`,
`If 0.5`, `If f*g` or `If Abs(f)`, the original called the
floating-point test routine without handing it the value. The routine
tested whatever an earlier statement had left in a processor register
instead, so the branch did not depend on the condition at all. With one
operator, as in `If f-f`, it tested the right operand.

**What happened**

```blitzbasic
a.l=5 : b.l=0 : c.l=7
f.f=1.5 : z.f=0
x.l=a+b : If f Then NPrint "f true" Else NPrint "f false"
x=a+c : If z Then NPrint "z true" Else NPrint "z false"
End
```

Here `x=a+b` leaves 0 behind and `x=a+c` leaves 7, so the original
prints

```text
f false
z true
```

A `While z` with `z=0` could run without end, a `While f` not run
at all. After a command of a library, the result depended on what that
command left behind: after an `NPrint` of a string, every Float
condition was true with the libraries of the Blitz Basic 2 CD and false
with the port's libraries.

**With the port**

A Float condition tests its own value, like a condition of any other
type. The program prints

```text
f true
z false
```

Comparisons such as `If f<>0` and conditions on a Quick or a whole
number were right in the original and are unchanged, so `If f<>0` is
the form to use for a program that must also run with the original.
AmiBlitz3 keeps the bug.

Issue: [`If`, `While` and `Until` on a Float value test the register d1 instead of the value (#1187)](https://github.com/fubar-coder/bb2-c/issues/1187).

## Other fixes

The fixes below need rarer conditions. Each row of a table says what the
original did and what the port does, and links the issue with the
details. A fix that makes the port refuse a source the original accepted,
or that needs more room, follows the table of its group as an entry of
its own, with a program whose comments give what the original did and
what the port does, and what to change in a source. A program that the
port compiles is run by the project's tests; one that it refuses is shown
as plain text.

### Numbers and constants {#numbers}

| What was wrong | Now | Issue |
|---|---|---|
| A Quick number just below 32768, such as `q=32767.9999`, was rounded to 32768 and became -32768, and `Data.q` refused such a value with "Bad Data". | It stays just below 32768, also in `Data.q`. Assigned to a Quick, a number of 32768 and more becomes the largest Quick number, 32767.99998. | [#1070](https://github.com/fubar-coder/bb2-c/issues/1070) |
| `Data.q -32768`, the smallest Quick number, stopped the compile with "Bad Data", although `q=-32768` worked. | It stores -32768, also when written `Data.q -$8000`. `Data.q 32768` stays "Bad Data". | [#1074](https://github.com/fubar-coder/bb2-c/issues/1074) |
| A negative whole constant in a Quick calculation, such as `On` (-1) or a constant `#c=-3`, came out just above its value: `q.q=On` gave -0.0000153, `q=#c` -2.0000153 and `q=1+On` 0.99998. | It is the exact Quick value: -1, -3 and 0. A minus sign before a number or constant, as in `q=-3`, gave the right value in the original too, and `flag=On : flag=NOT flag` toggles the flag as in the original. | [#1208](https://github.com/fubar-coder/bb2-c/issues/1208) |
| A number with a point and no fraction, such as `2.0`, was read as a whole number where the type so far was whole, so `NPrint 3/2.0` printed 1. | A number with a point is never a whole number: `NPrint 3/2.0` prints 1.5 ([Constants with a point](/docs/compared-with-original/expressions/type-system/#constants)). | [#1231](https://github.com/fubar-coder/bb2-c/issues/1231) |
| A number with a point or an exponent whose whole part or fraction, read as a whole number, was 8388608 or more, such as `r.l=2147483647.0` or `3.14159265`, was refused with "Numeric Over Flow", and a longer one could wrap: `4294967296.0` became 0. | Each compiles. A number whose written value is whole is that whole number where a whole number is wanted (`r.l=2147483647.0` is 2147483647), and otherwise its value rounded to the nearest Float. "Numeric Over Flow" comes only above the largest Float, and for a named constant beyond 140737488355327 (2^47-1). | [#1239](https://github.com/fubar-coder/bb2-c/issues/1239) |
| A number with a fraction read as a Quick, as in `x.q=30000.3` or `Data.q 30000.3`, was first rounded to a Float, so one of 128 and more could lose precision: `x.q=30000.3` was 30000.30078. | It is the written value, cut down to the Quick's steps of 1/65536: `x.q=30000.3` is 30000.29999. A Float keeps its value, also when it goes into a Quick later. | [#1250](https://github.com/fubar-coder/bb2-c/issues/1250) |
| A calculation of numbers with a point, written out as a constant, was worked out with each number's binary value instead of the decimals written. The result came out a little off: `q.q=0.7*10` was 6.99997, `q.q=1.3*10` 12.99988, `q.q=-1.3*10` -12.99988, and `f.f=0.1*3*10` was not exactly 3. | The calculation is worked out with the decimals as written and rounded once to the type of the result: `q.q=0.7*10` is 7, `q.q=1.3*10` is 13, `q.q=-1.3*10` is -13, `f.f=0.1*3*10` is exactly 3, and `q.q=0.1*3` is 0.29999 (the Quick just below 0.3) instead of 0.29997. A calculation with variables still runs in floating point while the program runs, so `f.f=a*3*10` can differ from the constant in the last digit. | [#1292](https://github.com/fubar-coder/bb2-c/issues/1292) |
| A number with an exponent from about 9.0E+18 to 9.22E+18, such as `f.f=9E+18` or `Data.f 9E+18`, was read as the largest Float, 9.223371E+18, which is 2.4 % too large for `9E+18`. A number above the largest Float, such as `9.5E+18`, was read as the largest Float too, without an error. | Each number below the largest Float is its value rounded to the nearest Float. A number above it, such as `9.5E+18`, is the compile error "Numeric Over Flow". | [#1294](https://github.com/fubar-coder/bb2-c/issues/1294) |
| `Data.w` and `Data.l` refused a number with a point and no fraction, such as `Data.w 3.0` or `Data.l 2.0`, with "Bad Data", and `Data.b` refused one from `128.0` on. | Such a number is stored as the whole number written without the point: `Data.w 3.0` as `Data.w 3`, `Data.w 65535.0` as `Data.w 65535`. Where the whole number is refused, as `Data.w 65536`, so is the number with a point. A number with a fraction is handled as before. | [#1366](https://github.com/fubar-coder/bb2-c/issues/1366) |

#### A whole number of 4294967296 and more {#whole-literal-overflow}

The original read a whole number written in decimal digit by digit into
a Long and checked only part of each step. Many numbers of 4294967296
(2^32) and more wrapped round without a message, and the program went on
with the wrapped value. Others stopped the compile with "Numeric Over
Flow", among them every number from 5368709120 to 10000000000:

```basic
; original: r is 0                 port: r is 0, warning decwrap
r.l=4294967296
; original: "Numeric Over Flow"    port: r is 1410065408, warning decwrap
r.l=10000000000
; original: r is -1                port: r is -1, warning decwrap
r.l=47244640255
; original: r is 0                 port: "Numeric Over Flow"
r.l=42949672960000000
```

The port reads every whole number up to 140737488355327 (2^47-1) with
its written value
([A single whole number beyond the Long range](#lone-decimal-beyond-long)).
Where a whole number is needed, such as in a Byte, Word or Long
destination, `Data.l`, a named constant, an array size or `CNIF`, it
keeps its low 32 bits, the value the original gave where it did not
refuse the number: `Data.l 4294967297` stores 1, and `#c=4294967297`
is 1. blitz2-compiler names each such place with the warning `decwrap`
([The exceptions and their warnings](/docs/how-blitz2-works/compiling/#the-exceptions-and-their-warnings)).
`Data.b`, `Data.w` and `Data.q` refuse a whole number of 4294967296 and
more with "Numeric Over Flow". A whole number beyond 2^47-1 is "Numeric
Over Flow" everywhere; the original wrapped some of them, as in the last
line above.

**What to change:** nothing where the program compiled with the original:
the value is the same, only the warning is new. Where you meant the
wrapped value, write it (`r.l=0` instead of `r.l=4294967296`). A number
beyond 2^47-1 needs a point, such as `1e15`, which is a Float.

Issue: [A whole-number literal from 2^32 wraps silently (#1248)](https://github.com/fubar-coder/bb2-c/issues/1248).

#### A Quick compared with a whole number beyond the Long range {#quick-compare-beyond-long}

A Long holds the whole numbers from -2147483648 to 2147483647. When a
Quick was compared with a whole number outside that range, the original
used the Long with the same low 32 bits instead of the number written,
so the comparison gave the wrong answer:

```basic
q.q=1
; original: no line (compared with -2147483648)    port: a
If q<2147483648 Then NPrint "a"
; original: no line (compared with 0)              port: b
If q<4294967296 Then NPrint "b"
; original: no line (compared with 2147483647)     port: c
If q>-2147483649 Then NPrint "c"
End
```

The port compares the Quick with the number as written, up to
140737488355327 (2^47-1), on either side of the operator and wherever
the comparison stands: in `If` and `While`, in an assignment such as
`r.l=(q<2147483648)`, or joined with `AND` and `OR`. The same holds when
the Quick side is a calculation, such as `-q<2147483648`.

A calculation of whole numbers written in decimal, such as
`2147483648+0` or `2147483647+1`, keeps its exact value as well, so
`q<2147483648+0` is true
([A calculation of whole numbers beyond the Long range](#decimal-calc-beyond-long)).
A named constant such as `#k=2147483648` is a Long and keeps the Long
with the same bits, as in the original: with `q.q=1`, `q<#k` is false.
A single number written in decimal and compared with a Byte, Word or
Long keeps its written value in `<`, `>`, `<=` and `>=` as well: with
`l.l=1`, `l<2147483648` is true
([A whole number beyond the Long range compared with a Byte, Word or Long](#whole-cmp-beyond-long)).
Where you mean a number beyond the Long range, write it into the
comparison, not into a named constant.

Issue: [A Quick compared with a whole constant beyond the Long range takes its low 32 bits (If q<4294967296) (#1318)](https://github.com/fubar-coder/bb2-c/issues/1318).

#### A calculation of whole numbers beyond the Long range {#decimal-calc-beyond-long}

When a calculation has only numbers, such as `2147483647+1` or
`65536*65536`, the compiler works out its value itself. The original
computed it as a Long, and a value beyond the Long range (-2147483648 to
2147483647) wrapped round to its low 32 bits without a message. Every
comparison, condition and output then used the wrapped number:

```basic
q.q=1 : l.l=1
; original: no line (compared with -2147483648)    port: a
If q<2147483647+1 Then NPrint "a"
; original: no line                                port: b
If l<2147483647+1 Then NPrint "b"
; original: no line (the condition is 0)           port: c
If 65536*65536 Then NPrint "c"
; original: 1410065408                             port: 1E+10
NPrint 100000*100000
; original: -1073741824                            port: 1073741824
r.l=(2147483647+1)/2 : NPrint r
End
```

The port computes a calculation of whole numbers written in decimal with
their exact values, up to 140737488355327 (2^47-1), and `/` and `Mod` on
the exact value (`(2147483647+1) Mod 3` is 2; the original gave 1). What
a value beyond the Long range becomes depends on where it is used:

* Beside a Quick or a Float, under a Float destination, where no type is
  wanted (`NPrint`, `Str$`), as a condition and in `<`, `>`, `<=` and
  `>=`, also beside a Byte, Word or Long, it is the exact value, as in
  the program above. `CNIF 2147483647+1>0` is true too. `NPrint` and
  `Str$` show it as a Float, such as `1E+10`.
* In `=`, `<>` and a `Case`, a value from 2147483648 to 4294967295
  beside a Long stands for the Long with the same bits, as a single
  number of that range does: with `l.l=-2147483648`, `l=2147483647+1` is
  true, with the warning `decpattern`. A value with more bits than the other side has is never equal,
  and `<>` is always true: with `l.l=0`, `l=65536*65536` is false and
  `Case 65536*65536` is not taken, and with `w.w=0`, `w=2147483647+1` is
  false.
* Where a whole number is needed, the value keeps its low 32 bits, as in
  the original: a Byte, Word or Long destination or typed parameter, a
  named constant, an array index or size, `Dc`, the inline assembler and
  the operand of a shift or of `AND`, `OR` and `EOR`. `l.l=2147483647+1`
  is -2147483648 and `w.w=100000*100000` is -7168. blitz2-compiler names
  each such place with the warning `decwrap` ("Decimal constant beyond
  the Long range wraps"). Under a Quick destination the whole number
  wraps as before, with the warning `quickwrap`
  ([The exceptions and their warnings](/docs/how-blitz2-works/compiling/#the-exceptions-and-their-warnings)).
* A value beyond 2^47-1, also in a part of the calculation, as in
  `l.l=65536*65536*65536`, is the compile error "Numeric Over Flow"; the
  original went on with 0.

A calculation with a number written with `$` or `%`, or with a named
constant defined with one, is a bit pattern: it stays a Long and wraps,
as in the original. With `q.q=1`, `q<$7FFFFFFF+$1` is false, and
`$10000*$10000` is 0. None of the programs on the Blitz Basic 2 CD
changes its result.

**What to change:** nothing where you meant the value written. Where a
program needs the wrapped Long, write the calculation with `$` numbers,
or store it in a Long variable first: `l.l=65536*65536` is 0, with the
warning `decwrap`. A calculation that is "Numeric Over Flow" in the port
gave a wrapped value in the original; write the value you meant.

Issue: [A decimal constant calculation beyond the Long range wraps silently (q<2147483648+0, #c=2147483647+1) (#1321)](https://github.com/fubar-coder/bb2-c/issues/1321).

#### A whole number beyond the Long range compared with a Byte, Word or Long {#whole-cmp-beyond-long}

```basic
l.l=1 : w.w=-1
; original: no line (compared with -2147483648)    port: a
If l<2147483648 Then NPrint "a"
; original: no line (compared with 0)              port: b
If l<4294967296 Then NPrint "b"
; original: c (compared with -1)                   port: no line
If w=4294967295 Then NPrint "c"
End
```

The original read a whole number beyond the Long range as the Long with
the same low 32 bits, also in a comparison with a Byte, Word or Long.
The port compares with the number as written, up to 140737488355327
(2^47-1):

* In `<`, `>`, `<=` and `>=` it is the exact value: `l<2147483648` is
  true for every Long, `l>=2147483648` false.
* In `=`, `<>` and a `Case`, a number from 2147483648 to 4294967295
  beside a Long stays the Long with the same bits, as in the original:
  with `l.l=-1`, `l=4294967295` is true, with the warning `decpattern`.
* A number that does not fit the width even as a bit pattern is never
  equal: beside a Byte or Word every number beyond the Long range,
  beside a Long one beyond 4294967295 or below -2147483648. `=` is
  false, `<>` true, and the `Case` is not taken.

A number written with `$` or `%`, and a named constant, stay the Long
with the same bits, as in the original: with `l.l=1`, `l<$80000000` is
false.

**What to change:** nothing where you meant the number written. Where a
program relies on the Long with the same bits, write the number with
`$`: `l<$80000000` instead of `l<2147483648`.

Issue: [A lone decimal literal beyond the Long range compared with a Byte, Word or Long takes its low 32 bits (If l<2147483648 is false) (#1327)](https://github.com/fubar-coder/bb2-c/issues/1327).

#### A single whole number beyond the Long range {#lone-decimal-beyond-long}

```basic
k.l=1 : h.f=0.5
; original: -2147483648            port: 2.147483E+9
NPrint 2147483648
; original: -2147483647            port: 2.147483E+9
NPrint k+2147483648
; original: f is -1.294967E+9      port: f is 3E+9
f.f=3000000000
; original: g is -1.073741E+9      port: g is 1.073741E+9
g.f=h*2147483648
End
```

A Long holds the whole numbers from -2147483648 to 2147483647. The
original read a larger whole number written in decimal as the Long with
the same low 32 bits wherever it stood, so `NPrint`, `Str$`, a Float
variable and a condition all got the wrapped number. A calculation such
as `2147483647+1` keeps its exact value in the port
([A calculation of whole numbers beyond the Long range](#decimal-calc-beyond-long)),
and the port reads a single number up to 140737488355327 (2^47-1), also
with a minus sign, in the same way:

* Where no whole number is needed, it is the number as written: in
  `NPrint` and `Str$`, under a Float destination, beside a Float, in
  `Data.f`, as a condition and in the comparisons of `CNIF`.
  `Str$(4294967296)` is "4.294967E+9", `If 4294967296` is true, and
  `CNIF 2147483648>0` is true.
* Under a Quick destination the whole number wraps to the Quick's range,
  with the warning `quickwrap`: `q.q=4294967295` is -1.
* Where a whole number is needed, it keeps its low 32 bits, as in the
  original: a Byte, Word or Long destination or typed parameter,
  `Data.l`, a named constant, an array index or size, `Dc`, the inline
  assembler and the operand of a shift or of `AND`, `OR` and `EOR`.
  `r.l=4294967295` is -1 and `#k=2147483648` is -2147483648.
  blitz2-compiler names each such place with the warning `decwrap`;
  `-2147483648`, the smallest Long, gives none.

A number with a point or an exponent whose value is whole, such as
`1e10` or `4294967297.0`, is taken the same way where a whole number is
needed: `r.l=1e10` is 1410065408 and `w.w=1e10` is -7168, with the
warning `decwrap`. The original gave the largest Long, 2147483647, and
-1. Comparisons with a Quick, Byte, Word or Long follow their own
entries above. None of the programs on the Blitz Basic 2 CD changes its
result.

**What to change:** nothing where you meant the number written. Where a
program needs the Long with the same bits, write the number with `$`:
`NPrint $80000000` prints -2147483648.

Issue: [A lone decimal literal beyond the Long range outside a comparison takes its low 32 bits silently (NPrint 2147483648) (#1328)](https://github.com/fubar-coder/bb2-c/issues/1328).

#### A calculation with a point whose value is whole {#point-calc-whole-cmp}

```basic
w.w=-28672 : a.b=-56
; original: no line                 port: a
If w=36864.0+0 Then NPrint "a"
; original: no line                 port: b
If a=400.0/2 Then NPrint "b"
; original: 2147483647              port: 1410065408
r.l=1e5*1e5 : NPrint r
End
```

A calculation of numbers with a point, such as `36864.0+0` or
`73728.0/2`, can have a whole value. The original compared it with a
Byte, Word or Long as a Float, so it never matched the word or byte it
stands for, while `w=36864.0` alone did
([A word compared with 32768 to 65535](#word-compare)).

The port takes such a calculation, when its exact value is whole, as
that whole number beside a Byte, Word or Long and as the `Case` of a
`Select`: `w=36864.0+0` is compared as `w=36864`, with the warning
`decpattern`. With `l.l=-2`,
`l=4294967293.5+0.5` and `l=4294967294.0` are true; the original refused
both with "Numeric Over Flow". Where a whole number is needed, as in a
Long destination or before `AND`, a value beyond the Long range keeps its
low 32 bits, with the warning `decwrap`: `r.l=1e5*1e5` is 1410065408, and
`(4294967297.0*1) AND 255` is 1, which the original refused with
"Illegal Operator for Type". A calculation with a variable, such as
`w+36864.0`, keeps its usual type.

Issue: [A decimal calculation with a point whose value is whole is compared as a Float (w=36864.0+0 never matches the word $9000) (#1334)](https://github.com/fubar-coder/bb2-c/issues/1334).

### Operations {#expressions-and-statements}

| What was wrong | Now | Issue |
|---|---|---|
| A string addition nested seven levels deep, or passed as the seventh or a later register argument of a library command, such as the text of `AddBox`, got a wrong length. | The length is right. | [#971](https://github.com/fubar-coder/bb2-c/issues/971) |
| `AND`, `OR` and `EOR` of two Byte values with different signs left a wrong upper byte behind, so the result was wrong as soon as it was used as a Word or Long: with `mb.b=-2` and `zb.b=0`, `If (mb AND zb)=zw` was false for `zw.w=0`, because `mb AND zb` came out as -256 instead of 0. | The result is the same as in a Word calculation. | [#1218](https://github.com/fubar-coder/bb2-c/issues/1218) |
| `Select` converted each `Case` to the type of the `Select` value first, so with `w.w=3`, `Select w` matched `Case 3.5`. | Each `Case` is compared exactly, as `If` does: `Case 3.5` does not match 3. A whole `Case` that is the byte or word the `Select` value holds (`Case $90` for a Byte, `Case $9000` for a Word) matches, as in the original ([`Select` and `Case`](/docs/compared-with-original/expressions/type-system/#select)). | [#1238](https://github.com/fubar-coder/bb2-c/issues/1238) |
| A Word `Mod` of -32768 by -1 gave -2: with `w1.w=-32768` and `w2.w=-1`, `w1 Mod w2` overflowed the Word division of the library, because the quotient 32768 does not fit in a Word. | It gives 0, as for every other divisor of -32768. A Long `Mod` was right in the original too. | [#1237](https://github.com/fubar-coder/bb2-c/issues/1237) |
| A string comparison inside an argument of `Print`, `NPrint` or `Str$` (also `UStr$`, `Abs`, `Int` and `Sgn`) lost the argument's type when the statement had used another string before it, and the value was read with a wrong type. With `a$="Hello" : b$="World"`, `NPrint "B ",(a$<b$)*300,"\|end"` printed `B -447` and dropped the rest of the line, and `Str$((a$<b$)*300)` in the same place gave -44. A plain comparison, 0 or -1, mostly printed right. | The argument keeps its type: the line prints `B -300\|end`. | [#1272](https://github.com/fubar-coder/bb2-c/issues/1272) |

#### An array index after the first one {#later-array-index}

The original computed an array index after the first one as a Word
without runtime error checking and as a Long with it, so the two builds of
a program could use different elements: with `y=200`, `g(1,y*200/2)` was
element 52768 without the checking and 20000 with it, and with `q=1.5`,
`b(1,q ASL 4)` was element 24 against 16.

The port computes every index as a Long in both builds, by the same
rules as any other expression: `g(1,y*200/2)` is element 20000 and
`b(1,q ASL 4)` element 24 (the shift keeps the fraction of 1.5) with and
without the checking. Simple indexes such as `a(i,j)` or `a(5,7)`
compile to the same code as in the original
([Array indexes](/docs/how-blitz2-works/compiling/#array-indexes)).
`AND`, `OR` and `EOR` with a constant with a fraction, such as
`ja(1,vq AND 1.5)`, compile in both builds and take its whole part, and
so does a constant with a point as a shift count
([A constant with a point as a shift count](#shift-count-with-point),
[Bit operators with a fraction](/docs/compared-with-original/expressions/type-system/#bit-operators)).

Issue: [A later array index is evaluated as a Word without runtime error checking and as a Long with it: the two builds address different elements (#1179)](https://github.com/fubar-coder/bb2-c/issues/1179).

#### A constant with a fraction under a Byte {#byte-fraction-constant}

When the type so far was Byte (a Byte destination, parameter, field or
array element), the original cut a constant with a fraction to a whole
number before the operation, where under a Word it kept the constant a
Float: with `vb.b=2`, `rb.b=(1.5*vb)` gave 2 and `rb.b=(1.5+1.5)` 2,
where a Word destination gave 3 and 3. One source on the Blitz Basic 2 CD has
`cprotect.b=swordhit*.8`, which computed `swordhit*0`.

The port keeps the fraction under every destination. A constant with a
point that is exact as a Quick, such as 1.5, is a Quick, so the operation
is computed as a Quick and the result is rounded down into the Byte at
the end; one that is not exact, such as .8 beside a whole number, is a
Float, and the result is cut towards zero. Both lines give 3, as under a
Word. A whole-valued constant written with a point, such as
`rb.b=2.0`, and a value of `Data.b` (`Data.b 1.5` is 1, which
blitz2-compiler names with the warning `datafrac`) give the original's
results. `AND`, `OR`, `EOR` and `NOT` take the whole part of
such a constant, rounded down: `rb.b=1.5 AND vb` is `1 AND vb`, as in the
original, but `rb.b=NOT -1.5` is 1 where the original, which cut -1.5 to
-1, gave 0. A constant with a point as a shift count also counts with its
whole part, rounded down
([A constant with a point as a shift count](#shift-count-with-point),
[Bit operators with a fraction](/docs/compared-with-original/expressions/type-system/#bit-operators)).

Issue: [Under a Byte destination a constant with a fraction is cut before the operation (#1188)](https://github.com/fubar-coder/bb2-c/issues/1188).

#### A division by a constant 0 {#division-by-zero}

When both operands of `/` or `Mod` are constants, the compiler computes
the result itself. The original did not look at the divisor first; the
port stops with "Division by Zero".

```basic
NPrint "before"
; original: compiles, prints 2147483647    port: "Division by Zero"
d.l=7/0
NPrint d
End
```

In the original a Long or Quick division by 0, also in a constant
definition such as `#c=5/0`, gave the largest Long number, and a Long
`Mod` by 0 gave the dividend. A Byte, Word or Float division by 0, and a
Word `Mod` by 0, crashed the compiler with "Software Failure". The port
gives the error for every type. It finds only a divisor that is a
constant; a division by a variable that holds 0 is a matter of the
running program, which gives a value or stops by the type of the
division
([Division and `Mod` by 0](/docs/compared-with-original/expressions/type-system/#edge-cases)).

**What to change:** write the value you meant instead of the division.

Issue: [A division or Mod by a constant 0 crashed the compiler (#1044)](https://github.com/fubar-coder/bb2-c/issues/1044).

#### A constant Mod by a divisor below 1 {#mod-fraction-divisor}

When both operands of a Quick `Mod` are constants and the divisor is
smaller than 1, such as `0.5`, the original crashed the compiler with
"Software Failure": it worked out the whole parts of the two numbers, and
the whole part of the divisor is 0. The port compiles the line and gives
the exact `Mod`, the same as for variables.

```basic
; original: Software Failure in the compiler    port: 0
rq.q=5 Mod 0.5
; original: Software Failure in the compiler    port: 0.25
rq.q=5.25 Mod 0.5
```

A divisor of exactly 0 stays the compile error
([A division by a constant 0](#division-by-zero)).

**What to change:** nothing; the port accepts the line. With a variable
divisor below 1 the original fails as well, when the program runs
("Software Failure"); the port gives the exact `Mod` there too.

Issue: [A constant Quick Mod by a divisor below 1 crashed the compiler (#1219)](https://github.com/fubar-coder/bb2-c/issues/1219).

#### An operator too deep in an expression {#expression-too-complex}

The compiler works out an expression in the processor's eight data
registers. The original did not check when an operator needed a ninth one
and took a wrong value; the port stops with "Expression too Complex".

```basic
a.l=1 : b.l=5 : c.l=6
; original: -1
NPrint RectsHit(20,0,10,10,0,0,b*c+a,10)
; original: 0    port: "Expression too Complex"
NPrint RectsHit(20,0,10,10,0,0,a+b*c,10)
End
```

Each level of an expression takes a register: when a tighter operator
such as `*`, or a part in brackets, has to be computed first, the value
on its left keeps its register and the rest goes into the next one. The
arguments of a statement or function from the 7th on already start in the
7th register, so `a+b*c` there needs a ninth register for `b*c`; so does
such an operator inside six levels of brackets. The original computed
`b*c` over `a` and took the second value of the addition from an address
register: the two rectangles overlap, but the second call got a wrong
width. With Word variables the compiled program crashed with "Software
Failure", and with constants, such as `1+5*6`, the compiler itself
crashed. Statements with many arguments, such as `InitCopList`, meet it
most easily; none of the programs on the Blitz Basic 2 CD contains such
an expression.

An expression that stays within the eight registers compiles as in the
original:
a chain of one precedence (`a+b+c`), the tighter operator first
(`b*c+a`), or brackets around the right part (`a+(b*c)`). A calculation
with a Quick takes two registers in the port, so a few such
expressions that the original compiled reach the limit; they are on
[Expression type system](/docs/compared-with-original/expressions/type-system/#edge-cases).

**What to change:** write the tighter operation first, `b*c+a`, or put it
in brackets, `a+(b*c)`; inside many levels of brackets, compute a part
into a variable first.

Issues:
[An operator whose right operand needs a ninth register took a wrong value (#1185)](https://github.com/fubar-coder/bb2-c/issues/1185),
and for the expressions with a Quick and a Long,
[The type of an operation depends on the order of its operands and its place in a chain (#1216)](https://github.com/fubar-coder/bb2-c/issues/1216).

#### An expression nested too deep for the compiler's stack {#expression-stack}

This entry is not a bug of the original but a limit of the port. The
port's compiler needs far more stack for each level of an expression than
the original: about 270 bytes for a level of brackets and 490 for a
function call, against 40 to 50 bytes in the original. It runs with a
stack of 32 KB and checks it while it works through an expression. An
expression nested so deep that it does not fit is refused with
"Expression too Complex" at its line, where the original compiled it.

Only extreme nesting reaches this limit: for example 31 function calls
inside each other with 32 levels of brackets inside the innermost one, or
30 nested calls around a sum of 64 constants. None of 1,648 programs from
the Blitz Basic 2 CD and Aminet comes near it; the deepest needs less than
a quarter of the stack. A long expression without nesting is not
affected: a sum of 3000 terms, `1+1+1+...`, compiles.

The same check applies to a line typed in the debugger's direct mode,
which is compiled on a part of the compiler's stack of about 28 KB. A line
that does not fit ends with "Expression too Complex", and the debugging
session goes on.

**What to change:** split the expression. Assign an inner part to a
variable first and use the variable in the outer part:

```basic
inner.l=Abs(Abs(Abs(b)))
b=Abs(Abs(Abs(inner)))
```

Issue: [The expression evaluator overruns the compiler stack on deep expressions (#1267)](https://github.com/fubar-coder/bb2-c/issues/1267).

#### A comparison as the right operand {#float-bit-operator-comparison}

A comparison as the right operand of an operator, such as
`lw AND (a=b)` or `lw AND a=b`, gives a Word (-1 or 0), and the original
converted the operator's left operand down to Word before the
operation: a Long lost its high word, a Quick or Float its fraction.
`If $10000 AND (a=b)` was false although `a=b` was true; with
`lb.l=100000`, `lb+(a=b)` gave -31073, with `q.q=1.5`, `q+(a=b)` gave 0,
and with `fh.f=0.5`, `fh+(a=b)` gave -1. The port takes the
comparison's result as the Word it is and computes the operation by the
types of both operands, so the left operand keeps its value: the
condition is true, and the results are 99999, 0.5 and -0.5. A Byte or Word left operand gives the same result
as in the original. `AND`, `OR` and `EOR` take only the whole part of a
Quick ([`NOT`, `AND`, `OR` and `EOR` on a Quick](#quick-bit-operators)),
so `If q OR (a<>b)` is false for `q=0.5`, as in the original.

A Float has no `AND`, `OR`, `EOR` or shift. The original's conversion cut
a Float left of one of them to a whole number when a comparison stood on
the right; in the port, a Float there is "Illegal Operator for Type", as
it is with any other right operand.

```basic
l1.l=1 : fh.f=0.5 : rf.f=0
; original: 0    port: "Illegal Operator for Type"
rf=fh AND (l1=l1) : NPrint rf
End
```

**What to change:** give the operator a whole-number left operand, for
example `lv.l=fh : rf=lv AND (l1=l1)`: the assignment cuts 0.5 to 0, and
the result is the original's 0.

Issue: [A comparison as the right operand converts the left operand down to Word: a Long loses its high word, a Float or Quick is cut (#1182)](https://github.com/fubar-coder/bb2-c/issues/1182).

### A fractional constant before a whole-number `Mod` {#fraction-before-whole-mod}

When the right operand of an operation is a whole-number `Mod` result, the
original cut the fraction from a constant on the left before doing the
operation. In a Quick or Float destination, `0.5+6 Mod 4` gave 2. The port
keeps the fraction and gives 2.5:

```blitzbasic
f.f=0.5+6 Mod 4 : NPrint f  ; original: 2    port: 2.5
q.q=0.5+6 Mod 4 : NPrint q  ; original: 2    port: 2.5
End
```

Issue: [A constant left of a whole-number Mod loses its fraction (#1227)](https://github.com/fubar-coder/bb2-c/issues/1227).
