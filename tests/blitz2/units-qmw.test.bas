; units-qmw - compilerlib's unit of qmw ($D616; change
; compilerlib-routine-linking, task 4.1): a product of two Quicks as a
; term of a sum under a Quick parameter deep in a call (the entry with the
; register save); the program links only its unit, not that of qmwns.
; Correct: 1.5*2.25+1.5 = 4.875 ($4E000).
Function.l qp6{a.l,b.l,c.l,d.l,e.l,f.q}
  Function Return Peek.l(&f)
End Function

!TestCase{product}
  a.q=1.5 : b.q=2.25
  x.l=qp6{0,0,0,0,0,a*b+a}
  !CheckEq{x,$4E000,"term"}
!EndTestCase
