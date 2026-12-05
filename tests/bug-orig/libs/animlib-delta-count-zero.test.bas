; animlib-delta-count-zero (#1258) - NextFrame loops over the count of a
; "same" op (0, count, value) and of a "uniq" op ($80 | count, the bytes)
; with SUBQ #1 on a word : DBF: a count of 0 runs 65536 times, so the
; column is written 65536 rows down (far behind the bitmap), and a uniq
; op takes 65536 data bytes.  Both the MOVE and the EOR path.
; Here: an ANIM (generated) of 16 x 1 pixels, one plane (2 bytes per
; row); after InitAnim plane 0 of the bitmap is pointed at a block of
; 131072 bytes filled with $55 (65536 rows: what the original writes
; stays inside it; restored before the end).  1. a run of count 0, value
; $FF; 2. a uniq op $80 followed by 65536 bytes 0 (the DLTA holds them,
; so the original reads inside the chunk), the second delta: the block
; is filled again behind the first; 3. the run of 1 with EOR.
; Row 100 (offset 200) shows the loop.
; Correct: a count of 0 writes no row, row 100 stays $55.
DEFTYPE .l

Statement fillbuf{b.l}
  For i.l=0 To 131068 Step 4
    Poke.l b+i,$55555555
  Next
End Statement

!TestCase{same_zero}
  b=AllocMem_(131072,1)
  !Require{b<>0,"memory"}
  fillbuf{b}
  BitMap 0,16,1,1
  LoadAnim 0,"CORPUS:zero.anim"
  InitAnim 0
  q=Addr BitMap(0)+8
  p=Peek.l(q)
  Poke.l q,b
  NextFrame 0
  Poke.l q,p
  v=Peek.b(b+200) AND 255
  FreeMem_ b,131072
  !CheckEq{v,$55,"row_100"}
!EndTestCase

!TestCase{uniq_zero}
  b=AllocMem_(131072,1)
  !Require{b<>0,"memory"}
  BitMap 0,16,1,1
  LoadAnim 0,"CORPUS:zero.anim"
  InitAnim 0
  q=Addr BitMap(0)+8
  p=Peek.l(q)
  Poke.l q,b
  NextFrame 0
  fillbuf{b}
  NextFrame 0
  Poke.l q,p
  v=Peek.b(b+200) AND 255
  FreeMem_ b,131072
  !CheckEq{v,$55,"row_100"}
!EndTestCase

!TestCase{eor_same_zero}
  b=AllocMem_(131072,1)
  !Require{b<>0,"memory"}
  fillbuf{b}
  BitMap 0,16,1,1
  LoadAnim 1,"CORPUS:zeroeor.anim"
  InitAnim 1
  q=Addr BitMap(0)+8
  p=Peek.l(q)
  Poke.l q,b
  NextFrame 1
  Poke.l q,p
  v=Peek.b(b+200) AND 255
  FreeMem_ b,131072
  !CheckEq{v,$55,"row_100"}
!EndTestCase
