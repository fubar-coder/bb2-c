# compiler/expression-types Specification

## Purpose
Says what the compiler's typing of operators and operands gives: comparisons (the type their operands are compared in, the type of the boolean, a comparison as an operand), arithmetic with a Quick operand under a whole-number type, the bit operators on a Quick, negative whole constants under a Quick type, array indexes, constants with a fraction under a Byte type, and `^` with a negative base.

## Requirements

### Requirement: The operands of a comparison are compared with their own values
The right operand and a left operand that is a single element (a variable, field, array element, function value, `&var` or constant) of `=`, `<>`, `<`, `<=`, `>`, `>=` SHALL NOT take the type the expression is wanted in (a destination, a parameter type, a type so far from the left): each operand keeps its own type, and the two operands are compared in the common type of the two. Only the boolean SHALL take the type of the context. A Quick SHALL NOT be cut to a Long; two whole numbers SHALL be compared as whole numbers.

#### Scenario: Long destination
- **WHEN** a program evaluates `r.l=(q>1)`, `r.l=(q=1)`, `r.l=(q>1.4)` and `r.l=(1.4<q)` with `q=1.5`
- **THEN** it gets -1, 0, -1 and -1

#### Scenario: Long parameter
- **WHEN** a program prints `Hex$(q>1)` with `q=1.5`
- **THEN** it prints FFFFFFFF

#### Scenario: Word and Byte destinations
- **WHEN** the destination is a Word or a Byte (`rw.w=(q>1)`)
- **THEN** the result is as before (-1)

#### Scenario: Quick destination
- **WHEN** a program evaluates `rq.q=(lw>1)` and `rq.q=(lw=1)` with `lw.l=65537`
- **THEN** it gets -1 and 0

#### Scenario: Float destination and parameter
- **WHEN** a program evaluates `rf.f=(l2=l3)`, `rf.f=(l2>l3)`, `rf.f=(l3<l2)` and `rf.f=tf{l2>l3}` (a Float parameter) with `l2.l=100000001`, `l3.l=100000000`
- **THEN** it gets 0, -1, -1 and -1

### Requirement: A Long or Word against a Quick is compared exactly
A comparison of a Byte, Word or Long with a Quick, in either order, SHALL compare the whole-number operand with `floor(q)` (the high word of the Quick, sign-extended) and, when they are equal, SHALL let the fraction (the low word) decide. A Long beyond +-32768 SHALL NOT be converted to a Quick. The two orders of the same comparison SHALL give the same result.

#### Scenario: Both orders
- **WHEN** a program evaluates `If q>l` and `If l<q` with `q=1.5`, `l=1`
- **THEN** both are true

#### Scenario: Equality decides by the fraction
- **WHEN** a program compares `l=q`, `l<q`, `l>q` with `l=1`, `q=1.5` and with `l=1`, `q=1.0`
- **THEN** the first is false, true, false; the second is true, false, false

#### Scenario: Negative and large values
- **WHEN** a program compares `l>n` and `n<l` with `n=-1.5` and `l=-1`, and `l=q` with `l=100000`, `q=1.5`
- **THEN** `l>n` and `n<l` are true (-1 is greater than -1.5), `l=q` is false

### Requirement: A comparison gives a boolean in the type of the context
The result of a comparison SHALL be true (-1) or false (0) in the type of the destination or parameter; the operands after a comparison start with the context type again (`If l=5 OR q*2>3` as before).

#### Scenario: Comparison inside arithmetic
- **WHEN** a program evaluates `r.l=l+(q>1)` with `q=1.5`, `l=10`
- **THEN** `r` is 9

### Requirement: Comparisons follow the same rule in both compiler modes
blitz2 and blitz2-ab3 (AB3 mode) SHALL apply the same rule for comparisons; AmiBlitz3 v3.14.0 keeps the old one.

#### Scenario: AB3 mode
- **WHEN** an AB3 source evaluates `r.l=(q>1)` with `q=1.5`
- **THEN** `r` is -1

### Requirement: Negation and conversion round down
Unary minus of a Quick under a whole-number type so far SHALL negate the value with its fraction and round it down; the conversion of a Quick to a Byte, Word or Long (an assignment, a parameter, the end of an expression) SHALL round down as before. `Int(q)` SHALL truncate towards zero as before.

#### Scenario: Negation
- **WHEN** a program evaluates `r.l=-q`, `r.l=0-q`, `x.w=-q` and `r.l=-q*2` with `q=1.5`
- **THEN** it gets -2, -2, -2 and -3

#### Scenario: Conversion
- **WHEN** a program evaluates `r.l=n` and `r.l=Int(n)` with `n=-1.5`
- **THEN** it gets -2 and -1

### Requirement: Float operands and powers take the fraction
A Quick that meets a Float operand or `^` under a whole-number type so far SHALL be converted to Float with its fraction; the Float result SHALL be converted to the whole-number type towards zero as before.

#### Scenario: Float and power
- **WHEN** a program evaluates `r.l=q+f` and `r.l=q^2` with `q=1.5`, `f=0.5`
- **THEN** it gets 2 and 2

### Requirement: The rule is the same in both compiler modes
blitz2 and blitz2-ab3 (AB3 mode) SHALL apply the same rule; AmiBlitz3 v3.14.0 keeps the old one.

#### Scenario: AB3 mode
- **WHEN** an AB3 source evaluates `r.l=q*2` with `q=1.5`
- **THEN** `r` is 3

#### Scenario: Any library set
- **WHEN** the port compiles `r.l=l*q`, `r.l=q*p` or `r.l=l/q` with its own libraries, with the CD's libraries, or in AB3 mode with AmiBlitz3's libraries
- **THEN** the program compiles and gives the same results: the routines of these operations come with the compiler (its internal library), not from the library set

### Requirement: A mixed product beyond 32 bits wraps
A Long times a Quick whose result does not fit a Long SHALL give the result modulo 2^32, as the Long multiplication does.

#### Scenario: Overflow
- **WHEN** a program evaluates `r.l=l*q` with `l=100000`, `q=30000.5`
- **THEN** `r` is the exact product, rounded down, modulo 2^32

### Requirement: Every array index is evaluated as a Long
The compiler SHALL evaluate every index of an array (the first and every later one) by the rules of this capability and convert it to a Long as a Long destination does (rounded down). An index SHALL address the same element with and without runtime error checking whenever the checked build does not report it.

#### Scenario: Quick calculation beyond the Quick range
- **WHEN** a program with `Dim g.b(1,60000),h.b(60000,1)` and a default-typed `y=200` reads `g(1,y*200/2)` and `h(y*200/2,1)`, compiled without and with runtime error checking
- **THEN** both builds read `g(1,20000)` and `h(20000,1)`

#### Scenario: Shift of a Quick in a later index
- **WHEN** a program reads `b(1,q ASL 4)` with `q=1.5`, compiled without runtime error checking
- **THEN** it reads `b(1,24)` (before: 16; the original: 24 without and 16 with runtime error checking)

#### Scenario: Quick with a fraction keeps its value
- **WHEN** a program reads `b(1,q*10)`, `c(1,5,q*10)` and assigns `v(1,q*10)=99` with `q=1.5`, compiled without and with runtime error checking
- **THEN** both builds use element 15 of the later index

#### Scenario: Large whole-number indexes
- **WHEN** a program with `Dim g.b(1,60000)` reads `g(1,40000)`, `g(1,l)` with `l.l=40000` and `g(1,wv*2)` with `wv.w=20000`, without and with runtime error checking
- **THEN** both builds read `g(1,40000)`, as before

### Requirement: Without runtime error checking an index keeps its low word
Without runtime error checking the compiler SHALL NOT check the range of an index; an index outside 0..65535 SHALL use its low word, as before. With runtime error checking an index outside 0..65535 or beyond its dimension SHALL give "Array Subscript out of Range", as before.

#### Scenario: Index beyond 65535 without the checking
- **WHEN** a program with `Dim g.b(1,60000)` and `l4.l=40000` reads `g(1,l4*2)` without runtime error checking
- **THEN** it reads the element at index 14464 (80000 modulo 65536), as before

#### Scenario: Index beyond 65535 with the checking
- **WHEN** the same program is compiled with runtime error checking
- **THEN** it stops with "Array Subscript out of Range"

### Requirement: The index code of a plain later index does not grow
Without runtime error checking, a later index that is one Byte, Word, Quick or Long variable or a constant SHALL compile to code of the same size as before this change, and a later index whose `*` or `/` has two Byte or Word operands (variables or constants up to 32767) SHALL call no library routine for it, in both builds. Its value SHALL be the Long operation's value, also for a Word -32768 divided by -1. A divisor 0 SHALL trap in the CPU as a Word division does: with runtime error checking the program stops with "Division by Zero", as the Long division reports it; without it the trap is not caught, as before.

#### Scenario: Two Word variables
- **WHEN** a program compiled without runtime error checking reads `a(iw,jw)` with Word variables
- **THEN** the code of the access has the same size as before

#### Scenario: Word multiplication in a later index
- **WHEN** a program reads `a(iw,jw*kw)` with `jw.w=300`, `kw.w=200` and `Dim a.b(1,60000)`
- **THEN** the access calls no library routine for the product and reads element 60000

#### Scenario: Word division overflow
- **WHEN** a program with runtime error checking and `Dim g.b(1,40000)` reads `g(1,wv/wm)` with `wv.w=-32768` and `wm.w=-1`
- **THEN** it reads `g(1,32768)` without a runtime error, as before

#### Scenario: Word division by 0 with the checking
- **WHEN** a program with runtime error checking and `Dim g.b(1,100)` reads `g(1,wv/wz)` with `wv.w=5` and `wz.w=0`
- **THEN** it stops with "Division by Zero", as before

### Requirement: A comparison as right operand keeps the left operand's type
When the right operand of an operator is a comparison (also in brackets, bound by precedence, nested in a bracket, or after `NOT` or unary minus), the compiler SHALL convert the comparison's boolean to the left operand's type and compute the operation in that type. The left operand SHALL keep its type and value.

#### Scenario: Long left operand
- **WHEN** a program evaluates `rl.l=lw AND (l1=l1)`, `rl.l=lw AND l1=l1`, `rl.l=lw OR (l1<>l1)` and `rl.l=lb+(l1=l1)` with `lw=65537`, `lb=100000`, `l1=1`
- **THEN** it gets 65537, 65537, 65537 and 99999

#### Scenario: Condition without a destination
- **WHEN** a program evaluates `If $10000 AND (l1=l1)` with `l1=1`
- **THEN** the condition is true

#### Scenario: Float and Quick left operands
- **WHEN** a program evaluates `rf.f=fh+(l1=l1)`, `rf.f=f25*(l1=l1)`, `rf.f=fh+(0+(l1=l1))` and `rq.q=q+(l1=l1)` with `fh=0.5`, `f25=2.5`, `q=1.5`, `l1=1`
- **THEN** it gets -0.5, -2.5, -0.5 and 0.5

#### Scenario: Unchanged cases
- **WHEN** a program evaluates `rl.l=(l1=l1) AND lw`, `rf.f=w+(l1=l1)` and `rf.f=fh+tf{l1=l1}` (a function with a Float parameter returning it)
- **THEN** it gets 65537, 2 and -0.5, as before

### Requirement: A Float left operand of a bit operator with a comparison is refused
When the left operand is a Float and the operator is `AND`, `OR`, `EOR` or a shift and its right operand is a comparison, the compiler SHALL refuse the expression with "Illegal Operator for Type", as for any other Float operand of these operators.

#### Scenario: Float AND comparison
- **WHEN** a program contains `rf.f=fh AND (l1=l1)`
- **THEN** compiling it gives "Illegal Operator for Type"

### Requirement: Byte data keeps its conversion
`Data.b` with a literal that has a fraction SHALL give the literal's whole part, as before.

#### Scenario: Data.b
- **WHEN** a program reads `Data.b 1.5` into a Byte
- **THEN** it gets 1

### Requirement: A negative base with a whole exponent keeps the sign of the power
In BB2 mode `x^y` with a negative `x` and a `y` whose value is a whole number SHALL give the power's magnitude as before, negative when `y` is odd and positive when `y` is even. This SHALL hold for every operand type and every destination.

#### Scenario: Odd exponent
- **WHEN** a program evaluates `rl.l=vf^nw` and `rf.f=vf^nw` with `vf=-2.5`, `nw=3`
- **THEN** it gets -15 and -15.625

#### Scenario: Even and negative exponents
- **WHEN** a program evaluates `rf.f=vm^2` and `rf.f=vm^-1` with `vm=-2`
- **THEN** it gets 4 and -0.5

#### Scenario: Whole exponent of a Float or Quick type
- **WHEN** a program evaluates `rf.f=vf^e` with `vf=-2.5` and `e.f=3` or `e.q=3`
- **THEN** it gets -15.625

#### Scenario: Positive base unchanged
- **WHEN** a program evaluates `rf.f=a^b` with `a=2.5` and any `b`
- **THEN** it gets the same value as before

### Requirement: A negative base with a fractional exponent stays as before
`x^y` with a negative `x` and a `y` with a fraction SHALL give the same value as before (the magnitude |x|^y).

#### Scenario: Fractional exponent
- **WHEN** a program evaluates `rl.l=(-3)^3.5`
- **THEN** it gets 46, as before

### Requirement: AB3 mode keeps AmiBlitz3's power
In AB3 mode `^` SHALL give the result of AmiBlitz3's math library, also for a negative base.

#### Scenario: AB3 mode
- **WHEN** an AB3-mode program evaluates `rf.f=vf^3` with `vf=-2.5`
- **THEN** it gets AmiBlitz3's result (15.625 with v3.14.0)

### Requirement: NOT, AND, OR and EOR under a Quick type take the whole part
`NOT`, `AND`, `OR`, `EOR`, `&` and `|` under a Quick type so far (a Quick or default-typed variable as an operand, a Quick destination or parameter) SHALL take the whole part of a Quick operand, its 16 fraction bits dropped and rounded down (`-1.5` is `-2`), and give a Quick. The shifts SHALL keep the 16.16 value and its fraction. Whole operands give the same values as before.

#### Scenario: Toggle of a default-typed flag
- **WHEN** a program evaluates `h=True : h=NOT h`, `h=-1 : h=NOT h`, `h=(l=5) : h=NOT h`, `h=On : h=NOT h` and `h=0 : h=NOT h`
- **THEN** it gets 0, 0, 0, 0 and -1

#### Scenario: NOT
- **WHEN** a program evaluates `h.q=NOT x` with `x=3`, `h=NOT 3`, `h=NOT 1.5`, `h=NOT -1.5` and `h=NOT q` with `q=1.5`
- **THEN** it gets -4, -4, -2, 1 and -2

#### Scenario: AND, OR and EOR of Quick operands
- **WHEN** a program evaluates `q AND p`, `q OR p`, `q EOR w`, `p & q` and `q | p` with `q=1.5`, `p=2.5`, `w.w=3`
- **THEN** it gets 0, 3, 2, 0 and 3

#### Scenario: Negative Quick operand and whole masks
- **WHEN** a program evaluates `q AND w` with `q=-1.5`, `w=3`, `z AND 6` with `z.q=13` and `y OR 8` with `y=7`
- **THEN** it gets 2, 4 and 15

#### Scenario: Truth test on a fraction
- **WHEN** a program evaluates `If h OR g` with `g=0` and `If h AND g` with `h=0.5`, `g=0.5`
- **THEN** `If h OR g` is false for `h=0.5` and true for `h=-0.5`, and `If h AND g` is false

#### Scenario: Shifts keep the fraction
- **WHEN** a program evaluates `x LSR 1` with `x=5`, `q LSL 1` and `q ASR 1` with `q=1.5` under a Quick destination
- **THEN** it gets 2.5, 3 and 0.75

### Requirement: A negative whole constant under a Quick type is the Quick of its value
A whole-number constant read under a Quick type so far (`On`, a `#` constant, a number in a sum or product) SHALL be the Quick whose integer part is the value and whose fraction is 0, for a negative value as for a positive one. A number outside -32768..32767 SHALL stay a Long. A minus sign before a literal or constant is not affected. A default-typed flag set to `On` and toggled with `NOT` SHALL give the same truth values as before.

#### Scenario: Negative constants
- **WHEN** a program evaluates `q.q=On`, `q=#c` with `#c=-3`, `q=1+On`, `q=0.5+#c`, `q=#c*0.5` and `q=#e` with `#e=-32768`
- **THEN** it gets -1, -3, 0, -2.5, -1.5 and -32768

#### Scenario: Unchanged
- **WHEN** a program evaluates `q=-3`, `q=-#d` with `#d=3`, `q=#g` with `#g=32767` and `q=0.25+#d`
- **THEN** it gets -3, -3, 32767 and 3.25

#### Scenario: Flag toggle with On
- **WHEN** a program sets `flag=On` and then evaluates `flag=NOT flag`, once and twice
- **THEN** `If flag` is false after one `NOT` and true after two

### Requirement: The type and format of an operation do not depend on the order of its operands
The compiler SHALL give each operation its type and its format (whole number, 48.16, Float) from its operator and its operands' types, never from the order of its operands, the place of a subexpression in a chain or the destination. The values in both orders SHALL agree unless a Long or 48.16 intermediate wraps. The rule SHALL be the same in AB3 mode.

#### Scenario: Base plus scaled Quick
- **WHEN** a program evaluates `adr.l=base+q*4` and `adr2.l=q*4+base` with `base.l=2097152`, `q=1.5`
- **THEN** adr and adr2 are both 2097158

#### Scenario: Chain of Words and a Quick under a Word destination
- **WHEN** a program evaluates `x.w=w+v+q*2` and `y.w=q*2+w+v` with `q=1.5`, `w=3`, `v=4`
- **THEN** x and y are both 10

#### Scenario: Comparison of a chain
- **WHEN** a program evaluates `If l+q*2>12` and `If q*2+l>12` with `l=10`, `q=1.5`
- **THEN** both conditions are true

#### Scenario: Chain of a Long and Quicks
- **WHEN** a program evaluates `r.l=l+q+p` and `r.l=q+p+l` with `l=10`, `q=1.5`, `p=2.75`
- **THEN** both give 14

#### Scenario: Bit operator, shift and Not of a mixed chain
- **WHEN** a program evaluates `r.l=(l+q+p) AND 255` and `r.l=(q+p+l) AND 255`, `r.l=(l+q+p) LSL 1` and `r.l=(q+p+l) LSL 1`, `r.l=Not (l+q+p)` and `r.l=Not (q+p+l)` with `l=10`, `q=1.5`, `p=1.5`
- **THEN** they give 13 and 13, 26 and 26, -14 and -14

#### Scenario: A Float in the chain
- **WHEN** a program evaluates `r.l=l+q+f` and `r.l=f+q+l` with `l=10`, `q=1.5`, `f.f=0.5`
- **THEN** both give 12

#### Scenario: Overflow of a Word sum in both orders
- **WHEN** a program executes `NPrint w+v+q` and `NPrint q+w+v` with `w=20000`, `v=20000`, `q=0.5`
- **THEN** both print 40000.5 (before: -25535.5)

#### Scenario: The limit: an intermediate leaves its format
- **WHEN** a program evaluates `x.q=q*q2*r` and `x.q=r*q*q2` with `q=300`, `q2=300`, `r=0.25`
- **THEN** both give 22500 (before: 6116 and 22500); only a 48.16 intermediate beyond 48 bits wraps

#### Scenario: AB3 mode
- **WHEN** an AB3 source evaluates `r.l=(l+q+p) AND 255` and `r.l=(q+p+l) AND 255` with `l=10`, `q=1.5`, `p=1.5`
- **THEN** both give 13, as in blitz2

### Requirement: The left operand of a comparison is compared with its own value whatever its shape
The left operand of a comparison SHALL be typed by its own operands, not by the type the expression is wanted in, also when it is an expression, a negation or a constant, and the comparison SHALL be exact for the two operand types. A whole-number operation inside the operands of a comparison SHALL be computed at least as a Long.

#### Scenario: Compound left operand with a Quick
- **WHEN** a program evaluates `r.l=(q*2>2.4)` with `q=1.25`
- **THEN** r is -1

#### Scenario: Sum of Quicks on the left
- **WHEN** a program evaluates `r.l=(q+q>2.4)` with `q=1.25`
- **THEN** r is -1

#### Scenario: Negated Quick on the left
- **WHEN** a program evaluates `r.l=(-q<-1.25)` with `q=1.5`
- **THEN** r is -1

#### Scenario: Long constant on the left under Float
- **WHEN** a program evaluates `rf.f=(100000001>l3)` with `l3.l=100000000`
- **THEN** rf is -1 (today 0)

#### Scenario: Long sum on the left under a Quick destination
- **WHEN** a program evaluates `rq.q=(l1+1>40000)` with `l1.l=40000`
- **THEN** rq is -1 (today 0)

#### Scenario: Whole-number sums and products on the left keep their values
- **WHEN** a program evaluates `r.l=(w+v>c)` and `r.l=(w-(-v)>c)` with `w=20000`, `v=20000`, `c=0`, `r.l=(q*1000>50000)` with `q=100`, and `rb.b=(b1+b2>150)` with `b1.b=100`, `b2.b=100`
- **THEN** r is -1 and -1, r is -1 and rb is -1

#### Scenario: A whole-number sum on the left under a Word type is compared as a Long
- **WHEN** a program evaluates `rw.w=(w+v>c)` and `If w+v>c` with `w=20000`, `v=20000`, `c=0`
- **THEN** rw is -1 and the condition is true (the comparison's common format is at least Long; today and in the original the Word sum overflows: 0 and false)

### Requirement: A Quick keeps its fraction when nothing asks for a whole number
When no destination, parameter or operand asks for a whole-number type, an expression with a Quick operand SHALL give the Quick value with its fraction.

#### Scenario: Constants plus a Quick in Print
- **WHEN** a program executes `NPrint 1+1+1+q` with `q=1.5`
- **THEN** it prints 4.5

#### Scenario: Word sums and products beside a Quick
- **WHEN** a program executes `NPrint w+v+q`, `NPrint q+w+v` and `NPrint w*v+q` with `q=1.5`, `w=3`, `v=4`
- **THEN** it prints 8.5, 8.5 and 13.5

### Requirement: A Quick used as a whole number keeps working
Booleans in Quicks, bit operators and `Not` on Quicks SHALL give today's values: a Quick operand of a bit operator or `Not` is rounded down once where the operator takes it; a comparison's boolean in arithmetic is a whole number (-1 or 0). A shift of a Quick keeps its fraction bits (requirement "A shift keeps the type of its left operand").

#### Scenario: Flags and masks
- **WHEN** a program evaluates `h=Not h` with `h=-1`, `If (q AND 1)=1` with `q=3` and with `q=1.5`, `x.w=(flag=-1)*5` with `flag=-1`, `r.l=x-(a>b)` with `x=10`, `a=2`, `b=1`, and `If q Mod 2=1` with `q=7`
- **THEN** it gets 0, true, true, -5, 11 and true, as today

#### Scenario: Shifts of a Quick under a Long
- **WHEN** a program evaluates `r.l=q LSL 2` and `r.l=q ASL 4` with `q=1.5`
- **THEN** it gets 6 and 24 (before: 4 and 16, the Quick rounded down before the shift)

#### Scenario: A boolean times a Long
- **WHEN** a program executes `NPrint l*(a>b)` and `NPrint (a>b)*100000` with `l.l=100000`, `a=2`, `b=1`
- **THEN** both print -100000

#### Scenario: A 48.16 operand of a bit operator or shift
- **WHEN** a program evaluates `r.l=(q+40000) AND b` with `q=1.5`, `b.b=3`, and `r.l=(l+q) LSL 1` with `l.l=100000`, `q=1.5`
- **THEN** it gets 1 and 200003 (before: 200002; the shift in 48.16)

#### Scenario: A Long and a Quick under AND in both orders
- **WHEN** a program evaluates `If q AND l` and `If l AND q` with `l.l=65536`, `q=-1`
- **THEN** both conditions are true

### Requirement: Bit operators take the whole part of a fraction
`AND`, `OR`, `EOR`, `NOT`, `&`, `|` and `BitTst`, `BitSet`, `BitClr`, `BitChg` (either operand, the bit number too) SHALL accept a Quick operand or a constant with a point or a fraction on either side, under every wanted type, also a Float destination or parameter, and in an index, with its fraction cut (the whole part rounded down, as for a Quick under a Quick type so far). A constant with a point that is a Quick by the requirement "A constant with a point is read by its operands" (a constant expression of such constants too; the user: "Ja, auch Ausdrücke (Recommended)") SHALL be taken as a Quick variable of its value (the user: "Wie Quick-Variable. ABER: Wenn der Nachkommateil nicht 0 ist, dann soll eine Warnung ausgegeben werden"; for the bit-number operators: "Ja, mach beides so"); where the fraction it loses is not 0 the compiler SHALL give the warning `constfrac` (compiler/warnings). Where its whole part is beyond the Long range it SHALL be the low 32 bits of that whole part, as the variable form takes it, with `constfrac` where a fraction is cut and, where it is a decimal calculation with a point that loses its bits beyond 32 as well, `decwrap` (compiler/warnings, "A decimal constant that wraps to 32 bits warns"; the user, 2026-12-10, "#1350 warnings": "Zu 1 und 2: Wie empfohlen"); a constant of Quick class whose 48.16 value wraps to -2^47 (`0.5 LSL 48`) SHALL be 0, the low 32 bits of -2^47, without a warning (the user, 2026-12-10, #1350, option (a): the constant form computes as the variable form instead of being refused). A constant that is a Float by that requirement (`0.1`, `30000.3`) and a Float variable SHALL be refused as before. The operands of a comparison that is an operand do not count, as its result is a whole boolean.

#### Scenario: A constant with a point in a comparison under a Float destination
- **WHEN** a program evaluates `rf.f=vw AND (vq>0.5)`, `rf.f=(0.5<vq) AND (1.5>vq)`, `rf.f=NOT (vq>0.5)` and `rf.f=vw AND (vq+0.5)` with `vw.w=3`, `vq.q=2.75`
- **THEN** rf is 3.0, 0.0, 0.0 and 3.0 (the Quick 3.25 cut to 3), as with a Quick variable in place of 0.5 (before: the fourth gave "Illegal Operator for Type", as in the original), and none gives `constfrac`: the 0.5 is not an operand of the operator

#### Scenario: A constant with a fraction as an operand under a Float destination
- **WHEN** a program evaluates `rf.f=vw AND 1.5` and `rf.f=Not 1.5` with `vw.w=3`
- **THEN** rf is 1.0 and -2.0 (before and in the original: "Illegal Operator for Type"), each line with the warning `constfrac`

#### Scenario: Both sides
- **WHEN** a program evaluates `rb.b=b AND 1.5`, `rb.b=1.5 AND b` and `rb.b=b AND 1` with `b.b=3`
- **THEN** all three give 1; the first two give `constfrac`, the third does not

#### Scenario: Other types and constants
- **WHEN** a program evaluates `x.w=w OR 2.5` with `w.w=4`, `r.l=2.5 EOR l` with `l.l=7`, `r.l=b AND -1.5` with `b.b=7`, `NPrint b AND 2.0` with `b.b=3` and `rb.b=Not 1.5`
- **THEN** it gets 6, 5, 6, 2 and -2, each but `b AND 2.0` with `constfrac` (a fraction of 0 is not cut)

#### Scenario: Constants only
- **WHEN** a program evaluates `rb.b=1.5 AND 3`, `NPrint 1.5 AND 3` and `r.l=(1.5 AND 3)+b` with `b.b=1`
- **THEN** it gets 1, 1 and 2, as `b AND 1.5` takes the fraction, each line with `constfrac`

#### Scenario: A bit number with a point
- **WHEN** a program evaluates `rl.l=a BitSet 1.5`, `rl.l=5 BitSet 1.5` and `rl.l=a BitSet qh` with `a.w=5`, `qh=1.5`, and `rl.l=5 BitTst 2.5`, `rl.l=5 BitClr 2.5`, `rl.l=5 BitChg 1.5` and `rl.l=1.5 BitSet 1`
- **THEN** rl is 7 three times (bit 1 set: the folded constant form gives the value of the variable form), then -1, 1, 7 and 3; each line with a constant with a fraction gives `constfrac`, the line with `qh` does not

#### Scenario: A constant whose whole part is beyond the Long range
- **WHEN** a program evaluates `r.l=l AND (1073741824.5*4.5)`, `r2.l=l AND (30000.5*30000.5*30000.5)`, `r3.l=Not ($80000000-1.5)`, `r4.l=l AND (0.5 LSL 48)` and `rf.f=l AND (30000.5*30000.5*30000.5)` with `l.l=-1`, and `If l AND (1073741824.5*4.5) Then c.l=1`
- **THEN** r is 536870914 (4831838210 modulo 2^32), r2 is -1109367452, r3 is -2147483647, r4 is 0, rf is the Float of -1109367452 and c is 1, the values of the variable forms (`l AND (q*q*q)` with `q.q=30000.5`, `Not (a*b*c-d)` with -32768, -32768, -2 and 1.5, `l AND (h LSL s)` with `h.q=0.5`, `s.l=48`); each line but the fourth gives `constfrac`; the lines with `1073741824.5*4.5`, `30000.5*30000.5*30000.5` and `$80000000-1.5` give `decwrap` as well (the last one with a `$` number: the user's decision of 2026-12-11), the fourth does not (before: each "Illegal Operator for Type"; the originals refuse them, blitz2 1.95 with "Numeric Over Flow" for `1073741824.5`)

#### Scenario: Later index
- **WHEN** a program compiled with and without runtime error checking contains `ja(1,vq AND 1.5)` with `vq.q=3`
- **THEN** it compiles and reads `ja(1,1)` in both builds

#### Scenario: Float variable
- **WHEN** a program contains `r.l=l AND f` with `f.f=1.5`, or `rb.b=Not 0.1` (a constant that is a Float)
- **THEN** compiling it gives "Illegal Operator for Type", as before

### Requirement: A shift count is a whole number
The count of `LSL`, `ASL`, `LSR` and `ASR` SHALL be whole: a Byte, Word, Long or Quick value (a Quick its whole part, rounded down), a Float refused. A constant with a point, or a constant expression that has a point, that is a Quick by the requirement "A constant with a point is read by its operands" SHALL be taken as a Quick variable of its value: its whole part, rounded down, and where the fraction is not 0 the warning `constfrac`. A constant count whose whole part is beyond the Long range SHALL be the Long of the low 32 bits of that whole part, as the variable form takes it, with `constfrac` where a fraction is cut, and SHALL then be taken as a whole count of that value (`l LSL 536870914`): the 68000 shifts by it modulo 64, and with runtime error and overflow checking on a count beyond the Word range stops with "OverFlow Error" at its conversion, as `l LSL 40000`, a Long variable of that value and the variable form do; a constant count of Quick class whose 48.16 value wraps to -2^47 SHALL be 0 (the user, 2026-12-10, #1350, option (a): the constant form computes as the variable form instead of being refused). The bit number of `BitTst`, `BitSet`, `BitClr` and `BitChg` SHALL be taken in the same way. A count that is a Float by that requirement (`0.1`) SHALL be refused ("Illegal Operator for Type"; the user: "(a) ablehnen"). A count that is not constant and has a constant with a point in it SHALL be a Quick expression, also under a Float destination, rounded down at run time, without a warning (the user: "Ja, Quick, zur Laufzeit abgerundet (Recommended)"). A constant with a point as the shifted operand SHALL be a Quick of its value and be shifted with its fraction bits, also where the destination is a Float; where it is a Float by that requirement it is refused. Such a constant left shift whose value is beyond -(2^47-1) to 2^47-1 (`0.5 LSL 48`, 2^47, its 48.16 value wrapped to -2^47; `1.5 LSL 47`, wrapped to -2^46) used as a value, under a Byte, Word, Long, Quick or Float destination, in `NPrint`, as a typed parameter or as an operand of arithmetic, SHALL have the value of its variable form (`h LSL 48` with `h.q=0.5`: its 48.16 value wrapped) and SHALL give the warning `shiftwrap` (#1364, a bug of the port; the user, 2026-12-10, "#1364: a warning and the variable form's value, not an error": "Es sollte eine Warnung werden mit Kappung. Also Option (b) mit Compiler-Warnung", for `1.5 LSL 47` "Wie 1"; 2026-12-11, "#1364 after the rework: shiftwrap, the wrap, a negated shift": "Zu 1: shiftwrap ist OK / Zu 2: So lassen wie es umgesetzt ist"), also under minus signs, as `-(h LSL 48)` (`-(0.5 LSL 48)` -2^47, its negation wrapped again; `-(1.5 LSL 47)` 2^46; the same decision: "Zu 3: Beheben"); as a bit operand or a count `0.5 LSL 48` is 0 (above).

#### Scenario: A constant with a point as count
- **WHEN** a program executes `NPrint b LSL 2.0`, `NPrint b LSL 1.5` and `x.w=x LSL 2.0` with `b.b=3`, `x.w=3` and evaluates `rq.q=3 LSL 2.5`
- **THEN** it prints 12 and 6, x is 12 and rq is 12, the same as with a Quick variable in the place of the count, and `b LSL 1.5` and `3 LSL 2.5` give `constfrac` (before: "Illegal Operator for Type"; the original compiles it under a Byte or a Quick destination)

#### Scenario: A constant expression as count
- **WHEN** a program evaluates `r.l=l ASR (3/1.5)`, `r2.l=l ASR (3/2.0)` and `r.l=l LSL -(40000=1.5)` with `l.l=100000`
- **THEN** r is 25000, r2 is 50000 (the count 1.5 rounded down to 1, with `constfrac`; before: "Illegal Operator for Type", as in the original) and r is 100000

#### Scenario: A constant count beyond the Long range
- **WHEN** a program evaluates `r.l=l LSL (1073741824.5*4.5)`, `r2.l=l LSL (32767.5*32767.5*4.5)` and `r3.l=m LSR (0.5 LSL 48)` with `l.l=1`, `m.l=-1`
- **THEN** r is 4 (the count 536870914, as `l LSL k` with `k.l=536870914`), r2 is 2, the value of `l LSL (a*b*c)` with `a.q=32767.5`, `b.q=32767.5`, `c.q=4.5`, and r3 is -1 (the count 0); the first two lines give `constfrac` and `decwrap` (before: each "Illegal Operator for Type")

#### Scenario: A constant count beyond the Long range with overflow checking
- **WHEN** a program compiled with runtime error checking and overflow checking evaluates `r.l=l LSL (1073741824.5*4.5)` or `r.l=l BitSet (1073741824.5*4.5)`, and `r2.l=l LSL (1073741824.5*4.5-536870912)` with `l.l=1`
- **THEN** the first two stop with "OverFlow Error", as `r.l=l LSL k` with `k.l=536870914` and `r.l=l LSL 40000`; r2 is 4 (the count 2); without overflow checking r is 4

#### Scenario: A constant that is a Float as count
- **WHEN** a program contains `NPrint b LSL 0.1`
- **THEN** compiling it gives "Illegal Operator for Type"

#### Scenario: A constant with a point as the shifted operand
- **WHEN** a program evaluates `rb.b=1.5 LSL 2`, `r.l=1.5 LSL 2`, `NPrint 1.5 LSR 1`, `NPrint 2.0 LSL 1` and `NPrint 1.5 LSL qh` with `qh=2.5`
- **THEN** it gets 6, 6 (before: 4), .75, 4 and 6, none with `constfrac` (a shifted operand keeps its fraction bits)

#### Scenario: A constant shift beyond the 48.16 range as a value
- **WHEN** a program compiled with and without runtime error checking and overflow checking evaluates `r.l=0.5 LSL 48`, `q.q=0.5 LSL 48`, `f.f=0.5 LSL 48`, `NPrint 0.5 LSL 48` and `r.l=l+(0.5 LSL 48)` with `l.l=1`, and the same with `1.5 LSL 47`
- **THEN** r is 0, q 0, f -2^47 (`1.5 LSL 47`: -2^46), NPrint prints -1.407374E+14 (-7.036874E+13) and the sum is 1, each the value of the variable form, without an error, and each line gives `shiftwrap` (before: `0.5 LSL 48` was refused, "Illegal Operator for Type"; `1.5 LSL 47` gave no warning but under a Quick destination); `f.f=0.5 LSL 47` is 2^46 without a warning and `r.l=l AND (0.5 LSL 48)` 0 with `l.l=-1`, as before

#### Scenario: A negated constant shift beyond the 48.16 range
- **WHEN** a program compiled with and without runtime error checking and overflow checking evaluates `r.l=-(0.5 LSL 48)`, `q.q=-(0.5 LSL 48)`, `f.f=-(0.5 LSL 48)`, `NPrint -(0.5 LSL 48)` and `r.l=l+(-(0.5 LSL 48))` with `l.l=1`, and the same with `-(1.5 LSL 47)`
- **THEN** r is 0, q 0, f -2^47 (`-(1.5 LSL 47)`: 2^46), NPrint prints -1.407374E+14 (7.036874E+13) and the sum is 1, each the value of the variable form (`-(h LSL 48)` with `h.q=0.5`), and each line gives `shiftwrap` (before: `-(0.5 LSL 48)` was "Numeric Over Flow")

#### Scenario: A count with a constant with a point in it
- **WHEN** a program evaluates `rf.f=q LSR (1.5*q)` and `rq.q=q LSR (1.5*q)` with `q=1.5`
- **THEN** rf is 0.375 and rq is 0.375 (the count 2.25 rounded down to 2 at run time, as `q LSR (qh*q)` with `qh=1.5`), no line gives `constfrac`, and neither is refused (before: the first gave "Illegal Operator for Type")

#### Scenario: Quick variables as count
- **WHEN** a program executes `NPrint x LSL q2`, `NPrint x LSL qh` and `NPrint x LSL qn` with `x.w=3`, `q2=2.0`, `qh=2.5`, `qn=2.99`
- **THEN** it prints 12, 12 and 12

#### Scenario: A Quick count beside a whole or Quick left operand
- **WHEN** a program executes `NPrint x LSR qh` with `x.w=3`, `qh=2.5` and evaluates `rl.l=q LSL qh` with `q=1.5`
- **THEN** it prints 0 (before: .75) and rl is 6 (before: 4)

### Requirement: A 48.16 division by 0 gives the largest value of the wanted type
A 48.16 division (every `/` of Quick class) by a run-time 0 SHALL give the largest value in the format of the wanted type with the dividend's sign (+ for a dividend 0): a Quick $7FFFFFFF ($80000001), a Word 32767, a Byte 127, a Long or no wanted type $7FFFFFFF, as `lqdiv`; the operands of a comparison have no wanted type. The program SHALL go on; with runtime error checking "Division by Zero" SHALL be reported.

#### Scenario: 48.16 division by zero without a wanted Long
- **WHEN** a program executes `NPrint l/q` with `l.l=-100`, `q=0`
- **THEN** it prints -2147483647, as today

#### Scenario: 48.16 division by zero under a Quick, Word or Byte destination
- **WHEN** a program evaluates `x.q=l/q`, `x.w=l/q` and `x.b=l/q` with `l.l=100`, `q=0`
- **THEN** x is $7FFFFFFF, 32767 and 127 (the original: $7FFFFFFF, -1 and -1, the low word and byte of $7FFFFFFF)

#### Scenario: A negative dividend
- **WHEN** a program evaluates `y.q=q/p` with `q=-1`, `p=0` and executes `For a.q=1 To 0 Step -1/s` with `s.w=0`
- **THEN** y is $80000001 (the original: $7FFFFFFF) and the loop's body runs once (the original: no time)

### Requirement: The destination does not change the computation
The compiler SHALL type and compute every operation from its operator and its operands only. A destination, a parameter type or an index SHALL only convert the finished value, except for the named exceptions: the shift exception and its left-shift wrap, the whole-division exception and the top operation under a Float destination (their requirements below).

#### Scenario: The same quotient without an exception
- **WHEN** a program evaluates `z.l=(7/2)*2`, `r.w=7/2` and executes `NPrint 7/2*2`
- **THEN** z is 6, r is 3 and it prints 6

#### Scenario: A whole-number Quick under a Long and without a destination
- **WHEN** a program with a default-typed `i=300` evaluates `r.l=i*300` and executes `NPrint i*300`
- **THEN** r is 90000 and it prints 90000 (before: 90000 and 24464)

### Requirement: Only the named exceptions depend on the destination
The exceptions named in the requirement "The destination does not change the computation" SHALL be the only ways in which a destination changes the computation inside an expression. A Quick or Float parameter SHALL take them like a destination of its type. Each place where one of them gives another type or conversion than the other rules SHALL give its warning (compiler/warnings).

#### Scenario: An exception and no exception
- **WHEN** a program evaluates `x.q=w/9` and `r.l=w/9` with `w.w=200`
- **THEN** x is 22.2222 with the warning `divfrac`, and r is 22 without a warning

#### Scenario: Typed parameters
- **WHEN** a program with `Statement pq{x.q}` and `Statement pf{x.f}` calls `pq{1/16}`, `pq{1 LSL 16}` and `pf{q/100}` with `q=20.875`
- **THEN** pq gets 0.0625 and 0, and pf gets 0.20875, as the original

### Requirement: A whole-number operation is one step wider than its operands
An operation on two whole operands SHALL be computed one step wider than the wider of them: Byte to Word, Word to Long, Long stays Long; the unary minus and `NOT` of a whole operand SHALL be one step wider than the operand, and `NOT` of a Quick a Long. Its value SHALL therefore be the exact value for `+`, `-` and `*` up to a Word operand, and the exact value modulo 2^32 for a Long.

#### Scenario: Byte and Word sums without a narrow destination
- **WHEN** a program executes `NPrint b+c` with `b.b=100`, `c.b=100` and `NPrint w+v` with `w.w=20000`, `v.w=20000`
- **THEN** it prints 200 and 40000 (before: 200 and -25536)

#### Scenario: A narrow destination wraps the exact value
- **WHEN** a program evaluates `x.b=b+c` and `y.w=w+v` with the same values
- **THEN** x is -56 and y is -25536

#### Scenario: Unary minus is one step wider
- **WHEN** a program executes `NPrint -q` and evaluates `x.q=-q` with `q=-32768`
- **THEN** it prints 32768 and x is $7FFFFFFF (before: -32768 and -32768)

#### Scenario: NOT is one step wider
- **WHEN** a program executes `NPrint (Not b) LSR 1` with `b.b=0`, `NPrint (Not w) LSR 1` with `w.w=0` and evaluates `x.w=(Not w) LSR 1`
- **THEN** it prints 2147483647 twice (the shift as a Long, #1244) and x is -1

#### Scenario: A Long result wraps
- **WHEN** a program evaluates `r.l=l*l` with `l.l=100000`
- **THEN** r is 1410065408

### Requirement: An operation with a Quick is computed in 48.16
An operation with a Quick operand and a whole or Quick operand SHALL convert both to 48.16 and compute the exact result there; a product or quotient SHALL be cut down to 1/65536. A 48.16 value SHALL wrap beyond 48 integer bits. The exception: the result of a `+`/`-` chain and of a minus sign of Quick class converted to a Quick SHALL wrap in 16.16 (requirement "A + or - chain converted to a Quick wraps"; `-q` of -32768 is -32768, as `0-q`).

#### Scenario: Quick sums and products beyond the Quick range
- **WHEN** a program executes `NPrint q+20000` with `q=20000` and evaluates `x.q=q*p*r` and `y.q=r*q*p` with `q=300`, `p=300`, `r=0.25`
- **THEN** it prints 40000, and x and y are both 22500 (before: -25536, 6116 and 22500)

#### Scenario: The cut of a product under a Long
- **WHEN** a program evaluates `r.l=q*p` with `q=-0.5`, `p=1/65536`
- **THEN** r is -1

### Requirement: An operation with a Float is computed in Float
An operation with a Float operand SHALL convert the other operand to Float (a Quick or 48.16 value with its fraction) and compute in Float; `^` SHALL always compute in Float.

#### Scenario: A Quick and a Float
- **WHEN** a program evaluates `r.l=q+f` with `q=1.5`, `f.f=0.5`
- **THEN** r is 2

#### Scenario: A Quick quotient below the top before a Float
- **WHEN** a program evaluates `x.f=q/100+f` with `q=20.875`, `f.f=0`
- **THEN** x is 0.2087402 (the 48.16 quotient; before: 0.20875)

### Requirement: A whole constant takes its smallest type
A constant written without a point SHALL be a Byte from -128 to 127, a Word from -32768 to 32767, else a Long; `DEFTYPE` SHALL NOT change it. A `$` or `%` constant SHALL be whole. A minus before a constant SHALL be the unary minus, one step wider (`-8` a Word). A whole constant beyond the Long range SHALL be read as requirements "A whole constant beyond the Long range beside a Quick is a 48.16 constant" and "A lone decimal whole literal beyond the Long range is read as its decimal calculation" say.

#### Scenario: Constants in a sum
- **WHEN** a program executes `NPrint 100+100` and `NPrint 20000+20000`
- **THEN** it prints 200 and 40000

#### Scenario: A negated constant
- **WHEN** a program executes `NPrint -8 LSR 1`
- **THEN** it prints 2147483644, as the original (`-8` a Word, shifted as a Long; before: 32764)

#### Scenario: DEFTYPE has no influence
- **WHEN** a program with `DEFTYPE .f` evaluates `x.l=7/2`
- **THEN** x is 3

### Requirement: A constant with a point is read by its operands
A constant with a point or an exponent SHALL be read by its operands. Beside a whole operand (a Byte, Word or Long value) in a comparison (`=`, `<>`, `<`, `>`, `<=`, `>=`, and the `Case` of a `Select`), a constant whose value is whole and lies from -(2^47-1) to 2^47-1 SHALL be the whole constant of that value (`w=36864.0` compares as `w=36864`, `3.6864E4` as `36864`, `l=4294967294.0` as `l=4294967294`), and so SHALL a calculation of decimal numbers with a point (literals with a point or an exponent, decimal whole literals and decimal `#` constants; no number written with `$` or `%`, no `Pi`; the operators `+`, `-`, `*`, `/`, `Mod` and the minus sign) whose exact value after the fold has the denominator 1 (`w=36864.0+0`, `w=73728.0/2` and `w=36863.5+0.5` compare as `w=36864`). `=`, `<>` and `Case` then take the bit pattern of the width as D-057 says: of a Byte or Word value as the requirements "A whole constant from 128 to 255 compared with a Byte variable is the byte it stands for" and "A whole constant from 32768 to 65535 compared with a Word variable is the word it stands for" say, beside a Long a value from 2147483648 to 4294967295 as the Long of its bit pattern (requirement "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value"), and a value outside the unsigned range of the width SHALL be compared exactly (`=` and `Case` never match, `<>` is always true); each such constant read as a bit pattern gives the warning of requirement "A decimal constant compared as a bit pattern warns" of `compiler/warnings`. `<`, `>`, `<=` and `>=` stay mathematical, comparing the value without a Float (`w<36864.0` is true for every word, as `w<36864`). Everywhere else (arithmetic, assignments, a Quick or Float operand, a constant that is not whole), except where requirements "A whole number written with a point is its whole value where a whole value is taken" and "A decimal calculation with a point whose exact value is whole keeps its low 32 bits where a whole value is needed" take its whole value, a constant with a point SHALL never be whole: it SHALL be a Quick when its value is exact in 16.16 or when a Quick is the other operand of the same operator, also with a unary minus before the constant; else the Float of the written value. Read as a Quick, it SHALL be its written value read from its digits, the magnitude cut down to 1/65536, a minus before it an operator (the original cuts its FFP value: kind F, #1250). A calculation and a value from 2147483648 up compared as a whole constant are task 3.6 of decimal-constant-intent (`#1334`), an intended deviation from the originals, which compare them as Floats and refuse a literal with a point from 8388608 up (the user: "`36863.5+0.5` ist doch `36864.0`? Also müsste sich das doch identisch verhalten?", "Ja, genau so meine ich das", "Ja, als Aufgabe 3.6 planen lassen. [...] Die kleineren Lücken kannst du gleich mit erledigen lassen.", D-057).

#### Scenario: A point and no fraction
- **WHEN** a program executes `NPrint 3/2.0` and `NPrint 7/2.0+0.5`
- **THEN** it prints 1.5 and 4 (before: 1 and 3.5; the original: 1 and 3; #1231)

#### Scenario: Beside a Quick
- **WHEN** a program evaluates `If q=0.1` with `q=0.1` and `x.q=(0.1=0.1)`, `y.q=(1.3<1.3)`
- **THEN** the condition is true, x is -1 and y is 0 (#1230)

#### Scenario: Under a unary minus and beyond the exact value
- **WHEN** a program evaluates `x.q=q+(-0.1)` with `q=3`, `y.q=q2+30000.3` with `q2=1` and executes `NPrint q3*(-0.3)` with `q3=157`
- **THEN** x is $0002E667, y is $75314CCC (before and in the original: $75314D00, the FFP value cut) and it prints -47.0981, as the original

#### Scenario: Beside whole numbers
- **WHEN** a program evaluates `r.l=l*0.5` with `l.l=-3`, `r2.l=l2*0.1` with `l2.l=100` and executes `NPrint l3*0.001` with `l3.l=1000000`
- **THEN** r is -2 (0.5 is exact: a Quick; before: -1), r2 is 10 and it prints 1000 (0.1 and 0.001 are not exact: Floats)

#### Scenario: Beside a Quick variable
- **WHEN** a program evaluates `x.q=q+0.1` with `q=1`
- **THEN** x is $00011999

#### Scenario: The written value, not the FFP value
- **WHEN** a program evaluates `x.q=30000.3`, `y.q=13333.2`, `z.q=128.1`, `w.q=q+32767.9999` with `q=0`, and reads `Data.q 30000.3` into `d.q`
- **THEN** x and d are $75304CCC, y is $34153333, z is $00801999 and w is $7FFFFFF9 (before: $75304D00, $34153340, $0080199A, and a Float operand for w)

#### Scenario: A whole value with a point beside a Word in a comparison
- **WHEN** a program evaluates `r.l=(w=36864.0)`, `r2.l=(w<36864.0)`, `r3.l=(w>=-32768.0)`, `r4.l=(w<40000.0)` and `r5.l=(w=3.6864E4)` with `w.w=$9000`
- **THEN** r is -1 (the whole constant 36864 as the bit pattern: `w=36864`), r2 is -1 (-28672 is less than 36864: `w<36864`), r3 is -1, r4 is -1 and r5 is -1; none is a Float comparison

#### Scenario: A whole value with a point beside a Byte or Long in a comparison
- **WHEN** a program evaluates `r.l=(a=144.0)`, `r2.l=(a<40000.0)` with `a.b=$90` and `r3.l=(l=100000.0)`, `r4.l=(l<100000.0)` with `l.l=100000`
- **THEN** r and r2 are -1, r3 is -1 (as `l=100000`) and r4 is 0 (as `l<100000`), both compared without a Float

#### Scenario: A value that is not whole, and arithmetic
- **WHEN** a program evaluates `r.l=(w=36864.5)` with `w.w=$9000` and `x.l=w+36864.0`
- **THEN** r is 0 (not whole: as before) and x is 8192: the constant keeps its value and is not whole in arithmetic

#### Scenario: A whole-valued calculation with a point beside a Word
- **WHEN** a program evaluates `r.l=(w=36864.0+0)`, `r2.l=(w=73728.0/2)`, `r3.l=(w=36864.0*1)`, `r4.l=(w<>36864.0+0)` and `r5.l=(w<36864.0*1)` with `w.w=-28672`, and executes `Select w` with the same `w` and the cases `Case 36864.0+0` and `Default`
- **THEN** r, r2 and r3 are -1, r4 is 0, r5 is -1 and it takes the case, as for `w=36864` (before: 0, 0, 0 and -1, compared as Floats; r5 and the case as now), and each equality and the case give `decpattern`

#### Scenario: A whole value with a point beside a Long from 2147483648 to 4294967295
- **WHEN** a program evaluates `r.l=(l=4294967294.0)`, `r2.l=(l=4294967293.5+0.5)` and `r3.l=(l<>4294967294.0)` with `l.l=-2`, `r4.l=(m=4294967294.5+0.5)` with `m.l=-1`, and executes `Select l` with `l.l=-2` and the cases `Case 4294967294.0` and `Default`, and `Select l` with the cases `Case 4294967293.5+0.5` and `Default`
- **THEN** r, r2 and r4 are -1, r3 is 0 and both `Select` take their case, as for `l=4294967294` (before: 0, 0, -1, 0 and `Default` twice), and each equality and case gives `decpattern`

#### Scenario: Outside the unsigned range and in an ordering comparison
- **WHEN** a program evaluates `r.l=(l=4294967296.0*1)` and `r2.l=(l<4294967296.0*1)` with `l.l=1`, and `r3.l=(w=73728.0+0)` with `w.w=8192`
- **THEN** r is 0, r2 is -1 and r3 is 0: compared exactly, without `decpattern`

#### Scenario: The exact value, not the Float
- **WHEN** a program evaluates `r.l=(l=16777217.0+0)` with `l.l=16777216` and `r2.l=(m=16777217.0+0)` with `m.l=16777217`
- **THEN** r is 0 and r2 is -1, the whole value 16777217 compared (before: compared as Floats, measured by task 3.6)

### Requirement: A constant with a point under a Quick destination saturates beyond the Quick range
A constant with a point whose value is beyond the Quick range and that is assigned to a Quick or passed as a `.q` parameter SHALL be the largest Quick of its sign: $7FFFFFFF, or $80000000 for a negated constant. A constant inside the range SHALL keep its value cut down to 1/65536. (`Data.q`: requirement "A Data.q value with a point is read in the Quick range".)

#### Scenario: Beyond the range
- **WHEN** a program evaluates `q1.q=40000.5`, `q2.q=32768.0` and `q3.q=-40000.5`
- **THEN** q1 and q2 are $7FFFFFFF and q3 is $80000000

#### Scenario: Just below the limit
- **WHEN** a program evaluates `q1.q=32767.9999` and `q2.q=32767.99998`
- **THEN** q1 is $7FFFFFF9 and q2 is $7FFFFFFE (before: $7FFFFFFF both, the FFP value 32768.0 clamped, #1070)

### Requirement: Only the Float reading of a constant takes its FFP value
A constant with a point SHALL be read from its digits in every reading but the Float one: as a Quick, as a 48.16 constant, in the test whether it is whole (the Byte sizing of a constant) and by `Data.q` and `Data.b` (#1250). Read as a Float it SHALL be the nearest FFP value of its decimal text, a lone constant as well as a constant inside an expression (not the FFP value the original's reader gives where that is the neighbour: a declared deviation, kind B). Inside a constant expression of Float class it is its exact written decimal value (requirement "A Float-class constant expression is computed with the written decimal values"), so `f.f=1.3` and `f.f=1.3+0` are equal.

#### Scenario: A Float keeps its FFP value
- **WHEN** a program evaluates `f.f=30000.3 : x.q=f` and `g.f=1.3`
- **THEN** f is the nearest FFP value of 30000.3 and x is $75304D00: the Float is read as a Float, the conversion is that of a Float; g is $A6666641, the nearest FFP value of 1.3 (the original's reader: $A6666741)

#### Scenario: Exact by its digits
- **WHEN** a program evaluates `r.l=w AND 0.0000152587890625` with `w.w=5` and `r2.l=l/0.0000152587890625` with `l.l=3`
- **THEN** the constant (1/65536, 16 fraction digits) is exact in 16.16, a Quick also beside a whole operand: r is 0 (its whole part 0) and r2 is 196608, computed in 48.16 (before: a Float, which `AND` refused; the original refuses the literal, #1239)

#### Scenario: Inside a Float-class constant expression
- **WHEN** a program evaluates `q.q=30000.3+0`
- **THEN** q is $75304CCC (300003/10 cut), not the FFP value of 30000.3 cut ($75304D00)

### Requirement: A Data.q value with a point is read in the Quick range
A `Data.q` value with a point SHALL be valid from -32768 up to below 32768 by its written value and SHALL be its written value cut down to 1/65536, a minus before it negating it; a value outside that range SHALL be "Bad Data", as in the original (#1250).

#### Scenario: Inside the range
- **WHEN** a program reads `Data.q 30000.3,32767.9999,-32767.9999,-32768.0` into `d.q`
- **THEN** d is $75304CCC, $7FFFFFF9, $80000007 and $80000000 in turn

#### Scenario: Outside the range
- **WHEN** a program contains `Data.q 32768.0`, another one `Data.q -32768.00001`, another one `Data.q 40000.5`
- **THEN** compiling each gives "Bad Data" at its line, as in the original

### Requirement: A constant with a point beyond the Quick range beside a Quick is a 48.16 constant
A constant with a point of 32768 or more, or of -32768 or less after a minus, that is an operand beside a Quick-class operand of `+`, `-`, `*`, `/` or `Mod`, an operand of a comparison with one, or a `Case` of a 48.16 `Select` SHALL be a 48.16 constant of its written value, the magnitude cut down to 1/65536 (an extension of the port, #1250; before and in the original a Float operand). Under a bit operator (`AND`, `OR`, `EOR`, `NOT`) and a shift it SHALL stay a Float.

#### Scenario: A constant with a point beyond the Quick range beside a Quick
- **WHEN** a program evaluates `r.l=q*100000.5` with `q=2` and `x.q=(q2+100000.3)-100000` with `q2=0.5`
- **THEN** r is 200001 and x is $0000CCCC (before: Float operands)

#### Scenario: Not under a bit operator
- **WHEN** a program contains `r.l=q AND 40000.5` with `q.q=1.5`
- **THEN** compiling it gives "Illegal Operator for Type" at its line: the constant is a Float, which `AND` refuses, as before and in the original

#### Scenario: A lone Quick compared with a constant with a point beyond the Quick range
- **WHEN** a program evaluates `If q<100000.5`, `If q>-32768.5` and `If q<2147483648.5` with `q.q=1`, and `If q>-2147483648.5` with `q=-1`
- **THEN** each condition is true (before: the low 32 bits of the 48.16 value were compared, #1317)

### Requirement: A whole constant beyond the Long range beside a Quick is a 48.16 constant
A whole constant from 2147483648 up to 2^47-1 SHALL be a 48.16 constant of its written value where it is an operand beside a Quick-class operand of `+`, `-`, `*`, `/` or `Mod`, an operand of a comparison with one, or a `Case` of a 48.16 `Select` (an extension of the port, #1250). A decimal calculation of whole constants beyond the Long range SHALL be a 48.16 constant by requirement "A decimal constant calculation beyond the Long range keeps its exact value"; a decimal constant beyond the Long range compared with a Byte, Word or Long SHALL be compared with its written value by requirement "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value".

#### Scenario: A whole constant beyond the Long range beside a Quick
- **WHEN** a program evaluates `r.l=q*5368709117` with `q=0.25`, `r2.l=q*2147483648` with `q=0.25`, and `If l*q2*65536=4294967296` with `l.l=65536`, `q2=1`
- **THEN** r is 1342177279, r2 is 536870912 (before: -536870912) and the condition is true (before and in the original: the constants wrap or are refused)

#### Scenario: A whole constant beyond the Long range as a Case of a 48.16 Select
- **WHEN** a program executes `Select lb*q+k` with `lb.l=2147483647`, `q=2.5`, `k.l=0` and the cases `Case 5368709117.5` and `Case 5368709117`
- **THEN** the first case is taken (before: the whole constant wraps to 1073741821)

#### Scenario: A lone Quick compared with a whole constant beyond the Long range
- **WHEN** a program evaluates `If q<2147483648`, `If q<4294967296`, `If q>-2147483649` and `If q<2147483648+0` with `q.q=1`
- **THEN** each condition is true (before and in the original: the constant's low 32 bits as a Long, #1318; `2147483648+0` since #1321), while `If q<#k` with `#k=2147483648` stays false (the Long of the bit pattern); `If l<2147483648` with `l.l=1` is true (#1327)

### Requirement: A lone decimal whole literal beyond the Long range is read as its decimal calculation
A whole literal written in decimal from 2147483648 up to 2^47-1, also under minus signs, SHALL be read as the decimal calculation of the same value (#1321) where no other requirement reads it: exact where no whole value is needed; modulo 65536 with `quickwrap` under a Quick destination; its low 32 bits with `decwrap` where a whole value is needed and as a `Data.l` value; `Data.f` takes it exact. Beyond ±(2^47-1) "Numeric Over Flow". Kind F, #1328 (the user: "Ich stimme zu", "Zu 2: OK", "C1-C5: OK", "Q0: OK").

#### Scenario: Where no whole value is needed
- **WHEN** a program executes `NPrint 2147483648`, `NPrint Str$(4294967296)`, `f.f=3000000000`, `g.f=h*2147483648` with `h.f=0.5`, `NPrint k+2147483648` with `k.l=1` and `If 4294967296 Then NPrint "t"`
- **THEN** it prints 2.147483E+9 and 4.294967E+9, f is 3E+9, g is 1.073741E+9, it prints 2.147483E+9 and t, the values of `2147483647+1` and `65536*65536` there (before: -2147483648, "Numeric Over Flow", -1.294967E+9, -1.073741E+9, -2147483647 and "Numeric Over Flow"; the originals: the Long of the low 32 bits)

#### Scenario: Comparisons that no other requirement reads
- **WHEN** a program evaluates `If g<2147483648` with `g.f=1`, and a source has `CNIF 2147483648>0` and `CNIF 4294967295=-1` around a line
- **THEN** the condition is true and the line is compiled, as for `2147483647+1`, and `CNIF 4294967295=-1` is false, the comparison being exact (before and in the originals: the Long -2147483648, so the first condition false and `CNIF 4294967295=-1` true); the user, 2026-12-11: "also exakter Vergleich. Option (a)"

#### Scenario: Under a Quick destination
- **WHEN** a program evaluates `q.q=2147483648`, `q2.q=4294967295` and `q3.q=10000000000`
- **THEN** q is 0, q2 is -1 and q3 is -7168, the whole number modulo 65536, and each line gives `quickwrap` (before: no warning for the first two, "Numeric Over Flow" for the third)

#### Scenario: A whole constant beyond the Long range where a Long is wanted
- **WHEN** a source evaluates `r.l=4294967295`, `l.l=2147483648`, `w.w=3000000000`, `r2.l=4294967296`, `r3.l=5368709117`, `r4.l=47244640255`, `b.b=4294967301`, defines `#c=4294967297` and `#k=2147483648`, calls a statement `s{p.l}` as `s{4294967296}`, has `Dc.l 3000000000`, `MOVE.l #4294967295,d0`, `Dim a.b(4294967299)` and evaluates `t.l=4294967296 LSR 1` and `u.l=k+4294967297` with `k.l=1`
- **THEN** r is -1, l is -2147483648, w is 24064, r2 is 0, r3 is 1073741821, r4 is -1, b is 5, #c is 1, #k is -2147483648, p is 0, the `Dc.l` value is -1294967296, the operand is -1, the array has the size of `Dim a.b(3)`, t is 0 and u is 2, and each line gives `decwrap` (before: the same values without a warning up to 4294967295, "Numeric Over Flow" from 4294967296; the originals: the same values without a warning where they accept the literal, "Numeric Over Flow" where the reading of a digit overflows, `reports/analysis.md` section 3)

#### Scenario: Data.l
- **WHEN** a program reads `Data.l 4294967301,2147483648,-2147483648` into Long variables
- **THEN** it reads 5, -2147483648 and -2147483648; the line gives `decwrap` once, for the first two values, and not for `-2147483648` (before: "Numeric Over Flow"; the original: the same values without a warning)

#### Scenario: Data.f
- **WHEN** a program reads `Data.f 3000000000,4294967296,-3000000000` into Float variables
- **THEN** it reads 3E+9, 4.294967E+9 and -3E+9, as `f.f=3000000000` and without a warning (before: the Float of the Long -1294967296 for the first, "Numeric Over Flow" for the second, by reading, probed by task 2.1; the originals: the Float of the low 32 bits); the user, 2026-12-11: "Q3: (a) für beide"

#### Scenario: The bit patterns of a Long stay
- **WHEN** a program evaluates `r.l=4294967295` and `r2.l=-2147483648`
- **THEN** r is -1 and r2 is -2147483648, as in the original; the first line gives `decwrap` (#1328), the second none

#### Scenario: The details of the reading
- **WHEN** a source has a whole literal written in decimal from 2147483648 up to 2^47-1 (also under minus signs) that requirements "A whole constant beyond the Long range beside a Quick is a 48.16 constant" and "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value" do not read
- **THEN** it is a 48.16 constant of its written value where requirement "A decimal constant calculation beyond the Long range keeps its exact value" makes the calculation one (`NPrint`, `Str$`, an untyped parameter, a Float destination or parameter, beside a Float, a comparison beside a Float and of two constants, also in a constant evaluation, a condition); its low 32 bits with `decwrap` where that requirement keeps the low 32 bits (a Byte, Word or Long destination or typed parameter, a `#` constant, `CNIF E`, `Dc`, `Dcb`, the inline assembler, `~E~`, an array index or size, a shift or bit operand, beside a whole value under a whole destination) and as a `Data.l` value; a value whose sign makes it fit the Long range (`-2147483648`, also in `Data.l`) is that Long without a warning; the originals take the low 32 bits as a Long without a warning and wrap 4294967296 and more silently or refuse it (the user, 2026-12-11, round `issues-2026-12`: "Ich stimme zu" for the whole uses, "Zu 2: OK" for a Quick destination, "Punkt 4, Option (b), C1-C5: OK" for the limit, #1248, `Data.l` and the new warnings; it replaces #1248's "Numeric Over Flow" from 4294967296 up to 2^47-1)

#### Scenario: Inside the Long range and patterns
- **WHEN** a source evaluates `r2.l=2147483647`, `r3.l=$FFFFFFFF` and `NPrint $FFFFFFFF`
- **THEN** r2 is 2147483647, r3 is -1 and it prints -1, as before, without a warning

#### Scenario: Beyond 48 bits
- **WHEN** a program contains `x.q=q+140737488355328`, another one `NPrint 140737488355328`, another one `r.l=-140737488355328`
- **THEN** compiling each gives "Numeric Over Flow" at its line, as before and in the originals

### Requirement: A number with a point or an exponent is read up to the range of a Float
A number written with a point or an exponent SHALL compile to its written value rounded to the nearest Float, whatever the number of its digits before and after the point; "Numeric Over Flow" SHALL be reported only when that value is above the largest Float, and a value below the smallest Float SHALL be 0. This holds for every such literal, also where the original's reader gives the neighbouring Float (`1.3`: $A6666641, the original $A6666741): a declared deviation, kind B, so that a lone literal and the same literal in a constant expression are equal. A literal that is exactly a Float (`1.5`, `.25`, `8388607.0`) is the same as in the original. An intended deviation from the original, which refuses a whole part or a fraction of 8388608 or more (kind F, #1239).

#### Scenario: A whole part of 2^23 and more
- **WHEN** a program evaluates `rf.f=8388608.0`, `rg.f=2147483647.0`, `rh.f=-2147483648.0` and `ri.f=9000000e1`
- **THEN** rf is 8388608, rg is 2^31 (`$80000060`), rh is -2^31 and ri is 90000000 (the original: "Numeric Over Flow" for each)

#### Scenario: A fraction of 8388608 and more
- **WHEN** a program evaluates `rf.f=3.14159265`, `rg.f=3.1415926535`, `rh.f=.123456789` and `ri.f=2.147483647e9`
- **THEN** rf and rg are `$C90FDB42`, rh is 0.123456789 rounded to the nearest Float and ri is 2^31 (the original: "Numeric Over Flow" for each)

#### Scenario: A whole part from 2^32
- **WHEN** a program evaluates `rf.f=4294967296.0` and `rg.f=5000000000.0`
- **THEN** rf is 2^32 (`$80000061`; before and in the original: 0, the whole part wrapped) and rg is 5000000000 (`$9502F961`; the original: "Numeric Over Flow")

#### Scenario: The largest Float and beyond
- **WHEN** a program contains `rf.f=9223371487098961920.0`, and another one `rg.f=10000000000000000000.0`
- **THEN** rf is the largest Float (`$FFFFFF7F`), and compiling the other gives "Numeric Over Flow" at its line

#### Scenario: A value between two Floats
- **WHEN** a program evaluates `rf.f=16777217.0` and `rg.f=l` with `l.l=16777217`
- **THEN** rf equals rg: a whole part above 2^24 is rounded as the conversion of a Long

#### Scenario: A fraction of 10 and more digits
- **WHEN** a program evaluates `rf.f=0.0000000001`
- **THEN** rf is 1e-10 rounded to the nearest Float (before and in the original: about 7.09e-10, the divisor 10^10 wrapped)

#### Scenario: Literals the original reads are unchanged
- **WHEN** a program contains `1.5`, `8388607.0` and `.25`
- **THEN** each compiles to the same FFP value as before this change

#### Scenario: A literal that is not exactly a Float
- **WHEN** a program evaluates `f.f=1.3` and `g.f=1.3+0`
- **THEN** f and g are both $A6666641 (before this change f was $A6666741, as the original); the other literals that are not exactly a Float (`0.1`, `1e10`, `1.0e5`, `32767.9999`) are their nearest Float, which can differ from the value before this change in the last bit

#### Scenario: A number without a point or an exponent
- **WHEN** a program contains `r.l=99999999999`, another one `r.l=999999999999999`
- **THEN** r is 1215752191, the low 32 bits of the written value, with `decwrap` (requirement "A lone decimal whole literal beyond the Long range is read as its decimal calculation"; before: "Numeric Over Flow"), and compiling the other, beyond 2^47-1, gives "Numeric Over Flow" at its line, as before

### Requirement: A whole division rounds towards zero
`/` of two whole operands SHALL give a whole number, rounded towards zero, whatever the destination.

#### Scenario: Negative and positive
- **WHEN** a program evaluates `r.l=-7/2`, `r2.l=i/2*2` with `i.l=7`, `x.q=(7/2=3)` and executes `NPrint 7/2`
- **THEN** r is -3, r2 is 6, x is -1 and it prints 3

#### Scenario: A Quick operand keeps the fraction
- **WHEN** a program evaluates `r.l=q/2*2` with `q=7` and `x.q=7.0/2`
- **THEN** r is 7 and x is 3.5

### Requirement: The whole-division exception under a Quick or Float destination
Under a Quick or Float destination, a `/` of two whole operands that is the whole expression or is reached from it only through `+`, `-`, `*`, `/` and the unary minus, at any depth, SHALL keep its fraction, for constants and variables alike: under a Quick a 48.16 quotient cut down, under a Float a quotient computed directly in Float. A whole `/` below any other operator, and under any other destination, SHALL stay whole.

#### Scenario: The top division
- **WHEN** a program evaluates `x.q=1/16`, `y.q=w/9` with `w.w=200` and `z.f=7/2`
- **THEN** x is 0.0625, y is 22.2222 ($001638E3) and z is 3.5

#### Scenario: Through + - *
- **WHEN** a program evaluates `x.q=15-(w/16)` with `w.w=117`, `y.q=1-(v/15)` with `v.w=70`, `z.f=(7/2)*2` and `u.q=2*(4/200)`
- **THEN** x is 7.6875, y is $FFFC5556 (-3.6667, as the original), z is 7 and u is $00000A3C (the original: $00000A3D, its quotient cut towards zero)

#### Scenario: Through a division and a unary minus
- **WHEN** a program with `a.w=7`, `b.w=2`, `c.w=2`, `d.w=1` evaluates `x.q=(a/b)/c`, `y.q=a/(d/b)`, `z.q=-(a/b)`, `fx.f=(a/b)/c`, `fy.f=a/(d/b)`, `fz.f=-(a/b)` and `r.l=(a/b)/c`
- **THEN** x and fx are 1.75, y and fy are 14, z and fz are -3.5, as the original, and r is 1

#### Scenario: Below another operator or another destination
- **WHEN** a program evaluates `x.q=(7/2=3)`, `y.q=(7/2) AND 3` and `z.l=(7/2)*2`
- **THEN** x is -1, y is 3 and z is 6

### Requirement: A whole division beside a Quick keeps its fraction
A `/` of two whole operands whose other operand at an arithmetic operator (`+ - * /`, `Mod`, `^`) or a comparison is of Quick class (a Quick variable, a subexpression with a Quick result, a constant with a point that is a Quick; not a Float) SHALL keep its fraction as a 48.16 quotient, under every destination, also when a unary minus stands between the `/` and that operator; at a bit operator or a shift it SHALL stay whole.

#### Scenario: Beside a Quick
- **WHEN** a program executes `NPrint q+w/2` and `NPrint w/2+q` with `q=0.5`, `w.w=3`, and evaluates `x.w=(q2+(w2/2))-2` with `q2=149.75`, `w2.w=135`
- **THEN** both print 2 and x is 215, as the original

#### Scenario: Other Quick-class neighbours and a Float
- **WHEN** a program with `q=0.25`, `n.w=2`, `w.w=3`, `d.w=2`, `f.f=0.5` executes `NPrint q+w/d`, `NPrint 0.5+w/2`, `NPrint (q*n)+w/2` and `NPrint f+w/2`
- **THEN** it prints 1.75, 2, 2 and 1.5

#### Scenario: Other operators
- **WHEN** a program evaluates `x.l=q AND w/2` with `q=5`, `w.w=-3` and executes `NPrint q2<w2/2` with `q2=1`, `w2.w=3`
- **THEN** x is 5 and it prints -1, as the original

#### Scenario: Through a unary minus
- **WHEN** a program executes `NPrint q+-(w/2)` with `q=0.5`, `w.w=3`
- **THEN** it prints -1

### Requirement: A whole division reached by two exceptions under a Float destination
Where the whole-division exception and a Quick-class neighbour both reach a whole `/` under a Float destination, its quotient SHALL be the Float quotient of the whole-division exception.

#### Scenario: Both exceptions
- **WHEN** a program evaluates `y.f=q+w/3` with `q=0.5`, `w.w=1`
- **THEN** y is 0.8333334, as the original

### Requirement: The top operation under a Float destination runs in Float
Under a Float destination the arithmetic operation (`+ - * /`, `Mod`, `^`) that is the whole expression SHALL be computed in Float when one of its operands is a Quick; its operands are converted to Float first, and a constant with a point there is read directly as the Float of its written value, not first as a Quick.

#### Scenario: Quick operands at the top
- **WHEN** a program evaluates `x.f=q/100` with `q=20.875`, `y.f=q2*0.002` with `q2=92` and `z.f=q3/q4` with `q3=17.5`, `q4=113.5`
- **THEN** x is 0.20875, y is 0.184 and z is 0.1541850, as the original

#### Scenario: A comparison or a unary minus at the top
- **WHEN** a program evaluates `x.f=(q=0.1)` with `q=0.1` and `y.f=-(q2/100)` with `q2=20.875`
- **THEN** x is -1 (1.95: 0) and y is -0.2087402 (1.95: -0.20875)

### Requirement: The conversion to a whole destination rounds down and wraps
The conversion of a Quick or 48.16 value to a Byte, Word or Long (an assignment, a parameter, an index) SHALL round down, and of a Float SHALL cut towards zero (as the original's `SPFix`); the result SHALL keep the low 8, 16 or 32 bits. A Float beyond the Long range SHALL be cut towards zero and wrap to its low 32 bits, not saturate as `SPFix`. A `Data.b` value with a point SHALL be cut towards zero as a Float.

#### Scenario: Negative fractions
- **WHEN** a program evaluates `r.l=-1.5`, `r1.l=-1.4`, `r2.l=f` with `f.f=-2.5`, `w2.w=q` with `q=-0.5` and `r3.l=v^n` with `v.f=-2.5`, `n.w=3`
- **THEN** r is -2 (an exact constant: a Quick; before: -1), r1 is -1 (a Float), r2 is -2, w2 is -1 and r3 is -15

#### Scenario: A quotient at the top
- **WHEN** a program evaluates `r.l=q/2`, `x.w=q/2` with `q=-3` and `r2.l=k/q2` with `k.l=-10`, `q2=1.5`
- **THEN** r is -2, x is -2 and r2 is -7 (before: -1, -1 and -6)

#### Scenario: Beyond the range
- **WHEN** a program evaluates `x.w=l` with `l.l=100000` and `r.l=f` with `f.f=1e10`
- **THEN** x is -31072 and r is 1410065408

#### Scenario: Data.b with a point
- **WHEN** a program reads `Data.b -1.5,1.0` into Byte variables
- **THEN** it reads -1 and 1

### Requirement: The conversion of a whole value to a Quick wraps
The conversion of a whole value (a Byte, Word or Long, a whole expression, a constant expression of whole class, the result of a bit operator) to a Quick, at every Quick destination and Quick parameter, SHALL wrap as the original does: the whole number modulo 65536 SHALL be the signed integer part and the fraction 0. There SHALL be no run-time diagnostic beyond the original's overflow check of runtime error checking.

#### Scenario: Whole variables and expressions
- **WHEN** a program evaluates `z.q=l` with `l.l=100000`, `x.q=b+100000` with `b.b=3`, `mx.q=w AND $fffc` with `w.w=-3` and `sx2.q=sx AND $fff0` with `sx.q=-5.5`
- **THEN** z is -31072 ($86A00000), x is $86A30000, mx is -4 and sx2 is -16, as the original

#### Scenario: Whole constants
- **WHEN** a program evaluates `fl.q=$8000`, `fl=32768`, `fl=$FFFF` and `fl=$10000`
- **THEN** fl is -32768, -32768, -1 and 0, as the original

### Requirement: The conversion to a Quick saturates
The conversion of a 48.16 value to a Quick SHALL round down to 1/65536, the conversion of a Float to a Quick SHALL cut towards zero to 1/65536 (as the original and as the conversion of a Float to a whole destination), and both SHALL give $7FFFFFFF above the Quick range and $80000000 below it, except the result of a `+`/`-` chain or a minus sign of Quick class, which wraps (requirement "A + or - chain converted to a Quick wraps").

#### Scenario: Saturation
- **WHEN** a program evaluates `y.q=q*40000` with `q=1.5`, `y2.q=l*q2` with `l.l=100000`, `q2=1` and `y3.q=f` with `f.f=100000`
- **THEN** y, y2 and y3 are $7FFFFFFF (before: $EA600000, $86A00000 and $86A00000)

#### Scenario: A Float cut towards zero
- **WHEN** a program evaluates `x.q=f/10` with `f.f=-144` and `y.q=v^n` with `v.f=-3`, `n.q=3` (SPPow's value -27.0000057)
- **THEN** x is $FFF1999A and y is -27 ($FFE50000), as the original converts them (not rounded down: $FFF19999 and -27.0000153)

### Requirement: A + or - chain converted to a Quick wraps
The result of a `+`/`-` chain of Quick class, and of a minus sign of Quick class, converted to a Quick (at a Quick destination or a Quick parameter) SHALL wrap modulo 2^32 in 16.16, as the original's 16.16 code does, whatever the chain's terms: a product or a quotient as a term SHALL be computed exactly (48.16, cut down to 1/65536) and only the chain's result SHALL wrap; the intermediates before `*`, `/`, `Mod`, a comparison or a Float operation SHALL stay exact. A product or quotient that is itself the converted result SHALL saturate (requirement "The conversion to a Quick saturates"). Under a Word or Byte destination the chain's value SHALL be the 48.16 value rounded down and wrapped, as before (the same bits).

#### Scenario: A sum beyond the Quick range
- **WHEN** a program evaluates `q3.q=q1+q2` with `q1=30000`, `q2=30000`, `x.q=(q1+q2)/2` and executes `NPrint q1+q2`
- **THEN** q3 is -5536 ($E8600000, the original's value; before: $7FFFFFFF), x is 30000 and it prints 60000

#### Scenario: A product as a term
- **WHEN** a program evaluates `q3.q=q1*q2+q4` with `q1=200`, `q2=200`, `q4=0.5` and `p.q=q1*q2`
- **THEN** q3 is -25535.5 (40000.5 wrapped) and p is $7FFFFFFF

#### Scenario: A minus sign
- **WHEN** a program evaluates `q3.q=-q1` and `r.q=0-q1` with `q1=-32768`
- **THEN** both are -32768 ($80000000), as the original

### Requirement: Bit operators take whole operands
`AND`, `OR`, `EOR`, `NOT`, `&`, `|` and the bit test operators SHALL round a Quick or 48.16 operand down to a whole number and give a whole result. A Float operand SHALL stay refused with "Illegal Operator for Type". Under a Float destination, whole operands SHALL compile: the whole result converts to Float at the end.

#### Scenario: Quick operands
- **WHEN** a program executes `NPrint q AND 3` with `q=7.5` and evaluates `h=Not h` with a default-typed `h=-1`
- **THEN** it prints 3 and h is 0

#### Scenario: A Float operand
- **WHEN** a program contains `r.l=l AND f` with `f.f=1.5`
- **THEN** compiling it gives "Illegal Operator for Type"

#### Scenario: Whole operands under a Float destination
- **WHEN** a program evaluates `rf.f=b AND 1` with `b.b=3`, `rf.f=Not w` with `w.w=5` and `rf.f=l AND f` with `l.l=5`, `f.f=1.5`
- **THEN** rf is 1.0 and -6.0 (before and in the original: "Illegal Operator for Type"), and the third gives "Illegal Operator for Type"

#### Scenario: Whole constants under a Float destination
- **WHEN** a program evaluates `rf.f=3 AND 3`
- **THEN** rf is 3.0, as `rf.f=b AND 3` with `b.b=3` (before and in the original: "Illegal Operator for Type")

#### Scenario: A constant with a point that is a Float
- **WHEN** a program contains `rb.b=w AND 30000.3` with `w.w=5` or `rb.b=Not 0.1`
- **THEN** compiling it gives "Illegal Operator for Type" (before, the port compiled them; the original refuses the first and compiles the second)

### Requirement: A whole constant in a bit operator is a positive Long mask
In `AND`, `OR`, `EOR`, `&` and `|` a whole constant from 32768 to 65535 (128 to 255) SHALL be the positive Long it is written as, and a Word or Byte operand SHALL be sign-extended, as blitz2 1.95 and 2.10 do; unlike a comparison, which gives -1 or 0 whatever its operands' type and takes such a constant as the word or byte it stands for (#1298, #1302), a bit operator gives a value whose type follows its operands and destination (#1308).

#### Scenario: A Word value under a Long destination
- **WHEN** a program evaluates `l.l=w AND $9000` and `l.l=w EOR $9000` with `w.w=$9000`
- **THEN** l is 36864 ($00009000) and -65536 ($FFFF0000), as in the originals

#### Scenario: The all-ones mask reads a word unsigned
- **WHEN** a program evaluates `x.l=Peek.w(a) AND $FFFF` where the word at a is $9000
- **THEN** x is 36864, as in the originals

#### Scenario: A Word destination
- **WHEN** a program evaluates `w2.w=w EOR $9000` with `w.w=$9000`
- **THEN** w2 is 0, the low word of the Long result

#### Scenario: A Byte value
- **WHEN** a program evaluates `l.l=a EOR $90` with `a.b=$90`
- **THEN** l is -256, as in the originals

### Requirement: BitTst, BitSet, BitClr and BitChg bind tightly and take the bit number modulo 32
`BitTst`, `BitSet`, `BitClr` and `BitChg` SHALL bind more tightly than every other binary operator, `^` and the shifts included, and apply from left to right among themselves. The bit number SHALL be taken modulo 32, negative bit numbers too. A Quick left operand SHALL be taken by its whole part, rounded down (the user, 2026-12-09: "Ganzer Teil, wie Original"). The fold of constants SHALL give the values of the variable form, as blitz2 1.95 does.

#### Scenario: Precedence
- **WHEN** a program evaluates `1+1 BitSet 2` and `1 LSL 1 BitSet 0`
- **THEN** it gets 6 (`1+(1 BitSet 2)`) and 2 (`1 LSL (1 BitSet 0)`)

#### Scenario: Bit numbers of 32 and more
- **WHEN** a program evaluates `rl.l=0 BitSet 32` and `rl.l=0 BitSet 33`, and the same with a variable bit number of 32 and 33
- **THEN** rl is 1 and 2 in both forms

#### Scenario: A constant left operand with a variable bit number
- **WHEN** a program evaluates, with `k` holding the bit number, `rl.l=0 BitSet k` and `rl.l=0 BitChg k` with k=31, `rl.l=0 BitSet k` with k=15 and `rl.l=$80 BitSet k` with k=15 and k=31
- **THEN** rl is $80000000, $80000000, $8000, $8080 and $80000080, the values of the constant form

### Requirement: The result type of BitTst, BitSet, BitClr and BitChg does not depend on the operands
`BitTst` SHALL give a Word, -1 for a set bit and 0 for a clear one; `BitSet`, `BitClr` and `BitChg` SHALL give a Long, which a Word or Byte destination cuts to its low word or byte without a run-time error, also with runtime error checking, as blitz2 1.95 does.

#### Scenario: A BitTst of a Quick left operand
- **WHEN** a program evaluates `rw.w=q BitTst 2` with `q.q=5`, and the same with a Byte, Word and Long bit number of 2
- **THEN** rw is -1 each time

#### Scenario: Bit 15 under a Word destination
- **WHEN** a program compiled with and without runtime error checking evaluates `rw.w=0 BitSet 15`, `k.b=15 : rw.w=0 BitSet k` and `rw.w=$80 BitSet k` with k=15
- **THEN** rw is -32768, -32768 and -32640, with no run-time error

#### Scenario: An upper bit under a Word destination
- **WHEN** a program compiled with and without runtime error checking evaluates `rw.w=0 BitSet 16`, and the same with a Byte or Long variable bit number of 16
- **THEN** rw is 0 (the set bit is outside the low word), with no run-time error; whether a run-time error would be useful there is open (#1295)

#### Scenario: Under a Byte destination
- **WHEN** a program evaluates `rb.b=0 BitSet k` with k=7 and `rb.b=$80 BitChg k` with k=7
- **THEN** rb is -128 and 0

### Requirement: A shift keeps the type of its left operand
A Quick left operand SHALL keep its fraction bits: `LSL`, `ASL`, `ASR` in 48.16, `LSR` on the 16.16 bits. A whole left operand (a Byte, Word or Long, a whole constant of any notation: decimal, `$`, `%`, a named constant, `On`/`True`) SHALL be converted to a Long and shifted in 32 bits by all four shifts, `LSL`, `ASL`, `LSR` and `ASR`, as the original; the result is a Long. The count SHALL be whole (a Quick, or a constant with a point as the Quick it is, rounded down) and SHALL NOT make the left operand fractional.

#### Scenario: A Quick under a Long
- **WHEN** a program evaluates `r.l=q LSL 2` with `q=1.5` and executes `NPrint q LSR 1` with `q=3`
- **THEN** r is 6 (before: 4) and it prints 1.5

#### Scenario: A whole shift beside a Quick
- **WHEN** a program executes `NPrint qa+3 LSR 3` and `NPrint qa+ba LSR bb` with `qa=1.25`, `ba.b=3`, `bb.b=3`, and evaluates `x.l=qa+3 LSR 3`
- **THEN** both print 1.25 and x is 1 (before: 1.625, 1.25 and 1)

#### Scenario: A Quick count
- **WHEN** a program executes `NPrint x LSR h` with `x.w=3`, `h=2.5`
- **THEN** it prints 0 (before and in the original: .75)

#### Scenario: The widths of whole shifts
- **WHEN** a program evaluates `x.w=w LSR 3` with `w.w=-3`, executes `NPrint b LSR 1` with `b.b=-8`, `NPrint w2 LSL 4` with `w2.w=$1000` and evaluates `r.l=1 LSL 17`
- **THEN** x is -1, it prints 2147483644 and 65536, and r is 131072, as the original (before: x 8191, it printed 124)

#### Scenario: Whole constants shifted right as a Long (#1244)
- **WHEN** a program evaluates `rl.l=$FFFFFFFF LSR 4`, `rl.l=-1 LSR 4`, `rl.l=On LSR 4`, `rl.l=#kn LSR 4` with `#kn=$FFFFFFFF`, `rl.l=($FFFFFFFF LSR 28)+vw` with `vw.w=3` and `rl.l=$FFFF0000 LSR 4`
- **THEN** rl is 268435455 four times, then 18 and 268431360, as the original (before: 15, 4095, 15, 15 and 3)

#### Scenario: ASR in any width
- **WHEN** a program executes `NPrint b ASR 1` with `b.b=-8` and evaluates `x.w=w ASR 1` with `w.w=-3`
- **THEN** it prints -4 and x is -2

#### Scenario: A Quick shifted in 48.16
- **WHEN** a program executes `NPrint q LSL 1` with `q=20000`
- **THEN** it prints 40000

#### Scenario: A shift under a Float destination
- **WHEN** a program evaluates `rf.f=b LSR 1` with `b.b=3`, `rf.f=q ASL 1` with `q=1.25`, `rf.f=3 LSL 2`, `rf.f=1.5 LSL b2` with `b2.b=2` and `rf.f=f LSR 1` with `f.f=1.5`
- **THEN** rf is 1.0, 2.5, 12.0 and 6.0, the shift converted to Float at the end (before and in the original: "Illegal Operator for Type"; for the fourth the port too), and the fifth gives "Illegal Operator for Type"

### Requirement: A shift at the top under a Quick destination
Under a Quick destination, a shift of a whole left operand that is the whole expression or is reached from it through binary `+`, `-` only (not through a unary minus) SHALL be the shift exception: a right shift (`LSR`, `ASR`) shifts the value with 16 fraction bits (on the 16.16 bits inside the Quick range, in 48.16 beyond it); a left shift (`LSL`, `ASL`) shifts it as a Long.

#### Scenario: Right shifts
- **WHEN** a program evaluates `x.q=1 LSR 7`, `y.q=b LSR 3` with `b.b=3` and `z.q=1 LSR 4`
- **THEN** x is 1/128 ($00000200), y is 0.375 and z is 0.0625

#### Scenario: Beyond the Quick range and negative values
- **WHEN** a program evaluates `x.q=100000 LSR 2` and `y.q=vb LSR 3` with `vb.b=-3`
- **THEN** x is 25000 and y is $1FFFA000

#### Scenario: Through + -
- **WHEN** a program evaluates `x.q=qa+3 LSR 3` with `qa=1.25` and `y.q=(v LSR 3)+14` with `v.b=63`
- **THEN** x is 1.625 and y is 21.875, as the original

#### Scenario: Below another operator
- **WHEN** a program evaluates `x.q=qa*(3 LSR 3)` with `qa=1.25` and `y.q=-(1 LSR 7)`
- **THEN** x and y are 0 (1.95: y is -1/128)

### Requirement: A left shift at the top under a Quick destination wraps
Under a Quick destination, a left shift (`LSL`, `ASL`) that is the whole expression, of a whole or of a Quick left operand, SHALL convert to the Quick wrapped (the low 32 bits of its 16.16 form), not saturated; a constant one SHALL be folded to that value at compile time. A left shift reached through `+`, `-` SHALL be a Long, and the sum SHALL convert as any other value: wrapped, a whole sum and a 48.16 sum alike (requirement "A + or - chain converted to a Quick wraps").

#### Scenario: Left shifts
- **WHEN** a program evaluates `x.q=1 LSL 4` and `y.q=1 LSL 16`
- **THEN** x is 16 and y is 0 (the Long 65536 wrapped)

#### Scenario: A Quick left operand and a left shift in a sum
- **WHEN** a program evaluates `z.q=q LSL 2` with `q=10000` and `u.q=(v LSL 4)+p` with `v.w=4096`, `p=0.5`
- **THEN** z is $9C400000 and u is $00008000 (both wrapped; before: u $7FFFFFFF)

#### Scenario: A constant Quick left operand
- **WHEN** a program compiled with and without runtime error checking and overflow checking evaluates `xq.q=20000.5 LSL 2`, `xq.q=1.5 LSL 15`, `xq.q=(1.5-$FF) ASL 8`, `xq.q=0.75 LSL 17`, `xq.q=1.5 LSL 47` and `xq.q=0.5 LSL 48`
- **THEN** xq is 14466, -16384, 640, -32768, 0 and 0, each the value of the variable form (`qa LSL 2` with `qa=20000.5`, ...), folded at compile time with the warning `shiftwrap`, without a conversion at run time and without an error (#1352, the user, 2026-12-10: "Der Compiler soll den Wert wie die Variablenform ausrechnen, aber eine Warnung ausgeben."; before: converted from a Float at run time, which stopped with "OverFlow Error" with runtime error and overflow checking on)

### Requirement: Without a destination a 48.16 value is a Quick, a Long or a Float
Where no type is wanted (Print, NPrint, Str$ and untyped parameters), a whole result SHALL be passed as a whole number, and a 48.16 result SHALL be passed at run time as a Quick when it fits the Quick range, else as a Long when it is whole and fits a Long, else as a Float.

#### Scenario: The three forms
- **WHEN** a program executes `NPrint q+w` with `q=1.5`, `w.w=3`, `NPrint q*l` and `NPrint q+l` with `l.l=100000`
- **THEN** it prints 4.5, 150000 and 100001.5 (before: 4.5, 150000 and 100001)

#### Scenario: Int and Frac of a 48.16 argument
- **WHEN** a program evaluates `c.l=Int(q+l)`, `c2.l=Int(-q-l)` and `r.q=Frac(-q-l)` with `q=1.5`, `l.l=100000`
- **THEN** c is 100001, c2 is -100001 and r is -0.5, compiled inline without a library call; a whole part beyond the Long range wraps, and raises "OverFlow Error" only with runtime error checking and the option "overflow checking" on, as the other overflow checks of conversions

### Requirement: Comparisons compare the full value
A comparison, `If`, `While`, `Until` and `Select`/`Case` SHALL compare the exact values of both operands (whole, 48.16 or Float, the wider of the two) without converting them first; the result of a comparison SHALL be a Word, -1 or 0, converted at the destination.

#### Scenario: A Quick sum beyond the Quick range
- **WHEN** a program evaluates `If q+q>40000` with `q=20000.5`
- **THEN** the condition is true

#### Scenario: A whole quotient compared with a fraction
- **WHEN** a program evaluates `r.l=(l/3>3.2)` and `r2.l=(l/3.0>3.2)` with `l.l=10`
- **THEN** r is 0 (before: -1) and r2 is -1

### Requirement: A constant expression is computed like its variable form
Folding SHALL type a constant expression by the same rules as its variable form (the same expression with each constant replaced by a variable of the constant's type: a whole constant its smallest type, a constant with a point by the requirement "A constant with a point is read by its operands"), independent of whether a constant is the left or the right operand, and SHALL compute and round it in the same way. A fold that computes with the exact written values (requirement "A Float-class constant expression is computed with the written decimal values") MAY differ from the variable form by the rounding of a written value to the variable's type. A decimal calculation of whole constants beyond the Long range SHALL keep its exact value (requirement "A decimal constant calculation beyond the Long range keeps its exact value"), where its variable form wraps. This is a direction, not an absolute limit: for a Float or a Quick small differences that do not show in practical use are allowed, also where the difference is more than the last bit of the destination type (`q.q=30000.3+0` against `f.f=30000.3 : q=f`).

#### Scenario: Division (#1225)
- **WHEN** a program evaluates `x.l=1-1.25/3` and `y.l=1-q/3` with `q=1.25`
- **THEN** x and y are both 0

#### Scenario: Mod over a division (#1229)
- **WHEN** a program evaluates `x.l=(7/-3) Mod 3` and `y.l=100 Mod (7/3)`
- **THEN** x is 1 and y is 0, as with variables

#### Scenario: Shifts (#1233, the constant shift beside a Quick)
- **WHEN** a program executes `NPrint (-8 ASR 40)+qh` and `NPrint (bn ASR b40)+qh` with `qh=0.5`, `bn.b=-8`, `b40.b=40`
- **THEN** both print -.5

#### Scenario: A shift of a constant with a point is folded like a Quick variable
- **WHEN** a program evaluates `rb.b=1.5 LSL 2`, `r.l=(1.5 LSL 2)+3` and `x.b=hq LSL 2` with `hq=1.5`, and contains `y.f=1/(0.5 LSL 1 - 1)`
- **THEN** rb is 6, r is 9 and x is 6, each folded to one constant where it is of constants only, and compiling the fourth gives "Division by Zero" at its line (before: it compiled and stopped at run time with the CPU's division trap)

#### Scenario: A folded byte-sized value
- **WHEN** a program evaluates `If a=$80+$10` with `a.b=$90`
- **THEN** the condition is true, as for `If a=$90` (requirement "A whole constant from 128 to 255 compared with a Byte variable is the byte it stands for")

#### Scenario: A decimal product beyond the Long range
- **WHEN** a program evaluates `rf.f=100000*100000` and `sf.f=l*cl` with `l.l=100000`, `cl.l=100000`
- **THEN** rf is 1E10 (the exact product, the originals' value) and sf is 1410065408 (the Long product wrapped, as before)

### Requirement: Mod takes the sign of the divisor
`Mod` SHALL give `a-b*floor(a/b)`: the remainder has the divisor's sign, computed exactly with the fractions of its operands, also for two constants. In AB3 mode a `Mod` of two whole operands calls AmiBlitz3's modlib when AmiBlitz3's modlib is linked, and SHALL then keep its value (as `^` keeps AmiBlitz3's library 44, #1189; D-030). A Word `Mod` of -32768 by -1 SHALL give 0 (the one overflow of `DIVS.W`; an intended deviation from the original, which gives -2: kind F, #1237). A divisor 0 at run time SHALL give the value or the trap of requirement "A division or Mod by a run-time 0 gives the originals' values".

#### Scenario: Signs
- **WHEN** a program evaluates `r1.l=-7 Mod 3`, `r2.l=7 Mod -3`, `r3.l=-7 Mod -3` and `r4.l=q Mod 2` with `q=-7`
- **THEN** r1 is 2, r2 is -2, r3 is -1 (before: -4, #1197) and r4 is 1

#### Scenario: Fractions
- **WHEN** a program evaluates `x.q=q Mod 2` with `q=7.5`, `y.q=q Mod p` with `p=0.5` and `z.q=b Mod 1.5` with `b.b=4`
- **THEN** x is 1.5, y is 0 and z is 1

#### Scenario: Two constants
- **WHEN** a program evaluates `x.q=5.25 Mod 2`, `y.w=5.25 Mod 2`, `z.q=-5.25 Mod 2` and `r.l=-5.25 Mod -2`
- **THEN** x is 1.25, y is 1, z is 0.75 and r is -2 (before: -4)

#### Scenario: Divisor 0
- **WHEN** a program evaluates `r.l=l Mod z` with `l.l=-7`, `z.l=0`, and `x.w=w Mod z` with `w.w=7`, `z.w=0`
- **THEN** r is -7, the dividend, as before, and the second raises the division trap

#### Scenario: Word dividend -32768, divisor -1
- **WHEN** a program evaluates `rw.w=w1 Mod w2` with `w1.w=-32768`, `w2.w=-1`
- **THEN** rw is 0 (the original: -2, the port before this change: -1)

#### Scenario: Divisor -1 with another dividend
- **WHEN** a program evaluates `rw.w=w1 Mod w2` with `w1.w=7`, `w2.w=-1`
- **THEN** rw is 0, as before

#### Scenario: Dividend -32768 with another divisor
- **WHEN** a program evaluates `rw.w=w1 Mod w2` with `w1.w=-32768`, `w2.w=2`
- **THEN** rw is 0, as before

#### Scenario: Constants give the value of the variables
- **WHEN** a program evaluates `x.l=-32768 Mod -1` and `y.l=-2147483648 Mod -1`, and the same operands as variables
- **THEN** the constant forms give the values of the variable forms: 0 and 0

### Requirement: A division or Mod by a run-time 0 gives the originals' values
Without runtime error checking a `/` or `Mod` whose divisor is 0 at run time SHALL give the originals' values: a Long `/` ldivlib's largest number with the dividend's sign (requirement "A 48.16 division by 0 gives the largest value of the wanted type" for every `/` of Quick class), a Long or Float `Mod` the dividend; a Byte or Word `/` (computed as a Byte or Word, not under a Long destination), a Float `/` and a Byte, Word, Quick or 48.16 `Mod` SHALL raise the CPU's division trap as in the originals. The compiled code SHALL NOT test the divisor before the routines. With the runtime error checking on, the checks' "Division by Zero" error SHALL stay where it is given today. A constant divisor 0 SHALL stay the compile error "Division by Zero".

#### Scenario: Values
- **WHEN** a program evaluates `x.l=w/z` with `w.w=7`, `z.w=0`, `y.q=l/q` with `l.l=100`, `q=0`, `u.q=a/z` with `a.w=7` and `d.q=100/i` with `i.q=0`
- **THEN** x is 2147483647, y, u and d are $7FFFFFFF and the program goes on

#### Scenario: Traps
- **WHEN** a program evaluates `r.f=f/fz` with `f.f=1`, `fz.f=0`, `x.w=w/z` with `w.w=7`, `z.w=0` or `y.q=q Mod p` with `q=7.5`, `p=0`
- **THEN** each raises the division trap, as in the originals

#### Scenario: A constant divisor 0
- **WHEN** a program contains `x.l=7/0`
- **THEN** compiling it gives "Division by Zero", as before

### Requirement: Optimizations keep the value
The compiler SHALL use narrower code or another order of operations only where the result is the value of these rules for every operand value.

#### Scenario: A Byte sum under a Byte destination
- **WHEN** a program evaluates `x.b=b1+b2+b3` and executes `NPrint b1+b2+b3` with `b1.b=100`, `b2.b=100`, `b3.b=100`
- **THEN** x is 44 and it prints 300

### Requirement: Both compiler modes follow the rework's rules
blitz2 and blitz2-ab3 (AB3 mode) SHALL apply these rules alike; where AmiBlitz3 v3.14.0 differs, `docs/ab3/variant.md` SHALL have a row.

#### Scenario: AB3 mode
- **WHEN** an AB3 source evaluates `x.q=(7/2=3)` and `r.l=q LSL 2` with `q=1.5`
- **THEN** x is -1 and r is 6, as in blitz2

### Requirement: A constant is converted to its consumer when the program is compiled
A constant, a negated constant or a folded constant expression whose value goes to a destination, a parameter or an operand of another type SHALL be written as the value of that type when the program is compiled; the compiled program SHALL NOT convert or negate it at run time. The value SHALL be the one the run-time conversion of the previous compiler gave: a constant read by its digits (a Quick or 48.16 reading) converted from its digits, a constant read as a Float converted from its FFP value; a constant with a point whose written value is whole SHALL go to a whole destination or parameter as that whole value (requirement "A whole number written with a point is its whole value where a whole value is taken").

#### Scenario: A literal under a Quick destination
- **WHEN** a program evaluates `q.q=0.9`, `q2.q=30000.3` and `q3.q=32767.9999`
- **THEN** q is $0000E666, q2 is $75304CCC and q3 is $7FFFFFF9, and the code of each assignment calls no library routine

#### Scenario: A literal under a Float destination
- **WHEN** a program evaluates `f.f=0.5` and `g.f=-2.5`
- **THEN** f and g are the FFP values of 0.5 and -2.5 and the code of each assignment calls no library routine

#### Scenario: A literal with a point under a Long destination
- **WHEN** a program evaluates `l.l=1.9` and `m.l=-1.9`
- **THEN** l is 1 and m is -1, as before, and the code of each assignment calls no library routine

#### Scenario: A whole literal with a point under a Long destination
- **WHEN** a program evaluates `l.l=16777217.0`
- **THEN** l is 16777217 (before: 16777218, the value of its Float) and the code of the assignment calls no library routine

#### Scenario: A literal as a Quick parameter
- **WHEN** a program evaluates `q.q=QLimit(0.9,0,1)`
- **THEN** q is $0000E666 and the code passes the constant without a conversion routine

### Requirement: A constant evaluation keeps its values and errors
A constant evaluation (a `#` constant, a `CNIF` or `CSIF` condition, an array or field size, the count of `Dcb` or `Ds`, an operand of the inline assembler, a `~` constant) SHALL give the value and the compile error, with its message and line, that the previous commit's compiler gives. It takes whole values only: a value that is not whole SHALL be refused with "Illegal Constant Expression", as the originals refuse it (#1297; the user: "Ablehnen wie das Original (Recommended)"), and a whole value SHALL be taken, also where a constant with a point leads to it, which the originals refuse (an intended deviation, kind B; the user: "Bleibt, als Abweichung erklärt (Recommended)"); a constant with a point whose written value is whole SHALL be taken by that value, not by its Float (#1325); a Float operation in it is refused, but a minus sign before a constant with a point is not a Float operation there (#1296; the user: "`#c=-2.0` soll nicht **als**, sondern **wie** `#c=2.0` angenommen werden", its value -2). A value with a point beyond -(2^47-1) to 2^47-1 by its written value SHALL be refused with "Numeric Over Flow" (#1300), the error the originals give for a literal with a point whose whole part is 8388608 or more; a lone constant with a point whose written value is whole and beyond the Long range inside that range SHALL keep the low 32 bits of its written value with a warning (requirement "A whole number with a point beyond the Long range keeps the low 32 bits of its written value where a whole value is needed", #1328). A decimal calculation of whole constants beyond the Long range, and a lone whole literal written in decimal beyond the Long range (requirement "A lone decimal whole literal beyond the Long range is read as its decimal calculation", #1328), that is the value taken SHALL keep its low 32 bits with a warning, a comparison in the evaluation SHALL compare its exact value, and beyond -(2^47-1) to 2^47-1 it SHALL be refused with "Numeric Over Flow" (requirement "A decimal constant calculation beyond the Long range keeps its exact value").

A `Data.b`, `Data.w` or `Data.l` value written with a point or an exponent whose written value is whole SHALL be taken as the whole literal of that value, accepted and refused as that literal is (`Data.w 65535.0` as `Data.w 65535`, `Data.w 65536.0` "Bad Data" as `Data.w 65536`; #1366); a value with a fraction keeps its handling (#1367).

#### Scenario: A Float value beyond the Long range
- **WHEN** a source has `#c=5000000000000000000.0`, `#c=2147483648.0`, `#c=4294967296.0`, `#c=1E10`, `CNIF 5000000000000000000.0`, `MOVE.l #5000000000000000000.0,d0`, `Dcb.l 1,5000000000000000000.0` or `a.l=~5000000000000000000.0~`
- **THEN** the compile stops with "Numeric Over Flow" at that line for each form with `5000000000000000000.0`, beyond 2^47-1, as before; `#c=2147483648.0`, `#c=4294967296.0` and `#c=1E10` are -2147483648, 0 and 1410065408, the low 32 bits of their written values, each with `decwrap` (#1328; before: "Numeric Over Flow", #1300; before #1300: the value wrapped or 0); blitz2 1.95 and 2.10 give "Numeric Over Flow" for each but `4294967296.0` and `1E10`, which they refuse with "Illegal Constant Expression" as every Float there (measured with both, #1300)

#### Scenario: A whole literal beyond the Long range
- **WHEN** a source has `#c=4294967297`, `#k=2147483648`, `CNIF 4294967296` around a line, `Dcb.l 1,3000000000` and `MOVE.l #4294967295,d0`
- **THEN** #c is 1, #k is -2147483648, the condition is false (0) and the line is not compiled, the `Dcb` value is -1294967296 and the operand -1, each line with `decwrap` (#1328; before: "Numeric Over Flow" for `4294967297` and `4294967296`, the others the same values without a warning)

#### Scenario: A whole value with a point inside the Long range whose Float is not
- **WHEN** a source has `#c=2147483646.0` or `#c=2147483647.0`
- **THEN** the constants are 2147483646 and 2147483647, their written values (before: "Numeric Over Flow", their Float is 2^31; #1325)

#### Scenario: Whole arithmetic beyond the Long range
- **WHEN** a source has `#c=2147483647+1` or `#c=65536*65536`
- **THEN** the constants are -2147483648 and 0, the value wrapped to 32 bits, as with the originals, and each line gives the warning of a decimal constant that wraps to 32 bits (#1321)

#### Scenario: A constant computed in Float
- **WHEN** a source has `#c=1.5*3`
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as before

#### Scenario: A Float operand of a bit operator or a shift
- **WHEN** a source has `#c=$c003 AND 65535.0`, `TokeJsr $c003 AND 65535.0`, `#c=1 LSL 65535.0` or `#c=65535.0 AND $c003`
- **THEN** the compile stops at that line with "Illegal Constant Expression" for the first three, a Float right operand beside a whole left one, and with "Illegal Operator for Type" for the last, a Float left operand, as with blitz2 1.95 and 2.10 (#1355; before: "Illegal Operator for Type" for each)

#### Scenario: A value that is not whole
- **WHEN** a source has `#c=1.9`, `#c=Pi`, `#c=32767.9`, `#c=1.5 LSR 1`, `#c=3.5 ASR 1`, `#c=-(1.5 LSR 1)`, `MOVEQ #1.5,d0`, `Dcb.b 1.5,0` or `z.l=~1.5~`
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as with the originals (before: 1, 3, 32767, 0, 1, -1, 1, 1 and 1)

#### Scenario: A negated value that is not whole
- **WHEN** a source has `#c=-1.5`, `#c=-Pi` or `MOVEQ #-1.5,d0`
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as with the originals

#### Scenario: A written fraction the Float loses
- **WHEN** a source has `#k=-2147483648.5`, `#k=-2147483648.00002`, `#k=-2147483647.5`, `#k=-100000000.5` or `#k=100000000.5`
- **THEN** the compile stops with "Illegal Constant Expression" at that line: whether the value is whole and whether it is inside the Long range are decided by the written value (before #1319 the Float, which has no fraction from 2^23 on, was taken as the whole value, `#k=-2147483648.5` -2147483648)

#### Scenario: A whole value reached through a point
- **WHEN** a source has `#c=2.0`, `#c=1.5 LSL 1`, `#c=4 LSL 1.5` and `#c=2.5 AND 1`
- **THEN** the constants are 2, 3, 8 (with the warning `constfrac`) and 0 (with `constfrac`); the originals refuse all four ("Illegal Constant Expression" for `#c=2.0` and `#c=4 LSL 1.5`, "Illegal Operator for Type" for the others; measured with blitz2 1.95, task 7.4/#1297)

#### Scenario: A negated whole value reached through a point
- **WHEN** a source has `#c=-2.0`, `#c=-2147483648.0`, `#c=-1.5 LSL 1`, `CNIF -2.0` or `MOVEQ #-2.0,d0`
- **THEN** the constants are -2, -2147483648 and -3, the condition is true and the operand is -2, as for `#c=2.0` (before: "Illegal Constant Expression", as in the originals, #1296)

#### Scenario: A library that cannot be used in a constant
- **WHEN** a constant expression needs a library routine that the previous commit's compiler refuses in a constant
- **THEN** the compile stops with "Illegal Constant Expression" at that line, as before

#### Scenario: Division by zero of two constants
- **WHEN** a source has `x=1/(2-2)+nofunc{}`
- **THEN** the compile stops with the error the previous commit's compiler gives first, at that line

### Requirement: A library-dependent constant takes the port's rule
Where a constant's value depends on the library loaded (a `*` of `lmullib`, a `Mod` of `modlib`), the compiler SHALL fold it by the port's rule in C, the value of the port's libraries, also with another library set (the user's decisions of 2026-12-07). For a decimal calculation beyond the Long range (requirement "A decimal constant calculation beyond the Long range keeps its exact value") this holds only where a whole value is needed: there it is the low 32 bits, the port's lmullib product, with the warning of a decimal constant that wraps to 32 bits; every other consumer takes its exact value (the user, 2026-12-09: "Narrow the old rule (Recommended)").

#### Scenario: A constant product beyond 32 bits
- **WHEN** an operand of the inline assembler is `196608*30000`
- **THEN** its value is 1603272704, the product modulo 2^32, with the port's and with the CD's lmullib, and the line gives the warning of a decimal constant that wraps to 32 bits

#### Scenario: The same product where no type is wanted
- **WHEN** a program executes `NPrint 196608*30000`
- **THEN** it prints 5.89824E+9, the exact product (before: 1603272704)

### Requirement: A Float-class constant expression is computed with the written decimal values
A constant expression of Float class SHALL take each constant with a point at its exact written decimal value, be computed exactly, and be converted once at its destination: to a Float the nearest Float, to a Quick cut towards zero to 1/65536, to a whole number cut towards zero. Its value can differ from its variable form by the rounding of a written value to the variable's type, and a comparison of such constants can decide differently from its variable form (an intended deviation from the originals).

#### Scenario: A Float-class constant under a Quick destination
- **WHEN** a program evaluates `q1.q=0.1*3`, `q2.q=0.7*10`, `q3.q=1-32767.9999`, `q4.q=30000.3+0` and `q5.q=100.3*2`
- **THEN** q1 is $00004CCC, q2 is $00070000, q3 is $80010007, q4 is $75304CCC and q5 is $00C89999: the exact decimal value cut towards zero (the originals: $4CCB, $6FFFE, $80010000, $75304D00, $C8999A)

#### Scenario: A Float-class product inside a Quick division
- **WHEN** a program evaluates `z.q=352/(260*0.05)`
- **THEN** z is $001B13B1, 352/13 cut (the originals: $001B1562)

#### Scenario: Float operations of constants
- **WHEN** a program evaluates `f.f=0.1*3*10` and `g.f=a*b*c` with `a.f=0.1`, `b.b=3`, `c.b=10`
- **THEN** f is 3.0 ($C0000042), and g is the variable form's value ($C0000142 on the Kickstart ROM's mathffp, the originals' value of both)

#### Scenario: A lone constant and the same constant in a fold
- **WHEN** a program evaluates `f.f=1.3` and `g.f=1.3+0` and executes `If f=1.3+0 Then NPrint "a"`
- **THEN** f and g are both $A6666641, the nearest Float of 1.3 (the original's reader gives f $A6666741), and it prints a

#### Scenario: A comparison of Float-class constants
- **WHEN** a program executes `If 0.1*3=0.3 Then NPrint "a"` and `If x*3=0.3 Then NPrint "b"` with `x.f=0.1`
- **THEN** it prints a; whether it prints b is the comparison of the two Float values at run time

### Requirement: A constant with a point is never cut to a whole number before its operation
A constant with a point or an exponent SHALL keep its fraction in its operation, folded or not; only the destination's conversion SHALL cut the result.

#### Scenario: Never cut to a whole number before its operation
- **WHEN** a program evaluates `r.l=-1.3*l`, `w.w=-1.3*l` and `x.q=-1.3*l` with `l.l=10`, and `r2.l=-1.3*10`
- **THEN** r, w and r2 are -13 and x is $FFF30000, not -10 and $FFF60000 (the constant read as -1)

### Requirement: A constant beyond the exact arithmetic is still folded
A constant expression of Float class whose exact value the compiler cannot hold in 64-bit numerators and denominators SHALL still be folded to one constant: computed in Float one operation after the other in the order of its classes by the mathffp.library the compiler runs with, the value of its variable form. A comparison with an operand of Float class whose exact difference the compiler cannot hold SHALL compare the Float values of its operands in the same way, wherever it stands in the constant expression: its operands are brought to their common type whatever the destination, which takes only the comparison's result (the user, 2026-12-10: "Bei einem Vergleich ist der Ziel-Typ nur für das Ergebnis des Vergleichs relevant. Die Operanden des Vergleichs selbst sollten angeglichen werden"), and its -1 or 0 SHALL be the operand of the operators above it, as in its variable form (#1351). An operand of Quick class in such a constant expression SHALL be converted to a Float as its variable form converts a Quick, over the whole range of its value (#1359).

#### Scenario: Products of small point constants
- **WHEN** a program evaluates `f.f=1E-6*1E-6*1E-6*1E-6` and `f2.f=a*a*a*a` with `a.f=1E-6`
- **THEN** f equals f2 when compiled on an Amiga or in the emulator, and the code of the first assignment is one move of a constant

#### Scenario: Within the exact arithmetic
- **WHEN** a program evaluates `f.f=0.1*0.1*0.1`
- **THEN** f is the nearest Float of 0.001 ($83126F37), written as one constant

#### Scenario: A comparison of such a constant under other operators
- **WHEN** a program evaluates `l1.l=-(U<1)`, `l2.l=NOT (U<1)`, `l3.l=(U<1)+1`, `l4.l=(U<1) AND 5` and `If U<1 AND U>0 Then c.l=-1`, U standing for `0.12345678*0.12345678*0.12345678`
- **THEN** l1 is 1, l2 0, l3 0, l4 5 and c -1, the values of the variable forms with `a.f=0.12345678` and `a*a*a` for U (before: each line "Illegal Operator for Type", #1351; blitz2 1.95 refuses them with "Numeric Over Flow")

#### Scenario: A Quick-class operand of such a constant
- **WHEN** a program evaluates `f1.f=U*(1.5 LSL 8)`, `f2.f=U*(16384+1.0/1024)` and `f3.f=U*-(32767+65535.0/65536)`, U standing for `0.12345678*0.12345678*0.12345678`
- **THEN** f1, f2 and f3 have the bits of the variable forms `a*a*a*(q LSL 8)`, `a*a*a*(w+1.0/1024)` and `a*a*a*-(y+65535.0/65536)` with `a.f=0.12345678`, `q.q=1.5`, `w.q=16384` and `y.q=32767` (f1 $B8F9EE40; before: "Illegal Operator for Type" for a Quick operand of 256 or more, #1359; blitz2 1.95 refuses them with "Numeric Over Flow")

### Requirement: A whole constant from 128 to 255 compared with a Byte variable is the byte it stands for
In an equality comparison (`=`, `<>`) of a single Byte value and a single whole constant from 128 to 255 the constant SHALL be the byte it stands for, sign-extended like the byte; the constant may be a literal, a named constant, the value of a constant expression (`$80+$10`) or a whole value written with a point (`144.0`, `143.5+0.5`, `72*2.0`, `1.44E2`); the Byte value is a variable, array element, field, function value or `Peek.b` (not `a+0` or `-a`), and what surrounds the comparison (an assignment to a Long, Quick or Float, an `If`, a parameter) does not change it. Every other Byte context (`a.b=200`, arithmetic) and the ordering comparisons SHALL keep the constant (an intended deviation from the original, kind F, #978); the `Case` of a `Select` is the requirement "A Case constant under a Byte or Word Select is the byte or word it stands for".

#### Scenario: A literal and a folded value
- **WHEN** a program executes `If a=$90 Then NPrint "a"`, `If a=$80+$10 Then NPrint "b"` and `If $90=a Then NPrint "c"` with `a.b=$90`
- **THEN** it prints a, b and c (the original: nothing for the first and the third)

#### Scenario: A whole constant written with a point
- **WHEN** a program executes `If a=144.0 Then NPrint "f"`, `If 72*2.0=a Then NPrint "g"` and `If a=144.5 Then NPrint "h"` with `a.b=$90`
- **THEN** it prints f and g, not h (the original: nothing)

#### Scenario: Not equal and the ordering comparisons
- **WHEN** a program executes `If a<>$80+$10 Then NPrint "d"` and `If a<200 Then NPrint "e"` with `a.b=$90`
- **THEN** it prints e only

#### Scenario: Another Byte context
- **WHEN** a program evaluates `x.w=a+($80+$10)` with `a.b=$90`
- **THEN** x is -112+144 = 32: the constant keeps its value 144 in arithmetic

### Requirement: A whole constant from 32768 to 65535 compared with a Word variable is the word it stands for
In an equality comparison (`=`, `<>`) of one Word element (a variable, array element, field, function value or `Peek.w`) and one whole constant from 32768 to 65535 (a literal, named constant, constant expression or whole value with a point, by its value, also beyond the Quick range), the constant SHALL be the word it stands for, sign-extended, and the comparison SHALL be the comparison with that whole constant, not a Float comparison (the user: "Welchen Typen hat denn \"w\"? Falls Word, würde ich das genauso betrachten wie `If w=36864`, bzw. `If w=-28672`."). Arithmetic, assignments, the ordering comparisons (these compare the whole value, `w<36864`, without the word) and a Byte value SHALL keep the constant (kind F, #1298). The whole value with a point is the rule of the requirement "A constant with a point is read by its operands" (modified below), not an exception to it; "Comparisons compare the full value" is unchanged.

#### Scenario: A literal, a named constant and a folded value
- **WHEN** a program with `#k=$9000` executes `If w=$9000 Then NPrint "a"`, `If $9000=w Then NPrint "b"`, `If w=#k Then NPrint "c"` and `If w=$8000+$1000 Then NPrint "d"` with `w.w=$9000`
- **THEN** it prints a, b, c and d (the original, expected from its code: nothing)

#### Scenario: A whole constant written with a point
- **WHEN** a program executes `If w=36864.0 Then NPrint "e"`, `If w<>36864.0 Then NPrint "g"`, `If w=3.6864E4 Then NPrint "h"` and `If w=36864.5 Then NPrint "f"` with `w.w=$9000`
- **THEN** it prints e and h, not g and not f (the original: g only; `w=36864.0` behaves as `w=36864` and `w=-28672`); `w<40000.0` and `w<36864.0` are true for every word (the whole value, as `w<40000` and `w<36864`)

#### Scenario: Not equal and the ordering comparisons
- **WHEN** a program executes `If w<>$9000 Then NPrint "g"`, `If w<40000 Then NPrint "h"` and `If w<36864.0 Then NPrint "j"` with `w.w=$9000`
- **THEN** it prints h and j only: -28672 is less than 40000 and than 36864; the ordering comparisons are mathematical with the whole value, not the bit pattern, and the one with a point is not a Float comparison

#### Scenario: The surroundings and the element forms
- **WHEN** a program evaluates `r.l=(w=$9000)`, `rq.q=(w=$9000)`, `rf.f=($9000=w)` with `w.w=$9000`, and `(a(2)=$9000)`, `(t\x=$9000)`, `(fw{}=$9000)` and `(Peek.w(adr)=$9000)` with a Word array element, a Word field, a Word function value and a word in memory, each holding $9000
- **THEN** each comparison is -1

#### Scenario: Another Word context
- **WHEN** a program evaluates `x.l=w+$9000` with `w.w=$9000`
- **THEN** x is -28672+36864 = 8192: the constant keeps its value 36864 in arithmetic

#### Scenario: A Byte value and a Long value
- **WHEN** a program evaluates `r.l=(a=$FF90)` with `a.b=$90` and `r2.l=(l=$90000000)` with `l.l=$90000000`
- **THEN** r is 0 (the Byte rule takes only 128 to 255; the constant 65424 keeps its value) and r2 is -1 (the constant is the Long of its bit pattern), both as before

### Requirement: A Case constant under a Byte or Word Select is the byte or word it stands for
In a `Case` of a `Select` of a Byte value whose Case is a whole constant from 128 to 255, and of a Word value whose Case is a whole constant from 32768 to 65535 (a literal, a named constant, the value of a constant expression or a whole value written with a point, also beyond the Quick range), the constant SHALL be the byte or word it stands for, sign-extended like the Select's value, so that it matches as in blitz2 1.95 and 2.10 (each Case converted to the Select's type; #1302, a regression of the port from the fix of #1238). Every other Case SHALL stay compared exactly (#1238): `Case $FF90` under a Byte, a Case with a fraction (`144.5`, `36864.5`), `Case 65536` under a Word and a Long, Quick or Float Case.

#### Scenario: A Case under a Byte Select
- **WHEN** a program executes `Select a`, `Case $90 : NPrint "i"` with `a.b=$90`, and the same with `Case 200` and `b.b=200`, `Case $80+$10`, `Case 144.0`, and `Select b`, `Case 255`, `Case -1` with `b.b=-1`
- **THEN** each prints its match (the first Case that holds: 255 matches `b=-1` before `Case -1`), as the originals

#### Scenario: A Case under a Word Select
- **WHEN** a program executes `Select w`, `Case $9000 : NPrint "m"` with `w.w=$9000`, and the same with `Case 36864`, a named constant, `Case $8000+$1000` and `Case 36864.0`
- **THEN** each prints m

#### Scenario: The Cases that stay exact
- **WHEN** a program executes `Select a`, `Case $FF90`, `Case 144.5 ... Default` with `a.b=$90`, and `Select w`, `Case 36864.5`, `Case 65536 ... Default` with `w.w=$9000` and with `w.w=0`
- **THEN** it takes `Default` each time (the originals match them: #1238's fix of the original bug stays)

#### Scenario: A Case that matched before
- **WHEN** a program executes `Select a`, `Case -112` with `a.b=$90`, `Select w`, `Case -28672` with `w.w=$9000` and `Case 5` under a Byte `c.b=5`
- **THEN** each matches, as before

### Requirement: A 48.16 value converts to a Float as a Quick does
A 48.16 value converted to a Float (a Quick-class operand of a Float operation, a Float `Select` or `Case`, the Float form of an untyped parameter) SHALL take every one of its bits into the conversion; in the Quick range it SHALL give the bits of the conversion of a Quick variable of the same value, and 1/65536 SHALL NOT become 0. A fix of a bug of the port (#1289: bit 0 of the 16.16 value was dropped and the value rounded twice).

#### Scenario: A quotient below a Float sum
- **WHEN** a program evaluates `x.f=q1/b3+f0`, `y.f=q1/b3+q1/b3` and `z.f=qn/b3+f0` with `q1=1.0`, `qn=-2`, `b3.b=3`, `f0.f=0`
- **THEN** x is $AAAA003F, y is $AAAA0040 and z is $AAAB00C0, the Floats of the 48.16 quotients $5555 and -$AAAB (before: $AAA8003F, $AAA80040 and $AAAA00C0)

#### Scenario: The smallest fraction
- **WHEN** a program evaluates `x.f=qa*qb+f0` and `y.f=-(qa*qb)+f0` with `qa` holding 1/65536 (`Poke.l &qa,1`), `qb=1`, `f0.f=0`
- **THEN** x is $80000031 and y is $800000B1, not 0

#### Scenario: The same bits as a Quick variable
- **WHEN** a program evaluates `x.f=(q256+qe)+f0` and `t.q=q256+qe : y.f=t+f0` with `q256=256`, `qe` holding 1/65536, `f0.f=0`
- **THEN** x and y are both $80000049 (256.0: the fraction lies below the mantissa), and for every Quick value v a 48.16 subtree with the value v gives the bits of `f.f=v` with a Quick variable

### Requirement: A 48.16 value beyond the Quick range converts by the same rule
A 48.16 value outside the Quick range converted to a Float SHALL be its magnitude rounded to the 24-bit mantissa, up from the midpoint, except that a fraction none of whose bits lies inside the mantissa SHALL be dropped and the whole part rounded alone (the original's sum of the Float of the whole part and the Float of the fraction); the sign SHALL be applied after the rounding.

#### Scenario: Beyond the Quick range
- **WHEN** a program evaluates `x.f=ql*wm+f0` with `ql=30000.5`, `wm.l=5`, and `y.f=(lx+qh)+f0` and `z.f=(lx+q3h)+f0` with `lx.l=8388608`, `qh=0.5`, `q3h=0.75`, `f0.f=0`
- **THEN** x is $927CA052 (150002.5), y and z are $80000058 (8388608.0: the fraction lies below the mantissa), and a value with a whole part of more than 24 bits is its whole part rounded to the nearest Float, up from the midpoint

### Requirement: A Quick-class constant expression converts to a Float with the bits of its variable form
A constant expression of Quick class whose 48.16 value goes to a Float SHALL be converted when the program is compiled by the rule of the requirement "A 48.16 value converts to a Float as a Quick does", so that it gives the bits of the same expression with variables. A constant expression of Float class keeps its own rule (requirement "A Float-class constant expression is computed with the written decimal values").

#### Scenario: A folded quotient and its variable form
- **WHEN** a program evaluates `x.f=1.0/3+f0` and `y.f=q1/b3+f0` with `q1=1.0`, `b3.b=3`, `f0.f=0`
- **THEN** x and y are both $AAAA003F

#### Scenario: A folded value whose fraction lies below the mantissa
- **WHEN** a program evaluates a constant expression of Quick class with the 48.16 value 256 + 1/65536 below a Float operation, and the same expression with variables
- **THEN** both give $80000049 (before: the folded form $80000149, rounded up from the midpoint)

### Requirement: A decimal constant calculation beyond the Long range keeps its exact value
A calculation of whole constants (`+`, `-`, `*`, `/`, `Mod` and the minus sign) in which every number is written in decimal or is a decimal `#` constant (requirement "The notation of a whole constant decides only its type"; no number written with `$` or `%`), and whose value or the value of a part of it is beyond the Long range (-2147483648 to 2147483647), SHALL be computed with its exact values: `/` and `Mod` SHALL be folded exactly as whole operations in 64 bits (a quotient rounded towards zero, a remainder with the divisor's sign; where a rule of whole division keeps the fraction, the fraction of the exact operands), and a result inside the Long range SHALL be a whole constant of that value. A result beyond the Long range SHALL be a 48.16 constant of its exact value in every consumer that does not need a whole value: beside a Quick or a Float; in an ordering comparison (`<`, `>`, `<=`, `=<`, `>=`, `=>`), also beside a Byte, Word or Long operand (compared exactly); under a Float destination; where no type is wanted (`NPrint`, `Str$`, untyped parameters; requirement "Without a destination a 48.16 value is a Quick, a Long or a Float"); as the condition of `If`, `While` or `Until` (the 48.16 value tested). In an equality (`=`, `<>`) with a Long operand and as the `Case` of a Long `Select`, a result from 2147483648 to 4294967295 SHALL be the Long of its bit pattern, the value of the originals (`l=2147483647+1` is true for `l.l=-2147483648`; D-057: `=`, `<>` and `Case` compare the bit pattern of the value's width). A result outside the unsigned range of the width (beside a Long below -2147483648 or beyond 4294967295, beside a Word or a Byte every result beyond the Long range) SHALL be compared exactly there too: `=` and the `Case` never match, `<>` is always true (`l=65536*65536` is false for every Long). The warning that such a comparison is always false or true is #1309's, not this requirement's; until it is fixed the comparison is computed at run time. An equality or a `Case` that takes such a result as the bit pattern SHALL give the warning of requirement "A decimal constant compared as a bit pattern warns" of `compiler/warnings`, not the warning of requirement "A decimal constant that wraps to 32 bits warns". Under a Quick destination it SHALL wrap as every whole value (requirement "The conversion of a whole value to a Quick wraps": the whole number modulo 65536), with the warning `quickwrap`, as before. Where a whole value is needed (a Long, Word or Byte destination or typed parameter, a `#` constant at its definition, the value of a `CNIF` condition, a `Dc` value, the count of `Dcb`, an operand of the inline assembler, a `~` constant, an array index, an array or field size, an operand of a shift or a bit operator, an operand beside a Byte, Word or Long under a whole destination) it SHALL keep its low 32 bits, the value of the originals, and SHALL give the warning of requirement "A decimal constant that wraps to 32 bits warns" of `compiler/warnings`. A calculation with at least one number written with `$` or `%`, or with a `#` constant whose definition has at least one such number or such a `#` constant (also a mixed definition such as `#x=$8000+12`), SHALL be a Long: it SHALL wrap to 32 bits as in the originals, without that warning, also when its other numbers are decimal (`#tag+11`, `#x*100000`). A decimal calculation whose value or the value of any part of it is beyond -(2^47-1) to 2^47-1 SHALL be refused with "Numeric Over Flow" at its line, in every consumer. An intended deviation from the originals, which wrap every such calculation silently (kind F, #1321; the user: "Die Dezimalzahl drückt eine Intention aus ud 2147483648 ist eben **nicht** -2147483648.", "Option 2, decimal everywhere (Recommended)", "Low 32 bits + warning (Recommended)", the round rule on the notation ("Ja, genau so meine ich das", "In decision-candidates.md (und auch für diese Runde)"; it replaces "Pattern only if all $/% (Recommended)"); on the open questions of this change: "Low 32 bits + warning (Recommended)" for a `#` constant, "Option 1, Wrap mit quickwrap" for a Quick destination, "/ Mod exact, shift/bit wrap+warn (Recommended)", "Numeric Over Flow everywhere (Recommended)", "By the value's use (Recommended)", and for a calculation beside a Byte, Word or Long "Ich bin für Option 1"; for the equality: "Bei `=`/`<>` gilt das Bitmuster, bei den anderen der exakte Vergleich.", "Yes, Case like = (Recommended)", D-057; outside the unsigned range of the width: "Bei \"einem Wert außerhalb des vorzeichenlosen Bereichs der Breite\": Warnung, ist immer false"; for the warning there: "decpattern (Recommended)"; for a `#` constant from a mixed definition: "Hmmm, also ich tendiere zu Option 1.").

#### Scenario: Beside a Quick
- **WHEN** a program evaluates `If q<2147483648+0` and `If q<2147483647+1` with `q.q=1`, `If q=65536*65536` with `q=0` and `r.l=q*(2147483647+1)` with `q=0.25`
- **THEN** both conditions of the first two are true, the third is false and r is 536870912 (before and in the originals: false, false, true and 0 or -536870912, the sum wrapped to -2147483648)

#### Scenario: Under a Float destination and beside a Float
- **WHEN** a program evaluates `f.f=2147483647+1`, `f2.f=65536*65536`, `f3.f=100000*100000` and `If g<2147483647+1` with `g.f=1`
- **THEN** f is 2147483648, f2 is 4294967296, f3 is 1E10 and the condition is true, the values of blitz2 1.95 and 2.10 (the port before: -2147483648, 0, 1410065408 and false)

#### Scenario: Where no type is wanted and as a condition
- **WHEN** a program executes `NPrint 100000*100000` and `If 65536*65536 Then NPrint "t"`
- **THEN** it prints 1E+10 and t (before and in the originals: 1410065408 and nothing)

#### Scenario: Beside a Byte, Word or Long in a comparison
- **WHEN** a program evaluates `If l<2147483647+1` with `l.l=1` and `If w>-2147483648-1` with `w.w=0`
- **THEN** both conditions are true (before and in the originals: false, the calculations wrapped to -2147483648 and 2147483647)

#### Scenario: An equality and a Case beside a Long
- **WHEN** a program evaluates `r.l=(l=2147483647+1)` and `r2.l=(l<>65536*32768)` with `l.l=-2147483648` and executes `Select l` with the same `l` and the cases `Case 2147483647+1` and `Default`
- **THEN** r is -1, r2 is 0 and it takes the case: the Long of the bit pattern, as before and in the originals (D-057); each of the three gives `decpattern` and not `decwrap`

#### Scenario: An equality and a Case outside the unsigned range of the width
- **WHEN** a program evaluates `r.l=(l=65536*65536)` and `r2.l=(l<>65536*65536)` with `l.l=0`, `r3.l=(w=2147483647+1)` with `w.w=0`, and executes `Select l` with `l.l=0` and the cases `Case 65536*65536` and `Default`
- **THEN** r is 0, r2 is -1, r3 is 0 and it takes `Default` (before and in the originals: -1, 0, 0 and the case, the calculations wrapped to 0 and -2147483648)

#### Scenario: A comparison in a constant evaluation
- **WHEN** a source has `CNIF 2147483647+1>0` around a line, and `CNIF 65536*65536` around another
- **THEN** the first condition is true and its line is compiled (before and in the originals: false); the second is the value's low 32 bits, 0, false as before, with the warning of a decimal constant that wraps to 32 bits

#### Scenario: Under a Quick destination
- **WHEN** a program evaluates `q.q=2147483647+1` and `q2.q=100000*100000`
- **THEN** q is 0 and q2 is -7168, the whole number modulo 65536, as before, and each line gives `quickwrap` and not the warning of a decimal constant that wraps to 32 bits

#### Scenario: Quotients and Mod
- **WHEN** a program evaluates `r.l=(2147483647+1)/2` and `s.l=65536*65536/2` and executes `NPrint (2147483647+1) Mod 3`
- **THEN** r is 1073741824 without a warning, s is -2147483648 (the low 32 bits of 2147483648) with the warning of a decimal constant that wraps to 32 bits, and it prints 2 (before and in the originals: -1073741824, 0 and 1)

#### Scenario: Shifts and bit operators
- **WHEN** a program evaluates `t.l=(2147483647+1) LSR 1` and `u.l=(65536*65536+5) AND 7`
- **THEN** t is 1073741824 and u is 5, the operands' low 32 bits as before, and each line gives the warning of a decimal constant that wraps to 32 bits

#### Scenario: Where a whole value is needed
- **WHEN** a source evaluates `l.l=2147483647+1`, `w.w=100000*100000`, `b.b=65536*65536+3`, defines `#c=2147483647+1`, calls a statement `s{p.l}` as `s{2147483647+1}`, has `Dim a.b(65536*65536+3)` and evaluates `r.l=k+(2147483647+1)` with `k.l=1`
- **THEN** l is -2147483648, w is -7168, b is 3, #c is -2147483648, p is -2147483648, the array has the size of `Dim a.b(3)` and r is -2147483647, as before and in the originals, and each line gives the warning of a decimal constant that wraps to 32 bits

#### Scenario: A bit pattern wraps
- **WHEN** a program evaluates `If q<$7FFFFFFF+$1` with `q.q=1`, `l.l=$10000*$10000` and `#h=%1111111111111111111111111111111+%1`
- **THEN** the condition is false (the Long -2147483648), l is 0 and #h is -2147483648, as before and in the originals, and none of the lines gives a warning

#### Scenario: A mixed calculation is a Long
- **WHEN** a program with `#tag=$80080000` evaluates `If q<$7FFFFFFF+1` with `q.q=1`, `r.l=#tag+11` and `If l<$7FFFFFFF+1` with `l.l=1`
- **THEN** the first condition is false (the Long -2147483648), r is -2146959349 and the last condition is false, as before and in the originals, and none of the lines gives a warning: one `$` or `%` number makes the calculation a Long

#### Scenario: A `#` constant from a mixed definition
- **WHEN** a program with `#x=$8000+12` evaluates `If q<#x*100000` with `q.q=1` and `r.l=#x*100000`
- **THEN** the condition is false and r is -1016967296 (3278000000 wrapped to the Long), as before and in the originals, and none of the lines gives a warning: a `#` constant whose definition has a `$` or `%` number counts as such a number (design Q20)

#### Scenario: Inside the Long range
- **WHEN** a program evaluates `l.l=2147483647+1-1` and `r.l=40000*40000`
- **THEN** l is 2147483647 and r is 1600000000, without a warning

#### Scenario: Beyond 2^47
- **WHEN** a source contains `x.q=q+65536*65536*65536`, another one `l.l=65536*65536*65536`, another one `NPrint 65536*65536*65536/65536`
- **THEN** compiling each gives "Numeric Over Flow" at its line (the third: its part `65536*65536*65536` is beyond 2^47-1)

### Requirement: A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value
A whole constant written in decimal, from 2147483648 up to 2^47-1 or from -2147483649 down to -(2^47-1), that is an operand of a comparison whose other operand is a Byte, Word or Long, or the `Case` of a Byte, Word or Long `Select`, SHALL be compared with its written value (with `l.l=1` `l<2147483648` is true for every Long), with one exception (D-057: `=`, `<>` and `Case` compare the bit pattern of the value's width; a constant from the unsigned range of that width is the value it stands for): in an equality (`=`, `<>`) with a Long and as the `Case` of a Long `Select`, a constant from 2147483648 to 4294967295 SHALL be the Long of its bit pattern, as before and in the originals (`l=4294967295` is true for `l.l=-1`), with the warning of requirement "A decimal constant compared as a bit pattern warns" of `compiler/warnings`. Every other such constant is outside the unsigned range of the other operand's width (a Long: beyond 4294967295 or below -2147483648; a Word or a Byte: every such constant), and an equality or a `Case` with it SHALL be compared exactly: `=` and the `Case` never match, `<>` is always true; a literal beyond 4294967295 there compiles (before: "Numeric Over Flow"). The ordering comparisons (`<`, `>`, `<=`, `=<`, `>=`, `=>`) SHALL compare the written value in the whole range. A constant written with `$` or `%`, and a `#` constant, SHALL stay the Long of their bit pattern. The warning that such a comparison is always true or false is #1309's, not this requirement's: until it is fixed the comparison is computed at run time. An intended deviation from the originals, which compare the constant's low 32 bits as a Long (kind F, #1327; the user: "Ich bin für Option 1, aber `If l<2147483648` sollte exakt geprüft werden", "Bei `=`/`<>` gilt das Bitmuster, bei den anderen der exakte Vergleich.", "Yes, Case like = (Recommended)", D-057, and "Bei \"einem Wert außerhalb des vorzeichenlosen Bereichs der Breite\": Warnung, ist immer false").

#### Scenario: An ordering comparison
- **WHEN** a program evaluates `If l<2147483648`, `If l<4294967296` and `If l>-2147483649` with `l.l=1`, `If w<2147483648` with `w.w=1` and `If a<2147483648` with `a.b=1`
- **THEN** each condition is true (before: false, `4294967296` refused with "Numeric Over Flow", false, false and false; the originals compare with the low 32 bits)

#### Scenario: Equality and a Case in the unsigned range of a Long
- **WHEN** a program evaluates `r.l=(l=4294967295)` and `r2.l=(l<>4294967295)` with `l.l=-1` and executes `Select l`, `Case 4294967295`, `Default` with the same `l`
- **THEN** r is -1, r2 is 0 and it takes the case, as before and in the originals: the constant is the Long -1 it stands for (D-057); each of the three gives `decpattern`

#### Scenario: Equality and a Case outside the unsigned range of the width
- **WHEN** a program evaluates `r.l=(l=4294967296)` and `r2.l=(l<>4294967296)` with `l.l=0`, `r3.l=(w=4294967295)` with `w.w=-1`, `r4.l=(a=4294967295)` with `a.b=-1`, and executes `Select w`, `Case 4294967295`, `Default` with the same `w`
- **THEN** r is 0, r2 is -1, r3 is 0, r4 is 0 and it takes `Default` (before: `4294967296` refused with "Numeric Over Flow"; for the Word and the Byte, expected from the constant's bit pattern -1 and checked by the bug-orig test of #1327: -1, -1 and the case; the originals compare with the low 32 bits)

#### Scenario: A bit pattern and a # constant stay
- **WHEN** a program with `#k=2147483648` evaluates `If l<$80000000` and `If l<#k` with `l.l=1`, and `r.l=(m=$FFFFFFFF)` with `m.l=-1`
- **THEN** both conditions are false and r is -1: the constants are the Long of their bit pattern, as before and in the originals

### Requirement: The notation of a whole constant decides only its type
The notation of a whole constant SHALL decide only its type: a constant written in decimal SHALL take the type of its value (Byte, Word or Long; beyond the Long range a 48.16 constant of its exact value where requirements "A decimal constant calculation beyond the Long range keeps its exact value", "A lone decimal whole literal beyond the Long range is read as its decimal calculation", "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value" and "A whole constant beyond the Long range beside a Quick is a 48.16 constant" take it so); a constant written with `$` or `%` up to $7FFFFFFF SHALL be its positive value, from $80000000 to $FFFFFFFF the Long of its bit pattern (`$FFFFFFFF` is -1); a calculation with at least one number written with `$` or `%` (or a `#` constant whose definition has at least one such number or such a `#` constant, also a mixed definition such as `#x=$8000+12`) SHALL be a Long and SHALL wrap to 32 bits; a `#` constant whose definition has none of them is decimal. A comparison of a Byte, Word or Long with such a constant SHALL follow D-057: `=`, `<>` and `Case` the bit pattern of the width (a constant from the unsigned range of the width is the value it stands for; outside it compared exactly), the ordering comparisons (`<`, `>`, `<=`, `=<`, `>=`, `=>`) the constant's typed value, signed; no comparison SHALL be unsigned. For `$` and `%` constants this is the behaviour of the previous commit and of the originals. A lone decimal constant beyond the Long range outside those comparisons (`NPrint 2147483648`) SHALL be read as its decimal calculation (requirement "A lone decimal whole literal beyond the Long range is read as its decimal calculation", #1328). The rule of the round `first-release` (the user: "Die Hex-Repräsentation sollte also schon anders behandelt werden als die dezimale Darstellung, aber nur Einfluss haben auf den Typen.", "Ja, genau so meine ich das", "In decision-candidates.md (und auch für diese Runde)"; for the ordering comparisons rule A of design Q17; for a `#` constant from a mixed definition design Q20, "Hmmm, also ich tendiere zu Option 1.").

#### Scenario: The value of a $ constant
- **WHEN** a program executes `NPrint $FFFF`, `NPrint $7FFFFFFF` and `NPrint $FFFFFFFF`
- **THEN** it prints 65535, 2147483647 and -1, as before and in the originals

#### Scenario: Ordering comparisons with a $ constant are signed
- **WHEN** a program evaluates `If a>$90` with `a.b` from -128 to 127, `If w<$9000` with `w.w` from -32768 to 32767 and `If l<$80000000` with `l.l=1`
- **THEN** the first condition is false for every Byte (144), the second true for every Word (36864) and the third false (the Long -2147483648), as before and in the originals

#### Scenario: A mixed and a pattern calculation in an ordering comparison
- **WHEN** a program evaluates `If w<($9000+12)` with `w.w=$9000` and with `w.w=32767`, and `If w<($9000-$10000)` with `w.w=-30000` and with `w.w=$9000`
- **THEN** both conditions of the first are true (36876, a Long), the second is true for -30000 and false for $9000 (the Long -28672), as before and in the originals

#### Scenario: A decimal constant against a $ constant of the same bits
- **WHEN** a program evaluates `If l<2147483648` and `If l<$80000000` with `l.l=1`
- **THEN** the first is true (the decimal constant is its exact value, requirement "A lone decimal whole constant beyond the Long range compared with a Byte, Word or Long is compared with its written value") and the second false (the Long -2147483648)

### Requirement: A whole number written with a point is its whole value where a whole value is taken
A constant with a point or an exponent whose written value is whole SHALL be that whole value wherever a whole value is taken from it: in a constant evaluation (a `#` constant, a `CNIF` condition, the count of `Dcb` or `Ds`, a `Dcb` value, an operand of the inline assembler, a `~` constant), in the `Case` of a Byte, Word or Long `Select`, under a Long, Word or Byte destination or parameter, and in the Long range check of a constant evaluation; the Float of the literal SHALL NOT decide its value there. Beyond the Long range such a lone constant SHALL keep the low 32 bits of its written value there (requirement "A whole number with a point beyond the Long range keeps the low 32 bits of its written value where a whole value is needed", #1328). Under a Word or Byte destination it SHALL keep the low 16 or 8 bits of that value. A Float destination, a Float operation and every place that reads it as a Float SHALL keep its Float. A fix of a bug of the port (#1325; the user: "Zu #1325: Ich habe aber auch gesagt, dass eine Zahl mit \".0\" auch als Ganzzahl betrachtet werden kann.", "Ok, dann Option 1").

#### Scenario: A constant evaluation
- **WHEN** a source has `#c=16777217.0`, `#d=-16777217.0`, `#e=100000001.0`, `MOVE.l #16777217.0,d0`, `Dcb.l 1,16777217.0` and `r.l=~33554435.0~`
- **THEN** #c is 16777217, #d is -16777217, #e is 100000001, the operand and the `Dcb` value are 16777217 and r is 33554435 (before: 16777218, -16777218, 100000000, 16777218, 16777218 and 33554436, the Float's values; the originals refuse each literal with "Numeric Over Flow")

#### Scenario: The Long range by the written value
- **WHEN** a source has `#c=2147483646.0`, `#d=2147483647.0`, another one `#k=2147483648.0`
- **THEN** #c is 2147483646 and #d is 2147483647 (before: "Numeric Over Flow", their Float is 2^31), and #k is -2147483648, the low 32 bits of its written value, with `decwrap` (#1328; before: "Numeric Over Flow")

#### Scenario: Whole destinations
- **WHEN** a program evaluates `l.l=16777217.0`, `w.w=16777217.0`, `b.b=16777217.0` and `m.l=2147483647.0`
- **THEN** l is 16777217, w is 1, b is 1 and m is 2147483647 (before: 16777218, 2, 2 and, without overflow checking, -2147483648)

#### Scenario: A Case of a Long Select
- **WHEN** a program executes `Select l` with `l.l=16777217` and the case `Case 16777217.0`
- **THEN** the case is taken (before: it matched 16777218, not 16777217)

#### Scenario: A Float keeps its Float
- **WHEN** a program evaluates `f.f=16777217.0` and `g.f=l` with `l.l=16777217`, and `r.l=k+16777217.0` with `k.l=1`
- **THEN** f equals g, as before, and r is the Float addition's value, as before

### Requirement: A decimal calculation with a point whose exact value is whole keeps its low 32 bits where a whole value is needed
A calculation of decimal numbers with a point (literals with a point or an exponent, decimal whole literals and decimal `#` constants; no number written with `$` or `%`, no `Pi`; the operators `+`, `-`, `*`, `/`, `Mod` and the minus sign) whose exact value after the fold has the denominator 1, is beyond the Long range and lies from -(2^47-1) to 2^47-1 SHALL be the whole constant of that value under a Byte, Word or Long destination or typed parameter and as an operand of a shift or a bit operator: it SHALL keep the low 32 bits of its exact value (under a Word or Byte destination the low 16 or 8 bits of these), as a decimal calculation of whole constants does there (requirement "A decimal constant calculation beyond the Long range keeps its exact value"), and SHALL give the warning of requirement "A decimal constant that wraps to 32 bits warns" of `compiler/warnings`. It SHALL NOT be converted from a Float there. Inside the Long range such a calculation already takes its exact value there (requirement "A whole number written with a point is its whole value where a whole value is taken", `#1326`). An intended deviation from the originals, which convert the Float (task 3.6, `#1334`; the user: "Ja, als Aufgabe 3.6 planen lassen. Wie würdest du denn die falschen Werte beheben? Mit der Verwendung von Quick 48.16 statt Float? Die kleineren Lücken kannst du gleich mit erledigen lassen.", and "`36863.5+0.5` ist doch `36864.0`? Also müsste sich das doch identisch verhalten?").

#### Scenario: Whole destinations beyond the Long range
- **WHEN** a program evaluates `s.l=4294967296.0*1`, `s2.l=4294967297.0*1`, `r.l=1e5*1e5` and `w.w=4294967297.0*1`
- **THEN** s is 0, s2 is 1, r is 1410065408 and w is 1, the low bits of the exact values, and each line gives `decwrap` (before: the Float's conversion, with `longwrap`)

#### Scenario: A shift operand
- **WHEN** a program evaluates `t.l=(4294967295.5+0.5) LSR 1`
- **THEN** t is 0, the low 32 bits of 4294967296 shifted, and the line gives `decwrap`

#### Scenario: Inside the Long range
- **WHEN** a program evaluates `w.w=36864.0+0`, `l.l=16777217.0+0` and `m.l=73728.0/2`
- **THEN** w is -28672, l is 16777217 and m is 36864, as before, without a warning

### Requirement: A whole number with a point beyond the Long range keeps the low 32 bits of its written value where a whole value is needed
A lone constant with a point or an exponent whose written value is whole and beyond the Long range, up to ±(2^47-1), SHALL take the low 32 bits of its written value wherever a whole value is needed (the places of the calculation `E*1`), the low 16 or 8 bits of these under a Word or Byte destination, with the warning `decwrap`. Kind F, #1328 (the user, 2026-12-11: "Zu 1: (b)", "C1-C5: OK").

#### Scenario: Whole destinations
- **WHEN** a program evaluates `r.l=1e10`, `r2.l=4294967297.0`, `r3.l=-1e10`, `w.w=1e10` and `b.b=1e10`
- **THEN** r is 1410065408, r2 is 1, r3 is -1410065408, w is -7168 and b is 0, the low bits of the written values as for `1e10*1` and `4294967297.0*1`, and each line gives `decwrap` (before: the same values but r2 0, the Float's, with `longwrap` for the Long destinations and without a warning for the Word and the Byte)

#### Scenario: A constant evaluation and the inline assembler
- **WHEN** a source has `#c=1e10`, `Dc.l 1e10`, `MOVE.l #1e10,d0` and `Data.l 1e10` read into a Long variable
- **THEN** the constant, the `Dc.l` value, the operand and the `Data.l` value are 1410065408, each line with `decwrap` (before: "Numeric Over Flow", "Bad Data" for `Data.l`; the user, 2026-12-11: "Q3: (a) für beide", `Data.l` with a point as `Dc.l 1e10`)

#### Scenario: A shift and a bit operand
- **WHEN** a program evaluates `t.l=1e10 LSR 1` and `u.l=k AND 1e10` with `k.l=-1`
- **THEN** t is 705032704 and u is 1410065408, as for `(1e10*1) LSR 1`, each line with `decwrap` (before: "Illegal Operator for Type")

#### Scenario: A value that is not whole and the Float readings
- **WHEN** a program evaluates `r.l=3000000000.5`, `f.f=1e10`, `q.q=1e10` and executes `NPrint 1e10`
- **THEN** r is -1294967296 with `longwrap`, f is 1E+10, q saturates and it prints 1E+10, as before

#### Scenario: Beyond 2^47
- **WHEN** a program evaluates `r.l=1e15`, and a source has `#c=1e15`
- **THEN** r is -1543503872, the Float's conversion, with `longwrap`, and compiling the other gives "Numeric Over Flow" at its line, as before and as the calculation `1e15*1` (design Q2)
