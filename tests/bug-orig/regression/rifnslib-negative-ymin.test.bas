; rifnslib-negative-ymin - FNSClip accepts a negative ymin when runtime
; error checking is off (the release code is unchanged, an invalid
; argument, D-005; the error check is #664).  A test of the port's
; drawing (the clip test once per text line, #1251), not of an original
; bug: it keeps the original's result.  FNSPrint tests the glyph rows
; signed at ymin and unsigned at ymax: a row at a negative y passes ymin
; but not ymax and is skipped, and the rows it draws go one below the
; other from the line's y, whose offset is that of row 65536 + y (about
; 64K rows away).  This
; test records that drawing.  Made safe: the bitmap's plane pointer is set
; 65533 rows before the plane for the print and back before reading, so
; the line's y = -3 is row 0 of the bitmap.  The font (built in memory,
; slot 1) is 16 pixels wide and 8 rows high, glyph row j of "!" the pixel
; in column j; a row of the bitmap is recorded as its pixel's column + 1
; (0: none), rows 0 to 6 one hex digit each.
; skipped (ymax 64): rows -3 to -1 skipped, glyph rows 3 to 7 at rows 0
;   to 4 ($4567800).
; tworuns (ymax 65534): row -3 (65533) passes, -2 and -1 not: glyph row 0
;   at row 0, glyph rows 3 to 7 at rows 1 to 5 ($1456780).
DEFTYPE .l

!TestCase{skipped}
  f=AllocMem_(1024,$10001)
  !Require{f<>0,"memory"}
  Poke.l f,$464E532E
  Poke.w f+4,8 : Poke.w f+6,16 : Poke.w f+8,0 : Poke.w f+10,16
  Poke.b f+33,8
  For j=0 To 7 : Poke.w f+272+j*2,32768 LSR j : Next
  BitMap 0,32,16,1
  r=InstallFNS(1,f)
  FNSOutput 0
  FNSClip 0,-5,32,64
  FNSInk 1
  a=Addr BitMap(0)+8
  p=Peek.l(a)
  Poke.l a,p-4*65533
  FNSPrint 1,0,-3,"!"
  Poke.l a,p
  v=0
  For y=0 To 6
    c=0
    For x=0 To 15
      If Point(x,y)<>0 Then c=x+1
    Next
    v=v*16+c
  Next
  RemoveFNS 1
  FreeMem_ f,1024
  !CheckEq{v,$4567800,"rows"}
!EndTestCase

!TestCase{tworuns}
  f=AllocMem_(1024,$10001)
  !Require{f<>0,"memory"}
  Poke.l f,$464E532E
  Poke.w f+4,8 : Poke.w f+6,16 : Poke.w f+8,0 : Poke.w f+10,16
  Poke.b f+33,8
  For j=0 To 7 : Poke.w f+272+j*2,32768 LSR j : Next
  BitMap 0,32,16,1
  r=InstallFNS(1,f)
  FNSOutput 0
  FNSClip 0,-5,32,65534
  FNSInk 1
  a=Addr BitMap(0)+8
  p=Peek.l(a)
  Poke.l a,p-4*65533
  FNSPrint 1,0,-3,"!"
  Poke.l a,p
  v=0
  For y=0 To 6
    c=0
    For x=0 To 15
      If Point(x,y)<>0 Then c=x+1
    Next
    v=v*16+c
  Next
  RemoveFNS 1
  FreeMem_ f,1024
  !CheckEq{v,$1456780,"rows"}
!EndTestCase
