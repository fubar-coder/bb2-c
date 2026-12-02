; shapeslib-anim-delta-bounds-short (#1193) - LoadShape of an ANIM whose
; DLTA ends in the middle of a column: the original read the missing bytes
; as $FF (iffbyte's -1 at the end of the file) and applied up to 255 ops
; of up to 127 rows each, far behind the shape's data.
; Fixed in the port: a short DLTA leaves the frame unchanged and ends the
; load.  Split off shapeslib-anim-delta-bounds because the original
; writes behind the shape's data, so this test runs under the inject guard.
;
; The ANIM is generated: 16 x 1 pixels, two planes.
DEFTYPE .l

!TestCase{short_dlta}
  ; short DLTA: the DLTA names 3 ops for plane 0 col 0 but the file ends
  ; after the first; correct: the frame stays the copy, plane 0 $0102,
  ; plane 1 $0304
  LoadShape 0,"CORPUS:short.anim"
  d=Peek.l(Addr Shape(1)+14)
  !CheckEq{Peek.w(d) AND $FFFF,$0102,"plane0"}
  !CheckEq{Peek.w(d+2) AND $FFFF,$0304,"plane1"}
!EndTestCase
