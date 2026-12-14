; windowslib-window-newlook-menus (#1383) - Window opens its window with
; OpenWindow(NewWindow), without WA_NewLookMenus: on Kickstart 3.x
; Intuition draws old-look menus, whose check mark and Amiga-key images
; keep their own two pens: on the Workbench's white menu panel (window
; pens 1/2) a black box with a grey check and a grey box with a black
; Amiga key, where the Workbench shows black on white.
; Here: windows on the Workbench screen (Kickstart 3.1); the window's
; WFLG_NEWLOOKMENUS flag (Window.Flags $200000) and its CheckMark against
; the screen's DrawInfo (GetScreenDrawInfo: dri_CheckMark, the bar pens
; BARDETAILPEN and BARBLOCKPEN).
; Correct (the user's variant C, 2026-12-13): a window whose pens are the
; screen's bar pens (1/2 on the Workbench) opens with new-look menus: the
; flag set and the screen's check mark; a window with other pens (0/1)
; keeps the old look.
DEFTYPE .l

; the DrawInfo of screen sc: its pens BARDETAILPEN, BARBLOCKPEN (bd, bb)
; and its check mark (cm)
Statement drawinfo{sc}
  SHARED ib,bd,bb,cm,dri
  GetReg d0,sc : MOVE.l d0,a0 : GetReg d1,ib : MOVE.l d1,a6 : JSR -690(a6) : PutReg d0,dri
  pn=Peek.l(dri+4)
  bd=Peek.w(pn+18) : bb=Peek.w(pn+20) : cm=Peek.l(dri+22)
  GetReg d0,sc : MOVE.l d0,a0 : GetReg d1,dri : MOVE.l d1,a1
  GetReg d0,ib : MOVE.l d0,a6 : JSR -696(a6)
End Statement

!TestBatchInit
  Dim nm.l(8) : Poke.s &nm(0),"intuition.library"
  GetReg d0,&nm(0) : MOVE.l d0,a1 : MOVEQ #39,d0 : MOVE.l 4,a6 : JSR -552(a6) : PutReg d0,ib
  !Require{ib<>0,"intuition_v39"}
!EndTestBatchInit

!TestCase{bar_pens}
  FindScreen 0
  Window 0,40,30,200,80,$1000+$2+$4,"newlook",1,2
  w0=Peek.l(Addr Window(0))
  drawinfo{Peek.l(w0+46)}
  !Require{bd=1 AND bb=2,"workbench_bar_pens"}
  !CheckEq{Peek.l(w0+24)&$200000,$200000,"newlook_flag"}
  !CheckEq{Peek.l(w0+100),cm,"checkmark"}
  CloseWindow 0
!EndTestCase

!TestCase{other_pens}
  FindScreen 0
  Window 0,40,30,200,80,$1000+$2+$4,"oldlook",0,1
  w0=Peek.l(Addr Window(0))
  drawinfo{Peek.l(w0+46)}
  !Check{Peek.l(w0+100)<>cm,"old_checkmark"}
  !CheckEq{Peek.l(w0+24)&$200000,0,"no_newlook_flag"}
  CloseWindow 0
!EndTestCase
