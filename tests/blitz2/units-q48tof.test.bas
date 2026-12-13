; units-q48tof - compilerlib's unit of q48tof ($D61B; change
; compilerlib-routine-linking, task 4.1): a 48.16 sum of Quicks to a
; Float (the sum inline, its conversion by q48tof); the program links
; only its unit.
; Correct: 1.5-2.25+1.5 = 0.75, (1.5+2.25)*2 = 7.5.
!TestCase{convert}
  a.q=1.5 : b.q=2.25
  g.f=a-b+a
  !CheckFltNear{g,0.75,0.0001,"sum"}
  g=(a+b)*2
  !CheckFltNear{g,7.5,0.0001,"double"}
!EndTestCase
