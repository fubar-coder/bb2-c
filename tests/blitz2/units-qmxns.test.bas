; units-qmxns - compilerlib's unit of qmxns ($D617; change
; compilerlib-routine-linking, task 4.1): the product of two Quicks at the
; top under a wanted Quick (the entry without the register save); the
; program links only its unit, not that of qmx.
; Correct: 1.5*2.25 = 3.375, 300.5*300.5 saturates to 32767.99998.
!TestCase{product}
  a.q=1.5 : b.q=2.25
  c.q=a*b
  !CheckQEq{c,3.375,"product"}
  a=300.5
  c=a*a
  !CheckEq{Peek.l(&c),$7FFFFFFF,"saturated"}
!EndTestCase
