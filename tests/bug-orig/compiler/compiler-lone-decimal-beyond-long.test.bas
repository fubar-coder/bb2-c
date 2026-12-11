; compiler-lone-decimal-beyond-long (#1328) - a lone whole literal written
; in decimal beyond the Long range, outside a comparison with a Quick, a
; Byte, a Word or a Long (#1250, #1327), is the Long of its low 32 bits:
; NPrint 2147483648 prints -2147483648, f.f=3000000000 is -1.294967E+9,
; CNIF 2147483648>0 is false and CNIF 4294967295=-1 true, Data.f
; 3000000000 the Float of the Long -1294967296; its calculation
; 2147483647+1 keeps its exact value (#1321).  blitz2 1.95 and 2.10 take
; the same Long and wrap 4294967296 and more silently (0, 1, ...) unless
; a shift of their reading overflows ("Numeric Over Flow": 5368709120,
; 10000000000).  The port gave "Numeric
; Over Flow" from 4294967296 (#1248) and took a whole literal with a point
; beyond the Long range under a whole destination as its Float's
; conversion with longwrap (r.l=4294967297.0 0), refused it in a constant
; evaluation ("Numeric Over Flow"), as a shift or bit operand ("Illegal
; Operator for Type") and as a Data.l value ("Bad Data").
; Correct (spec compiler/expression-types, "A lone decimal whole literal
; beyond the Long range is read as its decimal calculation" and "A whole
; number with a point beyond the Long range keeps the low 32 bits of its
; written value where a whole value is needed"): the literal from
; 2147483648 up to 2^47-1 (also under minus signs) is read as the decimal
; calculation of its value: exact where no whole value is needed (NPrint,
; Str$, a Float destination, beside a Float, a condition, a comparison
; beside a Float or of two constants), the whole number modulo 65536 under
; a Quick destination, its low 32 bits where a whole value is needed (a
; Byte, Word or Long destination or typed parameter, a # constant, Dc, an
; operand of the inline assembler, a Dim size, a shift or bit operand,
; beside a Long under a Long destination) and as a Data.l value; Data.f
; takes it exact.  A whole literal with a point beyond the Long range up
; to 2^47-1 takes the low 32 bits of its written value at those whole
; uses (r.l=4294967297.0 1, as 4294967297.0*1).  The literals from
; 4294967296 and the forms the port refused are in the children of
; compiler-lone-decimal-beyond-long.test/ (started by the cases
; beyond_2e32, beyond_5e9 and point_beyond); beyond 2^47-1 "Numeric Over
; Flow" (the children over-*.bas, asserted in the .toml).  The warnings
; (decwrap, quickwrap) are the compiler-cli tests' (warn_decwrap,
; warn_quickwrap).
; Agreement cases, the same in the originals and the port before and
; after the fix: the whole uses of 2147483648 to 4294967295 (their low
; 32 bits), a Quick destination of 2147483648, the controls -2147483648,
; $FFFFFFFF and 2147483647.
#k=2147483648

Function.l tl{p.l}
  Function Return p
End Function

.dcv1
Dc.l 3000000000
.dtl
Data.l 2147483648,-2147483648
.dtf
Data.f 3000000000,-3000000000

; where no whole value is needed: the exact value (NPrint asserted in the
; .toml)
!TestCase{no_whole}
  s$=Str$(2147483648)
  !CheckStrEq{s$,"2.147483E+9","str"}
  f.f=3000000000
  !CheckFltNear{f,30000.0*100000.0,1000,"float_dest"}
  h.f=0.5
  g.f=h*2147483648
  !CheckFltNear{g,32768.0*32768.0,1000,"float_product"}
  m.f=-2147483649
  !CheckFltNear{m,-32768.0*65536.0,1000,"float_negative"}
  k.l=1
  NPrint 2147483648
  NPrint k+2147483648
!EndTestCase

; comparisons that no other rule reads: exact
!TestCase{compare}
  g.f=1 : r.l=0
  r=(g<2147483648)
  !CheckEq{r,-1,"float_less"}
  r=0
  CNIF 2147483648>0
  r=1
  CEND
  !CheckEq{r,1,"cnif_greater"}
  r=0
  CNIF 4294967295=-1
  r=1
  CEND
  !CheckEq{r,0,"cnif_equal"}
!EndTestCase

; under a Quick destination: the whole number modulo 65536
!TestCase{quick_dest}
  q.q=2147483648
  !CheckQEq{q,0,"quick_2e31"}
  q2.q=4294967295
  !CheckQEq{q2,-1,"quick_max"}
!EndTestCase

; agreement: where a whole value is needed, the low 32 bits
!TestCase{whole_uses}
  r.l=4294967295
  !CheckEq{r,-1,"long_max"}
  l.l=2147483648
  !CheckEq{l,-2147483648,"long_2e31"}
  w.w=3000000000
  !CheckEq{w,24064,"word"}
  !CheckEq{#k,-2147483648,"hash"}
  !CheckEq{tl{3000000000},-1294967296,"param_long"}
  !CheckEq{Peek.l(?dcv1),-1294967296,"dc"}
  MOVE.l #4294967295,d0
  PutReg d0,ma.l
  !CheckEq{ma,-1,"assembler"}
  t.l=3000000000 LSR 1
  !CheckEq{t,1500000000,"lsr"}
  k.l=1
  u.l=k+3000000000
  !CheckEq{u,-1294967295,"beside_long"}
!EndTestCase

; Data.l the low 32 bits (agreement); Data.f the written value
!TestCase{data_values}
  Restore dtl
  Read dla.l,dlb.l
  !CheckEq{dla,-2147483648,"long_2e31"}
  !CheckEq{dlb,-2147483648,"long_negative"}
  Restore dtf
  Read dfa.f,dfb.f
  !CheckFltNear{dfa,30000.0*100000.0,1000,"float"}
  !CheckFltNear{dfb,-30000.0*100000.0,1000,"float_negative"}
!EndTestCase

; a whole literal with a point beyond the Long range under a whole
; destination: the low bits of its written value (the Float's are the
; same for these); beyond 2^47-1 the Float's conversion
!TestCase{point_whole}
  r.l=1e10
  !CheckEq{r,1410065408,"long"}
  r3.l=-1e10
  !CheckEq{r3,-1410065408,"long_negative"}
  w.w=1e10
  !CheckEq{w,-7168,"word"}
  b.b=1e10
  !CheckEq{b,0,"byte"}
  f.f=1e10
  !CheckFltNear{f,100000.0*100000.0,10000,"float"}
  r5.l=1e15
  !CheckEq{r5,-1543503872,"beyond_2e47"}
!EndTestCase

; the controls: inside the Long range by the sign, patterns
!TestCase{controls}
  r.l=-2147483648
  !CheckEq{r,-2147483648,"negative_min"}
  r2.l=$FFFFFFFF
  !CheckEq{r2,-1,"hex"}
  r3.l=2147483647
  !CheckEq{r3,2147483647,"max"}
  s$=Str$($FFFFFFFF)
  !CheckStrEq{s$,"-1","str_hex"}
!EndTestCase

; whole literals from 4294967296 to 5368709119 (the child)
!TestCase{beyond_2e32}
  *r.TLRun=!RunProgram{"@TESTDIR@/beyond-2e32","child"}
  n$=Chr$(10)
  e$="4.294967E+9"+n$+"1"+n$+"0"+n$+"1073741821"+n$+"5"+n$+"1"+n$+"0"+n$+"5"+n$+"0"+n$+"2"+n$
  e$=e$+"5"+n$+"-2147483648"+n$+"-2147483648"+n$+"4.294967E+9"+n$
  !CheckStrEq{*r\printed,e$,"printed"}
!EndTestCase

; whole literals from 5368709120 (the child)
!TestCase{beyond_5e9}
  *r.TLRun=!RunProgram{"@TESTDIR@/beyond-5e9","child"}
  n$=Chr$(10)
  !CheckStrEq{*r\printed,"-7168"+n$+"-1"+n$+"1E+10"+n$,"printed"}
!EndTestCase

; a whole literal with a point beyond the Long range where the port
; refused it (the child)
!TestCase{point_beyond}
  *r.TLRun=!RunProgram{"@TESTDIR@/point-beyond","child"}
  n$=Chr$(10)
  e$="1"+n$+"1410065408"+n$+"705032704"+n$+"1410065408"+n$+"1410065408"+n$+"1410065408"+n$
  e$=e$+"1410065408"+n$+"-2147483648"+n$+"0"+n$+"2147483647"+n$+"-2147483648"+n$
  !CheckStrEq{*r\printed,e$,"printed"}
!EndTestCase

; a literal with a point that is not whole keeps the Float's conversion
; (the child; the originals refuse it)
!TestCase{point_nonwhole}
  *r.TLRun=!RunProgram{"@TESTDIR@/point-nonwhole","child"}
  n$=Chr$(10)
  !CheckStrEq{*r\printed,"-1294967296"+n$,"printed"}
!EndTestCase
