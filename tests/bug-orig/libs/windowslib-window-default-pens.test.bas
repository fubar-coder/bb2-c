; windowslib-window-default-pens (#1389) - an extension of the port, not
; a bug of the original: Window with the pens -1,-1 gives a window in the
; Workbench's look on every Kickstart.  The original passes -1 to
; Intuition, which takes the screen's pens 0,1: the Workbench look on
; Kickstart 1.3 (blue on white), but on 3.1 old-look menus in the pens
; 0,1 (a black bar, the item texts black on black).
; Here: windows on the Workbench screen of the a500 (Kickstart 1.3), the
; a500-204 (2.04) and the a1200 (3.1); the window's DetailPen and
; BlockPen (Window +98, +99) and its WFLG_NEWLOOKMENUS flag (Window.Flags
; $200000) against the screen's DrawInfo (V39: BARDETAILPEN,
; BARBLOCKPEN).
; Correct (the user's decisions of 2026-12-14): -1,-1 gives on intuition
; V39 and later the screen's bar pens and new-look menus (#1383), below
; V39 the screen's pens 0,1 and the old look; a window with the explicit
; pens 1,2 keeps them on every Kickstart.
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
!EndTestBatchInit

!TestCase{neg_pens}
  FindScreen 0
  Window 0,40,30,200,80,$1000+$2+$4,"default",-1,-1
  w0=Peek.l(Addr Window(0))
  If iv>=39
    barpens{Peek.l(w0+46)}
    edp=bd : ebp=bb : enl=$200000
  Else
    edp=0 : ebp=1 : enl=0
  EndIf
  !CheckEq{Peek.b(w0+98) AND 255,edp,"detail_pen"}
  !CheckEq{Peek.b(w0+99) AND 255,ebp,"block_pen"}
  !CheckEq{Peek.l(w0+24) AND $200000,enl,"newlook_flag"}
  CloseWindow 0
!EndTestCase

!TestCase{pens_12}
  FindScreen 0
  Window 0,40,30,200,80,$1000+$2+$4,"explicit",1,2
  w0=Peek.l(Addr Window(0))
  !CheckEq{Peek.b(w0+98) AND 255,1,"detail_pen"}
  !CheckEq{Peek.b(w0+99) AND 255,2,"block_pen"}
  CloseWindow 0
!EndTestCase
