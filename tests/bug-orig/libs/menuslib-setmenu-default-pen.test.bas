; menuslib-setmenu-default-pen (#1389) - an extension of the port, not a
; bug of the original: a program that never calls MenuColour gets at
; SetMenu the window's DetailPen for the item texts with the default pen
; 1 when the window's BlockPen is 1, where the texts would be invisible
; on the menu panel.  The original keeps pen 1: with a window of the
; pens -1,-1 on Kickstart 1.3 and 2.04 (the screen's pens 0,1) the item
; texts are white on white (1.3) or black on black (2.04).
; Here: a menu with one item (and one subitem) attached with SetMenu to
; windows on the Workbench screen of the a500 (Kickstart 1.3), the
; a500-204 (2.04) and the a1200 (3.1) with the pens 1,2, 0,1 and -1,-1;
; then MenuColour 3 and a window with 0,1.  The FrontPen of the item's
; and the subitem's IntuiText (Window.MenuStrip +28, Menu.FirstItem +18,
; MenuItem.ItemFill +18, MenuItem.SubItem +28).
; Correct (the user's decisions of 2026-12-14): 1,2 keeps pen 1; 0,1
; gives pen 0; -1,-1 gives pen 0 below intuition V39 (the screen's pens
; 0,1) and keeps pen 1 on V39 and later (the bar pens, #1389 in
; windowslib); after MenuColour 3 the pen stays 3.
DEFTYPE .l

; the FrontPen of the first item (ip) and of its first subitem (sp) of
; the menus of window w
Statement itempens{w}
  SHARED ip,sp
  it=Peek.l(Peek.l(w+28)+18)
  ip=Peek.b(Peek.l(it+18)) AND 255
  sp=Peek.b(Peek.l(Peek.l(it+28)+18)) AND 255
End Statement

; the menu list l: one menu with an item and a subitem
Statement makemenu{l}
  MenuTitle l,0,"Project"
  MenuItem l,0,0,0,"Open"
  SubItem l,0,0,0,0,"File"
End Statement

!TestBatchInit
  Dim nm.l(8) : Poke.s &nm(0),"intuition.library"
  GetReg d0,&nm(0) : MOVE.l d0,a1 : MOVEQ #0,d0 : MOVE.l 4,a6 : JSR -552(a6) : PutReg d0,ib
  !Require{ib<>0,"intuition"}
  iv=Peek.w(ib+20)
!EndTestBatchInit

!TestCase{pens_12}
  FindScreen 0
  makemenu{0}
  Window 0,40,30,200,80,$1000+$2+$4,"menus",1,2
  SetMenu 0
  itempens{Peek.l(Addr Window(0))}
  !CheckEq{ip,1,"item_pen"}
  !CheckEq{sp,1,"subitem_pen"}
  CloseWindow 0
!EndTestCase

!TestCase{pens_01}
  FindScreen 0
  makemenu{1}
  Window 0,40,30,200,80,$1000+$2+$4,"menus",0,1
  SetMenu 1
  itempens{Peek.l(Addr Window(0))}
  !CheckEq{ip,0,"item_pen"}
  !CheckEq{sp,0,"subitem_pen"}
  CloseWindow 0
!EndTestCase

!TestCase{neg_pens}
  FindScreen 0
  makemenu{2}
  Window 0,40,30,200,80,$1000+$2+$4,"menus",-1,-1
  SetMenu 2
  itempens{Peek.l(Addr Window(0))}
  If iv>=39 Then e=1 Else e=0
  !CheckEq{ip,e,"item_pen"}
  !CheckEq{sp,e,"subitem_pen"}
  CloseWindow 0
!EndTestCase

; last: MenuColour holds for the rest of the program
!TestCase{menu_colour}
  FindScreen 0
  MenuColour 3
  makemenu{3}
  Window 0,40,30,200,80,$1000+$2+$4,"menus",0,1
  SetMenu 3
  itempens{Peek.l(Addr Window(0))}
  !CheckEq{ip,3,"item_pen"}
  !CheckEq{sp,3,"subitem_pen"}
  CloseWindow 0
!EndTestCase
