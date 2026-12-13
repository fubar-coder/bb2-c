; units-mixmult - compilerlib's unit of mixmult and qqmult ($D600, $D601;
; change compilerlib-routine-linking, task 4.1): a program whose only
; compilerlib calls are these two entries links only their unit, which
; holds both (they share code).  mixmult: a Long times a Quick under a
; Long, floor(l*q); qqmult: two Quicks under a Long parameter deep in a
; call (its register d5: the entry with the register save), floor(q*p).
; Correct: 3*1.5 = 4.5 gives 4, 1.5*2.25 = 3.375 gives 3, -3*1.5 gives -5.
Function.l lp6{a.l,b.l,c.l,d.l,e.l,f.l}
  Function Return f
End Function

!TestCase{mixmult}
  l.l=3 : q.q=1.5
  r.l=l*q
  !CheckEq{r,4,"floor"}
  l=-3
  r=l*q
  !CheckEq{r,-5,"floor_negative"}
!EndTestCase

!TestCase{qqmult}
  q.q=1.5 : p.q=2.25
  x.l=lp6{0,0,0,0,0,q*p}
  !CheckEq{x,3,"floor"}
!EndTestCase
