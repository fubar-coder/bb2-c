; warn-types-none - no type warning in the editor where no exception
; applies (change type-system-rework, spec compiler/warnings, scenario "No
; exception"): a whole division under a Long destination, a whole sum
; without a destination, a Quick division under a Quick destination, a
; right shift under a Long destination, a Float variable converted to a
; Long and a Data.b value whose fraction is zero.
!TestCase{none}
  w.w=200 : v.w=3 : q.q=1.5 : f.f=1e10
  r.l=w/9
  NPrint w+v
  x.q=q/2
  s.l=1 LSR 7
  t.l=f
  Restore wtn_d
  Read c.b
  !CheckEq{r,22,"whole"}
  !CheckFltNear{x,0.75,0,"quick"}
  !CheckEq{s,0,"shift"}
  !CheckEq{c,1,"data"}
!EndTestCase
.wtn_d
Data.b 1.0
