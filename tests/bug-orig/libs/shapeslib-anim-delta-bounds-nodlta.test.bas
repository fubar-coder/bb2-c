; shapeslib-anim-delta-bounds-nodlta (#1193) - LoadShape of an ANIM whose
; last ANHD has no DLTA: the original read the missing DLTA as $FF bytes
; (iffbyte's -1 at the end of the file) and applied up to 255 ops of up
; to 127 rows each, far behind the shape's data.
; Fixed in the port: a missing DLTA leaves the frame unchanged and ends
; the load.  Split off shapeslib-anim-delta-bounds because the original
; writes behind the shape's data, so this test runs under the inject guard.
;
; The ANIM is generated: 16 x 1 pixels, two planes.
DEFTYPE .l

!TestCase{no_dlta}
  ; no DLTA after the last ANHD; correct: the frame stays the copy,
  ; plane 0 $0102, plane 1 $0304
  LoadShape 0,"CORPUS:nodlta.anim"
  d=Peek.l(Addr Shape(1)+14)
  !CheckEq{Peek.w(d) AND $FFFF,$0102,"plane0"}
  !CheckEq{Peek.w(d+2) AND $FFFF,$0304,"plane1"}
!EndTestCase
