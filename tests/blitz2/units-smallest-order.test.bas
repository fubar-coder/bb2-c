; units-smallest-order - "make smallest code" with several compilerlib
; units (change compilerlib-routine-linking, task 4.4): the units are
; placed at their first call, so their order in the library area is that
; of the calls the compiler writes, not of the source: the product's unit
; first called inside a Function defined before the case, the Mod's
; inside a second one, the division's and the Float conversion's in the
; case, which calls the Functions after them.  The measuring pass of
; CREATE EXECUTABLE must measure the library area the second pass writes
; (the size check of the test compiler, BLITZ2_SIZECHECK).
; Correct: 6.75/1.5 = 4.5, 2.5 gives 2, 6.75*1.5 = 10.125, 6.75 Mod 1.5 =
; 0.75.
Function.q mulfirst{a.q,b.q}
  Function Return a*b
End Function

Function.q modsecond{a.q,b.q}
  c.q=a Mod b
  Function Return c
End Function

!TestCase{order}
  a.q=6.75 : b.q=1.5
  c.q=a/b
  !CheckQEq{c,4.5,"division"}
  f.f=2.5
  r.l=f
  !CheckEq{r,2,"float"}
  d.q=mulfirst{a,b}
  !CheckQEq{d,10.125,"product"}
  e.q=modsecond{a,b}
  !CheckQEq{e,0.75,"mod"}
!EndTestCase
