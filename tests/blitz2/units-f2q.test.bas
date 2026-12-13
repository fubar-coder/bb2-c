; units-f2q - compilerlib's unit of f2q ($D614; change
; compilerlib-routine-linking, task 4.1): a Float to a Quick, cut towards
; zero to 1/65536; the program links only its unit.
; Correct: 2.5 gives 2.5, -0.75 gives -0.75.
!TestCase{convert}
  f.f=2.5
  c.q=f
  !CheckQEq{c,2.5,"positive"}
  f=-0.75
  c=f
  !CheckQEq{c,-0.75,"negative"}
!EndTestCase
