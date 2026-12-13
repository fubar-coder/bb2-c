; units-qmx - compilerlib's unit of qmx ($D615; change
; compilerlib-routine-linking, task 4.1): the product of two Quicks under
; a Quick parameter deep in a call (its register d5: the entry with the
; register save); the program links only its unit, not that of qmxns.
; Correct: 1.5*2.25 = 3.375 ($36000), 300.5*300.5 saturates ($7FFFFFFF).
Function.l qp6{a.l,b.l,c.l,d.l,e.l,f.q}
  Function Return Peek.l(&f)
End Function

!TestCase{product}
  a.q=1.5 : b.q=2.25
  x.l=qp6{0,0,0,0,0,a*b}
  !CheckEq{x,$36000,"product"}
  a=300.5
  x=qp6{0,0,0,0,0,a*a}
  !CheckEq{x,$7FFFFFFF,"saturated"}
!EndTestCase
