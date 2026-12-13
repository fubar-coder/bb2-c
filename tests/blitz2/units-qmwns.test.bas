; units-qmwns - compilerlib's unit of qmwns ($D618; change
; compilerlib-routine-linking, task 4.1): a product of two Quicks as a
; term of a sum at the top (the entry without the register save); the
; program links only its unit, not that of qmw.
; Correct: 1.5*2.25+1.5 = 4.875.
!TestCase{product}
  a.q=1.5 : b.q=2.25
  c.q=a*b+a
  !CheckQEq{c,4.875,"term"}
!EndTestCase
