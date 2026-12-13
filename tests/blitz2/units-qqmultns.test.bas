; units-qqmultns - compilerlib's unit of qqmultns ($D619; change
; compilerlib-routine-linking, task 4.1): two Quicks under a Long type so
; far at the top (the entry without the register save); the program links
; only its unit, not mixmult's.
; Correct: floor(1.5*2.25) = floor(3.375) = 3, floor(-1.5*2.25) = -4.
!TestCase{product}
  Dim d.l(1) : p.l=&d(0)
  a.q=1.5 : b.q=2.25
  Poke.l p,a*b
  !CheckEq{Peek.l(p),3,"floor"}
  a=-1.5
  Poke.l p,a*b
  !CheckEq{Peek.l(p),-4,"floor_negative"}
!EndTestCase
