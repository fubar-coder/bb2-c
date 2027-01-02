# compiler/warnings Specification

## Purpose
Gives the compiler a warning level below an error: a condition the user
should know about that does not stop the compile or change its result.
Every warning has a name and can be disabled or turned into an error.

## Requirements

### Requirement: Named warnings, enabled and error sets
Every warning SHALL have a name (the first: `resclash`). The compiler SHALL keep two sets of warnings: the enabled warnings and the warnings that are errors; a disabled warning SHALL never be an error. Without a setting all warnings SHALL be enabled and none SHALL be an error.

#### Scenario: Disabled warning
- **WHEN** a condition that warns is met and its warning is disabled
- **THEN** nothing is shown and the compile or load goes on as without the check

#### Scenario: Disabled and error
- **WHEN** a warning is in the error set but not enabled
- **THEN** it is silent, not an error

### Requirement: A warning does not stop the compile
An enabled warning that is not an error SHALL be shown to the user and the compile or the load of the options SHALL go on; a warning SHALL NOT change the executable, the `.xtra` files or any other result. In direct mode (calculator) warnings SHALL be silent, as errors are.

#### Scenario: Warning, compile goes on
- **WHEN** a source is compiled whose residents give an enabled warning that is not an error
- **THEN** the warning is shown, the compile finishes and the executable is the same as without the check

### Requirement: A warning can be an error
A warning in the error set SHALL behave exactly as an error with the same text: the same requester, the same line, the same abort.

#### Scenario: Warning that is an error
- **WHEN** a condition that warns is met and its warning is enabled and in the error set
- **THEN** the compiler reports the same message as an error and stops as for an error

### Requirement: The editor's setting
The editor's second options requester SHALL have one setting for all warnings with three states: off (none enabled), on (all enabled, none an error) and errors (all enabled, all errors). A click SHALL step it off, on, errors, off; Cancel SHALL restore it with the other options.

#### Scenario: Stepping the setting
- **WHEN** the setting shows ON and the user clicks it
- **THEN** it shows ERRORS; after OK warnings are errors for the source

### Requirement: The setting is stored without changing the .xtra format
The setting SHALL be stored in the `.xtra` file in the word that was unused before (offset +24): `$0080` on, `$0000` off, `$0180` errors (read by bits: bit 7 clear is off, bits 7 and 8 set is errors). The `.xtra` file of a source whose setting is untouched SHALL be saved byte-identical.

#### Scenario: Old .xtra files
- **WHEN** a source with an `.xtra` written before this change (the word is `$0080`) is loaded
- **THEN** the setting is on, and saving it writes the same file

### Requirement: The user sees a warning
In the editor an enabled warning SHALL be shown through the editor's message requester with the prefix `Warning: `, without aborting the compile or the load. In a command-line run (`blitz2-compiler -s ... -e ...`) it SHALL be printed on the console as `SOURCE: warning: MESSAGE [NAME]` (with `:LINE` after the source name when it has a line).

#### Scenario: Editor
- **WHEN** a warning is raised outside a compile
- **THEN** the requester shows `Warning: MESSAGE`; after OK the load goes on

#### Scenario: Command line
- **WHEN** a source with clashing residents is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas: warning: Clash in Residents: #NAME (...) [resclash]`, the executable is written and the return code is 5

### Requirement: Clashing resident constants warn
After the residents are loaded, a constant name defined more than once in the residents with a value different from its first definition SHALL give the warning `resclash` with the text `Clash in Residents: #NAME`, once per name, at most 8 names followed by one `Clash in Residents: N more`; a name defined again with the same value SHALL NOT warn. The first definition SHALL stay the one the compiler uses. Types and macros SHALL keep the error "Clash in Residents".

#### Scenario: Two residents, different values
- **WHEN** one resident defines `#c=1` and another `#c=2`
- **THEN** one warning `Clash in Residents: #c` is shown and the program using `#c` gets 1

#### Scenario: Same value
- **WHEN** two residents both define `#c=1`
- **THEN** no message is shown

#### Scenario: Many clashes
- **WHEN** two residents define 10 constants with the same names and different values
- **THEN** 8 warnings name the first 8 constants and one says `Clash in Residents: 2 more`

#### Scenario: Clash as an error
- **WHEN** the same residents as in the first scenario are loaded with `resclash` as an error
- **THEN** "Clash in Residents: #c" is an error, the residents are dropped as for a clashing type, and no `#c` is defined

### Requirement: The type exceptions warn
Each place where a type exception of `compiler/expression-types` gives another type or conversion than the standard rules SHALL give that exception's warning, also where the value is the same, in both modes: `divfrac` (the whole-division exception), `divquick` (a whole division beside a Quick), `floattop` (the top operation under a Float destination), `shiftfrac` (the shift exception), `shiftwrap` (the left-shift wrap of a Quick left operand; also a constant left shift of Quick class taken as a value under any destination whose value is beyond -(2^47-1) to 2^47-1, its 48.16 value wrapped as the variable form wraps it: `r.l=1.5 LSL 47`, `NPrint 0.5 LSL 48`, also under minus signs, `f.f=-(0.5 LSL 48)`, #1364). The standard rules SHALL NOT warn; the left-shift wrap of a whole left operand is the conversion of a whole value to a Quick and SHALL NOT give `shiftwrap`.

#### Scenario: A whole division under a Quick destination
- **WHEN** a source evaluates `x.q=w/9` with `w.w=200` and `y.q=4/2`
- **THEN** each line gives the warning `divfrac`, and the executable is the same as with the warning disabled

#### Scenario: A typed parameter and no destination
- **WHEN** a source with `Statement pq{x.q}` calls `pq{1/16}` and executes `NPrint q+w/2`
- **THEN** the first line gives `divfrac` and the second `divquick`

#### Scenario: No exception
- **WHEN** a source evaluates `r.l=w/9` and executes `NPrint w+v`
- **THEN** no warning is given

#### Scenario: A shift under a Quick destination
- **WHEN** a source evaluates `x.q=1 LSR 7`, `z.q=q LSL 2` with a Quick variable `q` and `y.q=w LSL 4` with a Word variable `w`
- **THEN** the first line gives `shiftfrac`, the second `shiftwrap` and the third none

#### Scenario: A constant left shift beyond the 48.16 range
- **WHEN** a source evaluates `r.l=1.5 LSL 47`, `f.f=0.5 LSL 48`, `NPrint 1.5 LSL 47`, `k.l=w+(0.5 LSL 48)`, `o.f=-(0.5 LSL 48)`, `p.l=-(1.5 LSL 47)`, `m.l=0.5 LSL 47` and `n.l=w AND (0.5 LSL 48)` with a Word variable `w`
- **THEN** the first six lines give `shiftwrap` (the variable form `r.l=k LSL 47` with `k.q=1.5` gives none; the user, 2026-12-11, "#1364 after the rework: shiftwrap, the wrap, a negated shift": `shiftwrap` is kept) and the last two none

### Requirement: The texts of the type warnings
The type warnings SHALL have these texts: `divfrac` `Whole division keeps its fraction`, `divquick` `Whole division beside a Quick keeps its fraction`, `floattop` `Quick operation computed in Float`, `shiftfrac` `Whole shift computed with fraction bits`, `shiftwrap` `Left shift wraps instead of saturating`.

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `x.q=q LSL 2` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Left shift wraps instead of saturating [shiftwrap]`

### Requirement: A Float conversion that wraps warns
A conversion of a Float to a Long that the compiler can tell at compile time wraps beyond the Long range SHALL give the warning `longwrap` with the text `Float beyond the Long range wraps`; a conversion known only at run time SHALL NOT warn. A lone constant with a point whose written value is whole and beyond the Long range up to ±(2^47-1) SHALL give `decwrap` instead (#1328).

#### Scenario: A constant beyond the Long range
- **WHEN** a source evaluates `r.l=3000000000.5`, `r2.l=1e15` and `s.l=f` with a Float variable `f`
- **THEN** the first two lines give `longwrap`, the third gives none

#### Scenario: A whole constant with a point
- **WHEN** a source evaluates `r.l=1e10` and `r2.l=4294967297.0`
- **THEN** each line gives `decwrap` and not `longwrap` (before #1328: `longwrap`)

### Requirement: A Data.b value with a fraction warns
A `Data.b` value with a point whose fraction is not zero SHALL give the warning `datafrac` with the text `Fraction of a Data.b value discarded`.

#### Scenario: Data.b values
- **WHEN** a source contains `Data.b -1.5,1.0`
- **THEN** one warning `datafrac` is given, for -1.5

### Requirement: A whole constant that wraps in a Quick warns
A whole constant expression converted to a Quick whose value loses bits in the wrap SHALL warn `quickwrap`, text `Whole constant wraps in a Quick`: a pattern only beyond -32768..65535, any other beyond -32768..32767. A constant, or a `#` constant by its definition, with a `$` or `%` number or a pattern `#` constant in it (also mixed: `$7FFF+1`) SHALL count as a pattern, any other as decimal (Q20). A value known only at run time SHALL NOT give it.

#### Scenario: A left shift at the top
- **WHEN** a source evaluates `y.q=1 LSL 16` and `y=w LSL 4` with a Word variable `w`
- **THEN** the first line gives `quickwrap` only, the second none

#### Scenario: `#` constants
- **WHEN** a source defines `#HIRES=$8000`, `#BIG=$10000`, `#D=40000` and `#M=$7FFF+1` and evaluates `fl.q=#HIRES`, `fl=#BIG`, `fl=#D` and `fl=#M`
- **THEN** the lines with `#HIRES` and `#M` give no warning, the lines with `#BIG` and `#D` each `quickwrap`

#### Scenario: `#` constants of a resident
- **WHEN** a resident defines `#HIRES=$8000`, `#BIG=$10000` and `#D=40000` and a source evaluates `fl.q=#HIRES`, `fl=#D` and `fl=#BIG`
- **THEN** the first two lines give no warning and the third `quickwrap`

#### Scenario: Constants that lose bits
- **WHEN** a source evaluates `fl.q=$10000`, `fl=40000` and `fl=32768`
- **THEN** each line gives `quickwrap`

#### Scenario: A mixed calculation is a pattern
- **WHEN** a source with `#M=$7FFF+1` evaluates `fl.q=$7FFF+1`, `fl=#M` and `fl=$FFFF+1`
- **THEN** the first two lines give no warning and the third `quickwrap`, and fl holds the same values as in the previous commit (32768 and 65536 wrapped modulo 65536)

#### Scenario: A decimal literal beyond the Long range
- **WHEN** a source evaluates `fl.q=2147483648`, `fl=4294967295` and `fl=$FFFFFFFF`
- **THEN** the first two lines give `quickwrap` (before #1328: none, the literal was the Long of its bit pattern), the third none

#### Scenario: Patterns of 16 bits and run-time values
- **WHEN** a source evaluates `fl.q=$8000`, `fl=$FFFF` and `mx.q=w AND $fffc` with a Word variable `w`
- **THEN** no warning is given

### Requirement: Where the type warnings are shown
In the editor, the warnings `divfrac`, `divquick`, `floattop`, `shiftfrac`, `shiftwrap`, `longwrap`, `datafrac`, `quickwrap`, `constfrac`, `decwrap` and `decpattern` SHALL NOT be shown (no requester) until a non-blocking display of the compiler's warnings in the editor is specified. On the console every place SHALL be printed, as `SOURCE:LINE: warning: MESSAGE [NAME]`. A type warning that is an error (setting ERRORS, `-werr`) stops the compile in both.

#### Scenario: Many places in the editor
- **WHEN** a source with 10 places of `divfrac` is compiled in the editor with warnings on
- **THEN** no requester names a type warning and the executable is written

#### Scenario: Many places on the console
- **WHEN** the same source is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows 10 warning lines, the executable is written and the return code is 5

### Requirement: A fraction cut from a constant warns
A constant with a point that is taken as a Quick variable of its value where a whole number is wanted (the count of a shift, an operand of `AND`, `OR`, `EOR`, `&`, `|`, `NOT`, an operand or bit number of `BitTst`, `BitSet`, `BitClr`, `BitChg`; a constant expression with a fraction too; requirements "A shift count is a whole number" and "Bit operators take the whole part of a fraction" of `compiler/expression-types`) and whose fraction is not 0 SHALL give the warning `constfrac` with the text `Fraction of a constant discarded`. A fraction of 0 (`b LSL 2.0`), a shifted operand (it keeps its fraction bits) and a value known only at run time SHALL NOT give it. An expression SHALL give it once, however many of its constants lose a fraction. The warning SHALL NOT change the executable.

#### Scenario: A count and an operand with a fraction
- **WHEN** a source evaluates `r.l=b LSL 1.5` and `s.l=b AND 2.5` with `b.b=3`
- **THEN** each line gives `constfrac`, and the executable is the same as with the warning disabled

#### Scenario: No fraction cut
- **WHEN** a source evaluates `r.l=b LSL 2.0`, `s.l=1.5 LSL b` and `t.l=b AND q` with a Quick variable `q`
- **THEN** no warning is given

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `r.l=b LSL 1.5` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Fraction of a constant discarded [constfrac]`

### Requirement: A decimal constant that wraps to 32 bits warns
A decimal calculation of whole constants whose value is beyond the Long range and that keeps its low 32 bits where a whole value is needed, also a lone whole literal written in decimal there and as a `Data.l` value (`r.l=4294967295`, `Dc.l 3000000000`, `#k=2147483648`, `Data.l 4294967301`, `Data.l 1e10`; requirement "A lone decimal whole literal beyond the Long range is read as its decimal calculation" of `compiler/expression-types`, #1328), a lone constant with a point or an exponent whose written value is whole and beyond the Long range up to ±(2^47-1) there (`r.l=1e10`, `r.l=4294967297.0`; requirement "A whole number with a point beyond the Long range keeps the low 32 bits of its written value where a whole value is needed", #1328), also a decimal calculation with a point whose exact value is a whole number beyond the Long range under a Byte, Word or Long destination or typed parameter or as an operand of a shift or a bit operator (`s.l=4294967295.5+0.5` as `s.l=4294967295+1`, `s.l=4294967296.0*1`, `r.l=1e5*1e5`, `t.l=(4294967295.5+0.5) LSR 1`; requirement "A decimal calculation with a point whose exact value is whole keeps its low 32 bits where a whole value is needed" of `compiler/expression-types`), and a decimal calculation of Quick class with a point beyond the Long range that is not whole under a Byte, Word or Long destination (`s.l=4294967295.5+0.25`, its value unchanged), and a decimal calculation of Quick class with a point that is not whole and whose whole part, rounded down, is beyond the Long range as an operand of a bit operator or `NOT`, a bit number or a shift count, which loses both its fraction and its bits beyond 32 (`r.l=l AND (1073741824.5*4.5)`, `r.l=l LSL (1073741824.5*4.5)`; it gives `constfrac` as well, requirement "A fraction cut from a constant warns"; #1350, decided 2026-12-10: constfrac and decwrap where both are lost), also one with a number written with `$` or `%` in it (`r.l=Not ($80000000-1.5)`, exact -2147483649.5, its whole part's low 32 bits 2147483646; decision of 2026-12-11) (requirement "A decimal constant calculation beyond the Long range keeps its exact value" of `compiler/expression-types`: a Long, Word or Byte destination or typed parameter, a `#` constant at its definition, the value of a `CNIF` condition, a `Dc` value, the count of `Dcb`, an operand of the inline assembler, a `~` constant, an array index, an array or field size, an operand of a shift or a bit operator, an operand beside a Byte, Word or Long under a whole destination) SHALL give the warning `decwrap` with the text `Decimal constant beyond the Long range wraps` (for a calculation with a point: task 3.6). A calculation with at least one number written with `$` or `%` (or a `#` constant whose definition has at least one such number or such a `#` constant, also a mixed definition such as `#x=$8000+12`: design Q20) SHALL NOT give it, except the bit operand, `NOT` operand, bit number or shift count with a fraction above, nor a calculation whose value is inside the Long range, nor one under a Quick destination (which gives `quickwrap`), nor one that an equality or a `Case` reads as a bit pattern (which gives `decpattern`), nor a value known only at run time, nor a lone constant with a point or an exponent that is not whole (`r.l=3000000000.5`) or whose written value is beyond ±(2^47-1) (`r.l=1e15`), or a calculation with a point that is not whole and of Float class (`s.l=4294967296.5*1`): these give `longwrap`; nor a value whose sign makes it fit the Long range (`r.l=-2147483648`, `Data.l -2147483648`) (requirement "A Float conversion that wraps warns"). An expression SHALL give it once. The warning SHALL NOT change the executable.

#### Scenario: Whole destinations and a constant
- **WHEN** a source evaluates `l.l=2147483647+1`, `w.w=100000*100000` and `t.l=(2147483647+1) LSR 1` and defines `#c=65536*65536`
- **THEN** each line gives `decwrap`, and the executable is the same as with the warning disabled

#### Scenario: A calculation with a point whose exact value is whole
- **WHEN** a source evaluates `s.l=4294967295.5+0.5`, `s.l=2147483647.5+0.5`, `s.l=4294967296.0*1`, `r.l=1e5*1e5` and `t.l=(4294967295.5+0.5) LSR 1`
- **THEN** each line gives `decwrap`, as `s.l=4294967295+1` (before task 3.6: `longwrap` for the third and fourth, no `decwrap` for the fifth)

#### Scenario: A calculation with a point that is not whole
- **WHEN** a source evaluates `s.l=4294967295.5+0.25`, `s2.l=4294967296.5*1` and `r.l=3000000000.5`
- **THEN** the first line gives `decwrap` (before task 3.6: no warning) and s is -1, as before; the second and the third give `longwrap` and not `decwrap`

#### Scenario: Lone literals
- **WHEN** a source evaluates `r.l=4294967295`, `w.w=3000000000`, `r2.l=4294967296`, `r3.l=1e10`, `t.l=1e10 LSR 1`, defines `#k=2147483648` and has `Dc.l 3000000000`, `Data.l 4294967301` and `Data.l 1e10`
- **THEN** each line gives `decwrap` once, and the executable is the same as with the warning disabled (before #1328: no warning for the first, the sixth and the seventh line, `longwrap` for the fourth, "Numeric Over Flow" for the third and the last, "Illegal Operator for Type" for the fifth)

#### Scenario: Lone literals without the warning
- **WHEN** a source evaluates `r.l=-2147483648`, `r2.l=$FFFFFFFF`, `f.f=3000000000`, `q.q=4294967295` and has `Data.l -2147483648` and `Data.f 3000000000`
- **THEN** none of the lines gives `decwrap` (the fourth gives `quickwrap`)

#### Scenario: A bit operand or shift count that loses its fraction and its bits beyond 32
- **WHEN** a source evaluates `r.l=l AND (1073741824.5*4.5)`, `r.l=l LSL (1073741824.5*4.5)`, `rf.f=l AND (30000.5*30000.5*30000.5)`, `r.l=Not ($80000000-1.5)` and `r.l=l AND (1073741824.5*1.5)` with a Long variable `l`
- **THEN** each of the first four lines gives `decwrap` and `constfrac` (before: `constfrac` only; the fourth has a `$` number and a number with a fraction, the user's decision of 2026-12-11); the fifth, whose whole part is inside the Long range, gives `constfrac` and not `decwrap`

#### Scenario: No warning
- **WHEN** a source with `#tag=$80080000` and `#x=$8000+12` evaluates `l.l=$7FFFFFFF+$1`, `p.l=$7FFFFFFF+1`, `t.l=#tag+11`, `u.l=#x*100000`, `m.l=2147483647+1-1`, `f.f=2147483647+1`, `n.l=(2147483647+1)/2` and `r.l=k+1` with a Long variable `k`
- **THEN** no warning is given

#### Scenario: A Quick destination gives quickwrap only
- **WHEN** a source evaluates `q.q=2147483647+1`
- **THEN** the line gives `quickwrap` and not `decwrap`

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `l.l=2147483647+1` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Decimal constant beyond the Long range wraps [decwrap]`

### Requirement: A decimal constant compared as a bit pattern warns
A whole constant written in decimal (a literal, a whole value written with a point, a calculation of decimal numbers, also one with a point whose exact value is a whole number, its denominator 1 after the exact fold (`36863.5+0.5` is 36864, as `36864.0` and `36864`), or a `#` constant defined from decimal numbers only) that an equality (`=`, `<>`) with a Byte, Word or Long or the `Case` of a Byte, Word or Long `Select` takes as the bit pattern of that width (D-057, requirements "The notation of a whole constant decides only its type" and "A whole constant from 32768 to 65535 compared with a Word variable is the word it stands for" of `compiler/expression-types` and their Byte and `Case` counterparts: a constant from 128 to 255 beside a Byte, 32768 to 65535 beside a Word, 2147483648 to 4294967295 beside a Long, is the value it stands for) SHALL give the warning `decpattern` with the text `Decimal constant compared as a bit pattern` (Q18; for a calculation with a point: every constant whose denominator is 1). A constant with a `$` or `%` number (also a mixed calculation such as `#tag+11`, and a `#` constant whose definition has such a number, also a mixed one such as `#x=$8000+12`), a `#` constant of a resident (its notation is not stored), a constant inside the signed range of the width (`w=-28672`, `l=-1`, `w=99.5+0.5`), a constant outside the unsigned range of the width (compared exactly), a constant that is not whole (`w=36864.5`), an ordering comparison and a value known only at run time SHALL NOT give it. A comparison SHALL give it once. The warning SHALL NOT change the executable.

#### Scenario: Decimal constants read as a bit pattern
- **WHEN** a source evaluates `r.l=(w=36864)` with a Word `w`, `r2.l=(l=4294967295)` and `r3.l=(l<>2147483647+1)` with a Long `l`, `r4.l=(a=200)` with a Byte `a`, `r5.l=(w=36864.0)`, and has `Select a`, `Case 200`
- **THEN** each of the six places gives `decpattern`, and the executable is the same as with the warning disabled

#### Scenario: Calculations whose exact value is whole
- **WHEN** a source evaluates `r.l=(w=36863.5+0.5)`, `r2.l=(w<>36863.5+0.5)` and `r3.l=(w=40000-3136)` with a Word `w`, `r4.l=(a=199.5+0.5)` with a Byte `a`, and has `Select w`, `Case 36863.5+0.5` and `Select a`, `Case 199.5+0.5`
- **THEN** each of the six places gives `decpattern`, as `w=36864.0`, `w=36864` and `a=200`

#### Scenario: Calculations once compared as Floats and whole values with a point beside a Long
- **WHEN** a source evaluates `r.l=(w=36864.0+0)`, `r2.l=(w=73728.0/2)` and `r3.l=(w=36864.0*1)` with a Word `w`, `r4.l=(l=4294967294.0)` and `r5.l=(l=4294967293.5+0.5)` with a Long `l`, and has `Select l`, `Case 4294967294.0`
- **THEN** each of the six places gives `decpattern` (before task 3.6: none; the Word comparisons were in Float, the Long ones exact)

#### Scenario: No warning
- **WHEN** a source evaluates `r.l=(w=100)`, `r2.l=(w=-5)`, `r3.l=(w=99.5+0.5)`, `r4.l=(w=$8FFF+1)`, `r5.l=(w=70000)`, `r6.l=(w=4294967295)` and `r7.l=(w=36864.5)` with a Word `w`
- **THEN** none of them gives `decpattern`

#### Scenario: No warning for a pattern or outside the range
- **WHEN** a source with `#tag=$80080000` and `#x=$8000+12` evaluates `r.l=(w=$9000)`, `r2.l=(l=#tag+11)`, `r3.l=(w=-28672)`, `r4.l=(w<36864)`, `r5.l=(l=4294967296)`, `r6.l=(l=$FFFFFFFF)` and `r7.l=(w=#x)`
- **THEN** none of them gives `decpattern`

#### Scenario: The text on the console
- **WHEN** line 3 of `prog.bas` is `If w=36864 Then NPrint "a"` with a Word `w` and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:3: warning: Decimal constant compared as a bit pattern [decpattern]`

### Requirement: A jump into a loop warns
A Goto or On..Goto that enters the body of a For loop and leaves no other
loop SHALL give the warning `forenter` with the text `Jump into a For loop`,
at the line of the jump. A Gosub and a jump to the For itself SHALL NOT give
it.

#### Scenario: Out and back
- **WHEN** code behind a loop jumps with Goto to a label in its body
- **THEN** the line gives `forenter` and the executable is the same as with the warning disabled

#### Scenario: A subroutine in the body
- **WHEN** a Gosub outside a loop calls a label in its body
- **THEN** no warning is given

### Requirement: A block that goes on behind its Pop For warns
A block (If, Select, While, Repeat, SetErr), or a branch of it, that contains
a Pop For with no unconditional Goto, Return or End behind it in the same
block SHALL give the warning `popforstay` with the text `Pop For without leaving
the loop`, at the line of the Pop For.

#### Scenario: An If block that falls through
- **WHEN** a loop contains `If j=2`, `Pop For`, `End If`
- **THEN** the line of the Pop For gives `popforstay`

#### Scenario: Statements between Pop For and the jump
- **WHEN** an If block contains `Pop For`, further statements and then `Goto out`
- **THEN** no warning is given

#### Scenario: Jumps in an inner block
- **WHEN** an If block contains `Pop For` and behind it an If that jumps out in both of its branches
- **THEN** the line of the Pop For gives `popforstay`, since the jumps are not in the same block

### Requirement: A Goto out of a loop without Pop For warns
A Goto or On..Goto that leaves more For loops than the Pop For before it have
removed SHALL give the warning `forleave` with the text `Goto out of a For
loop without Pop For`, when one of the loops left over has anything on the
stack in this compile, or when the compiler ends it in place of the Pop For.

#### Scenario: A dynamic loop
- **WHEN** the body of `For i=1 To n` contains `Goto out` without Pop For and `out` lies behind the loop
- **THEN** the line gives `forleave`

#### Scenario: A constant loop
- **WHEN** the same is done in `For i=1 To 10`
- **THEN** the line gives `forleave` with runtime error checking and no warning without it

#### Scenario: A constant loop in a program with a Defer
- **WHEN** the same is done in `For i=1 To 10` in a program with a Defer
- **THEN** the line gives `forleave` with and without runtime error checking

### Requirement: Where the loop warnings are shown
The warnings `forenter`, `popforstay` and `forleave` SHALL be printed on the
console for every place, as `SOURCE:LINE: warning: MESSAGE [NAME]`, and SHALL
NOT be shown in the editor, as the type warnings.

#### Scenario: The text on the console
- **WHEN** line 9 of `prog.bas` is a Goto into a loop and it is compiled with `blitz2-compiler -s prog.bas -e RAM:prog`
- **THEN** the console shows `prog.bas:9: warning: Jump into a For loop [forenter]`

### Requirement: A ClrErr without a handler in its block warns
A ClrErr inside a block (For, While, Repeat, If, Select) with no SetErr in that
block, before or behind it, SHALL give the warning `clrerrscope` with the text `ClrErr
without SetErr in this block`, at the line of the ClrErr.

#### Scenario: ClrErr in an If
- **WHEN** a SetErr stands outside every block and `If ready`, `ClrErr`, `End If` follow
- **THEN** the line of the ClrErr gives `clrerrscope`

#### Scenario: SetErr and ClrErr in the same block
- **WHEN** a For loop contains a SetErr and behind it a ClrErr
- **THEN** no warning is given

### Requirement: A subroutine that only installs a handler warns
A Return outside every block whose preceding statement is the End SetErr of a
SetErr outside every block, with no label between them, SHALL give the warning
`seterrreturn` with the text `Return ends the SetErr of this subroutine`, at the
line of the Return, with and without runtime error checking.

#### Scenario: A helper that installs a handler
- **WHEN** a subroutine consists of a SetErr block whose handler ends with `End`, and `Return`
- **THEN** the line of the Return gives `seterrreturn`

#### Scenario: A subroutine that guards its commands
- **WHEN** a subroutine contains a SetErr block, a command and Return
- **THEN** no warning is given
