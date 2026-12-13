; units-q16modns - compilerlib's unit of q16modns ($D61A; change
; compilerlib-routine-linking, task 4.1): the Mod of two Quicks at the top
; of an expression (the entry without the register save); the program
; links only its unit, not that of q16mod.
; Correct: 6.75 Mod 1.5 = 0.75, -6.75 Mod 1.5 = 0.75 (floor Mod).
!TestCase{modulo}
  a.q=6.75 : b.q=1.5
  c.q=a Mod b
  !CheckQEq{c,0.75,"mod"}
  a=-6.75
  c=a Mod b
  !CheckQEq{c,0.75,"floor"}
!EndTestCase
