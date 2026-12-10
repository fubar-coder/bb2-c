; compiler-resident-const-redefine-dcb (#1361) - a constant of a resident
; that decides a size (Dcb.b #rk,$55) before the source redefines it
; (#rk=3000): the second pass of Create Executable started with the new
; value, the block grew from 1 to 3000 bytes after the first pass had
; measured the program, and the compile stopped with "Not Enough Object
; Memory Available!" (after "INCREASE 150% - RECOMPILE" the block had 3000
; bytes).
; Correct: the resident's value at the start of every pass; the block has
; one byte.
DEFTYPE .l

!TestCase{t}
  z1 = 0
  Goto over1
blk1:
  Dcb.b #rk,$55
blk1e:
  Even
over1:
  z1 = z1+1
  #rk = 3000
  !CheckEq{?blk1e-?blk1,1,"dcbcount"}
  !CheckEq{Peek.b(?blk1),$55,"fill"}
  !CheckEq{z1,1,"flow"}
!EndTestCase
