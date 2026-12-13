; units-q16mod - compilerlib's unit of q16mod ($D60F; change
; compilerlib-routine-linking, task 4.1): the Mod of two Quicks deep in a
; call (its parameter in d5: the entry with the register save); the
; program links only its unit, not that of q16modns.
; Correct: 6.75 Mod 1.5 = 0.75 ($C000), -6.75 Mod 1.5 = 0.75 (floor Mod).
Function.l qp6{a.l,b.l,c.l,d.l,e.l,f.q}
  Function Return Peek.l(&f)
End Function

!TestCase{modulo}
  a.q=6.75 : b.q=1.5
  x.l=qp6{0,0,0,0,0,a Mod b}
  !CheckEq{x,$C000,"mod"}
  a=-6.75
  x=qp6{0,0,0,0,0,a Mod b}
  !CheckEq{x,$C000,"floor"}
!EndTestCase
