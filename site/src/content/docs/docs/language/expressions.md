---
title: Expressions and operators
description: The operands of an expression, the operators of Blitz Basic 2 in
  their order, comparisons and truth values, addresses, and the type in which an
  expression is computed.
sidebar:
  order: 3
---

Before this page you should know the types
([Types, variables and constants](/docs/language/types/)).

An expression is a calculation that gives one value: `a*7+3`,
`Left$(n$,2)+"..."`, `x>5 AND y<10`. This page lists what an expression
can contain, the operators in the order the compiler applies them, and
the rule that decides in which type the expression is computed.

## Operands

An expression is built of operands joined by operators:

* numbers (`42`, `1.5`, `$FF`, `%101`) and strings in double quotes
  (`"Hello"`);
* variables, array elements and fields (`a`, `a$`, `a(3)`, `p\x`,
  `*p\x`);
* constants (`#width`) and the built-in values `Pi`, `On` and `Off`;
* functions of the libraries, with their arguments in brackets
  (`Sqr(2)`, `Left$(a$,2)`, `Event`), and your own functions with their
  arguments in curly brackets (`fact{5}`,
  [Procedures](/docs/language/procedures/));
* `SizeOf` of a type or a field
  ([NewTypes, arrays and lists](/docs/language/newtypes-arrays-lists/#newtypes));
* the address of a variable with `&` or of a label with `?`
  ([Addresses](#addresses));
* another expression in round or curly brackets: `(a+1)*2`, `{a+1}*2`.

A string expression joins strings with `+`, and compares them with the
comparison operators. A string and a number cannot be mixed: `"a"*2` is
the compile error "Type Mismatch"; `Str$` and `Val` convert between them.

## The operators

The table lists the operators that join two operands, from the one that
binds most tightly to the one that binds least. Operators in the same row
have the same precedence and are applied from left to right.

| Operators | Meaning |
|---|---|
| `BitTst` `BitSet` `BitClr` `BitChg` | test, set, clear or change the bit of the left operand that the right one numbers |
| `^` | the left operand to the power of the right one |
| `LSL` `ASL` `LSR` `ASR` | shift left (both the same), shift right without and with the sign |
| `&` `\|` `MOD` | bitwise and, bitwise or, remainder of a division |
| `*` `/` | multiplication, division |
| `+` `-` | addition (and joining strings), subtraction |
| `=` `<>` `<` `>` `<=` `>=` | comparisons |
| `AND` `OR` `EOR` | bitwise and, or, exclusive or |

So `7 MOD 3*2` is 2, `1+2 LSL 2` is 9, and `6 AND 3+1` is 4, but
`6 & 3+1` is 3: `&` and `|` bind more tightly than the arithmetic, `AND`
and `OR` less tightly than the comparisons. `1 OR 2 AND 4` is
`(1 OR 2) AND 4`, which is 0. Brackets change the order, as usual.

The comparisons can also be written with their two characters swapped:
`><` is `<>`, `=<` is `<=` and `=>` is `>=`.

Two operators stand in front of one operand:

* **The minus sign** negates the operand right after it, before any
  other operator: `-3^2` squares -3 and is positive. Write `-(3^2)`
  to negate the square.
* **`NOT`** inverts every bit of the value of the whole rest of the
  expression: `NOT a=b` is `NOT (a=b)`, and `NOT 5+1` is `NOT 6`, which
  is -7. Put `NOT` in brackets to apply it to one operand only:
  `(NOT a) AND b`.

Some details of the operators:

* `/` of two whole numbers gives a whole number, rounded towards zero:
  `7/2` is 3, `-7/2` is -3. With a Quick or Float operand, or a number
  written with a point, the result has a fraction: `7.0/2` and `7/2.0`
  are 3.5. A division of whole numbers also keeps its fraction beside a
  Quick and under a Quick or Float destination
  ([Where the destination counts](#where-the-destination-counts)).
* `MOD` gives the remainder of a division whose quotient is rounded
  down, so the remainder has the sign of the divisor: `10 MOD 3` is 1,
  `-7 MOD 3` is 2, `7 MOD -3` is -2 and `-7 MOD -3` is -1. Since `/`
  rounds towards zero, `MOD` does not match it when the signs differ:
  `-7/3` is -2, but the quotient of `-7 MOD 3` is -3, and -3*3+2 is -7.
  With a fraction the remainder is exact: `7.5 MOD 2` is 1.5. In AB3
  mode a `MOD` of two whole numbers uses AmiBlitz3's library, which
  gives `7 MOD -3` as 1 and `-7 MOD -3` as -4
  ([`Mod`](/docs/compared-with-original/expressions/type-system/#mod)).
* A division or `MOD` by the constant 0 is the compile error "Division
  by Zero". By a variable that holds 0, with runtime error checking on,
  it stops the program with the error "Division by Zero". Without it, a
  Long or Quick division gives the largest number with the sign of the
  dividend (`-5/z` is -2147483647), a Long or Float `MOD` gives the
  dividend, and the other divisions and `MOD`s stop the program with the
  system requester "Software Failure"
  ([Division and `Mod` by 0](/docs/compared-with-original/expressions/type-system/#edge-cases)).
* `^` always computes in Float, also with whole numbers, and the result
  is not always exact: `3^2` is 9.000001. A negative base with a whole
  odd exponent gives a negative result, `(-2)^3` is -8, and with a whole
  even exponent a positive one. With a fraction in the exponent a
  negative base has no real power, and `^` gives the power of the
  absolute value: `(-2)^0.5` is 1.414213, as `2^0.5`. The original
  dropped the sign also for an odd exponent, and so does AB3 mode, which
  uses AmiBlitz3's libraries
  ([Fixed bugs in the libraries](/docs/compared-with-original/libraries/commands/mathtranslib/#power-negative-base)).
* `&`, `|`, `AND`, `OR`, `EOR`, `NOT` and the bit operators work on
  whole numbers. A Quick operand, also a number with a point such as
  `1.5`, is rounded down first (1.5 counts as 1, -1.5 as -2); a Float
  operand is the compile error "Illegal Operator for Type". The result is a whole
  number, which may also go to a Float variable: with `b.b=3`,
  `f.f=b AND 1` is 1.
* A shift of a Quick gives a Quick and keeps its fraction: with `q=3`,
  `q LSR 1` is 1.5. A whole number is shifted as a Long. `LSR` fills with zeros, `ASR` with the sign: with `w.w=-1`,
  `w LSR 12` is 1048575, and `-16 ASR 2` is -4. The count is a whole number of bits: a Quick count, also a number with
  a point such as `2.5`, is rounded down, so `b LSL 2.5` shifts by 2.
* `BitTst` gives true or false; `BitSet`, `BitClr` and `BitChg` give the
  left operand with the bit changed: `1 BitSet 3` is 9.

## Truth values

A comparison gives -1 for true and 0 for false, and `If`, `While` and
`Until` take every value that is not 0 as true. Because true is -1, a
value with all bits set, the bitwise operators `AND`, `OR`, `EOR` and
`NOT` also work as the logical ones: `2=2 AND 5=6` is 0, `NOT 0` is -1.

```
NPrint 2=2           ; -1
NPrint 2=2 AND 5=6   ; 0
If a>0 AND a<10 Then NPrint "a digit"
```

Two values that are not truth values do not combine logically: `1 AND 2`
is 0, although both are true for `If`. Compare them with 0 first:
`a<>0 AND b<>0`.

Strings are compared character by character by their codes, so `"B"`
is less than `"a"`, and a string is less than a longer one that starts
with it: `"ab"<"abc"` is true.

## Addresses

`&` in front of a variable gives its address in memory as a Long, and
`?` in front of a label the address of the program's code or data at
that label. They are mostly used with `Peek`, `Poke`, the AmigaOS calls
and the inline assembler:

```
v.l=5
NPrint Peek.l(&v)      ; 5
```

The address of a string variable points to the first character of the
text; its length is a Long at the address less 4. The pointer variables
of [NewTypes, arrays and lists](/docs/language/newtypes-arrays-lists/#pointers)
take such addresses.

## The type of an expression

The compiler computes every operation of an expression in one of the
number types, and it takes that type from the two operands of the
operation, not from where the result goes:

1. Two whole numbers give a whole number one step wider than the wider
   of them: two Bytes a Word, two Words a Long. A Long stays a Long and
   wraps around beyond its range.
2. A Quick with a whole number or another Quick is computed as a Quick
   with a whole part of 48 bits, so a sum or a product beyond the Quick
   range keeps its value on the way. A product or a quotient is cut down to the
   Quick's step of 1/65536.
3. An operation with a Float operand is computed in Float, and `^`
   always is.
4. A division of two whole numbers is a whole number, rounded towards
   zero.
5. A comparison compares the full values of its two sides and gives a
   truth value, -1 or 0.

Then the finished value is converted to where it goes: the variable of
an assignment, a parameter, or a Long for an array index. A whole type
takes a Quick rounded down and a Float cut towards zero, and keeps the
bits it has room for. A Quick type keeps the low 16 bits of a whole
number as its whole part; it rounds a Quick calculation down and cuts a
Float towards zero to 1/65536, and gives its largest or smallest value to one beyond its
range, except that the result of a `+` or `-` wraps around as in a Long:
with `q1.q=30000`, `x.q=q1+q1` is -5536, but `x.q=q1*q1` is 32767.99998.
Where no type is
wanted, as in `Print`, `NPrint` and `Str$`, a whole number stays whole,
and a Quick calculation is passed as a Quick if it fits one, as a Long
if it is whole, and as a Float otherwise.

```blitzbasic
b.b=100 : c.b=100
NPrint b+c           ; 200: two Bytes give a Word
x.b=b+c : NPrint x   ; -56: the 200 converted to a Byte
NPrint 7/2           ; 3: two whole numbers
NPrint 7.0/2         ; 3.5
r.l=7/2*2 : NPrint r ; 6
q=1.5 : l.l=100000
NPrint q+l           ; 100001.5
r=q*2 : NPrint r     ; 3
```

**Numbers in an expression.** A whole number takes the smallest type
that holds it: 100 is a Byte, 20000 a Word, 40000 a Long, whatever
`DEFTYPE` says. A minus in front is the operator and makes it one step
wider, so -8 is a Word. A number with a point or an exponent is never
whole: it is a Quick when its value is exact as a Quick (such as `0.5`,
`2.0` or `1.25`) or when the other operand of its operator is a Quick,
and a Float otherwise. So `NPrint 3/2.0` prints 1.5, and with `l.l=100`,
`l*0.1` is computed in Float. A calculation of numbers alone, which the
compiler does itself, gives the same value as the same calculation with
variables of the numbers' types, with one exception: a calculation of
whole numbers written in decimal is not held to the Long range, so
`NPrint 100000*100000` prints 1E+10, where two Long variables give the
wrapped 1410065408
([A calculation of whole numbers beyond the Long range](/docs/compared-with-original/expressions/#decimal-calc-beyond-long)).

### Where the destination counts

Programs written for Blitz Basic 2 rely on the destination in a few
places, so the compiler keeps the original's results there:

* Under a Quick or Float destination, a division of whole numbers keeps
  its fraction: `x.q=1/16` is 0.0625 and `f.f=7/2` is 3.5. This holds
  for the division that is the whole expression, and for one inside `+`,
  `-`, `*` and `/` around it.
* A division of whole numbers beside a Quick keeps its fraction: with
  `q=0.5` and `w.w=3`, `q+w/2` is 2.
* Under a Float destination, the last operation is computed in Float
  when it has a Quick operand: with `q=20.875`, `f.f=q/100` is 0.20875,
  and not the Quick quotient 0.2087402.
* Under a Quick destination, a shift of a whole number is computed with
  the Quick's fraction bits: `x.q=1 LSR 7` is 1/128. A left shift of a
  Quick there wraps around instead of giving the largest Quick: with `q=10000`, `z.q=q LSL 2` is -25536.

The compiler marks every such place with a warning when you compile from
the Shell; the editor does not show these warnings
([The exceptions and their warnings](/docs/how-blitz2-works/compiling/#the-exceptions-and-their-warnings)).

Blitz Basic 2 itself read an expression from left to right with one
type, which started with the destination, so the type of an operation
depended on the place of its operands and on the variable the result
went to, and some results differ from the port's;
[Expression type system](/docs/compared-with-original/expressions/type-system/)
shows them by example. The page
[From source to executable](/docs/how-blitz2-works/compiling/#the-type-of-an-expression)
explains how the compiler applies the rules, with the comparisons, the
array indexes and the warnings.

Based on the Blitz Basic 2 manual by Acid Software, which lists `NOT` and
the minus sign with the highest precedence; the compiler applies the
minus sign to the next operand only and `NOT` to the rest of the
expression, as described above.
