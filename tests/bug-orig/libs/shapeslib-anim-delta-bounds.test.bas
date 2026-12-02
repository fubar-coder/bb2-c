; shapeslib-anim-delta-bounds (#1193) - LoadShape of an ANIM applied the
; ops of a DLTA column (skip rows, unique bytes, a run) without a check
; against the height of the frame: an op that went past the last row
; wrote into the next plane, and from the last plane on behind the
; shape's data.  A DLTA that ended early or was missing was read as $FF
; bytes (iffbyte's -1 at the end of the file).
; Fixed in the port: each DLTA column is bounded by the frame's height;
; a short or missing DLTA leaves the frame unchanged and ends the load.
;
; The cases whose original writes behind the shape's data run under the
; inject guard in shapeslib-anim-delta-bounds-run, -short and -nodlta; the
; two here stay inside the shape's data in the original.
;
; All ANIMs generated: 16 x 1 or 16 x 2 pixels, two planes.
DEFTYPE .l

!TestCase{delta_bounds}
  ; skip past the last row: plane 0 col 0 skips 1 row (the plane has
  ; only 1) then sets $EE; correct: plane 1 stays $0304 (original: $EE04)
  LoadShape 0,"CORPUS:skip.anim"
  d=Peek.l(Addr Shape(1)+14)
  !CheckEq{Peek.w(d) AND $FFFF,$0102,"plane0"}
  !CheckEq{Peek.w(d+2) AND $FFFF,$0304,"plane1"}
!EndTestCase

!TestCase{unique_past_row}
  ; unique bytes that start inside and run past: plane 0 col 0 writes
  ; 4 unique bytes $A1 $A2 $A3 $A4 (the plane has 2 rows); correct:
  ; rows 0,1 col 0 are $A1,$A2, plane 1 unchanged, col 1 gets $BB
  LoadShape 0,"CORPUS:unique.anim"
  d=Peek.l(Addr Shape(1)+14)
  !CheckEq{Peek.w(d) AND $FFFF,$A1BB,"plane0_row0"}
  !CheckEq{Peek.w(d+2) AND $FFFF,$A206,"plane0_row1"}
  !CheckEq{Peek.w(d+4) AND $FFFF,$0304,"plane1_row0"}
  !CheckEq{Peek.w(d+6) AND $FFFF,$0708,"plane1_row1"}
!EndTestCase

