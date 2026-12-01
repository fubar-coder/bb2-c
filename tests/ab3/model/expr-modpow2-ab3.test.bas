; expr-modpow2-ab3 - a Mod by a constant power of two in AB3 mode (OpenSpec
; change perf-fastpaths, task 2.3; spec compiler/fast-paths, "Mod by a
; constant power of two", scenario "AB3 mode"): a Mod of two whole
; operands keeps AmiBlitz3's modlib and its value (no andi in its code), a
; Quick Mod follows blitz2 (andi.l).  Every value equals the same Mod by a
; variable divisor of the same value (the twin of
; tests/blitz2/expr-modpow2).
; Correct: every check passes.
; codewords{a,b,w,m}: the words w (masked with m) in the code from label a to
; label b
Function.l codewords{a.l,b.l,w.l,m.l}
  n.l=0
  While a<b
    If (Peek.w(a) AND m)=w Then n=n+1
    a=a+2
  Wend
  Function Return n
End Function

!TestCase{ab3_scenario}
  l.l=-7 : v4.l=4 : r.l=0 : r2.l=0
.a1
  r=l MOD 4
.a2
  r2=l MOD v4
  !CheckEq{r,r2,"long"}
  n1.l=codewords{?a1,?a2,$0280,$FFF8} : n2.l=codewords{?a1,?a2,$0240,$FFF8}
  !CheckEq{n1+n2,0,"long_modlib"}
  w1.w=-1 : w.w=0 : wv.w=16
.a3
  w=w1 MOD 16
.a4
  !CheckEq{w,w1 MOD wv,"word"}
  n1=codewords{?a3,?a4,$0240,$FFF8}
  !CheckEq{n1,0,"word_modlib"}
  q.q=-0.5 : x.q=0 : qv.q=16
.a5
  x=q MOD 16
.a6
  !CheckQEq{x,15.5,"quick"}
  !CheckQEq{x,q MOD qv,"quick_variable"}
  n1=codewords{?a5,?a6,$0280,$FFF8}
  !CheckEq{n1,1,"quick_andi"}
!EndTestCase

; the constant form against the variable form
!TestCase{ab3_values}
  bad.l=0 : a.l=0 : c.l=0 : e.l=0 : aq.q=0 : cq.q=0 : eqv.q=0
  For i.l=-40 To 40
    a=i*53687091
    c=a MOD 16 : e=16 : If c<>a MOD e Then bad=bad+1
    c=a MOD -256 : e=-256 : If c<>a MOD e Then bad=bad+1
    aq=i*800.3
    cq=aq MOD 16 : eqv=16 : If cq<>aq MOD eqv Then bad=bad+1
    cq=aq MOD -0.25 : eqv=-0.25 : If cq<>aq MOD eqv Then bad=bad+1
  Next
  !CheckEq{bad,0,"differences"}
!EndTestCase
