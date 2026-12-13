; menuslib-shortcut-width (#1382) - SetMenu gives every item of a list
; the width of its widest text (+ 2 * MenuGap), also to an item with a
; shortcut: Intuition draws the Amiga-key image and the key at the right
; end of the item, over the end of its text ("Save 8SVX..." shows as
; "Save 8SV").
; Here: own screens with topaz 8, windows with the pens 0/1 (old-look
; menus); a menu with "Save 8SVX..." (shortcut S, 12 characters = 96
; pixels), "Quit" (Q) and a plain item, and an item with the subitems
; "Box" (B) and "Circle" (C, 48 pixels); the Width of the items after
; SetMenu, and after a second SetMenu.  Intuition's old-look layout
; (measured on Kickstart 2.04 and 3.1 with the menu opened): the image
; region of the Amiga key 23 pixels wide on a hires screen, 14 on a lores
; one, the key (8 pixels) and 4 pixels behind it.
; Correct: an item with a shortcut is as wide as its text + 2 * MenuGap
; (4) + the image + the key + 4: hires 96+8+23+8+4 = 139, the subitems
; 48+8+35 = 91; lores 96+8+14+8+4 = 130 and 48+8+26 = 82.  A plain
; item of the list gets the same width; a second SetMenu changes nothing.
DEFTYPE .l

Statement mkmenus{}
  MenuTitle 0,0,"Project"
  MenuItem 0,0,0,0,"Save 8SVX...","S"
  MenuItem 0,0,0,1,"Quit","Q"
  MenuItem 0,0,0,2,"Plain"
  MenuTitle 0,1,"Draw"
  MenuItem 0,0,1,0,"Shapes"
  SubItem 0,0,1,0,0,"Box","B"
  SubItem 0,0,1,0,1,"Circle","C"
End Statement

; the Width of the items of menu 0 (w0-w2) and of the subitems of item 0
; of menu 1 (s0, s1)
Statement widths{}
  SHARED w0,w1,w2,s0,s1
  m=Peek.l(Addr MenuList(0))
  i=Peek.l(m+18)
  w0=Peek.w(i+8) : i=Peek.l(i) : w1=Peek.w(i+8) : i=Peek.l(i) : w2=Peek.w(i+8)
  m=Peek.l(m)
  i=Peek.l(Peek.l(m+18)+28)
  s0=Peek.w(i+8) : s1=Peek.w(Peek.l(i)+8)
End Statement

!TestCase{hires}
  Screen 0,0,0,640,200,2,$8000,"hires",1,2
  mkmenus{}
  Window 0,0,12,400,100,$1000,"m",0,1
  SetMenu 0
  widths{}
  !CheckEq{w0,139,"save"}
  !CheckEq{w1,139,"quit"}
  !CheckEq{w2,139,"plain"}
  !CheckEq{s0,91,"box"}
  !CheckEq{s1,91,"circle"}
  SetMenu 0
  widths{}
  !CheckEq{w0,139,"save_again"}
  !CheckEq{s1,91,"circle_again"}
  CloseWindow 0
  CloseScreen 0
!EndTestCase

!TestCase{lores}
  Screen 0,0,0,320,200,2,0,"lores",1,2
  mkmenus{}
  Window 0,0,12,300,100,$1000,"m",0,1
  SetMenu 0
  widths{}
  !CheckEq{w0,130,"save"}
  !CheckEq{w2,130,"plain"}
  !CheckEq{s0,82,"box"}
  !CheckEq{s1,82,"circle"}
  CloseWindow 0
  CloseScreen 0
!EndTestCase
