; shapeslib-anim-planes (#1249) - LoadShape of an ANIM5 reads one plane
; offset per plane of the picture from every DLTA into a table of 8 longs
; (offs) without comparing the number of planes (BMHD, 1 to 255) with it:
; from 9 planes on, the offsets of plane 9 and up are written behind the
; table (in the original over the code of DecodeShapes).
; Here (generated) an ANIM5 of 16 x 1 pixels with 9 planes (plane 0
; $0102, plane 1 $0304 ... plane 8 $1112) and one delta frame whose DLTA
; has 16 longs of 0: the original writes one long of 0 behind the table
; (over two instructions of DecodeShapes, which the test does not use)
; and makes shape 1.  SetErr catches the error.
; Correct: LoadShape refuses the delta frames with "ANIM format not
; supported" (caught: the handler checks that shape 0 holds the first
; frame and shape 1 stays empty, and ends the program).
DEFTYPE .l

!TestCase{anim_planes}
  SetErr
    d=Peek.l(Addr Shape(0)+14)
    !CheckEq{Peek.w(Addr Shape(0)),16,"shape0_width"}
    !CheckEq{Peek.w(d) AND $FFFF,$0102,"shape0_plane0"}
    !CheckEq{Peek.w(d+16) AND $FFFF,$1112,"shape0_plane8"}
    !CheckEq{Peek.w(Addr Shape(1)),0,"shape1_width"}
    End
  End SetErr
  ; act
  LoadShape 0,"CORPUS:planes.anim"
  !CheckEq{Peek.w(Addr Shape(1)),0,"loaded_shape1_width"}
  !Check{0,"not_refused"}
!EndTestCase
