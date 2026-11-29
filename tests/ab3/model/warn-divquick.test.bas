; warn-divquick - the warning divquick (change type-system-rework, spec
; compiler/warnings, scenario "A typed parameter and no destination"): a
; whole division beside a Quick keeps its fraction also without a
; destination (NPrint q+w/2: divquick) and in a comparison (If w/2>...);
; a whole division at a typed Quick parameter is divfrac.
Statement wdq_pq{x.q}
  SHARED wdq_p.q
  wdq_p=x
End Statement
!TestCase{divquick}
  q.q=20.875 : w.w=201
  wdq_pq{1/16}
  NPrint q+w/2
  c.w=0
  If w/2>q+79.5 Then c=1
  !CheckFltNear{wdq_p,0.0625,0,"parameter"}
  !CheckEq{c,1,"compare"}
!EndTestCase
