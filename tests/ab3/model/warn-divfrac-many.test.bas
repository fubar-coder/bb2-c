; warn-divfrac-many - 10 places of the warning divfrac (change
; type-system-rework, spec compiler/warnings, scenario "Many places on the
; console"): the console gives every place, the executable is written and
; the return code is 5 (the editor shows no type warning;
; the console is the place of the warnings).
!TestCase{divfrac_many}
  w.w=200
  x1.q=w/2
  x2.q=w/3
  x3.q=w/4
  x4.q=w/5
  x5.q=w/6
  x6.q=w/7
  x7.q=w/8
  x8.q=w/9
  x9.q=w/10
  x10.q=w/11
  !CheckFltNear{x1,100,0,"first"}
  !CheckFltNear{x10,18.1818,0.0001,"last"}
!EndTestCase
