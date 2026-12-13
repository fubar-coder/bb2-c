; gadgetslib-cycle-text-tail (#1381) - a cycling text gadget (TextGadget
; with "|" in its text) is as wide as its longest part; cycling changes
; only the IntuiText's IText and redraws the gadget with RefreshGList,
; which draws the new text over the old one: a shorter part leaves the
; tail of a longer one ("Triangle" -> "Organ" shows "Organgle").
; Here: on an own 8 colour screen, a borderless window with the gadget
; "WWWW|I" (the second part one character wide); the pixels of the text
; area behind the first character (ReadPixel of the window's RastPort)
; are counted before and after the gadget shows "I": by SetGadgetStatus
; and Redraw, and by a click (a gadget up put to the window's port by the
; program, as windowslib-stringgadget-double-up; Event cycles the text).
; Correct: after the switch to "I" the area behind it is background
; (pen 0), no pixel of "WWWW" stays.
DEFTYPE .l

; the number of pixels with a pen other than 0 in the text area of
; gadget g behind its first character (8 pixels of topaz 8) -> v
Statement tail{g}
  SHARED gfx,rp,v,pp
  it=Peek.l(g+26)
  x0=Peek.w(g+4)+Peek.w(it+4)+8 : x1=Peek.w(g+4)+Peek.w(g+8)-Peek.w(it+4)-1
  y0=Peek.w(g+6)+Peek.w(it+6) : y1=y0+7
  v=0
  For yy=y0 To y1
    For xx=x0 To x1
      GetReg d0,gfx : MOVE.l d0,a6
      GetReg d0,rp : MOVE.l d0,a1
      GetReg d1,yy
      GetReg d0,xx
      JSR -318(a6)
      PutReg d0,pp
      If pp<>0 Then v+1
    Next
  Next
End Statement

; put a gadget up of gadget eia to the port of window w0, from the
; message buffer pm
Statement post{pm,eia}
  SHARED rport,port,w0
  For k=0 To 15 : Poke.l pm+k*4,0 : Next
  Poke.l pm+14,rport : Poke.w pm+18,52
  Poke.l pm+20,$40 : Poke.l pm+28,eia : Poke.l pm+44,w0
  GetReg d0,pm : MOVE.l d0,a1 : GetReg d0,port : MOVE.l d0,a0
  MOVE.l 4,a6 : JSR -366(a6)
End Statement

!TestCase{set_status}
  Screen 0,0,0,320,200,3,0,"cycle",1,2
  Dim nm.l(8) : Poke.s &nm(0),"graphics.library"
  GetReg d0,&nm(0) : MOVE.l d0,a1 : MOVE.l 4,a6 : JSR -408(a6) : PutReg d0,gfx
  TextGadget 0,10,20,0,1,"WWWW|I"
  Window 0,20,30,200,80,$0800,"",0,1,0
  rp=RastPort(0)
  g=Peek.l(Addr GadgetList(0))
  tail{g} : !Require{v>0,"wwww_drawn"}
  SetGadgetStatus 0,1,2 : Redraw 0,1
  !CheckEq{GadgetStatus(0,1),2,"shows_i"}
  tail{g} : !CheckEq{v,0,"tail_cleared"}
  CloseWindow 0
  CloseScreen 0
!EndTestCase

!TestCase{click}
  Screen 0,0,0,320,200,3,0,"cycle",1,2
  Dim nm.l(8) : Poke.s &nm(0),"graphics.library"
  GetReg d0,&nm(0) : MOVE.l d0,a1 : MOVE.l 4,a6 : JSR -408(a6) : PutReg d0,gfx
  TextGadget 0,10,20,0,1,"WWWW|I"
  DefaultIDCMP $40
  Window 0,20,30,200,80,$0800,"",0,1,0
  rp=RastPort(0)
  w0=Peek.l(Addr Window(0)) : port=Peek.l(w0+86)
  rport=CreateMsgPort("")
  Dim mb.l(16)
  g=Peek.l(Addr GadgetList(0))
  tail{g} : !Require{v>0,"wwww_drawn"}
  post{&mb(0),g}
  ev=Event
  !Require{ev=$40,"gadget_up"}
  !CheckEq{GadgetStatus(0,1),2,"shows_i"}
  tail{g} : !CheckEq{v,0,"tail_cleared"}
  CloseWindow 0
  CloseScreen 0
!EndTestCase
