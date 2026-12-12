# The type of an expression in blitz2

The original compiler (`blitz2.s`) gives an expression one type while it
compiles it from left to right. The rule is not described in the manual,
and it has consequences when a Quick (a number with a fraction in 16.16
format) meets a Long. The first two sections describe what the original
does, measured with blitz2 1.95 and the CD's libraries with runtime error
checking off (AmiBlitz3 v3.14.0 has the same code). The rest describes
`blitz2` and `blitz2-ab3`: they type every operation by its operator and
its operands only, the destination converts the finished value, and a
closed list of named exceptions lets the destination reach into the
expression (spec `compiler/expression-types` and `compiler/warnings` of the
OpenSpec change `type-system-rework`, issue #1235). Where the original
differs, the section says so; the deviations with their tests are in
[deviations.md](deviations.md).

Every rule as a table (each operator with each pair of operand types under
each wanted type, and the constants): [Expression type
tables](expression-type-tables.md), a page generated from the compiler's
type rules.

## The types and the "type so far"

A value has one of the types Byte, Word, Long, Quick, Float, in this order
(the compiler numbers them 1 to 5). While the original compiles an
expression, it keeps one **type so far**. Every variable or function value
that is fetched is converted up to the type so far if that is higher; if
the value's own type is higher, the type so far becomes that type
(promotion). The result of the expression has the type so far at the end.

The type so far starts as the type the expression is wanted in:

| Expression | Starts as |
|---|---|
| right side of an assignment | the type of the destination (`r.l=...`: Long) |
| a parameter of a command or function | the type of the parameter (`Poke.l`, the position and length of `Mid$`, the colour of `Boxf`, every parameter of an OS call `Name_`: Long) |
| an index of an array, the first and every later one | Long, always (a later index in the original: Long with runtime error checking on, Word with it off, #1179) |
| `If`, `While`, `Until`, `Print` | none: the first value sets it |

### The exception: a Quick is cut to Long (the original)

In the original, if the type so far is Long and the value is a Quick, the
Quick is converted to Long at once and its fraction is cut off
(`varcont`, `blitz2.s:10491-10498`). Without it the Quick (4) would win
over the Long (3), and the Long operands would be computed in Quick with a
range of +-32768: `adr.l=base+i*4` with a default-typed `i` would break
for addresses.

The cut is towards minus infinity (`-1.5` becomes `-2`). It applies to a
Quick variable and to the value of a Quick function. Floats and constants
with a fraction are not cut: in a Long context they make the type so far
Float. The operation is then done with the whole number, so `r.l=q*2`
gives 2 for `q=1.5`, and the result depends on the order of the operands:
`NPrint 1+1+1+q` is 4 and `NPrint q+1+1+1` 4.5 in the original.

The type so far is also what the original's operators take their handler
from: Byte+Byte gives a Word (`doplusb`), Word+Word and Word*Word a Long
(`doplusw`, `dotimesw`), a shift of a Byte, Word or Long a Long (`shpoke`),
a comparison a Word (`cpoke`). The flow of the type so far is still
computed at build time in the port, for the errors and the strings
(`programs/blitz2/src/exprtype.c`).

## The destination does not change the computation

In the port every operation is typed from its operator and its operands
only (a variable's or function value's type, a constant by its value). The
destination of an assignment, a parameter type or an index only converts the
finished value of the expression ([Converting the
value](#converting-the-value-to-its-destination)). So `z.l=(7/2)*2` is 6,
`r.w=7/2` is 3 and `NPrint 7/2*2` prints 6; with a default-typed `i=300`
`r.l=i*300` and `NPrint i*300` both give 90000. The same operation has the
same type in every place of an expression, and both orders of the operands
of an operation give the same value, unless a Long or 48.16 intermediate
wraps ([The order of the operands](#the-order-of-the-operands)).

The destination reaches into the expression only through a closed list of
named exceptions; a further one needs a decision of its own. A Quick or
Float parameter takes them like a destination of its type
(`Statement pq{x.q}`: `pq{1/16}` passes 0.0625):

* the shift exception under a Quick destination, with the left-shift wrap
  ([Shifts](#shifts));
* the whole-division exception under a Quick or Float destination
  ([Division of whole numbers](#division-of-whole-numbers));
* the top operation under a Float destination ([The top operation under a
  Float destination](#the-top-operation-under-a-float-destination)).

Every place where one of them gives another type or conversion than the
standard rules gives its warning ([The type warnings](#the-type-warnings)).
`q+w/2` is no destination exception: it keeps its fraction by its operands,
under every destination ([A whole division beside a Quick](#a-whole-division-beside-a-quick)).

## Whole numbers

An operation on two whole operands is computed one step wider than the
wider of them: Byte to Word, Word to Long, Long stays Long. The unary minus
and `NOT` of a whole operand are one step wider than the operand, and `NOT`
of a Quick is a Long. So `+`, `-` and `*` give the exact value up to a Word
operand, and the exact value modulo 2^32 for a Long:

| Expression | Value |
|---|---|
| `NPrint b+c` with `b.b=100`, `c.b=100` | 200 |
| `NPrint w+v` with `w.w=20000`, `v.w=20000` | 40000 |
| `x.b=b+c`, `y.w=w+v` (the same values) | -56, -25536: a narrow destination wraps the exact value |
| `r.l=l*l` with `l.l=100000` | 1410065408 |
| `NPrint -q`, `x.q=-q` with `q=-32768` | 32768, $7FFFFFFF |
| `NPrint (Not w) LSR 1` with `w.w=0` | 2147483647 |
| `x.w=(Not w) LSR 1` | -1 |

The compiler writes narrower code or another order of operations only where
the result is the rule's value for every operand value: `x.b=b1+b2+b3` with
100 each is 44 in Byte code, `NPrint b1+b2+b3` prints 300.

**Constants.** A constant written without a point is a Byte from -128 to
127, a Word from -32768 to 32767, else a Long; `DEFTYPE` does not change it
(`DEFTYPE .f` : `x.l=7/2` is 3), and a `$` or `%` constant is whole. A minus
before a constant is the unary minus, one step wider: `-8` is a Word.

## Quick: every operation in 48.16

An operation with a Quick operand and a whole or Quick operand converts both
to 48.16 (a whole part of 48 bits and 16 bits of fraction, in a register
pair: D0 the low 32 bits, D1 the high ones) and computes the exact result
there; a product or quotient is cut down to 1/65536. A 48.16 value wraps
beyond 48 integer bits. The routines are the port's internal library
`compilerlib` (library 64030, `libs/compilerlib`, `q48add` to `q48mulf`),
which `blitz2` brings itself and links in both modes whatever library set it
loads; a program without such an operation gets nothing of it. Where
a faster code gives the same value for every operand value, it is used: a
`+`/`-` chain converted to a Quick, Word or Byte in 32 bits (it wraps, see
below), a power of two by a shift, the product of two Quicks by
compilerlib's `qmx` and `qmw`, a two-term sum before a comparison or a
power of two in 32 bits with its overflow, a whole-valued operand; a faster
code that would give a less exact value is not.

| Expression | Value |
|---|---|
| `NPrint q+20000` with `q=20000` | 40000 |
| `x.q=q*p*r`, `y.q=r*q*p` with `q=300`, `p=300`, `r=0.25` | 22500, 22500 |
| `r.l=q*p` with `q=-0.5`, `p=1/65536` | -1 (the product cut down to 1/65536) |
| `adr.l=base+q*4`, `adr2.l=q*4+base` with `base.l=2097152`, `q=1.5` | 2097158, 2097158 |

A 48.16 operation takes a register pair, the right operand of an operation
on it the register after them; one that would need a register beyond d7 is
"Expression too Complex" (#1185). It is found when the whole expression has
been read, so an error read later in the same expression (a Type Mismatch)
is reported first.

A tree deeper than 64 levels (`P5DEPTH` in `eval.c`; the pass recurses) is
"Expression too Complex" (section "The depth of a constant tree").

Where a 48.16 value is wanted as a Quick it is rounded down and saturates
(a whole value wraps), except the result of a `+`/`-` chain or a minus
sign of Quick class, which wraps in 16.16 as in the original
([A + or - chain](#a--or---chain-converted-to-a-quick); `-q` with
`q=-32768` is -32768.0, as `0-q`)
([Converting the value](#converting-the-value-to-its-destination)); where
no type is wanted it is a Quick, a Long or a Float
([Without a destination](#without-a-destination)).

## Float: every operation in Float

An operation with a Float operand converts the other operand to Float (a
Quick or 48.16 value with its fraction) and computes in Float. `^` always
computes in Float: it takes both operands as Floats of their own values.
`r.l=q+f` with `q=1.5`, `f.f=0.5` is 2. A quotient below the top before a
Float is the 48.16 quotient: `x.f=q/100+f` with `q=20.875`, `f.f=0` is
0.2087402.

A 48.16 value converted to a Float (a Quick-class subtree below a Float
operation, a Quick-class minus sign under a Float destination, a 48.16
`Select` with a Float `Case` and the reverse, the Float form of a value
without a destination) takes the rule of a Quick variable
(floatquicklib's `qutofl`): the magnitude rounded half up to 24 bits,
except that a fraction none of whose bits lies inside the mantissa is
dropped and the whole part rounded alone; the sign after. In the Quick
range that gives the bits of a Quick variable of the same value; beyond it
the same rule (from a whole part of 2^24 on it is the nearest Float). The
code calls compilerlib's `q48tof` (`$D61B`, OpenSpec change
`q48-to-float`, #1289); a constant expression of Quick class is converted
by the same rule (`exprarith_q48_ffp`), so it gives the bits of its
variable form.

| Expression | Value |
|---|---|
| `x.f=q1/b3+f0` with `q1=1`, `b3.b=3`, `f0.f=0` | `$AAAA003F` (0.3333282, the Quick `$5555`) |
| `x.f=qa*qb+f0` with `qa` = 1/65536, `qb=1` | `$80000031` (1/65536) |
| `x.f=(q256+qe)+f0` and `t.q=q256+qe : y.f=t+f0` with `q256=256`, `qe` = 1/65536 | `$80000049` (256.0) both |
| `x.f=(lx+qh)+f0` with `lx.l=8388608`, `qh=0.5` | `$80000058` (8388608.0) |
| `x.f=1.0/3+f0`; `x.f=(256+1.0/65536)+f0` | `$AAAA003F`; `$80000049` |

### The top operation under a Float destination

Under a Float destination, the arithmetic operation (`+ - * /`, `Mod`, `^`)
that is the whole expression is computed in Float when one of its operands
is a Quick; its operands are converted to Float first, and a constant with
a point there is read directly as the Float of its written value, not first
as a Quick (warning `floattop`). So `x.f=q/100` with `q=20.875` is
0.20875, `y.f=q2*0.002` with `q2=92` is 0.184 and `z.f=q3/q4` with
`q3=17.5`, `q4=113.5` is 0.1541850, as in the original. It does not apply
to a comparison or a unary minus at the top: `x.f=(q=0.1)` with `q=0.1` is
-1, and `y.f=-(q2/100)` with `q2=20.875` is -0.2087402 (the original:
-0.20875).

## Constants with a point

A constant with a point or an exponent is never whole. It is

* a Quick when its written value is exact in 16.16 (judged on its digits,
  not on its FFP value: 13333.2 is not exact) or when a Quick is the other
  operand of the same operator, also with a unary minus before the
  constant;
* else the Float of the written value.

Read as a Quick, it is its written value read from its digits, the
magnitude cut down to 1/65536, a minus before it an operator (#1250; the
original cuts its FFP value: `x.q=30000.3` is `$75304D00` there,
`$75304CCC` in the port). Every other reading but the Float one is taken
from the digits as well: whether it is whole (the Byte sizing of a
constant, `Data.b`), whether it is exact in 16.16 (all its digits:
`0.0000152587890625` is exact, a Quick) and `Data.q`; read as a Float it
is the FFP value (`f.f=30000.3 : x.q=f` gives `$75304D00`). Assigned to a
Quick or passed as a `.q` parameter a constant of 32768 and more is the
largest Quick of its sign (`q=40000.5` and `q=32768.0` `$7FFFFFFF`,
`q=-40000.5` `$80000000`; `q=32767.9999` `$7FFFFFF9`). A `Data.q` value
is valid from -32768 up to below 32768 by its written value
(`Data.q -32768.0` `$80000000`); outside that range it is "Bad Data", as
in the original (`Data.q 32768.0`, `Data.q -32768.00001`).

Beside a Quick-class operand of `+`, `-`, `*`, `/` or `Mod` or in a
comparison with one a constant with a point of 32768 and more is a 48.16
constant of its written value (an extension of the port, #1250; the
original: a Float operand): `r.l=q*100000.5` with `q=2` is 200001,
`x.q=(q2+100000.3)-100000` with `q2=0.5` `$0000CCCC`; under a bit
operator or a shift it stays a Float (`q AND 40000.5` is refused). So is a whole
constant from 2147483648 up to 2^47-1 beside a Quick-class operand of `+`,
`-`, `*`, `/` or `Mod` or in a comparison with one (`r.l=q*5368709117`
with `q=0.25` 1342177279, `r2.l=q*2147483648` 536870912: 2147483648 is
the positive value there), and a literal `Case` of a 48.16 `Select`
(`Case 5368709117.5`, `Case 5368709117`). So is a whole literal written
in decimal from 2147483648 up to 2^47-1 (or from -2147483649 down to
-(2^47-1)) compared with a Byte, Word or Long value (#1327, an original
bug: the originals compare its low 32 bits as a Long): an ordering
comparison compares its written value (`If l<2147483648` and `If
l>-2147483649` are true for every Long, `If w<2147483648` for every
Word), and `=`, `<>` and the `Case` of a `Select` compare it exactly where
it is outside the unsigned range of the other operand's width (beside a
Long beyond 4294967295 or below -2147483648, beside a Word or a Byte every
such literal: `w=4294967295` is false for `w.w=-1`, `l<>4294967296` true,
`Case 4294967296` never taken; the warning that the comparison is always
true or false is #1309's), while beside a Long one from 2147483648 to
4294967295 stays the Long of its bit pattern there (D-057: `l=4294967295`
is true for `l.l=-1`, with the warning `decpattern`). A literal written with `$` or `%` and a `#`
constant stay the Long of their bit pattern (`l<$80000000`, `l<#k` with
`#k=2147483648` false for `l.l=1`). Elsewhere a whole literal written
in decimal beyond the Long range is read as its decimal calculation (#1328,
below); beyond 2^47-1 a whole constant is refused everywhere.

A calculation of whole decimal constants (`+`, `-`, `*`, `/`, `Mod` and
minus signs; every number written in decimal or a decimal `#` constant) is
computed with its exact values when its value or a part of it is beyond
the Long range (#1321, an original bug: the originals fold it as a Long
modulo 2^32): `/` towards zero and `Mod` with the divisor's sign in 64
bits (`r.l=(2147483647+1)/2` is 1073741824, `(2147483647+1) Mod 3` 2), a
result inside the Long range is a whole constant of that value
(`l.l=2147483647+1-1` 2147483647). A result beyond the Long range is a
48.16 constant of its exact value where no whole value is needed: beside a
Quick or a Float (`If q<2147483647+1` true for `q=1`, `g.f=h*(65536*65536)`
2147483648 for `h=0.5`), in an ordering comparison also beside a Byte, Word
or Long (`If l<2147483647+1` true for `l.l=1`), under a Float destination
(`f.f=100000*100000` 1E10, the originals' value), without a destination
(`NPrint 100000*100000` 1E+10, `Str$(2147483647+1)` "2.147483E+9"), as a
condition (`If 65536*65536` true) and in a comparison of a constant
evaluation (`CNIF 2147483647+1>0` true). In `=`, `<>` and the `Case` of a
Long `Select` a result from 2147483648 to 4294967295 is the Long of its bit
pattern (D-057: `l=2147483647+1` true for `l.l=-2147483648`; the warning
`decpattern`), any other
result beyond the Long range is compared exactly and never equal
(`l=65536*65536` false, `Case 65536*65536` never taken; the warning that it
is always false is #1309's). Where a whole value is needed (a Byte, Word or
Long destination or typed parameter, a `#` constant, `CNIF E`, `Dc`, the
count of `Dcb`, an operand of the inline assembler, a `~` constant, an
array index or size, an operand of a shift or a bit operator, an operand
beside a whole value under a whole destination) it keeps its low 32 bits,
the originals' value, with the warning `decwrap` (`l.l=2147483647+1`
-2147483648, `r.l=k+(2147483647+1)` -2147483647 for `k.l=1`,
`(2147483647+1) LSR 1` 1073741824); under a Quick destination it wraps
modulo 65536 with `quickwrap`, as every whole value (`q.q=2147483647+1` 0).
A calculation with a `$` or `%` number, or with a `#` constant whose
definition has one (also a mixed one, `#x=$8000+12`), is a Long and wraps
without a warning, as in the originals (`q<$7FFFFFFF+1` false for `q=1`,
`#tag+11` with `#tag=$80080000` -2146959349): the notation decides only
the type (the round rule of 2026-12-10). A decimal calculation whose value
or a part of it is beyond -(2^47-1) to 2^47-1 is "Numeric Over Flow" in
every consumer (`l.l=65536*65536*65536`, `NPrint 65536*65536*65536/65536`).
A lone whole literal written in decimal from 2147483648 up to 2^47-1 (also
under minus signs) is read as the decimal calculation of its value
(#1328, an original bug: the originals take the Long of its low 32 bits
everywhere, `NPrint 2147483648` -2147483648, and wrap 4294967296 to
5368709119 silently; the port refused a literal from 4294967296 until then,
#1248): a 48.16 constant of its written value where no whole value is
needed (`NPrint 2147483648` 2.147483E+9, `f.f=3000000000` 3E+9,
`g.f=h*2147483648` 1.073741E+9 for `h.f=0.5`, `If g<2147483648` true for
`g.f=1`, `CNIF 2147483648>0` true, `CNIF 4294967295=-1` false, `If
4294967296` true), the whole number modulo 65536 with `quickwrap` under a
Quick destination (`q.q=4294967295` -1, `q.q=10000000000` -7168), and its
low 32 bits with `decwrap` where a whole value is needed and as a `Data.l`
value (`r.l=4294967295` -1, `r.l=4294967296` 0, `#k=2147483648`
-2147483648, `Dc.l 3000000000` -1294967296, `Data.l 4294967301` 5; a value
whose sign brings it into the Long range, `-2147483648`, gives no warning).
`Data.f` takes it exact (`Data.f 3000000000` 3E+9); `Data.b`, `Data.w` and
`Data.q` refuse it as before. A whole literal with a point or an exponent
whose written value is whole and beyond the Long range up to 2^47-1 takes
the low 32 bits of its written value at the same whole uses, with `decwrap`
(`r.l=1e10` 1410065408, `r.l=4294967297.0` 1, `w.w=1e10` -7168, `#c=1e10`,
`Dc.l 1e10`, `MOVE.l #1e10,d0` and `Data.l 1e10` 1410065408, `1e10 LSR 1`
705032704), as the calculation `1e10*1`; one that is not whole
(`r.l=3000000000.5`) or beyond 2^47-1 (`r.l=1e15`; `#c=1e15` "Numeric Over
Flow") keeps the Float's reading and `longwrap`.

A `Data.b`, `Data.w` or `Data.l` value written with a point or an exponent
whose written value is whole is the whole literal of that value (#1366):
`Data.w 3.0` is `Data.w 3`, `Data.l -2.0` is -2, `Data.w 65535.0` the bit
pattern of `Data.w 65535`, `Data.b 255.0` that of `Data.b 255`;
`Data.w 65536.0` and `Data.b 256.0` are "Bad Data" as `Data.w 65536` and
`Data.b 256` are. The originals refuse every such `Data.w` and `Data.l`
value and a `Data.b` value from 128.0 on ("Bad Data"). A value with a
fraction keeps its handling (`Data.b 2.5` is 2 with `datafrac`, `Data.w
2.5` and `Data.l 2.5` "Bad Data"); `Data.q`, `Data.f`, `$` and `%` numbers
and `Data$` are as before.

The reading does not depend on the destination (except the top operation
under a Float destination, above) or on `DEFTYPE`:

| Expression | Value |
|---|---|
| `NPrint 3/2.0`, `NPrint 7/2.0+0.5` | 1.5, 4 (the original: 1, 3; #1231) |
| `If q=0.1` with `q=0.1`; `x.q=(0.1=0.1)`; `y.q=(1.3<1.3)` | true; -1; 0 (#1230) |
| `x.q=q+(-0.1)` with `q=3` | $0002E667 |
| `y.q=q2+30000.3` with `q2=1` | $75314CCC (the original: $75314D00, the FFP value cut) |
| `NPrint q3*(-0.3)` with `q3=157` | -47.0981 |
| `r.l=l*0.5` with `l.l=-3` | -2 (0.5 is exact: a Quick, rounded down) |
| `r2.l=l2*0.1` with `l2.l=100`; `NPrint l3*0.001` with `l3.l=1000000` | 10; 1000 (0.1 and 0.001 are not exact: Floats) |
| `x.q=q+0.1` with `q=1` | $00011999 |
| `r.l=-1.5`, `r1.l=-1.4` | -2 (an exact constant: a Quick), -1 (a Float) |

The original reads a whole-valued constant with a point (`3/2.0`) as a
whole number where no type is wanted, and cuts a constant with a fraction
to a whole number at once under a Byte type so far (`rb.b=(1.5*vb)` with
`vb=2` is 2 there, 3 in the port and under a Word in both; #1188). In the
port the constant keeps its class under every destination and the value is
rounded at the end. A whole-valued constant as an operand of a bit operator
takes its whole part (`rb.b=1.5 AND vb` is `1 AND vb`); one that is a Float
is refused ([Bit operators](#bit-operators)). AmiBlitz3 v3.14.0 makes a
constant with a point a Float as well and refuses `vb AND 2.0`, `1.5 AND vb`
and `Data.b 1.5` (`docs/ab3/variant.md`).

By this reading `WBSNAKE.BB2:45` of the CD computes another value than the
original (`a1/180.0` is a Quick: 0.33332825 instead of 0.33333334); the
user accepted it (decision of 2026-11-29). `CHECKS.BB2:40`
(`j=j+(Joyx(1)*0.07)`) computes 0.07 as a Float, but its Float result is
cut towards zero to the Quick as in the original, so it gives the
original's -4587 (in units of 1/65536). The tests are in
`tests/blitz2/expr-tsr-const-point`.

## Division of whole numbers

`/` of two whole operands gives a whole number, rounded towards zero,
whatever the destination: `r.l=-7/2` is -3, `r2.l=i/2*2` with `i.l=7` is 6,
`x.q=(7/2=3)` is -1, `NPrint 7/2` prints 3. A Quick operand keeps the
fraction: `r.l=q/2*2` with `q=7` is 7, `x.q=7.0/2` is 3.5.

There are two exceptions where a whole `/` keeps its fraction.

### The whole-division exception under a Quick or Float destination

Under a Quick or Float destination, a `/` of two whole operands that is the
whole expression, or is reached from it only through `+`, `-`, `*`, `/` and
the unary minus at any depth, keeps its fraction, for constants and
variables alike (warning `divfrac`): under a Quick it is a 48.16 quotient cut
down, under a Float a quotient computed directly in Float. A whole `/` below
any other operator, and under any other destination, stays whole.

| Expression | Value |
|---|---|
| `x.q=1/16`, `y.q=w/9` with `w.w=200`, `z.f=7/2` | 0.0625, 22.2222 ($001638E3), 3.5 |
| `x.q=15-(w/16)` with `w.w=117`; `y.q=1-(v/15)` with `v.w=70` | 7.6875; $FFFC5556 (-3.6667, as the original) |
| `z.f=(7/2)*2`; `u.q=2*(4/200)` | 7; $00000A3C (the original: $00000A3D, its quotient cut towards zero) |
| with `a.w=7`, `b.w=2`, `c.w=2`, `d.w=1`: `x.q=(a/b)/c`, `y.q=a/(d/b)`, `z.q=-(a/b)` (and the same with `fx.f`, `fy.f`, `fz.f`) | 1.75, 14, -3.5 (as the original) |
| `r.l=(a/b)/c` | 1 |
| `x.q=(7/2=3)`, `y.q=(7/2) AND 3`, `z.l=(7/2)*2` | -1, 3, 6 |

### A whole division beside a Quick

A `/` of two whole operands whose other operand at an arithmetic operator
(`+ - * /`, `Mod`, `^`) or a comparison is of Quick class (a Quick variable,
a subexpression with a Quick result, a constant with a point that is a Quick;
not a Float) keeps its fraction as a 48.16 quotient, under every
destination (warning `divquick`), also when a unary minus stands between the
`/` and that operator. At a bit operator or a shift it stays whole.

| Expression | Value |
|---|---|
| `NPrint q+w/2`, `NPrint w/2+q` with `q=0.5`, `w.w=3` | 2, 2 |
| `x.w=(q2+(w2/2))-2` with `q2=149.75`, `w2.w=135` | 215 (as the original) |
| with `q=0.25`, `n.w=2`, `w.w=3`, `d.w=2`, `f.f=0.5`: `NPrint q+w/d`, `NPrint 0.5+w/2`, `NPrint (q*n)+w/2`, `NPrint f+w/2` | 1.75, 2, 2, 1.5 |
| `x.l=q AND w/2` with `q=5`, `w.w=-3`; `NPrint q2<w2/2` with `q2=1`, `w2.w=3` | 5; -1 (as the original) |
| `NPrint q+-(w/2)` with `q=0.5`, `w.w=3` | -1 |

Where both exceptions reach a whole `/` under a Float destination, its
quotient is the Float quotient: `y.f=q+w/3` with `q=0.5`, `w.w=1` is
0.8333334, as the original.

## Converting the value to its destination

**To a Byte, Word or Long** (an assignment, a parameter, an index): a Quick
or 48.16 value is rounded down (towards minus infinity), a Float is cut
towards zero, as the original's `SPFix` does; the result keeps the low 8, 16
or 32 bits. A Float beyond the Long range is cut towards zero and wraps to
its low 32 bits, where `SPFix` saturates (`f2l`, compilerlib $D613;
warning `longwrap` where the compiler can tell at compile time, only for a
Long destination or parameter). A lone literal with a point whose written
value is whole and beyond the Long range up to 2^47-1 keeps the low bits of
that value instead, with `decwrap` (#1328: `r.l=4294967297.0` 1, the
Float's conversion 0). `Data.b` with a point is cut towards zero as
a Float (warning `datafrac` for a nonzero fraction).

| Expression | Value |
|---|---|
| `r.l=-1.5`, `r1.l=-1.4`, `r2.l=f` with `f.f=-2.5`, `w2.w=q` with `q=-0.5`, `r3.l=v^n` with `v.f=-2.5`, `n.w=3` | -2, -1, -2, -1, -15 |
| `r.l=q/2`, `x.w=q/2` with `q=-3`; `r2.l=k/q2` with `k.l=-10`, `q2=1.5` | -2, -2; -7 |
| `x.w=l` with `l.l=100000`; `r.l=f` with `f.f=1e10` | -31072; 1410065408 |
| `Data.b -1.5,1.0` read into Byte variables | -1, 1 |

**To a Quick**: a whole value (a Byte, Word or Long, a whole expression, a
constant expression, the result of a bit operator) wraps as in the
original: the whole number modulo 65536 is the signed integer part, the
fraction 0. `fl.q=$8000` and `fl=32768` are -32768, `fl=$FFFF` is -1,
`fl=$10000` is 0, `z.q=l` with `l.l=100000` is -31072 ($86A00000),
`x.q=b+100000` with `b.b=3` is $86A30000, `mx.q=w AND $fffc` with `w.w=-3`
is -4 and `sx2.q=sx AND $fff0` with `sx.q=-5.5` is -16. A 48.16 value is
rounded down to 1/65536, a Float cut towards zero to 1/65536 (as the
original and as a Float to a whole number: -1.5 is `$FFFE8000`, -0.00001
is 0, `x.q=f/10` with `f.f=-144` is $FFF1999A, `x.q=v^3` with `v.f=-3` is
-27 where SPPow gives -27.0000057), and both give $7FFFFFFF above the
Quick range and $80000000 below it: `y.q=q*40000` with `q=1.5`, `y=l*q2`
with `q2=1` and `y=f` with `f.f=100000` are $7FFFFFFF. The original keeps
the low bits of a 48.16 or Float value beyond the range. A whole constant that loses bits in the wrap gives
the warning `quickwrap`: a `$` or `%` pattern of more than 16 bits
(`fl=$10000`) and any other one beyond -32768..32767 (`fl=40000`,
`fl=32768`, `y.q=1 LSL 16`); a pattern that fits 16 bits (`fl=$8000`,
`fl=$FFFF`) and a value known only at run time (`fl=l`, `mx=w AND $fffc`,
`y.q=w LSL 4`) do not warn. A constant with at least one `$` or `%` number
or pattern `#` constant in it is a pattern, also a mixed one (`fl=$7FFF+1`
does not warn, `fl=$FFFF+1` does; the user's decision of 2026-12-10, the
one classification of the notation, #1321), and so is a `#` constant whose
definition has one: after `#HIRES=$8000`, `fl=#HIRES` does not warn, after
`#BIG=$10000`, `fl=#BIG` does, and `#M=$7FFF+1` is a pattern too (`fl=#M`
does not warn); a `#` constant of decimal numbers only is decimal
(`#D=40000`: `fl=#D` warns). A `#` constant of a resident (the resident does not keep how its value
was written), of the AB3 extension and of the debugger counts as a pattern:
`fl=#HIRES` with `HIRES` () of `amigalibs.res` does not warn, a
resident constant of `$10000` or more does.

### A + or - chain converted to a Quick

The result of a `+`/`-` chain of Quick class, and of a minus sign of Quick
class, converted to a Quick (a destination or a Quick parameter) wraps
modulo 2^32 in 16.16, as the original's 16.16 code does, whatever its
terms: a product or a quotient as a term is computed exactly (48.16, cut
down) and only the chain's result wraps; the intermediates before `*`,
`/`, `Mod`, a comparison or a Float stay exact; a product or quotient that
is itself the result saturates (the user's decisions of 2026-11-30, H(a),
(i) and (a)). The compiler computes such a chain in 32 bits, one `add.l`
or `sub.l` per term as the original (`p5lowmark`, the path `P5Y_LOW`;
under a Word or Byte destination too, where the wanted bits lie inside the
low 32 bits); a constant chain folds to the wrapped value.

| Expression | Value |
|---|---|
| `q3.q=q1+q2` with `q1=30000`, `q2=30000`; `x.q=(q1+q2)/2`; `NPrint q1+q2` | -5536 ($E8600000, the original's value); 30000 (the original: -2768); 60000 |
| `q3.q=q1*q2+q4` with `q1=200`, `q2=200`, `q4=0.5`; `p.q=q1*q2` | -25535.5 ($9C408000); $7FFFFFFF (the original: $9C400000) |
| `q3.q=-q1`, `q3=0-q1` with `q1=-32768`; `r.q=40000+1.5` | -32768 ($80000000); $9C418000 |
| `rw.w=q1+q2+q3` with `q3=30000.5` | 24464 (90000 wrapped, as before) |

Measured with `f.f=-1.5` or `q.q=-1.5` (V in the table), `l.l=3`, `sl{}`
and `sw{}` printing a Long and a Word parameter; the original (blitz2 2.10
and 1.95, with the CD's libraries, with runtime error checking off and on)
gives the first two columns, the port the third:

| Expression | Float -1.5 | Quick -1.5, original | Quick -1.5, port |
|---|---|---|---|
| `r.l=V` | -1 | -2 | -2 |
| `r.l=-V` | 1 | 2 | 1 |
| `x.w=V` / `b.b=V` | -1 | -2 | -2 |
| `x.w=-V` | 1 | 1 | 1 |
| `r.l=V*2` | -3 | -4 | -3 |
| `r.l=V/2` | 0 | -1 | -1 |
| `r.l=l*V` | -4 | -6 | -5 |
| `r.l=l/V` | -2 | -1 | -2 |
| `r.l=l+V` | 1 | 1 | 1 |
| `r.l=Int(V)` | -1 | -1 | -1 |
| `Hex$(V)` | FFFFFFFF | FFFFFFFE | FFFFFFFE |
| `sl{V}` / `sw{V}` | -1 | -2 | -2 |
| `r.l=a(V+3)` (`a(i)=10*i`) | 10 | 10 | 10 |

Sources: `eval.c:443-477` (`floattobyte`, `floattoword`, `floattolong`,
`floattoquick`; `blitz2.s:8652-8680`) and `eval.c:404-421` (`quicktob2`,
`quicktoword`, `quicktolong`; `blitz2.s:8624-8634`); `Int` in
`libs/acidlibs/vallib.c:517-541` truncates towards zero where the
conversion of a Quick to a whole number rounds down. In the original the two
types differ a second time through the cut of a Quick operand in a Long
context (above), which a Float does not have: `r.l=V*2` with 1.5 gives 3 for
a Float and 2 for a Quick.

## Bit operators

`BitTst`, `BitSet`, `BitClr` and `BitChg` bind more tightly than every other
binary operator, `^` and the shifts included: `1+1 BitSet 2` is `1+(1 BitSet 2)`
= 6, `1 LSL 1 BitSet 0` is `1 LSL (1 BitSet 0)` = 2; they apply from left to
right among themselves, and the bit number is taken modulo 32
(`tests/blitz2/expr-bitops.test.bas`).

The result type does not depend on the operands: `BitTst` gives a Word,
-1 for a set bit and 0 for a clear one, `BitSet`, `BitClr` and `BitChg` a
Long (`blitz2.s:9583`, `:9590`), also of a Quick operand or a Quick bit
number. Under a Long, Quick or Float destination, in a comparison, a sum
or as a parameter the Word -1 stays -1: with `a.w=4`, `qk.q=2`, `q.q=4`
`rl.l=a BitTst 2` is -1, `rq.q=a BitTst qk` -1.0, `(a BitTst 2)=-1` true,
`rw.w=q BitSet 1` 6 and `(a BitSet 20)=1048580` true. The fold of
constants gives the same Long: `0 BitSet 15` is 32768, `0 BitSet 31` and
`0 BitChg 31` are $80000000 (#1299, #1303, #1304;
`tests/blitz2/expr-bitops-result-type.test.bas`,
`expr-bitops-tst-quick-left.test.bas`, `expr-bitops-float-dest.test.bas`,
`expr-bitops-fold-high-bits.test.bas`).

`AND`, `OR`, `EOR`, `NOT`, `&`, `|` and the bit test operators round a
Quick or 48.16 operand down to a whole number once, where the operator
takes it, and give a whole result. A Float operand is refused ("Illegal
Operator for Type"), and so is a constant with a point that is a Float
(`rb.b=w AND 30000.3`, `rb.b=Not 0.1`); a constant with a point that is a
Quick takes its whole part. Under a Float destination whole operands
compile and the whole result converts to Float at the end: `rf.f=b AND 1`
with `b.b=3` is 1.0, `rf.f=Not w` with `w.w=5` is -6.0, `rf.f=3 AND 3` is
3.0; `rf.f=l AND f` with `f.f=1.5` is refused. A constant with a point
that is a Quick, or a constant expression with a fraction, is the Quick
variable of its value, also under a Float destination and as the bit
number of `BitTst`, `BitSet`, `BitClr` and `BitChg` (the user's decision
of 2026-12-08): with `vw.w=3`, `vq.q=2.75`, `a.w=5` `rf.f=vw AND 1.5` is
1.0, `rf.f=Not 1.5` -2.0, `rf.f=vw AND (vq+0.5)` 3.0 (the Quick 3.25 cut
to 3), `rf.f=1.5 AND 3` 1.0 (the original refuses these four), `rl.l=a
BitSet 1.5` and `rl.l=5 BitSet 1.5` 7; where a constant's fraction is cut
the compiler warns `constfrac` (not for `vw AND (vq+0.5)`, whose operand
is not a constant). A whole part beyond the Long range is taken as its low
32 bits, as the variable form takes it (#1350, the user's decision of
2026-12-10): with `l.l=-1` `r.l=l AND (1073741824.5*4.5)` is 536870914
(4831838210 modulo 2^32), `r.l=l AND (30000.5*30000.5*30000.5)`
-1109367452 as `l AND (q*q*q)` with `q.q=30000.5`, `r.l=Not
($80000000-1.5)` -2147483647, each with `constfrac`; all three lose
their bits beyond 32 too and give `decwrap` beside it (the user's
decision of 2026-12-10, "#1350 warnings"; the third, with a `$` number,
the decision of 2026-12-11, "decwrap beside constfrac also with a
`$`/`%` number"; a `$` or `%` calculation without a fraction gives no
`decwrap`); a constant of Quick class whose 48.16
value wraps to -2^47 (`0.5 LSL 48`) is 0, as `h LSL s` with `h.q=0.5`,
`s.l=48`, without a warning (it has no fraction). The originals refuse
them (blitz2 1.95: "Numeric Over Flow" for `1073741824.5`). The operands of a comparison are no operands of the
operator, its result is a whole boolean: `rf.f=vw AND (vq>0.5)` is 3.0
and `rf.f=NOT (vq>0.5)` 0.0, as in the original (#1243). `NPrint q AND 3`
with `q=7.5` prints 3, `h=Not h` with a default-typed `h=-1` gives 0.

In the original, a Quick operand of these operators is the Long operation
on the 16.16 value: the fraction bits take part (`notit` emits `not.l`, the
Quick column of the operator table has the Long handlers,
`blitz2.s:9688-9698`, `:9496-9521`, `:14725-14745`). `NOT` inverts them, so
the `NOT` of a whole number has the fraction $FFFF and is almost 1 too high,
and the usual toggle of a default-typed flag does not work (#1209). With
`x=3`, `q.q=1.5`, `p.q=2.5`, `w.w=3`, `l.l=5`:

| Expression | Original | Port |
|---|---|---|
| `h=-1 : h=NOT h`, also `h=True`, `h=(l=5)` | 0.9999847 ($0000FFFF, true) | 0 |
| `h=On : h=NOT h` | 0 | 0 |
| `h=0 : h=NOT h` | -0.0000153 ($FFFFFFFF) | -1 |
| `q2.q=NOT x`, `NOT 3` | -3.0000153 ($FFFCFFFF) | -4 |
| `q2.q=NOT q`, `NOT 1.5` | -1.5000153 ($FFFE7FFF) | -2 |
| `q2.q=NOT -1.5` | 1.4999847 ($00017FFF) | 1 |
| `q2.q=q AND p` | 0.5 | 0 |
| `q2.q=q OR p` | 3.5 | 3 |
| `q2.q=q EOR w` | 2.5 | 2 |
| `If h OR g` with `h=0.5`, `g=0` | true | false |
| `If h OR g` with `h=-0.5`, `g=0` | true | true |
| `q2.q=x AND 6` with `x=13`, `q2.q=y OR 8` with `y=7` | 4, 15 | 4, 15 |

For `AND`, `OR` and `EOR` this is a rule change rather than the repair of a
visibly wrong result: whole operands give the original's value, and only a
fraction differs. A truth test on a fraction between 0 and 1 with one of
these operators is false (`If h OR g` for `h=0.5`), one on a fraction
between -1 and 0 true (it rounds down to -1). A comparison's boolean in
arithmetic is a whole number, -1 or 0: `x.w=(flag=-1)*5` with `flag=-1` is
-5, `r.l=x-(a>b)` with `x=10`, `a=2`, `b=1` is 11, `If (q AND 1)=1` is true
for `q=3` and for `q=1.5`, `If q Mod 2=1` for `q=7`; `If q AND l` and
`If l AND q` with `l.l=65536`, `q=-1` are both true.

## Shifts

A shift keeps the type of its left operand. A Quick left operand keeps its
fraction bits: `LSL`, `ASL` and `ASR` work in 48.16, `LSR` on the 16.16
bits. A whole left operand (a Byte, Word or Long, a whole constant of any
notation) is converted to a Long and shifted in 32 bits, all four shifts,
as in the original (#1244). The count is whole (a Quick count
is rounded down) and does not make the left operand fractional. A Float
left operand is refused.

| Expression | Value |
|---|---|
| `r.l=q LSL 2` with `q=1.5`; `NPrint q LSR 1` with `q=3` | 6; 1.5 |
| `r.l=q ASL 4` with `q=1.5` | 24 |
| `NPrint q LSL 1` with `q=20000` | 40000 |
| `x.w=w LSR 3` with `w.w=-3`; `NPrint b LSR 1` with `b.b=-8`; `NPrint -8 LSR 1` | -1; 2147483644; 2147483644 |
| `rl.l=$FFFFFFFF LSR 4`, `rl.l=-1 LSR 4`, `rl.l=On LSR 4` | 268435455 |
| `NPrint b ASR 1` with `b.b=-8`; `x.w=w ASR 1` with `w.w=-3` | -4; -2 (the same in any width) |
| `NPrint w2 LSL 4` with `w2.w=$1000`; `r.l=1 LSL 17` | 65536; 131072 |
| `NPrint qa+3 LSR 3`, `NPrint qa+ba LSR bb` with `qa=1.25`, `ba.b=3`, `bb.b=3`; `x.l=qa+3 LSR 3` | 1.25, 1.25; 1 |
| `NPrint x LSR h` with `x.w=3`, `h=2.5` | 0 (the original: .75) |
| `NPrint x LSL q2`, `x LSL qh`, `x LSL qn` with `x.w=3`, `q2=2.0`, `qh=2.5`, `qn=2.99` | 12, 12, 12 |
| `rf.f=b LSR 1` with `b.b=3`, `rf.f=q ASL 1` with `q=1.25`, `rf.f=3 LSL 2` | 1.0, 2.5, 12.0 (the shift converted to Float at the end; the original refuses them) |
| `rf.f=f LSR 1` with `f.f=1.5` | refused |
| `r.l=(l+q) LSL 1` with `l.l=100000`, `q=1.5`; `r.l=(q+40000) AND b` with `b.b=3` | 200003; 1 |

**The count.** A constant with a point as the count, or a constant
expression with a fraction, is the Quick variable of its value, its whole
part rounded down (the user's decision of 2026-12-08, "Wie
Quick-Variable"), also under a Float destination; where the fraction is
not 0 the compiler warns `constfrac`. With `b.b=3`, `x.w=3`, `q=1.5`,
`l.l=100000`: `NPrint b LSL 2.0` 12, `NPrint b LSL 1.5` 6, `x.w=x LSL
2.0` 12, `rq.q=3 LSL 2.5` 12, `NPrint q LSL 2.5` 6, `r.l=l ASR (3/1.5)`
25000, `r.l=l ASR (3/2.0)` 50000, `r.l=l LSL -(40000=1.5)` 100000,
`rf.f=b LSR 1.5` 1.0. A constant count whose whole part is beyond the
Long range is its low 32 bits, which the 68000 takes modulo 64: with
`l.l=1` `r.l=l LSL (1073741824.5*4.5)` is 4 (the count 536870914) and
`r.l=l LSL (32767.5*32767.5*4.5)` 2, as `l LSL (a*b*c)` with `a.q=32767.5`,
`b.q=32767.5`, `c.q=4.5` (#1350), each with `constfrac` and `decwrap`. It is then a whole count of that
value: with runtime error and overflow checking on a count beyond the
Word range stops with "OverFlow Error" at its conversion, as `l LSL
40000`, `l LSL k` with `k.l=536870914` and the variable form do; the bit
number of `BitSet` likewise. A count that is a Float by its reading is refused
(`NPrint b LSL 0.1`), and so is a Float variable. A count that is not
constant with a constant with a point in it is a Quick expression,
rounded down at run time: `rf.f=q LSR (1.5*q)` is .375 (the count 2.25
taken as 2). A constant with a point as the shifted operand is a Quick of
its value, refused where it is a Float:
`rb.b=1.5 LSL 2` and `r.l=1.5 LSL 2` are 6, `NPrint 1.5 LSR 1` .75,
`NPrint 2.0 LSL 1` 4, `NPrint 1.5 LSL qh` with `qh=2.5` 6. Such a
left shift whose value is beyond -(2^47-1) to 2^47-1 (`0.5 LSL 48`, 2^47;
`1.5 LSL 47`, 3*2^46) used as a value has the value of its variable form
(`h LSL 48` with `h.q=0.5`), its 48.16 value wrapped (to -2^47 and -2^46),
and gives the warning `shiftwrap` (#1364, a bug of the port: `0.5 LSL 48`
was "Illegal Operator for Type"; the user's decision of 2026-12-10, "#1364:
a warning and the variable form's value, not an error"), also under a
minus sign as `-(h LSL 48)`: `-(0.5 LSL 48)` is -2^47 again (the
negation wraps), `-(1.5 LSL 47)` 2^46 (the decision of 2026-12-11; it was
"Numeric Over Flow"); as a bit operand or a count `0.5 LSL 48` is 0
(#1350). The variable form gives `shiftwrap`
only at the top under a Quick destination. The originals refuse a
constant with a point as the shifted operand there (also `r.l=0.5 LSL 2`)
with "Illegal Operator for Type" but compile `q.q=0.5 LSL 48` and
`q.q=1.5 LSL 47` (0), both negated too.

| Expression | Value |
|---|---|
| `r.l=0.5 LSL 48`, `r.l=1.5 LSL 47` | 0, 0 |
| `q.q=0.5 LSL 48`, `q.q=1.5 LSL 47` | 0, 0 |
| `f.f=0.5 LSL 48`, `f.f=1.5 LSL 47` | -2^47, -2^46 |
| `NPrint 0.5 LSL 48`, `NPrint 1.5 LSL 47` | -1.407374E+14, -7.036874E+13 |
| `r.l=l+(0.5 LSL 48)`, `r.l=l+(1.5 LSL 47)` with `l.l=1` | 1, 1 |
| `f.f=-(0.5 LSL 48)`, `f.f=-(1.5 LSL 47)` | -2^47, 2^46 |
| `NPrint -(0.5 LSL 48)`, `NPrint -(1.5 LSL 47)` | -1.407374E+14, 7.036874E+13 |

### The shift exception under a Quick destination

Under a Quick destination, a shift of a whole left operand that is the whole
expression, or is reached from it through binary `+` and `-` only (not
through a unary minus), shifts the value with its 16 fraction bits (warning
`shiftfrac`): a right shift (`LSR`, `ASR`) on the 16.16 bits inside the Quick
range and in 48.16 beyond it; a left shift (`LSL`, `ASL`) as a Long.

| Expression | Value |
|---|---|
| `x.q=1 LSR 7`, `y.q=b LSR 3` with `b.b=3`, `z.q=1 LSR 4` | 1/128 ($00000200), 0.375, 0.0625 |
| `x.q=100000 LSR 2`, `y.q=vb LSR 3` with `vb.b=-3` | 25000, $1FFFA000 |
| `x.q=qa+3 LSR 3` with `qa=1.25`; `y.q=(v LSR 3)+14` with `v.b=63` | 1.625; 21.875 (as the original) |
| `x.q=qa*(3 LSR 3)` with `qa=1.25`; `y.q=-(1 LSR 7)` | 0, 0 (below another operator the shift stays whole) |

### The left-shift wrap

Under a Quick destination, a left shift (`LSL`, `ASL`) that is the whole
expression, of a whole or of a Quick left operand, is converted to the Quick
wrapped (the low 32 bits of its 16.16 form), not saturated. For a whole left
operand this is the conversion of any whole value to a Quick (it wraps), so
only a Quick left operand is an exception here (warning `shiftwrap`: `z.q=q
LSL 2`); a whole constant that loses bits warns `quickwrap` (`y.q=1 LSL 16`),
a whole variable none (`y.q=w LSL 4`). A left shift reached through `+` or
`-` is a Long, and the sum converts as any other `+`/`-` chain: wrapped
([A + or - chain](#a--or---chain-converted-to-a-quick)). A constant
Quick left operand is folded at compile time to the value of the variable
form, with `shiftwrap` as it (#1352, the user's decision of 2026-12-10:
`xq.q=20000.5 LSL 2` is 14466 as `qa LSL 2` with `qa=20000.5`); it was
read as a Float and converted at run time, which with runtime error and
overflow checking on stopped with "OverFlow Error". One whose 48.16 value
wraps to -2^47 (`q.q=0.5 LSL 48`) is 0 (#1364).

| Expression | Value |
|---|---|
| `x.q=1 LSL 4`, `y.q=1 LSL 16` | 16, 0 (the Long 65536 wrapped) |
| `z.q=q LSL 2` with `q=10000`; `u.q=(v LSL 4)+p` with `v.w=4096`, `p=0.5` | $9C400000, $00008000 (both wrapped) |
| `xq.q=20000.5 LSL 2`, `xq.q=1.5 LSL 15`, `xq.q=(1.5-$FF) ASL 8`, `xq.q=1.5 LSL 47`, `xq.q=0.5 LSL 48` | 14466, -16384, 640, 0, 0 (folded, as the variable form) |

## Without a destination

Where no type is wanted (`Print`, `NPrint`, `Str$` and untyped parameters),
a whole result is passed as a whole number, and a 48.16 result is passed at
run time as a Quick when it fits the Quick range, else as a Long when it is
whole and fits a Long, else as a Float. `NPrint q+w` with `q=1.5`, `w.w=3`
prints 4.5, `NPrint q*l` with `l.l=100000` 150000 and `NPrint q+l`
100001.5.

`Int` and `Frac` of a 48.16 argument are computed inline without a library
call: `c.l=Int(q+l)` is 100001, `c2.l=Int(-q-l)` -100001 and `r.q=Frac(-q-l)`
-0.5, with `q=1.5`, `l.l=100000`; a whole part beyond the Long range wraps,
and raises "OverFlow Error" only with runtime error checking and the option
"overflow checking" on, as the other overflow checks of conversions.

## Comparisons

A comparison, `If`, `While`, `Until` and `Select`/`Case` compare the exact
values of both operands (whole, 48.16 or Float, the wider of the two)
without converting them first; the result of a comparison is a Word, -1 or
0, converted at the destination. In the original a comparison starts the
type so far again and hands it to both operands, so a Quick fetched under a
Long is cut to its whole part (`r.l=(q>1)` is 0 and `r.l=(q=1)` -1 for
`q=1.5`, `q>l` differs from `l<q`), a Long under a Quick keeps its low word
(`If q>b` is true for `b.l=65537`) and two Longs beyond 2^24 under a Float
destination can compare as equal (#1177, #1183).

| Expression | Value |
|---|---|
| `r.l=(q>1)` with `q=1.5` | -1 |
| `If q>b` with `b.l=65537` | false |
| `rq.q=(lw>1)` with `lw.l=65537` | -1 |
| `rf.f=(l2=l3)` with 100000001 and 100000000 | 0 (compared as Longs) |
| `r.l=(q*2>2.4)` with `q=1.25` | -1 |
| `rf.f=(100000001>l3)` with `l3.l=100000000` | -1 |
| `If base<i*4+base` with `base.l=$40000`, a default-typed `i=20000` | true |
| `If q+q>40000` with `q=20000.5` | true |
| `r.l=(l/3>3.2)`, `r2.l=(l/3.0>3.2)` with `l.l=10` | 0, -1 |

`If q=0.1` with `q=0.1` is true (the constant beside a Quick is the Quick of
its text, [Constants with a point](#constants-with-a-point)); `l/3>3.2` is
false because the whole quotient 3 stays whole, and `l/3.0>3.2` is true
(10/3.0 is the Quick 3.333). `Select` follows the same rule: a 48.16 value of
the `Select` is kept as 48.16 (8 bytes on the stack) and each `Case` is
compared with it exactly (a Float `Case` in Float); with a Quick, whole or
Float `Select` each `Case` is evaluated as itself and compared with the
`Select`'s value in the wider of the two types, so `Select w` with `w=3` does
not match `Case 3.5` (#1238); a constant `Case` that the `Select`'s type holds
exactly is compiled as the `Select`'s type, the code as before, and so is a
whole constant from 128 to 255 under a Byte `Select` and from 32768 to 65535
under a Word `Select` (a literal, a `#constant`, a fold, a whole value with a
point): the byte or word it stands for, so `Case $90` matches `a.b=$90` and
`Case $9000` matches `w.w=$9000`, as in the original (#1302; `Case $FF90`,
`Case 144.5` and `Case 65536` stay exact). The original
converts each `Case` to the `Select`'s type first (`Select w` matches
`Case 3.5`).

A whole constant, with its minus signs, that is the right operand of a
comparison with a Quick or a Float is compiled as a constant of that type
(`cmpconst`): `If f>5` loads the FFP value 5.0 and `If q>-5` the Quick
-5.0, so nothing is converted or negated at run time (as the right operand
starts at its own type, #1177, the constant was a Word converted by
`SPFlt` each time the comparison ran). The value is the same: the minus
signs negate in the constant's own type, the conversion is `SPFlt`'s at
compile time. The original gets the same code for a constant without a
minus sign and negates the positive constant at run time with one.

A comparison that is the right operand of another operator (`lw AND
(l1=l1)`, also bound by precedence as in `lw AND l1=l1`, in brackets, nested,
after `NOT` or a minus) gives its boolean, a Word, to that operator. The
original then converts the operator's left operand down to Word before the
operation (`convtypef`, `blitz2.s:8998`): a Long loses its high word, a
Float or a Quick its fraction. In the port (#1182) the boolean (-1 or 0), or
a value computed from it, is converted up to the left operand's type and the
operation is done in that type; a Byte or Word left operand, a comparison on
the left and one passed through a function are as in the original. With
`lw.l=65537`, `lb.l=100000`, `fh.f=0.5`, `q.q=1.5`, `qh.q=0.5`, `l1.l=1`:

| Expression | Original | Port |
|---|---|---|
| `rl.l=lw AND (l1=l1)` | 1 | 65537 |
| `rl.l=lb+(l1=l1)` | -31073 | 99999 |
| `If $10000 AND (l1=l1)` | false | true |
| `rf.f=fh+(l1=l1)` | -1 | -0.5 |
| `rq.q=q+(l1=l1)` | 0 | 0.5 |
| `If qh OR (l1<>l1)` | false | false (the whole part of `qh`) |
| `rl.l=q*(l1=l1)` | -1 | -2 (rounded down) |
| `rf.f=fh AND (l1=l1)` | 0 | "Illegal Operator for Type" |
| `rf.f=lw AND (l1=l1)` | 1 | 65537 (whole operands under a Float destination, #1242) |

A Float has no `AND`, `OR`, `EOR` or shift, so a Float left operand of one of
them with a comparison on the right is refused, as any Float there.

## Constant expressions

Folding gives, for every operator, operand order and destination, the value
of the same expression with each constant replaced by a variable of the
constant's type (a whole constant its smallest type, a constant with a point
as above): the fold uses the same rule table as the typing pass
(`exprtyping.c`, `exprarith.c`). The exception: a calculation of decimal
whole constants beyond the Long range keeps its exact value where its
variable form wraps (#1321, [Constants with a point](#constants-with-a-point),
the paragraph of the whole constants beyond the Long range). So `x.l=1-1.25/3` and `y.l=1-q/3` with
`q=1.25` are both 0, `x.l=(7/-3) Mod 3` is 1 and `y.l=100 Mod (7/3)` is 0 as
with variables, and `NPrint (-8 ASR 40)+qh` and `NPrint (bn ASR b40)+qh`
with `qh=0.5`, `bn.b=-8`, `b40.b=40` both print -.5 (a constant shift is the
68000's, #1233). A constant divisor 0 is the compile error "Division by
Zero" ([Division by Zero](#division-by-zero-of-two-constants)).

A constant may be defined again (`#k=1` and later `#k=2`, also
`#k=#k+1`): the new value holds from its line on. Every use takes the
value at its line: a BASIC expression, `If`, `CNIF`, a constant
definition, a `~` constant, the counts of `Dcb` and `Ds`, and also the
operands of the inline assembler and the `Dc` elements (#1362: the
originals evaluate those at the end of the pass and give them the
constant's last value, `#k=1 : MOVE.l #k+100000,d0 : #k=2` loads 100002
there and 100001 in the port). An assembler operand or `Dc` element may
use a constant defined only in a later line, as it may a label: it gets
the value at the end of the pass, the last one; in BASIC such a constant
is "Constant Not Found".

The compiler folds without running code. The pass computes the value of a
constant subtree from the classes (`exprtyping.c`, `exprarith.c`), writes it
as the value of its consumer's type, and a constant evaluation (a `~`
constant, `CNIF`, an operand of the inline assembler) takes that value; a
value the pass does not know is "Illegal Constant Expression", and so is a
value that is not whole, as in the originals (#1297: `#c=1.9`, `#c=Pi`,
`#c=1.5 LSR 1`, `MOVEQ #1.5,d0`, `Dcb.b 1.5,0`). A whole value is taken
also where a point leads to it (`#c=2.0` 2, `#c=1.5 LSL 1` 3, `#c=4 LSL
1.5` 8, `#c=2.5 AND 1` 0), which the originals refuse ("Illegal Constant
Expression" or "Illegal Operator for Type"). A literal with a point
whose written value is whole is taken by that value, not by its 24-bit
Float (#1325: `#c=16777217.0` is 16777217, `#c=2147483646.0` 2147483646;
the port took 16777218 and "Numeric Over Flow", the Floats' values).
A Float value beyond the
Long range is "Numeric Over Flow" (#1300: `#c=5000000000000000000.0`,
`MOVE.l #5000000000000000000.0,d0`), the error blitz2 1.95 and 2.10 give
for a literal with a point whose whole part is 8388608 or more; they give
"Illegal Constant Expression" for `4294967296.0`, `1E10` and `3E9`, as for
every Float there. A lone literal with a point whose written value is
whole and beyond the Long range up to 2^47-1 keeps the low 32 bits of that
value with `decwrap` (#1328: `#c=2147483648.0` -2147483648,
`#c=4294967296.0` 0, `#c=1E10` 1410065408); beyond 2^47-1 it is "Numeric
Over Flow" (`#c=1e15`). A decimal
calculation beyond the Long range keeps its low 32 bits, as in the
originals, with the warning `decwrap` (`#c=2147483647+1` is -2147483648),
but is computed exactly (`#c=65536*65536/2` -2147483648, the low bits of
2147483648; the originals 0), and a comparison in it compares the exact
value (`CNIF 2147483647+1>0` true; #1321). No second
value is computed: the pass's is the only one (the value the old build's
code gave of a folded subtree, `p5buildval` and its block, is gone).

The value by the classes:

* A whole subtree is computed in the whole rules (`exprarith_whole`), a
  Quick-class subtree in 48.16 and cut to 16.16 by its class, as its
  variable form. A Long or Quick `*` and a Long or Float `Mod` are the
  port's rule whichever library the compiler loaded: the product modulo
  2^32, the floor `Mod`, a Float `Mod` by the `SPFix` of both operands. The
  port's libraries are the reference; a build with the CD's `acidlibs` is
  supported without a promise of full compatibility, and a folded constant
  `Mod` gives the original's result except where the port fixes the
  original's modlib (#1197, #1198).
* A subtree of Float class is computed exactly with the written decimal
  values of its literals (`0.1` is 1/10, `1E-6` and `.25` likewise; `Pi` its
  FFP number) and converted once, at its consumer: to a Float the nearest
  FFP value (rounded as `SPFlt` rounds a Long, in integers, `exprarith_q_ffp`;
  one rounding, the same on every host), to a Quick cut towards zero to
  1/65536, to a whole number cut towards zero. So `f=0.1*3*10` is 3.0
  (`$C0000042`) where the variable form `a=0.1 : f=a*3*10`, which computes
  in FFP, is `$C0000142`, and `f=1.3+0` is `$A6666641`, the nearest Float of
  1.3, as the lone literal `f=1.3`: every literal with a point or an
  exponent is read as the nearest Float of its decimal text (`fetchnum`,
  `fetchpoint2`, `decffp`; the original's reader gives `$A6666741`, a
  declared deviation, kind B). Under a Quick `q=0.7*10` is `$70000`, `q=0.1*3` `$4CCC` and
  CHECKBOARD.BB2's `352/(260*0.05)` `$1B13B1`, the values of their variable
  forms. A constant with a point is never cut to a whole number before its
  operation (`-1.3*l` under a Long is not `-1*l`). Quick-class and whole
  subtrees keep their class's value (`f=1.0/3+1.0/3` is the Quick `$AAAA`
  before it is converted, `$AAAA0040`); a Quick-class value converted to a
  Float takes the rule of its variable form, not the nearest Float
  (`x.f=(256+1.0/65536)+f0` is 256.0, `$80000049`; "Float: every operation
  in Float").
* The fallback: where the exact value of a Float-class subtree leaves 64-bit
  integers (`1E-6*1E-6*1E-6*1E-6`, a literal of more than 19 significant
  digits) it is computed in FFP as its variable form, each operation in the
  order of the classes through the mathffp.library the compiler loaded
  (`p5ffpfall`: `SPAdd`, `SPSub`, `SPMul`, `SPDiv`, `SPNeg`; a whole or Quick
  operand converted as the run-time conversion converts it: a whole value by
  `SPFlt`, a Quick-class value by the rule of `qutofl` and `q48tof`,
  `exprarith_q48_ffp`, in its whole range), a Float `Mod`
  by the steps of the run-time Float `Mod` (`p5ffpmod`). A lone literal the
  pass has no exact value for (`f=-2.5E-12`, `9E+18`) is its FFP value with
  its minus signs; where its conversion overflows (`r.l=-9E+18`) it is
  written as the Float and converted when the program runs. The fallback is
  the only place the compiler calls mathffp for a value.
* A folded comparison compares the exact values: `If 0.1*3=0.3` is true,
  where the comparison of two variables compares two FFP values (#1293: the
  original's FFP values are equal there too). Where the exact difference of
  its two Float operands leaves 64 bits, or an operand is a fallback, the
  classes do not know the result and `p5cmpfall` compares the FFP values as
  the code does (`SPCmp` and the operator's Scc). It does so wherever the
  comparison stands in the constant (`exprtyping_constvalue_dec` asks it for
  each such comparison): the operands of a comparison are brought to their
  common type whatever its destination, which takes only the comparison's
  result (the user, 2026-12-10: "Bei einem Vergleich ist der Ziel-Typ nur
  für das Ergebnis des Vergleichs relevant. Die Operanden des Vergleichs
  selbst sollten angeglichen werden"), and its -1 or 0 feeds the operators
  above it. With `U` = `0.12345678*0.12345678*0.12345678`, `l.l=-(U<1)` is
  1, `NOT (U<1)` 0, `(U<1)+1` 0, `(U<1) AND 5` 5, `U*(U<1)` -U and
  `If U<1 AND U>0` true, the values of the variable forms, and
  `1/((U<1)+1)` is "Division by Zero" (#1351: only a comparison at the top
  of the constant had a value, the others were "Illegal Operator for
  Type"; blitz2 1.95 refuses these sources with "Numeric Over Flow").
  `f.f=U*(1.5 LSL 8)` is `$B8F9EE40` and `U*(16384+1.0/1024)` takes
  16384.0 for the Quick (the midpoint lies in the fraction alone and is cut,
  as `qutofl` cuts it), the values of the variable forms (#1359: a
  Quick-class operand whose 16.16 value was not below 2^24 in magnitude,
  256 or more, was refused, "Illegal Operator for Type"; blitz2 1.95 refuses
  these sources with "Numeric Over Flow").

A fold of Float class can therefore differ from its variable form by the
rounding of a written value to the variable's type. The aim is a direction,
not an absolute limit (the user, 2026-12-08: "Rundung des Werts" is a
direction; for a Float or a Quick small differences that do not show in
practical use are allowed, so not always only the last bit): kind B,
`docs/blitz2/deviations.md`. A Quick destination does not change it: the
exact value is cut once (`q.q=30000.3+0` is `$75304CCC`, `f.f=30000.3 :
q=f` `$75304D00`), and neither does a Word or Byte destination: a fold
whose exact value is whole and fits a Long is that value's low 16 or 8
bits, written into the code (`w.w=16777217.0+0` and `b.b=16777217.0+0`
are 1; #1326, a bug of the port: it converted the Float 16777218 at run
time, 2, with overflow checking "OverFlow Error"; `p5constconv`). Where the original's values are the ones that
move, they are in `docs/blitz2/deviations.md` (the rows of #1292 and
"A constant expression with a point is computed with its written decimal
values").

### A whole constant compared with a Byte variable

In an equality comparison (`=`, `<>`) of one Byte value (a variable, array
element, field, function value or `Peek.b`; `a+0` and `-a` are not) and one
whole constant from 128 to 255 the constant is the byte it stands for, sign
extended like the byte (#978): `If a=$90` with `a.b=$90` is true. This holds
for the value of a fold too (`If a=$80+$10`, `$80+$10=a`, `a<>$80+$10`) and for a
whole value written with a point (`If a=144.0`, `143.5+0.5`, `72*2.0`,
`1.44E2`, either order, also under a Quick or Float destination); `144.5` is no
whole value and `$FF90` no value from 128 to 255, neither matches. The
typing pass marks a constant subtree compared with a Byte value
(`P5F_SIGNEXT`, in a Word comparison or in the exact comparison of a whole
value with a point) and `p5encode` writes its value as the byte in the
type of the comparison. The ordering
comparisons (`a<200`) and every other Byte context keep the constant
(`x.w=a+($80+$10)` is -112+144 = 32); the `Case` of a Byte `Select` with
such a constant matches as in the original (#1302, "Comparisons" above; the Word counterpart is the next section). A constant written in decimal (`a=200`, `Case 200`) gives the warning `decpattern`; one with a `$` or `%` number (`a=$C8`) none. The original never matches these
comparisons (the constant stays $0090 beside the byte's $FF90): a fixed
original bug, kind F, #978 (`docs/blitz2/deviations.md`).

### A whole constant compared with a Word variable

In an equality comparison (`=`, `<>`) of one Word value (a variable, array
element, field, function value or `Peek.w`; `w+0` and `-w` are not) and one
whole constant from 32768 to 65535 the constant is the word it stands for,
sign extended like the word (#1298): `If w=$9000` with `w.w=$9000` is true,
as are `$9000=w`, `w=36864`, `w=#k`, `w=$8000+$1000` and a whole value
written with a point (`w=36864.0`, `36863.5+0.5`, `3.6864E4`), under every
destination and in `If`, `While`, `Until` and as a parameter. `w=36864.5`
and `w=$19000` are no value from 32768 to 65535 and never match; `If
w=-28672` matched before. The typing pass marks the constant (`P5F_SIGNEXTW`,
a flag of its own beside #978's `P5F_SIGNEXT`; `p5wordconst` tests the
value, `p5binpre` sets the mark) and `p5encode` writes its value minus
65536 in the type of the comparison; `p5constapply` does not keep the
build's code for such a constant, and every other Word comparison keeps it.
A constant written in decimal (`w=36864`, `w=36864.0`, `w=36863.5+0.5`, `Case 36864`)
gives the warning `decpattern`; one with a `$` or `%` number (`w=$9000`) none.
The ordering comparisons (`w<40000`) stay mathematical, and a Byte value
with `$FF90` and a Long value with a constant from 2147483648 up keep their
exact comparison.

A literal with a point whose written value is whole, up to 2^47-1, is the
whole literal of that value beside one Byte, Word or Long value, in every
comparison (`=`, `<>`, `<`, `>`, `<=`, `>=`): `w=36864.0` is `w=36864`,
`w<40000.0` is `w<40000`, `l=100000.0` is `l=100000`, `l=100000001.0`
compares the written value exactly, and from 2147483648 up it is the whole
literal of #1327 (`l=4294967294.0` is `l=4294967294`, the Long of its bit
pattern, true for `l.l=-2`; `l<4294967296.0` compares the written value;
#1334). Before it these were Float comparisons (SPFlt of the value and
SPCmp) for a literal beyond the Quick range. The change is made in `p5end`
before the classes (`p5cmpwhole`, `p5pointwhole`), so the classes and the
typing see the whole literal. "Beside a whole operand" is read as beside
one element: `w+1<40000.0` keeps its Float comparison, the classes of an
operation not being known before the classing. A whole value with a point
inside the Quick range changes code too: `1.0=vb` is a Word comparison, no
longer the exact Quick one (as `a=144.0` under #978). As the `Case` of a
Byte, Word or Long `Select` such a literal from 2147483648 up is the whole
literal too (`Case 4294967294.0` of a Long `Select` is taken for `l.l=-2`).

A calculation of decimal numbers with a point (literals with a point or an
exponent, decimal whole literals and decimal `#` constants; no `$` or `%`
number, no `Pi`; `+`, `-`, `*`, `/`, `Mod` and minus signs) whose exact
value, as its classes fold it, is whole and up to 2^47-1 is the whole
constant of that value beside one Byte, Word or Long value in a comparison
and as the `Case` of a Byte, Word or Long `Select` (#1334, an original bug:
the originals compare it as a Float): `w=36864.0+0`, `w=73728.0/2`,
`w=36864.0*1` and `w=36863.5+0.5` are `w=36864` (true for `w.w=-28672`),
`a=199.0+1` is `a=200`, `l=4294967293.5+0.5` is `l=4294967294` (true for
`l.l=-2`), `l=16777217.0+0` compares 16777217 exactly; a value outside the
unsigned range of the width is compared exactly (`l=4294967296.0*1` false
for every Long), the ordering comparisons are exact. Beyond the Long range
where a whole value is needed (the expression under a Byte, Word or Long
destination or typed parameter, an operand of a shift, a bit operator or
`NOT`) it keeps its low 32 bits with the warning `decwrap`, as a decimal
calculation of whole constants: `s.l=4294967296.0*1` 0,
`s2.l=4294967297.0*1` and `w.w=4294967297.0*1` 1, `r.l=1e5*1e5`
1410065408, `(4294967297.0*1) AND 255` 1 (a Float operand before, refused).
The compiler finds these places in `p5end` after classing the tree once
(`p5calcwhole`, `p5pwwalk`, `p5pwmark`: the value of `p5qdec`) and marks
the calculation (`pw`); the classes take it as a decimal calculation of
whole constants of its value (`cls_node`, `cv_node`, `dc_node` in
`exprtyping.c`). Everywhere else the calculation keeps its reading:
arithmetic beside a variable (`NPrint l/(2.0*1)` 1.5 for `l.l=3`), a Quick
or Float destination, no wanted type, a constant evaluation and a value
beyond 2^47-1 (design Q22 of the change decimal-constant-intent).

Where a whole value is taken from a lone literal with a point whose written
value is whole (with its minus signs; not `Pi`), the written value is taken,
not the value of its 24-bit Float (#1325, a bug of the port: the originals
refuse such a literal from 8388608 on): a constant evaluation (`#c=`, `Dcb`,
an operand of the inline assembler, `~E~`; above), the `Case` of a Long
`Select` (`Case 16777217.0` matches 16777217, not 16777218), and a Long,
Word or Byte destination or parameter: `l.l=16777217.0` is 16777217,
`w.w=16777217.0` and `b.b=16777217.0` 1 (the low 16 or 8 bits),
`m.l=2147483647.0` 2147483647. The value is written into the code as the
destination's value; no conversion is left to run time, so overflow
checking has nothing to check (`m.l=2147483647.0` was -2147483648, with
overflow checking "OverFlow Error"; `w.w=16777217.0` likewise; a whole
constant `w.w=16777217` keeps its run-time conversion). The place is
`p5pointlit` in `eval.c`, read by `p5constresult`, `p5litconv` (the
destinations and the `Case`), `p5encode`, the `Case` constant of
`selcasefits` and the warning `longwrap`. A Float destination, a Float
operation and every reading as a Float keep the Float: `f.f=16777217.0`
equals `g.f=l` with `l.l=16777217`, `r.l=k+16777217.0` is the Float sum,
`NPrint 16777217.0` prints 1.677721E+7.

The `Case` of a `Select` (#1302): the original converts each `Case` to the
`Select`'s type (`docase`, `selcomb`/`selcomw`, `blitz2.s:13023-13026`,
`:13130-13165`), so the bits meet: `Select a : Case $90` matches `a.b=$90`
and `Select w : Case $9000` matches `w.w=$9000` in blitz2 1.95 and 2.10,
also for `Case 36864`, `Case #k`, a fold and `Case 36864.0`. #1238's fix
compared such a `Case` exactly in the wider type and so never matched;
`selcasefits` now takes a whole `Case` from 128 to 255 under a Byte
`Select` and from 32768 to 65535 under a Word `Select` (also an operation of
constants, whose value `p5end` records after the classing: `p5casefold`),
`docase` evaluates it again in the `Select`'s type and `p5end` writes it as
the byte or word it stands for (`p5casebits`). Every other `Case` stays
exact as #1238 has it, and the originals match these controls too
(`Case $FF90` under a Byte, `Case 144.5`, `Case 36864.5`, `Case 65536`
under a Word); they are the port-only test `select-case-const-exact`. The
original's `=` and `<>` never match the constants above (the constant stays
$00009000 beside the sign-extended $FFFF9000): a fixed original bug, kind F,
#1298 (`docs/blitz2/deviations.md`); the `Case` is no original bug.

### Division by Zero of two constants

A `/` or `Mod` of two constants whose divisor is computed as 0 is the
compile error "Division by Zero", in every type (FFP has no infinity). The
divisor is the pass's value in the division's class: a Float-class divisor
by the written decimal values, so `x.f=1/(0.1*3*10-3)` is "Division by
Zero" (0 exactly; in FFP 0.1*3*10 is 3.0000002, so the originals compile it
and divide by 0.0000002; the user decided that an exact 0 is an error, kind
B), and so are the Quick and `Mod` forms of it; a divisor without an exact
value is 0 by its FFP value of the fallback or, for a comparison, by `SPCmp`.

The error is reported when the operator is built where the divisor's value
cannot depend on the types: whole constants under `+ - *`, `AND OR EOR`, `Not`,
minus signs and comparisons, every value within -128..127, at most 64 nodes
(`p5divearly`, called from `p5divzero`): `a.l=1/(2-2)+nofunc{}` is "Division by Zero"
at once, before what is read after the operator. Every other divisor is
decided at the end of the expression, before any code is written
(`p5divcheck`, `exprtyping_divzero`), so an error read before that end wins:
`a.l=1/(1/2)+nofunc{}` (the divisor is 0 only under a whole division),
`a.l=1/(100+28-128)+nofunc{}` (an intermediate value beyond 127) and
`x.f=1/(0.1*3-0.3)+nofunc{}` are "Procedure not found". In a tree the classes
do not type (a string in it) each division of two constants is classed as
an evaluation of its own (`If a$="x" AND 1/(1/2) Then End`). A divisor with
a shifted constant with a point is folded as its Quick variable form computes
it: `x.f=1/(0.5 LSL 1 - 1)` is "Division by Zero" (the original refuses the
constant with a point as the shifted operand, "Illegal Operator for Type").

### The depth of a constant tree

The typing pass takes an expression up to `P5DEPTH` (64) levels deep: the
operand is one level, each `NOT`, each run of minus signs around it and each
right operand one more. 64 levels compile; one more is "Expression too
Complex" (`tests/blitz2/expr-limits.test/nesting65.bas`: 32 times `NOT -`
around a variable). The original (blitz2 1.95) compiles that source: a
declared deviation, kind B (the user's decision of 2026-12-07;
[deviations.md](deviations.md)).

## Mod

`Mod` gives `a-b*floor(a/b)`: the remainder has the divisor's sign, computed
exactly with the fractions of its operands, also for two constants. The
original's `Mod` is modlib's, the remainder of the division towards zero
with the divisor added when it is negative (#1197, #1198). In AB3 mode a
`Mod` of two whole operands calls AmiBlitz3's modlib and keeps its value
(`docs/ab3/variant.md`, as `^` keeps AmiBlitz3's library 44).

| Expression | Value |
|---|---|
| `r1.l=-7 Mod 3`, `r2.l=7 Mod -3`, `r3.l=-7 Mod -3`, `r4.l=q Mod 2` with `q=-7` | 2, -2, -1, 1 |
| `x.q=q Mod 2` with `q=7.5`; `y.q=q Mod p` with `p=0.5`; `z.q=b Mod 1.5` with `b.b=4` | 1.5; 0; 1 |
| `x.q=5.25 Mod 2`, `y.w=5.25 Mod 2`, `z.q=-5.25 Mod 2`, `r.l=-5.25 Mod -2` | 1.25, 1, 0.75, -2 |
| `NPrint f Mod g` with `f.f=7.5`, `g.f=2` | 1.5 |

A Float `Mod` finds the whole part of a/b in Float, not through `SPFix`,
which saturates at 2^31: `f.f=1e10 : g.f=3 : rf.f=f Mod g` is 1, as the
constant form `1e10 Mod 3` (`p5fmod` works on the mantissas of the FFP
values). The original's `modfloat` cuts both operands with `SPFix` and takes
the Long `Mod`, which loses the fractions (`f Mod g` with `f=100000`,
`g=0.3` is 100000 there).

## Division and Mod by a run-time 0

A `/` or `Mod` whose divisor is 0 at run time gives the originals' values
without runtime error checking, and the program goes on:

| Operation | Value |
|---|---|
| a Long `/` (also a Byte or Word quotient under a Long destination) | ldivlib's largest number with the dividend's sign: $7FFFFFFF, -$7FFFFFFF for a negative dividend (#200; the original: $7FFFFFFF for every sign) |
| every `/` of Quick class (48.16) | the largest value of the wanted type with the dividend's sign: a Quick $7FFFFFFF ($80000001), a Word 32767, a Byte 127, a Long or none $7FFFFFFF (the original: quickdiv's $7FFFFFFF for every sign, under a Word or Byte its low word or byte, -1) |
| a Long or Float `Mod` | the dividend |
| a Byte or Word `/` (under a Byte or Word destination or without one), a Float `/`, a Byte, Word, Quick or 48.16 `Mod` | the CPU's division trap, as in the original |

So `distance(i)=100/i` with `i=0` (LINE_TORUS1.BB2) is $7FFFFFFF, and
`For a.q=1 To 0 Step -1/speed.w` with `speed=0` (AGA_FADE.BB2) has the
step -32767.99998: its body runs once (the original's positive step: no
time). The compiled code does not test the divisor before the routines. A
constant divisor 0 is the compile error "Division by Zero". With runtime
error checking the checks' "Division by Zero" error stays where it is
given.

## Fast paths

Where the compiler knows a case at compile time, or the code can test it at
run time, it writes a shorter code or calls a shorter routine; the value is
the one of the general code for every operand value, with the same
saturation, wrap and division trap (spec `compiler/fast-paths`). Each fast
path has a host test of its sequence against the general model
(`programs/blitz2/tests/host/test_exprarith.cpp`) and a loop of the
benchmark (`tests/perf/budgets.txt`). Both modes have them, except where
named.

* **compilerlib's routines without the register save.** `qmx`, `qmw`,
  `qqmult` and `q16mod` save the registers above d1 they use; their
  entries `qmxns`, `qmwns`, `qqmultns` and `q16modns` (`$D617`-`$D61A`)
  are the same instructions without the save. The compiler calls them
  where the operation is written at `regat` <= 2 (`domylibns`): there the
  operands are in D(regat) and D(regat+1), the values below them in d0
  and d1 are saved around the call, and no register from d2 to d5 holds a
  live value; deeper in an expression it calls the existing tokens. A
  statement may therefore change d2-d5 (`docs/libs/deviations.md`,
  "Registers across a statement"), which only inline assembler can see.
* **A product of two Quicks with a whole factor.** `qmx` and `qmw` test
  the factors' fractions first: both whole is one `MULS` (`qmx`, saturated
  outside a word) or `MULU` (`qmw`, its low word), one whole factor two
  multiplications of its halves. `qmx` keeps the short product only where
  its whole part fits a signed word and the add does not overflow, else it
  goes on into the four `MULU` of the general case (so `32767.5*1` is
  exact). The general case pays the two tests.
* **qqmult's core.** The product of two Quicks under a Long
  (floor(q*p), bits 32..63 of the 64-bit product) is summed from the four
  unsigned half products; a negative factor is corrected by subtracting
  the other factor from the high half, so no factor is negated.
* **Mod by a constant power of two.** The floor Mod by a positive 2^k is
  the low k bits of the two's-complement value, one `andi` in the type the
  Mod is computed in (after the widening of a whole operation): `andi.w
  #m-1` for a Byte or Word, `andi.l #m-1` for a Long, `andi.l
  #(m<<16)-1` for a Quick; by -2^k `neg`, `andi`, `neg`. The divisors: a
  Quick 2^0 to 2^14 and 2^-1 to 2^-16 with either sign (`p5modpow2const`
  in `p5bin`); a Byte 2^0 to 2^6 and down to -2^7, a Word up to 2^14 and
  down to -2^15 but not -1 (modlib's Word Mod by -1 is kept), a Long
  +-2^0 to +-2^30 (`modpow2right`, `operate`). `Peek.b(x) Mod 256` keeps its
  value (a Byte Mod a Word is computed in Word). In AB3 mode a Mod of two
  whole operands keeps AmiBlitz3's modlib ([Mod](#mod)); a Quick Mod is
  the `andi` too.
* **The Quick Mod by a run-time whole divisor.** `p5qmod`'s code for a
  divisor whose fraction is 0 at run time takes a lane without signs when
  the dividend and the divisor are not negative: the whole part of the
  dividend divided by the divisor's (`divu.w`), the dividend's fraction
  below the remainder. Negative operands take the signed code. Neither
  tests the divisor for 0: a divisor 0 traps in the `divu`
  ([Division and Mod by a run-time 0](#division-and-mod-by-a-run-time-0)).
* **A condition that ends in a comparison.** When the last operation of the
  condition of `If` (block or one-line), `While` or `Until` is a
  comparison (`cpoke` at `regat` 0, the 48.16 comparison; `condcmpmark`
  records its end), `doif2` writes a `Bcc.w` with the inverse condition on
  the condition codes the comparison leaves instead of `Scc : ext.w :
  tst.w : beq.w` (6 bytes and 12 to 15 cycles less). The exact comparison
  of a Long with a Quick (`cmplq`) branches on the same flags. A condition
  whose last operation is not a comparison (`And`, `Or`, `Not`, a value, a
  comparison folded to a constant) and a comparison used as a value keep
  their `Scc` and the test.

## The order of the operands

The type and the format of an operation (whole number, 48.16, Float) come
from its operator and its operands' types, never from the order of its
operands, the place of a subexpression in a chain or the destination. The
values in both orders agree unless a Long or 48.16 intermediate wraps.

| Expression | Value |
|---|---|
| `x.w=w+v+q*2`, `y.w=q*2+w+v` with `q=1.5`, `w=3`, `v=4` | 10, 10 (the original: 9, 10) |
| `If l+q*2>12`, `If q*2+l>12` with `l=10` | true, true (the original: false, true) |
| `r.l=l+q+p`, `r.l=q+p+l` with `l=10`, `q=1.5`, `p=2.75` | 14, 14 (the original: 13) |
| `r.l=(l+q+p) AND 255`, `r.l=(q+p+l) AND 255` with `p=1.5` | 13, 13 |
| `r.l=(l+q+p) LSL 1`, `r.l=(q+p+l) LSL 1` | 26, 26 |
| `r.l=Not (l+q+p)`, `r.l=Not (q+p+l)` | -14, -14 |
| `r.l=l+q+f`, `r.l=f+q+l` with `f.f=0.5` | 12, 12 |
| `NPrint w+v+q`, `NPrint q+w+v` with `w=20000`, `v=20000`, `q=0.5` | 40000.5, 40000.5 |
| `NPrint 1+1+1+q` | 4.5 (the original 4; `NPrint q+1+1+1` 4.5) |
| `r.l=(q+p)*l` | 42 |

Only a 48.16 intermediate beyond 48 bits wraps: `x.q=q*q2*r` and
`x.q=r*q*q2` with `q=300`, `q2=300`, `r=0.25` are both 22500.

## Array indexes

Every index of an array (the first and every later one) is evaluated by the
rules above and converted to a Long as a Long destination does (rounded
down). An index addresses the same element with and without runtime error
checking whenever the checked build does not report it. In the original a
later index is a Word without runtime error checking and a Long with it
(`arrevalchk`, `blitz2.s:8809-8811`), so with a Quick operand the same source
uses another element depending on that option: with a default-typed `y=200`
`g(1,y*200/2)` is element 52768 unchecked (`y*200` overflows the Quick range)
and 20000 checked, `b(1,q ASL 4)` with `q=1.5` element 24 against 16
(blitz2 1.95 and 2.10). In the port both builds use element 20000 and 24,
`b(1,q*10)` and `c(1,5,q*10)` use element 15 and `v(1,q*10)=99` writes it;
`g(1,40000)`, `g(1,l)` with `l.l=40000` and `g(1,wv*2)` with `wv.w=20000`
read element 40000 in both. A shift or bit operator of a Quick and a constant
with a point in a later index is typed as in the first index and the checked
build: `ja(1,vq AND 1.5)` takes the whole part of the constant, and so does
a shift count with a point.

Without the checking the size check stays off: an index above 65535 still
uses its low word (`g(1,l4*2)` with 80000 is element 14464). The code:
without the checking only the low word of a later index is read
(`makelmul`), so the upper word is not built: a constant index is loaded with
`move.w`, and the final sign extension of an index that is one Byte, Word or
Quick element is left out; `a(i,j)`, `b(i,j,k)` and `a(5,7)` keep the
original's code byte for byte. A `*` or `/` of two Word values (Byte or Word
variables and function values, constants 0 to 32767) is computed inline in
both builds (`muls.w`; `divs.w` with a fall-back that gives 32768 for
-32768 / -1) instead of calling `lmullib` or `ldivlib`
(`tests/blitz2/array-index-code` pins the code). A Word division by 0 in a
later index stops in the CPU's division trap without the checking (as the
original's Word division there), where a Long division gave the largest
number in the original (`ldivlib`, #200); with the checking it stops with
"Division by Zero" in both (`tests/blitz2/array-index-div0`).

## The power with a negative base (#1189)

`^` converts both operands to Float and calls the first entry of the math
library (`dopow`, `programs/blitz2/src/eval.c`; BB2 mode library 192,
`mathtranslib`), whatever their types; the result is a Float. In the
original that entry is the inline call of mathtrans `SPPow`, which gives
|x|^y for a negative base: the sign was lost also for a whole odd exponent.
`rl.l=vf^nw` with `vf=-2.5`, `nw=3` gave 15, `rf.f=vf^nw` 15.625,
`(-1.5)^3` 3.374999 (blitz2 1.95, 2.10, AmiBlitz3 v3.14.0).

In the port (original bug #1189, fixed) the entry is a routine
(`libs/acidlibs/mathtranslib.c`): a base that is not negative goes to
`SPPow` as before; a negative one goes to it as |x|, and the result is
negative when the exponent's Float value is a whole odd number. The
magnitude is `SPPow`'s, with its precision (`3^2` is 9.000001, `1000^2`
999999: not in scope).

| Expression (`vf.f=-2.5`, `vm.w=-2`, `nw.w=3`) | Original | Port |
|---|---|---|
| `rf.f=vf^nw`, also with a Float or Quick 3 | 15.62499 | -15.62499 |
| `rl.l=vf^nw` | 15 | -15 |
| `rf=vm^2`, `vm^-2` | 4, .25 | 4, .25 |
| `rf=vm^-1`, `vm^-3` | .5, .125 | -.5, -.125 |
| `rf=vm^0` | 1 | 1 |
| `rf=(-1)^16777215` (the largest whole odd Float) | 1 | -1 |
| `rl.l=(-3)^3.5`, `rf=(-3)^1.5` | 46, 5.196152 | 46, 5.196152 |

A fractional exponent has no real power with a negative base; it keeps the
original's |x|^y (whether it becomes a runtime error is an open question of
#1189). A power beyond the Long range converts to its low 32 bits like every
Float (the original saturates). AB3 mode takes `^` from AmiBlitz3's library
44 and keeps its value, the original's (`docs/ab3/variant.md`).

## The type warnings

Each place where an exception gives another type or conversion than the
standard rules gives its warning, also where the value is the same
(`x.q=4/2`); the standard rules do not warn. Both modes:

| Name | Text | Where |
|---|---|---|
| `divfrac` | Whole division keeps its fraction | the whole-division exception |
| `divquick` | Whole division beside a Quick keeps its fraction | a whole `/` beside a Quick |
| `floattop` | Quick operation computed in Float | the top operation under a Float destination |
| `shiftfrac` | Whole shift computed with fraction bits | the shift exception |
| `shiftwrap` | Left shift wraps instead of saturating | the left-shift wrap of a Quick left operand (`z.q=q LSL 2`, also a constant one folded at compile time: `xq.q=20000.5 LSL 2`; a whole one converts as any whole value); a constant left shift of Quick class taken as a value under any destination whose value is beyond -(2^47-1) to 2^47-1, also negated (`r.l=1.5 LSL 47`, `NPrint 0.5 LSL 48`, `f.f=-(0.5 LSL 48)`, #1364) |
| `longwrap` | Float beyond the Long range wraps | a Float to a Long that wraps, known at compile time (`r.l=3000000000.5`, `r.l=1e15`; not `s.l=f`; a lone literal with a point whose written value is whole up to 2^47-1, `r.l=1e10`, gives `decwrap`, #1328) |
| `datafrac` | Fraction of a Data.b value discarded | a `Data.b` value with a nonzero fraction |
| `quickwrap` | Whole constant wraps in a Quick | a whole constant under a Quick that loses bits: a pattern (a `$` or `%` number in it, also mixed: `$7FFF+1`) of more than 16 bits (`fl=$10000`, `fl=$FFFF+1`), any other one beyond -32768..32767 (`fl=40000`, `y.q=1 LSL 16`; a lone decimal literal by its written value, `fl=4294967295`, #1328); a `#` constant whose definition has a `$` or `%` number is a pattern (`#HIRES=$8000 : fl=#HIRES` none, `#M=$7FFF+1 : fl=#M` none, `#BIG=$10000 : fl=#BIG` warns), any other `#` constant decimal (`#D=40000`); not `fl=$8000`, `fl=$FFFF`, `fl=l` |
| `constfrac` | Fraction of a constant discarded | a constant with a point, or a constant expression, whose fraction is cut as a shift count (`b LSL 1.5`, `l ASR (3/2.0)`), an operand of `AND`, `OR`, `EOR`, `&`, `|`, `NOT` (`b AND 2.5`, `1.5 AND 3`, `Not 1.5`) or an operand of `BitTst`, `BitSet`, `BitClr`, `BitChg` (`a BitSet 1.5`); one warning per expression; not a fraction of 0 (`b LSL 2.0`), not the shifted operand (`1.5 LSL b`), not a value known only at run time (`b AND q`, `q LSR (1.5*q)`) |
| `decwrap` | Decimal constant beyond the Long range wraps | a calculation of decimal whole constants beyond the Long range that keeps its low 32 bits where a whole value is needed (#1321): a Byte, Word or Long destination or typed parameter (`l.l=2147483647+1`, `w.w=100000*100000`), a `#` constant (`#c=65536*65536`), `CNIF E`, an operand of the inline assembler (`MOVE.l #196608*30000,d0`, reported at the end of the pass), a shift or bit operand (`(2147483647+1) LSR 1`), an operand beside a whole value under a whole destination (`r.l=k+(2147483647+1)`); a lone whole literal written in decimal there and as a `Data.l` value (`r.l=4294967295`, `#k=2147483648`, `Dc.l 3000000000`, `Data.l 4294967301`; not `-2147483648`; #1328) and a lone literal with a point whose written value is whole up to 2^47-1 (`r.l=1e10`, `r.l=4294967297.0`, `#c=1e10`, `Data.l 1e10`; #1328); also a decimal calculation with a point whose exact value is whole, under a Byte, Word or Long destination or typed parameter and as a shift or bit operand (`l.l=4294967295.5+0.5` as `l.l=4294967295+1`, `s.l=4294967296.0*1`, `r.l=1e5*1e5`, `(4294967295.5+0.5) LSR 1`; #1334), one of Quick class beyond the Long range that is not whole under a Byte, Word or Long destination (`s.l=4294967295.5+0.25`, -1: the low 32 bits of its whole part), and one of Quick class whose whole part is beyond the Long range as a shift count, a bit operand or a bit number, beside `constfrac` (`l AND (1073741824.5*4.5)`, `l LSL (1073741824.5*4.5)`; #1350), also with a `$` or `%` number in it (`Not ($80000000-1.5)`); a lone literal with a point that is not whole or beyond 2^47-1 (`r.l=3000000000.5`, `r.l=1e15`) and a calculation with a point that is not whole and of Float class (`s.l=4294967296.5*1`) give `longwrap`; one warning per expression; not with a `$` or `%` number (`$7FFFFFFF+1`, `#tag+11`) but such a bit operand or count with a fraction, not inside the Long range (`2147483647+1-1`, `(2147483647+1)/2`), not where the value is exact (`f.f=2147483647+1`, `NPrint 100000*100000`), not under a Quick destination (`quickwrap`), not in `=`, `<>` or a `Case` (the bit pattern: `decpattern`) |
| `decpattern` | Decimal constant compared as a bit pattern | a whole constant written in decimal (a literal, a whole value with a point, a calculation, also one with a point whose exact value is whole, its denominator 1: `36863.5+0.5`, a `#` constant defined from decimal numbers only) that `=`, `<>` or the `Case` of a `Select` reads as the bit pattern of the width (D-057): 128 to 255 beside a Byte value (`a=200`, `Case 200` of a Byte `Select`; #978, #1302), 32768 to 65535 beside a Word value (`w=36864`, `w=36864.0`, `w=36863.5+0.5`, `w=36864.0+0`, `w=#k` with `#k=36864`; #1298, #1334), 2147483648 to 4294967295 beside a Long (`l=4294967295`, `l<>2147483647+1`, `l=4294967294.0`, `l=4294967293.5+0.5`, `Case 4294967295`, `Case 4294967294.0`); one warning per expression; not with a `$` or `%` number (`w=$9000`, `l=#tag+11`, `w=#x` with `#x=$8000+12`; a `#` constant of a resident), not inside the signed range of the width (`w=-28672`) or outside its unsigned range (`l=4294967296`, compared exactly), not in an ordering comparison (`w<36864`), not beside an operation (`a+0=200`, compared exactly), not for a value that is not whole (`w=36864.5`) |

On the console every place is printed as `SOURCE:LINE: warning: MESSAGE
[NAME]` (`prog.ab3:3: warning: Whole constant wraps in a Quick
[quickwrap]`), the executable is written, and the return code is 5 where
only warnings were given. In the editor these warnings are not shown (no
requester) until a non-blocking display of the compiler's warnings is
specified (`TODO.md`). A warning that is an error (setting ERRORS, `-werr`)
stops the compile in both.

## Both compiler modes

`blitz2` and `blitz2-ab3` (AB3 mode) apply these rules alike. Where AmiBlitz3
v3.14.0 differs, `docs/ab3/variant.md` has a row. An AB3 source gives
`x.q=(7/2=3)` -1 and `r.l=q LSL 2` 6 (`q=1.5`) as `blitz2` does; the
differences from AmiBlitz3 are in that file.

## Measured examples

The measured source of the rules on this page is the expression matrix
([`tests/README.md`](../../tests/README.md), "The expression matrix";
[`tools/exprmatrix`](../../tools/exprmatrix/README.md)): every expression of
two operands (or one) in every context, measured with 2.10, 1.95, the port
and AmiBlitz3, with its expected value and its test. The examples below have
more operands than its cells:

`q.q=1.5`, `h.q=0.5`, `l.l=10`, `w.w=3`, `v.w=4`:

| Expression | Original | Port | Mathematical value |
|---|---|---|---|
| `r.l=q*2` | 2 | 3 | 3 |
| `r.l=l-q` | 9 | 8 | 8.5 |
| `r.l=q/h` | 2147483647 (`h` is cut to 0) | 3 | 3 |
| `r.l=2.0*q` | 3 | 3 | 3 (a Float is not cut) |
| `t.q=q*2 : r.l=t` | 3 | 3 | 3 (the Quick is stored first) |
| `NPrint 1+1+q` | 3.5 | 3.5 | 3.5 |
| `NPrint 1+1+1+q` | 4 | 4.5 | 4.5 (Word+Word is a Long) |
| `x.w=w+v+q*2` | 9 | 10 | 10 |
| `x.w=q*2+w+v` | 10 | 10 | 10 |
| `If l+q*2>12` | false | true | true |
| `If q*2+l>12` | true | true | true |
| `a(q*10)` (first index) | element 10 | element 15 | element 15 |
| `Mid$("abcdefghij",q*2,1)` | b | c | c |
| `r.l=(q>1)` | 0 | -1 | -1 |
| `If q>b` (`b.l=65537`) | true | false | false |

## Array size and index limits

A dimension of an array holds at most 65535 elements, the highest index
is 65534; the number of dimensions and the total size are limited only by
4 GB (#58). The manual states no limit. The original has these limits and
the port keeps them: a `Dim` or an index outside them is a programming
error, and the check for it exists (runtime error checking). Measured with
2.10 and 1.95 of the CD, and the port, with the CD's and the C libraries:
the four give the same results, except for `Dim a(65535)` with checking
(below).

* **`Dim`** (`dimwit`, `blitz2.s:14571-14610`; port
  `tokens2.c:1449-1480`) multiplies the size so far by the count of each
  dimension with `arrmult` (`bblibsrc/arrayslib:38-39`; port
  `libs/acidlibs/arrayslib.c:162-176`), which does `ADDQ #1,d1` and two
  `MULU d1`: the count is a word. Without checking, `Dim a.l(70000)` gets
  17860 bytes (4465 elements, 70001 mod 65536), `Dim a.l(65535)` gets 0
  bytes and no error is shown; nothing keeps the program from writing
  behind the block. With checking, `arrchk` (`blitz2.s:14591`) refuses
  65536 and more at the `Dim` with "Array Dimension out of Range"
  (`bblibsrc/runerrlib:162`); 65535 is refused only by the port's C
  library (`libs/acidlibs/runerrlib.c:451-454`, #1037), the CD's library
  passes it and the first access is "Array Subscript out of Range".
* **Index** (`calcvar`, `blitz2.s:8214-8290`; port `parse.c:1340-1385`):
  the first index is multiplied with the element size by `muld1`
  (`blitz2.s:11106-11137`; port `libcall.c:603-630`): a shift for a power
  of two (the whole Long counts, so an index of 65536 and more addresses
  behind the array), `mulu` otherwise (only the low word counts: the index
  wraps modulo 65536 into the array). A later index is multiplied by
  `makelmul` (`blitz2.s:8084-8166`; port `parse.c:1280-1295`): `mulu` of
  the low word of the index, unsigned, so it wraps modulo 65536 too (the
  port evaluates a later index as a Long, #1179, and keeps this).
  Indexes 32768 to 65534 are valid in every dimension (written and read
  back, measured). With checking every index is compared with the size of
  its dimension (`zarrchk`, `blitz2.s:8077`) and an index of 65536 or more
  is "Array Subscript out of Range" (`arrszchk`, `blitz2.s:8234`).
* A Word variable with 32768 to 65535 in it is negative as a first index of
  an array of a power-of-two element size (a wrong address without
  checking, "Array Subscript out of Range" with it), and the right element
  as a later index or with another element size (without checking); its
  value is outside the type's range, so this is a programming error too.

## Where the original differs, by issue

Original bugs fixed in the port, and the rules of this change that replace
a fix. Each has its row in [deviations.md](deviations.md) and its test.

* **Comparisons** (#1177, #1183): the original cuts a Quick to a whole
  number under a Long and converts a Long to a Quick before comparing
  (above, "Comparisons"); a compound left operand is typed by its own
  operands.
* **A Quick under a Long** (#1178): the cut of a Quick to a whole number
  before the operation (above, "The exception: a Quick is cut to Long").
* **A comparison as the right operand** (#1182): above, "Comparisons".
* **Later array indexes** (#1179): above, "Array indexes".
* **Constants with a fraction under a Byte** (#1186, #1188): the original
  cuts them to a whole number at once under a Byte type so far
  (`makeint`, `blitz2.s:10938`): `rb.b=(1.5+1.5)` is 2, `rb=(0.5*4)` 0,
  `rb=(1.5*vb)` 2 for `vb=2`. In the port they are 3, 2 and 3, as under a
  Word; `Data.b 1.5` is cut towards zero as a Float, with the warning
  `datafrac`.
* **The power with a negative base** (#1189): above.
* **Bit operators under a Quick type so far** (#1209): above, "Bit
  operators".
* **The order of the operands** (#1216 and the issues of its constant
  forms #1221 to #1228): in the original the type of an operation depends
  on its place in the expression (`NPrint 1+1+1+q` 4, `NPrint q+1+1+1` 4.5);
  above, "The order of the operands" and "Constant expressions".
* **`Mod`** (#1197, #1198): above, "Mod".
* **`Select`/`Case`** (#1238): above, "Comparisons".
* **A decimal calculation beyond the Long range** (#1321): the original
  folds it as a Long modulo 2^32 (`q<2147483647+1` false for `q=1`,
  `NPrint 100000*100000` 1410065408); above, "Constants with a point".
* **A decimal literal beyond the Long range beside a Byte, Word or Long**
  (#1327): the original compares its low 32 bits as a Long
  (`l<2147483648` false for `l.l=1`, `w=4294967295` true for `w.w=-1`);
  above, "Constants with a point".

## Where the rules are in the code

The rules are the typing pass `programs/blitz2/src/exprtyping.c` over the
tree the evaluator records while it builds the expression (`p5end` in
`programs/blitz2/src/eval.c`, at the end of `evalbuild`). It has two steps:
`exprtyping_classify` gives every node its class (whole width, 48.16,
Float) from its operator and its operands and applies the named exceptions
of the destination (`cls_mark` sets the warnings, `p5typewarn` in `eval.c`
raises them), and `exprtyping_type` decides, by those classes, the code of
every operation, the conversions of its operands and how its value is taken
at the consumer. The code of every numeric operation, conversion and
constant is written from the decisions (`p5bin`, `p5apply`, `p5constapply`
in `eval.c`); the build writes only the code of strings and of the leaves it
shapes itself, and still finds the errors while the expression is read, as
in the original. The classes
refuse what the rules refuse ("Illegal Operator for Type" for a Float
operand of a bit operator or a shift, a constant with a point as a count).

* Constants: `const_type`, `const_fetch`, `cls_pcexact` and `is_floaty` in
  `exprtyping.c` (the class of a constant with a point), `litinexact`,
  `fetchnum`, `fetchpoint2` and `decffp` in `libcall.c` (the literal read
  as the nearest FFP value of its decimal text and cut down to a Quick).
* The fold: `exprarith.c` (`exprarith_whole`, `exprarith_q48`: the rule
  table on `int32_t` and `int64_t`; `exprarith_dec_ffp` and
  `exprarith_q_ffp`: a decimal or an exact rational to the nearest Float in
  64-bit integers; `exprarith_q48_ffp`: a 48.16 value to a Float by
  compilerlib's `q48tof`) and `cls_val` / `exprtyping_constvalue` (the classes'
  value), `exprtyping_constvalue_dec` (the decimal values of the literals,
  a mode of `cv_node`) and `exprtyping_divzero` in `exprtyping.c`, so that a
  constant expression is its variable form. The literal node keeps the
  digits and the decimal exponent of its literal (`p5decval`, from
  `fetchnum3` in `libcall.c`). `p5encode` (with `p5qdec`, `p5constconv`)
  writes the value in the consumer's type, `p5constapply` and `p5constset`
  put it in the code's place, `p5constresult` hands it to a constant
  evaluation (`evalconst2`, `constknown`, `constvalue`). `p5divzero`,
  `p5divearly` and `p5divcheck` decide "Division by Zero" of two constants.
  Only the fallback calls mathffp, through `MathBase` (`p5ffpfall`,
  `p5ffpmod`, `p5cmpfall`; `p5spflt`, `p5spop`); a Long or Quick `*` and a
  Long or Float `Mod` take the port's rule in `exprarith.c`. A lone
  constant's leaf type is `p5leaft`.
* Conversions: `floattolong2` in `eval.c` calls compilerlib's `f2l`
  ($D613), `f2q` ($D614) and `q48sat` ($D612) convert to a Quick,
  `q48floor` and `q48trunc` to a Long. The routines of the 48.16 formats are
  `libs/compilerlib/compilerlib.c`, library 64030 ($D600-$D61A: `mixmult`,
  `qqmult`, `lqdiv`, `q48add` to `q48mod`, `l2q48`, `q2q48`, `q16mod`,
  `q48mull`, `q48mulf`, `q48sat`, `f2l`, `f2q`, `qmx`, `qmw` and the
  entries without the register save, [Fast paths](#fast-paths)); a
  division by 0 gives the wanted type's largest
  value (`q48div`, `q48divq`, `q48divw`, `q48divb`), `q48mod` raises the
  division trap.
* `Mod`: `p5fmod` (the Float `Mod` on the mantissas), `p5qmod`,
  `p5wholemod` in `eval.c`; the Mod by a constant power of two
  `p5modpow2const` and `modpow2right` in `eval.c`.
* The fast paths: `domylibns` (the entries without the register save),
  `condcmpmark` and `doif2` (`tokens1.c`: the branch on a comparison's
  condition codes).
* The warnings: `p5typewarn` in `eval.c` (the five exception warnings from
  `exprtyping_classify`, `longwrap` and `quickwrap` for a constant that
  wraps, `decwrap` and "Numeric Over Flow" of a decimal calculation from
  `exprtyping_decimal` through `p5decimal`), `typewarn` in `parse.c`, the names and texts in
  `shared/ab3job/warnlist.h`; the tests are `tests/ab3/model/warn-*` and
  `tests/ab3/cli/typewarn_*.expect`.
* `Select`: `selwidecase`, `selcasefits`, `selcmptype`, `selload` in
  `eval.c` and `docase` in `tokens1.c`.
* The constant of a comparison in the compared type: `cmpconst` in
  `eval.c` (called by `binopbuild`; test `tests/blitz2/expr-tsr-cmp-const`);
  it and `ownleft` still shape the leaves the build records, until the later
  change that lets the pass write them.
* The flow of the type so far, which the build still uses for the errors, the
  strings and the leaves, is `programs/blitz2/src/exprtype.c` (issue #1180):
  `exprtype_binop`, `exprtype_element`, `exprtype_optype`. The evaluator
  (`exprtree_pre`, `operate` for the operators of strings, `doop`,
  `ownleft`, `binopbuild`, `contleaf`, `consttype2`; `convprep` and `opprep`
  for the errors and the libraries) asks them. The code of every numeric
  operator is written by the pass (`p5bin`; `mixedop`'s switch and `cmplq`
  are its code for a raw Quick under a Long and for the exact Long and Quick
  comparison); what was removed is listed in
  [expression-tree.md](expression-tree.md), "Step 5: one emitter".

The pass is pinned by the host test `blitz2_exprtyping`
(`programs/blitz2/tests/host/test_exprtyping.cpp`), which checks every class
of `exprtyping_classify` against the expression matrix's model
`EM_RULES_TSR` (`tools/lib/exprmatrix/model.c`, written from the spec and
independent of the pass) and the decisions of `exprtyping_type`; the
decisions of `exprtype.c` by the host test `blitz2_exprtype` against the
committed table `programs/blitz2/tests/host/exprtype.tsv`. The tables of
[expression-type-tables.md](expression-type-tables.md) are generated from the
rule of the pass by `tools/exprtables`; the build checks that the committed
page is up to date. The tests of each requirement are
`tests/blitz2/expr-tsr-*` (`extension = 1235`, the original's values as the
declared deviations). Which routine of the original each rule comes from:
[expression-tree.md](expression-tree.md).
