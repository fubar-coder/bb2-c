; warn-none - no type warning where no exception applies (change
; type-system-rework, spec compiler/warnings, scenario "No exception"): a
; whole division under a Long destination, a whole sum and a whole
; division without a destination and beside no Quick, a Quick division
; under a Quick destination and a right shift under a Long destination.
!TestCase{none}
  w.w=200 : v.w=3 : q.q=1.5
  r.l=w/9
  NPrint w+v
  NPrint w/9
  x.q=q/2
  s.l=1 LSR 7
  !CheckEq{r,22,"whole"}
  !CheckFltNear{x,0.75,0,"quick"}
  !CheckEq{s,0,"shift"}
!EndTestCase
