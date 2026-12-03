; bb-blitlib-createshape-count0 (#428) - CreateShape counts its shape
; objects with SUBQ.w #1 / DBRA: a count of 0 makes 65536 objects of 32
; bytes, written from shape 1 on.  The original has no error check for
; CreateShape, not even with runtime error checking: it raises no error and
; creates the 65536 shapes.  The test gives the program its own shape table
; of 65535 shapes (jobline max=154|65535, 2 MB less 32 bytes), so the
; 65536th object lies behind the table: one object (32 bytes) is written
; there.  The test keeps those 32 bytes and puts them back under Disable_,
; and clears the shape data pointers of the shapes it created, so the
; program ends normally.  Shape 2 is a copy of shape 0 (width 16).
; Here with runtime error checking.
; Correct: the error check refuses the count 0: "CreateShape count must
; be at least 1!", nothing is written.
DEFTYPE .l

!TestCase{count_zero}
  Dim sv(15)
  BitMap 0,320,64,1
  Boxf 0,0,15,15,1
  GetaShape 0,0,0,16,16
  m=AllocMem_(256,$10002)
  !Require{m<>0,"memory"}
  a=Addr Shape(0)
  e=a+2097120
  n=0
  fb=1
  Disable_
  For i=0 To 7 : sv(i)=Peek.l(a+i*4) : sv(i+8)=Peek.l(e+i*4) : Next
  !ExpectError{"CreateShape count must be at least 1!","refused"}
  CreateShape 0,n,m,0
  ov=0
  For i=0 To 7
    If Peek.l(e+i*4)<>sv(i+8) Then ov=1
    Poke.l e+i*4,sv(i+8)
  Next
  Enable_
  fb=0
  w=Peek.w(a+64)
  For i=1 To 65534 : Poke.l a+i*32+14,0 : Next
  For i=0 To 7 : Poke.l a+i*4,sv(i) : Next
  !CheckEq{w,0,"shape2_width"}
  !CheckEq{ov,0,"behind_table"}
  FreeMem_ m,256
!EndTestCase

!TestBatchCleanup
  If fb Then Enable_ : fb=0
!EndTestBatchCleanup
