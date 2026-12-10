; compiler-point-calc-whole-cmp (#1334) - a constant calculation of
; decimal numbers with a point whose exact value is whole is compared as a
; Float, not as the whole constant of its value: with w.w=-28672,
; r=(w=36864.0+0), r=(w=73728.0/2) and r=(w=36864.0*1) are 0 and
; r=(w<>36864.0+0) is -1, where r=(w=36864.0) and r=(w=36864) are -1 (the
; word 36864 stands for, D-057).  blitz2 1.95 and 2.10 agree on these;
; they refuse a literal with a point from 8388608 up ("Numeric Over
; Flow"), so the cases with such literals are the child of
; compiler-point-calc-whole-cmp.test/ (started by the case beyond_2e23),
; where the port compares l=4294967294.0 and l=4294967293.5+0.5 exactly
; (0 for l.l=-2), takes neither as the Case of a Long Select and converts
; s.l=4294967296.0*1 from the Float (with longwrap).
; Correct (spec compiler/expression-types, "A constant with a point is
; read by its operands" and "A decimal calculation with a point whose
; exact value is whole keeps its low 32 bits where a whole value is
; needed"): beside a Byte, Word or Long value in a comparison and as the
; Case of a Byte, Word or Long Select such a calculation, and a lone
; literal with a point from 2147483648 up, is the whole constant of its
; value: =, <> and Case take the bit pattern of the width (-1 for
; w=36864.0+0, l=4294967293.5+0.5 with l.l=-2), a value outside the
; unsigned range of the width is compared exactly, the ordering
; comparisons are exact; where a whole value is needed a value beyond the
; Long range keeps its low 32 bits (s.l=4294967296.0*1 is 0,
; w.w=4294967297.0*1 is 1, r.l=1e5*1e5 is 1410065408).
; Agreement cases, the same in the originals and the port before and
; after the fix: w<36864.0*1 is true for w.w=-28672, Case 36864.0+0 of a
; Word Select is taken, w=73728.0+0 is false for w.w=8192.
; Each comparison is stored as r.l: -1 true, 0 false.

; beside a Word: the word the value stands for
!TestCase{word}
  w.w=-28672 : r.l=0
  r=(w=36864.0+0)
  !CheckEq{r,-1,"equal_sum"}
  r=(w=73728.0/2)
  !CheckEq{r,-1,"equal_quotient"}
  r=(w=36864.0*1)
  !CheckEq{r,-1,"equal_product"}
  r=(w<>36864.0+0)
  !CheckEq{r,0,"not_equal_sum"}
!EndTestCase

; beside a Byte: the byte the value stands for
!TestCase{byte}
  a.b=-56 : r.l=0
  r=(a=199.0+1)
  !CheckEq{r,-1,"equal_sum"}
  r=(a=400.0/2)
  !CheckEq{r,-1,"equal_quotient"}
!EndTestCase

; agreement: an ordering comparison, the Case of a Word Select, a value
; outside the unsigned range of the width.  rc: 1 the Case taken, 2
; Default
!TestCase{agreement}
  w.w=-28672 : r.l=0
  r=(w<36864.0*1)
  !CheckEq{r,-1,"word_less"}
  rc.l=0
  Select w
    Case 36864.0+0 : rc=1
    Default : rc=2
  End Select
  !CheckEq{rc,1,"word_case"}
  w=8192
  r=(w=73728.0+0)
  !CheckEq{r,0,"word_equal_outside"}
!EndTestCase

; a whole destination beyond the Long range: the low 32 bits
!TestCase{whole_dest}
  r.l=1e5*1e5
  !CheckEq{r,1410065408,"long_product"}
!EndTestCase

; the literals from 8388608 up (the child): beside a Long, as the Case of
; a Long Select, the exact value, where a whole value is needed
!TestCase{beyond_2e23}
  *r.TLRun=!RunProgram{"@TESTDIR@/beyond-2e23","child"}
  n$=Chr$(10)
  e$="-1"+n$+"-1"+n$+"0"+n$+"-1"+n$+"1"+n$+"1"+n$
  e$=e$+"0"+n$+"-1"+n$+"0"+n$+"-1"+n$
  e$=e$+"0"+n$+"1"+n$+"1"+n$+"0"+n$+"1"+n$+"1"+n$
  !CheckStrEq{*r\printed,e$,"printed"}
!EndTestCase

; a calculation of Float class beyond the Long range as an AND operand
; (the child and-float): its low 32 bits, (4294967297.0*1) AND 255 is 1
!TestCase{and_float}
  *r.TLRun=!RunProgram{"@TESTDIR@/and-float","child"}
  !CheckStrEq{*r\printed,"1"+Chr$(10),"printed"}
!EndTestCase
