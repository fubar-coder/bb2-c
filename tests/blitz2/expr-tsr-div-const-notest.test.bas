; expr-tsr-div-const-notest (type-system-rework, 4.7) - a division or Mod
; is compiled without a test of its divisor for 0, whatever the divisor
; (the user's decision of 2026-11-30, "division and Mod by a run-time 0
; after review 1": the routines give the originals' values for a divisor
; 0, ldivlib's longdiv the largest number with the dividend's sign, #200,
; modlib's domodlong the dividend; spec compiler/expression-types, "A
; division or Mod by a run-time 0"), as in the original.  The expression
; is compiled in both ways the compiler has: an assignment and an argument
; of Poke (t130_blit's Poke.b pl+k,(k*7+k/5)); each case compiles the
; statement with a constant divisor, the same with a variable one and the
; same with a constant 0 beside a variable: none of them has a test, and
; the last one runs and gives the routine's value for 0.  The Quick, mixed
; and Float divisions of the typing pass: their values and the constant
; divisor's code without a test.
; traps{a,b}: the tests of a divisor ($6602 bne.s +2 followed by a DIVU.W
; D,D) in the code from label a to label b
Function.l traps{a.l,b.l}
  n.l=0
  While a<b
    If Peek.w(a)=$6602
      If (Peek.w(a+2) AND $F1F8)=$80C0 Then n=n+1
    EndIf
    a=a+2
  Wend
  Function Return n
End Function

; Long / Long: ldivlib's longdiv
!TestCase{long}
  Dim d.l(4) : p.l=&d(0)
  k.l=100 : z.l=5
.a1
  Poke.l p,k/5
.a2
  !CheckEq{Peek.l(p),20,"value"}
.a3
  Poke.l p,k/z
.a4
  !CheckEq{Peek.l(p),20,"value_variable"}
.a5
  Poke.l p,k/0
.a6
  !CheckEq{Peek.l(p),$7FFFFFFF,"value_zero"}
  !CheckEq{traps{?a1,?a2},0,"traps_constant"}
  !CheckEq{traps{?a3,?a4},0,"traps_variable"}
  !CheckEq{traps{?a5,?a6},0,"traps_zero"}
!EndTestCase

; Long / Long in an assignment (the typing pass)
!TestCase{long_assign}
  k.l=-100 : z.l=5
.f1
  r.l=k/5
.f2
.f3
  s.l=k/z
.f4
.f5
  t.l=k/0
.f6
  !CheckEq{r,-20,"value"}
  !CheckEq{s,-20,"value_variable"}
  !CheckEq{t,-2147483647,"value_zero"}
  !CheckEq{traps{?f1,?f2},0,"traps_constant"}
  !CheckEq{traps{?f3,?f4},0,"traps_variable"}
  !CheckEq{traps{?f5,?f6},0,"traps_zero"}
!EndTestCase

; Quick / Quick: ldivlib's quickdiv
!TestCase{quick}
  Dim d.l(4) : p.l=&d(0)
  kq.q=10 : zq.q=2.5
.b1
  Poke.q p,kq/2.5
.b2
  !CheckQEq{Peek.q(p),4,"value"}
  !CheckEq{traps{?b1,?b2},0,"traps_constant"}
!EndTestCase

; Long / Quick: compilerlib's lqdiv; Quick / Long: longdiv
!TestCase{mixed}
  Dim d.l(4) : p.l=&d(0)
  k.l=10 : zq.q=2.5 : kq.q=10 : z.l=4
.c1
  Poke.l p,k/2.5
.c2
  !CheckEq{Peek.l(p),4,"value_lq"}
.c5
  Poke.l p,kq/4
.c6
  !CheckEq{Peek.l(p),2,"value_ql"}
  !CheckEq{traps{?c1,?c2},0,"traps_lq_constant"}
  !CheckEq{traps{?c5,?c6},0,"traps_ql_constant"}
!EndTestCase

; Mod of a Long: modlib's domodlong
!TestCase{mod_long}
  Dim d.l(4) : p.l=&d(0)
  k.l=103 : z.l=5
.d1
  Poke.l p,k Mod 5
.d2
  !CheckEq{Peek.l(p),3,"value"}
.d3
  Poke.l p,k Mod z
.d4
  !CheckEq{Peek.l(p),3,"value_variable"}
.d5
  Poke.l p,k Mod 0
.d6
  !CheckEq{Peek.l(p),103,"value_zero"}
  !CheckEq{traps{?d1,?d2},0,"traps_constant"}
  !CheckEq{traps{?d3,?d4},0,"traps_variable"}
  !CheckEq{traps{?d5,?d6},0,"traps_zero"}
!EndTestCase

; Mod of a Float: modlib's domodfloat
!TestCase{mod_float}
  Dim d.l(4) : p.l=&d(0)
  f.f=10.5 : zf.f=4
.e1
  Poke.l p,f Mod 4
.e2
  !CheckEq{Peek.l(p),2,"value"}
  !CheckEq{traps{?e1,?e2},0,"traps_constant"}
!EndTestCase
