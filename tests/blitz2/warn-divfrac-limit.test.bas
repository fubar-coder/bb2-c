; warn-divfrac-limit - the editor shows a type warning (change
; type-system-rework, spec compiler/warnings, scenario "Many places in the
; editor") for at most 8 places per name and compile, then one "divfrac: 2
; more": 10 whole divisions under a Quick destination (the console prints
; all 10: tests/ab3/model/warn-divfrac-many). The values are the
; exception's, as without the warning.
!TestCase{divfrac_limit}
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
