; shapeslib-anim-delta-bounds-run (#1193) - LoadShape of an ANIM whose
; DLTA column has a run past the last row: the original wrote the run's
; rows into the next plane and from the last plane on behind the shape's
; data.
; Fixed in the port: each DLTA column is bounded by the frame's height.
; Split off shapeslib-anim-delta-bounds because the original writes behind
; the shape's data, so this test runs under the inject guard.
;
; The ANIM is generated: 16 x 1 pixels, two planes.
DEFTYPE .l

!TestCase{run_past_row}
  ; run past the last row: plane 0 col 0 run of 3 bytes $EE (the plane
  ; has only 1 row); correct: row 0 is $EE, plane 1 stays $0304
  LoadShape 0,"CORPUS:run.anim"
  d=Peek.l(Addr Shape(1)+14)
  !CheckEq{Peek.w(d) AND $FFFF,$EE02,"plane0"}
  !CheckEq{Peek.w(d+2) AND $FFFF,$0304,"plane1"}
!EndTestCase
