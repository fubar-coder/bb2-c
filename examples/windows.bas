; windows - a window on the Workbench screen, drawing and window events
;
; Shows: FindScreen, Window with its flags, drawing in a window (WCls,
; WLine, WBox, WCircle, WEllipse, WPlot, WLocate and Print), and the
; events of a window: the close gadget, a mouse click, a key and a new
; size, read with Event, EventCode, WMouseX and WMouseY.
; Click into the window to draw a circle, Space draws the picture again, Esc
; or the close gadget ends the program.
; From the Shell: windows [SECONDS] ends by itself after SECONDS.
;
; This example may be used, copied and changed without restriction.

; window flags: sizing, dragging, depth and close gadget, active at once,
; and GIMMEZEROZERO (drawing starts inside the borders)
; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

#flags=$1+$2+$4+$8+$1000+$400

endafter=0 : If NumPars>0 Then endafter=Val(Par$(1))

; draws the picture into the inner part of the window
Statement drawpicture{}
  w=InnerWidth : h=InnerHeight
  WCls 0
  WBox 4,4,w-5,h-5,3                 ; a filled box in colour 3
  WBox 10,10,w-11,h-11,0
  For x=10 To w-11 Step 12           ; lines from the bottom edge
    WLine w/2,10,x,h-11,1
  Next
  WCircle w/4,h/2,h/5,2
  WEllipse w*3/4,h/2,w/8,h/5,2
  For i=0 To 40                      ; a few dots
    WPlot 12+i*3,14,2
  Next
  WLocate 14,16
  Print "Click, type, or resize me"
End Statement

FindScreen 0                         ; the Workbench screen
Window 0,40,30,360,150,#flags,"Blitz Basic window",-1,-1 ; -1,-1: the Workbench's pens
drawpicture{}

done=False : ticks=0 : clicks=0
Repeat
  ev.l=Event                         ; the next event, 0 if there is none
  Select ev
    Case $200                        ; the close gadget
      done=True
    Case $8                          ; a mouse button
      If EventCode=$68               ; the left button pressed
        WCircle WMouseX,WMouseY,8,1
        clicks+1
      EndIf
    Case $400                        ; a key
      If EventCode=$45 Then done=True     ; Esc
      If EventCode=$40 Then drawpicture{} ; Space
    Case $2                          ; a new size
      drawpicture{}
    Case 0                           ; nothing happened: wait a frame
      VWait : ticks+1
  End Select
  If endafter>0 AND ticks>=endafter*50 Then done=True
Until done

CloseWindow 0
DefaultOutput
NPrint "The window got ",clicks," clicks."
End
