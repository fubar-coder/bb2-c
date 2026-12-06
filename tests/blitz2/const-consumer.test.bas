; const-consumer - a constant converted to its consumer when the program
; is compiled (spec compiler/expression-types, "A constant is converted
; to its consumer when the program is compiled"; OpenSpec change
; single-expression-emitter, design D2): a literal, also a negated one,
; whose value goes to a destination or a parameter of another type is
; written as the value of that type; the code of the assignment calls no
; library routine (no conversion, no SPNeg) and the value is the one the
; run-time conversion gave.  A literal with a point under a Quick is its
; written value read from its digits (#1250), under a Float its FFP value,
; under a Long one of Float class cut towards zero (1.9 is 1, -1.9 is -1:
; the value of the previous compiler's f2l).
; calls{a,b}: the library calls of the code from label a to label b: JSR
; with an absolute address ($4EB9, the routines of the libraries) and
; JSR d16(a6) ($4EAE, mathffp's)
Function.l calls{a.l,b.l}
  n.l=0
  While a<b
    w.l=Peek.w(a) AND $FFFF
    If w=$4EB9
      n=n+1 : a=a+4
    EndIf
    If w=$4EAE
      n=n+1 : a=a+2
    EndIf
    a=a+2
  Wend
  Function Return n
End Function

!TestCase{quick_destination}
.qa
  q.q=0.9
  q2.q=30000.3
  q3.q=32767.9999
  q4.q=-0.9
.qb
  !CheckEq{Peek.l(&q),$0000E666,"q_0_9"}
  !CheckEq{Peek.l(&q2),$75304CCC,"q2_30000_3"}
  !CheckEq{Peek.l(&q3),$7FFFFFF9,"q3_32767_9999"}
  !CheckEq{Peek.l(&q4),$FFFF199A,"q4_m0_9"}
  !CheckEq{calls{?qa,?qb},0,"calls"}
!EndTestCase

!TestCase{float_destination}
.fa
  f.f=0.5
  g.f=-2.5
  h.f=-3
.fb
  !CheckEq{Peek.l(&f),$80000040,"f_0_5"}
  !CheckEq{Peek.l(&g),$A00000C2,"g_m2_5"}
  !CheckEq{Peek.l(&h),$C00000C2,"h_m3"}
  !CheckEq{calls{?fa,?fb},0,"calls"}
!EndTestCase

!TestCase{long_destination}
.la
  l.l=1.9
  m.l=-1.9
  n.l=-1.5
  o.l=-1
  w.w=-1.9
  b.b=-1
.lb
  !CheckEq{l,1,"l_1_9"}
  !CheckEq{m,-1,"m_m1_9"}
  !CheckEq{n,-2,"n_m1_5"}
  !CheckEq{o,-1,"o_m1"}
  !CheckEq{w,-1,"w_m1_9"}
  !CheckEq{b,-1,"b_m1"}
  !CheckEq{calls{?la,?lb},0,"calls"}
!EndTestCase

!TestCase{quick_parameter}
.pa
  q.q=QLimit(0.9,0,1)
.pb
  !CheckEq{Peek.l(&q),$0000E666,"q_0_9"}
  ; QLimit's own call only
  !CheckEq{calls{?pa,?pb},1,"calls"}
!EndTestCase
