; warn-divfrac - the warning divfrac (change type-system-rework, spec
; compiler/warnings, "The type exceptions warn"): a whole division under a
; Quick destination keeps its fraction (the whole-division exception), at
; each place, also where the value is the same (4/2) and at a typed Quick
; parameter; the values are those of the exception.
Statement wdf_pq{x.q}
  SHARED wdf_p.q
  wdf_p=x
End Statement
!TestCase{divfrac}
  w.w=200
  x.q=w/9
  y.q=4/2
  wdf_pq{1/16}
  !CheckFltNear{x,22.2222,0.0001,"x_quick"}
  !CheckFltNear{y,2,0,"y_quick"}
  !CheckFltNear{wdf_p,0.0625,0,"parameter"}
!EndTestCase
