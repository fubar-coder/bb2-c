; compile-run-default-buffers - COMPILE/RUN with the built-in buffer
; options (Object Buffer 32768, Libs Buffer 98304) compiles a program
; that needs more than the original's defaults (16384 and 32768) without
; the requester "Not Enough Object Memory Available!": the program is
; the menus example (examples/menus.bas) with runtime error checking and
; the debugger, which never runs here (never is 0); the cell runs the
; driver once from the editor (run=first) and looks in the log of
; that compile for the requester (docs/blitz2/deviations.md, #1388).
; Correct: no requester "Not Enough Object Memory Available!" (the line of the
; job's block of the log, not the REQUESTERS count); the program runs and v is 5.
!TestCase{buffers}
  #flags=$1+$2+$4+$8+$1000+$400
  never=0
  If never
    endafter=0 : If NumPars>0 Then endafter=Val(Par$(1))
    
    ; menu list 0; the flags: 0 a plain item, 1 a toggle, 3 a toggle that
    ; starts checked, 2 and 4 the same but excluding the other items
    MenuTitle 0,0,"Project"
    MenuItem 0,0,0,0,"Clear window","K"
    MenuItem 0,0,0,1,"------------"
    MenuItem 0,0,0,2,"Quit","Q"
    MenuTitle 0,1,"Draw"
    MenuItem 0,0,1,0,"Shapes    "
    SubItem 0,0,1,0,0,"Box","B"
    SubItem 0,0,1,0,1,"Circle","C"
    SubItem 0,0,1,0,2,"Line","L"
    MenuItem 0,3,1,1,"  Filled"            ; a toggle, checked at the start
    MenuTitle 0,2,"Colour"
    MenuItem 0,4,2,0,"  Black"             ; three items that exclude each
    MenuItem 0,2,2,1,"  White"             ; other, Black checked
    MenuItem 0,2,2,2,"  Blue"
    MenuState 0,0,1,Off                    ; the line can't be picked
    
    FindScreen 0
    Window 0,40,30,360,150,#flags,"Menus",1,2
    SetMenu 0
    WLocate 4,4 : Print "Hold the right mouse button for the menus"
    
    pen=1 : picks=0 : shapes=0
    x=10 : y=20                            ; where the next shape goes
    done=False : ticks=0
    Repeat
      ev.l=Event
      Select ev
        Case $100                          ; a menu was picked
          picks+1
          Select MenuHit
            Case 0                         ; Project
              If ItemHit=0 Then InnerCls 0 : x=10 : y=20
              If ItemHit=2 Then done=True
            Case 1                         ; Draw
              If ItemHit=0
                filled=MenuChecked(0,1,1)
                Select SubHit
                  Case 0
                    If filled Then WBox x,y,x+40,y+25,pen Else WLine x,y,x+40,y,x+40,y+25,x,y+25,x,y,pen
                  Case 1
                    WCircle x+20,y+12,12,pen
                    If filled Then WCircle x+20,y+12,6,pen
                  Case 2
                    WLine x,y+25,x+40,y,pen
                End Select
                shapes+1
                x+50 : If x>InnerWidth-50 Then x=10 : y+32
                If y>InnerHeight-30 Then y=20
              EndIf
            Case 2                         ; Colour: the number of the pen
              Select ItemHit
                Case 0 : pen=1
                Case 1 : pen=2
                Case 2 : pen=3
              End Select
          End Select
        Case $200
          done=True
        Case 0
          VWait : ticks+1
      End Select
      If endafter>0 AND ticks>=endafter*50 Then done=True
    Until done
    
    f=MenuChecked(0,1,1)
    CloseWindow 0
    DefaultOutput
    NPrint picks," menu picks, ",shapes," shapes drawn"
    If f Then NPrint "Filled was on at the end" Else NPrint "Filled was off at the end"
  EndIf
  !CheckEq{v,5,"v"}
!EndTestCase
