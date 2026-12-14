; windowslib-windowtags-default-pens (#1389) - an extension of the port,
; not a bug of the original: WindowTags whose tags give no WA_DetailPen
; and WA_BlockPen opens its window as Window with the pens -1,-1.  The
; original leaves the pens to Intuition, which takes the screen's pens
; 0,1.
; Here: windows on the Workbench screen of the a500-204 (Kickstart 2.04)
; and the a1200 (3.1) with a tag list of position and size only, and one
; with WA_DetailPen 0 and WA_BlockPen 1; the window's DetailPen and
; BlockPen (Window +98, +99) against the screen's DrawInfo (V39:
; BARDETAILPEN, BARBLOCKPEN).
; Correct (the user's decisions of 2026-12-14): without pen tags the
; window gets on intuition V39 and later the screen's bar pens, below V39
; the screen's pens 0,1; pens the tags give stay.
DEFTYPE .l

; the bar pens of screen sc (bd, bb) from its DrawInfo (V39 and later)
Statement barpens{sc}
  SHARED ib,bd,bb,dri
  GetReg d0,sc : MOVE.l d0,a0 : GetReg d1,ib : MOVE.l d1,a6 : JSR -690(a6) : PutReg d0,dri
  pn=Peek.l(dri+4)
  bd=Peek.w(pn+18) : bb=Peek.w(pn+20)
  GetReg d0,sc : MOVE.l d0,a0 : GetReg d1,dri : MOVE.l d1,a1
  GetReg d0,ib : MOVE.l d0,a6 : JSR -696(a6)
End Statement

!TestBatchInit
  Dim nm.l(8) : Poke.s &nm(0),"intuition.library"
  GetReg d0,&nm(0) : MOVE.l d0,a1 : MOVEQ #0,d0 : MOVE.l 4,a6 : JSR -552(a6) : PutReg d0,ib
  !Require{ib<>0,"intuition"}
  iv=Peek.w(ib+20)
  Dim t.l(20)                         ; room behind TAG_DONE (the original writes there)
!EndTestBatchInit

!TestCase{no_pen_tags}
  FindScreen 0
  t(0)=$80000064 : t(1)=40 : t(2)=$80000065 : t(3)=30
  t(4)=$80000066 : t(5)=200 : t(6)=$80000067 : t(7)=80 : t(8)=0
  WindowTags 0,$1000+$2+$4,"tags",&t(0)
  w0=Peek.l(Addr Window(0))
  If iv>=39
    barpens{Peek.l(w0+46)}
    edp=bd : ebp=bb
  Else
    edp=0 : ebp=1
  EndIf
  !CheckEq{Peek.b(w0+98) AND 255,edp,"detail_pen"}
  !CheckEq{Peek.b(w0+99) AND 255,ebp,"block_pen"}
  CloseWindow 0
!EndTestCase

!TestCase{pen_tags}
  FindScreen 0
  t(0)=$80000064 : t(1)=40 : t(2)=$80000065 : t(3)=30
  t(4)=$80000066 : t(5)=200 : t(6)=$80000067 : t(7)=80
  t(8)=$80000068 : t(9)=0 : t(10)=$80000069 : t(11)=1 : t(12)=0
  WindowTags 0,$1000+$2+$4,"tags",&t(0)
  w0=Peek.l(Addr Window(0))
  !CheckEq{Peek.b(w0+98) AND 255,0,"detail_pen"}
  !CheckEq{Peek.b(w0+99) AND 255,1,"block_pen"}
  CloseWindow 0
!EndTestCase
