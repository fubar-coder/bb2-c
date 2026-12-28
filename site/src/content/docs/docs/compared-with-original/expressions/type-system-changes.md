---
title: Type system changes
description: Does a program compute other values with the BB2 C port than with
  Blitz Basic 2? The fixes of the expression type system by theme, each with a
  short program and the original's and the port's results.
sidebar:
  order: 2
prev:
  link: /docs/compared-with-original/expressions/type-system/
  label: Expression type system
next:
  link: /docs/compared-with-original/compiled-programs/
  label: Compiled programs
---

The port computes each operation in the type of its own two operands and
compares exact values. Blitz Basic 2 often used the type of the
destination instead and lost fractions or high bits on the way. So some
programs that ran with the original compute other values with the port.

Each example below shows the value with the original and with the port.
A Quick is a number with 16 bits of fraction, the type of a variable
without a suffix. The rules:
[Expression type system](/docs/compared-with-original/expressions/type-system/).

## The order of the operands {#operand-order}

The order no longer changes the result.

```basic
q.q=1.5 : l.l=10 : p.q=2.75
NPrint 1+1+1+q                 ; original: 4         port: 4.5
NPrint q+1+1+1                 ; original: 4.5       port: 4.5
r.l=l+q+p : NPrint r           ; original: 13        port: 14
w.w=20000 : v.w=20000
NPrint w+v                     ; original: -25536    port: 40000
x.w=w+v : NPrint x             ; original: -25536    port: -25536
q=7.5 : y.q=q Mod 2 : NPrint y ; original: 1         port: 1.5
```

Issue [#1216](https://github.com/fubar-coder/bb2-c/issues/1216) ·
[The order of the operands](/docs/compared-with-original/expressions/#operand-order)

## A Quick in a whole-number calculation {#quick-arithmetic}

A Quick keeps its fraction until the result is stored.

```basic
q.q=1.5 : l.l=10
r.l=q*2 : NPrint r             ; original: 2         port: 3
r.l=l/q : NPrint r             ; original: 10        port: 6
NPrint q*100000                ; original: 100000    port: 150000
```

For the original's result, write `Int(q)`: `r.l=Int(q)*2` is 2.

Issue [#1178](https://github.com/fubar-coder/bb2-c/issues/1178) ·
[A Quick in a Long computation](/docs/compared-with-original/expressions/#quick-long-arithmetic)

## Comparisons {#comparisons}

Both sides are compared with their full values.

```basic
q.q=1.5 : l.l=1
r.l=(q>1) : NPrint r                 ; original: 0          port: -1
If l<q Then NPrint "l<q"             ; original: no line    port: l<q
l2.l=100000001 : l3.l=100000000
rf.f=(l2=l3) : NPrint rf             ; original: -1         port: 0
q=1.25
r=(q*2>2.4) : NPrint r               ; original: 0          port: -1
```

Issues [#1177](https://github.com/fubar-coder/bb2-c/issues/1177),
[#1183](https://github.com/fubar-coder/bb2-c/issues/1183) ·
[A comparison with a Quick, or of large Longs](/docs/compared-with-original/expressions/#quick-compare)

### A comparison as an operand {#comparison-as-operand}

The value left of the comparison keeps its type.

```basic
l1.l=1 : lb.l=100000 : q.q=1.5
rl.l=lb+(l1=l1)                      ; original: -31073     port: 99999
rq.q=q+(l1=l1)                       ; original: 0          port: 0.5
If $10000 AND (l1=l1) Then NPrint "yes"   ; original: no line    port: yes
```

A Float before `AND`, `OR` or `EOR`, as in `fh AND (l1=l1)`, is now the
compile error "Illegal Operator for Type".

Issue [#1182](https://github.com/fubar-coder/bb2-c/issues/1182) ·
[A comparison as the right operand](/docs/compared-with-original/expressions/#float-bit-operator-comparison)

### A Byte or Word compared with a large constant {#byte-word-compare}

`=` and `<>` take the constant as the byte or word it gives.

```basic
a.b=$90 : w.w=$9000
If a=$90 Then NPrint "byte"          ; original: no line    port: byte
If w=$9000 Then NPrint "word"        ; original: no line    port: word
If w=36864.0+0 Then NPrint "point"   ; original: no line    port: point
```

A calculation with a point whose value is whole counts as that whole
number. Written in decimal, as in `w=36864`, such a comparison gives the
warning `decpattern`.

Issues [#978](https://github.com/fubar-coder/bb2-c/issues/978),
[#1298](https://github.com/fubar-coder/bb2-c/issues/1298),
[#1334](https://github.com/fubar-coder/bb2-c/issues/1334) ·
[A byte compared with 128 to 255](/docs/compared-with-original/expressions/#byte-compare),
[A word compared with 32768 to 65535](/docs/compared-with-original/expressions/#word-compare),
[A calculation with a point whose value is whole](/docs/compared-with-original/expressions/#point-calc-whole-cmp)

## `NOT`, `AND`, `OR` and `EOR` on a Quick {#bit-operators}

These operators drop the fraction first (round down).

```basic
h=True : h=NOT h                     ; original: 0.99998    port: 0
q.q=1.5 : p.q=2.5 : NPrint q OR p    ; original: 3.5        port: 3
```

So `If h OR g` is false for `h=0.5`. Where the fraction matters, write
`If h<>0 OR g<>0`.

Issue [#1209](https://github.com/fubar-coder/bb2-c/issues/1209) ·
[`NOT`, `AND`, `OR` and `EOR` on a Quick](/docs/compared-with-original/expressions/#quick-bit-operators)

## Numbers with a point {#numbers-with-a-point}

A number with a point is never a whole number, and keeps its fraction.

```basic
NPrint 3/2.0                         ; original: 1          port: 1.5
vb.b=2
rb.b=(1.5*vb) : NPrint rb            ; original: 2          port: 3
f.f=0.5+6 Mod 4 : NPrint f           ; original: 2          port: 2.5
```

Issues [#1231](https://github.com/fubar-coder/bb2-c/issues/1231),
[#1188](https://github.com/fubar-coder/bb2-c/issues/1188),
[#1227](https://github.com/fubar-coder/bb2-c/issues/1227) ·
[Numbers and constants](/docs/compared-with-original/expressions/#numbers),
[A constant with a fraction under a Byte](/docs/compared-with-original/expressions/#byte-fraction-constant),
[A fractional constant before a whole-number `Mod`](/docs/compared-with-original/expressions/#fraction-before-whole-mod)

## Array indexes {#array-indexes}

Every index is a Long, with and without runtime error checking.

```basic
Dim g.b(1,60000)
y=200
g(1,y*200/2)=1     ; original: element 52768 without runtime error checking
                   ;           and 20000 with it     port: element 20000
```

Issue [#1179](https://github.com/fubar-coder/bb2-c/issues/1179) ·
[An array index after the first one](/docs/compared-with-original/expressions/#later-array-index)

## `Select` and `Case` {#select}

Each `Case` is compared exactly, as in `If`.

```basic
w.w=3
Select w
  Case 3.5 : NPrint "Case 3.5"
  Default : NPrint "Default"
End Select
; original: Case 3.5    port: Default
```

Issue [#1238](https://github.com/fubar-coder/bb2-c/issues/1238) ·
[Operations](/docs/compared-with-original/expressions/#expressions-and-statements)

## Whole numbers beyond the Long range {#beyond-long}

Decimal numbers and calculations keep their value beyond the Long range
(up to 2^47-1) in comparisons and calculations.

```basic
q.q=1 : l.l=1 : w.w=-1
If q<2147483648 Then NPrint "a"      ; original: no line       port: a
If l<2147483648 Then NPrint "b"      ; original: no line       port: b
If l<2147483647+1 Then NPrint "c"    ; original: no line       port: c
If w=4294967295 Then NPrint "d"      ; original: d             port: no line
NPrint 100000*100000                 ; original: 1410065408    port: 1E+10
r.l=(2147483647+1)/2 : NPrint r      ; original: -1073741824   port: 1073741824
```

In `=` and `<>` with a Long, a number from 2147483648 to 4294967295
stays the Long with the same bits: with `l.l=-1`, `l=4294967295` is
true, with the warning `decpattern`. Stored into a Byte, Word or Long,
the value wraps as before: `l.l=2147483647+1` is -2147483648, with the
warning `decwrap`.

Issues [#1318](https://github.com/fubar-coder/bb2-c/issues/1318),
[#1321](https://github.com/fubar-coder/bb2-c/issues/1321),
[#1327](https://github.com/fubar-coder/bb2-c/issues/1327) ·
[A Quick compared with a whole number beyond the Long range](/docs/compared-with-original/expressions/#quick-compare-beyond-long),
[A calculation of whole numbers beyond the Long range](/docs/compared-with-original/expressions/#decimal-calc-beyond-long),
[A whole number beyond the Long range compared with a Byte, Word or Long](/docs/compared-with-original/expressions/#whole-cmp-beyond-long)

## The issues {#issues}

* [#978](https://github.com/fubar-coder/bb2-c/issues/978):
  [A byte compared with 128 to 255](/docs/compared-with-original/expressions/#byte-compare)
* [#1177](https://github.com/fubar-coder/bb2-c/issues/1177):
  [A comparison with a Quick, or of large Longs](/docs/compared-with-original/expressions/#quick-compare)
* [#1178](https://github.com/fubar-coder/bb2-c/issues/1178):
  [A Quick in a Long computation](/docs/compared-with-original/expressions/#quick-long-arithmetic)
* [#1179](https://github.com/fubar-coder/bb2-c/issues/1179):
  [An array index after the first one](/docs/compared-with-original/expressions/#later-array-index)
* [#1182](https://github.com/fubar-coder/bb2-c/issues/1182):
  [A comparison as the right operand](/docs/compared-with-original/expressions/#float-bit-operator-comparison)
* [#1183](https://github.com/fubar-coder/bb2-c/issues/1183):
  [A comparison with a Quick, or of large Longs](/docs/compared-with-original/expressions/#quick-compare)
* [#1188](https://github.com/fubar-coder/bb2-c/issues/1188):
  [A constant with a fraction under a Byte](/docs/compared-with-original/expressions/#byte-fraction-constant)
* [#1209](https://github.com/fubar-coder/bb2-c/issues/1209):
  [`NOT`, `AND`, `OR` and `EOR` on a Quick](/docs/compared-with-original/expressions/#quick-bit-operators)
* [#1216](https://github.com/fubar-coder/bb2-c/issues/1216):
  [The order of the operands](/docs/compared-with-original/expressions/#operand-order)
* [#1227](https://github.com/fubar-coder/bb2-c/issues/1227):
  [A fractional constant before a whole-number `Mod`](/docs/compared-with-original/expressions/#fraction-before-whole-mod)
* [#1231](https://github.com/fubar-coder/bb2-c/issues/1231):
  [Numbers and constants](/docs/compared-with-original/expressions/#numbers)
* [#1238](https://github.com/fubar-coder/bb2-c/issues/1238):
  [Operations](/docs/compared-with-original/expressions/#expressions-and-statements)
* [#1298](https://github.com/fubar-coder/bb2-c/issues/1298):
  [A word compared with 32768 to 65535](/docs/compared-with-original/expressions/#word-compare)
* [#1318](https://github.com/fubar-coder/bb2-c/issues/1318):
  [A Quick compared with a whole number beyond the Long range](/docs/compared-with-original/expressions/#quick-compare-beyond-long)
* [#1321](https://github.com/fubar-coder/bb2-c/issues/1321):
  [A calculation of whole numbers beyond the Long range](/docs/compared-with-original/expressions/#decimal-calc-beyond-long)
* [#1327](https://github.com/fubar-coder/bb2-c/issues/1327):
  [A whole number beyond the Long range compared with a Byte, Word or Long](/docs/compared-with-original/expressions/#whole-cmp-beyond-long)
* [#1334](https://github.com/fubar-coder/bb2-c/issues/1334):
  [A calculation with a point whose value is whole](/docs/compared-with-original/expressions/#point-calc-whole-cmp)
