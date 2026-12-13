; menus - a menu strip with shortcuts, check marks and subitems
;
; Shows: MenuTitle, MenuItem with keyboard shortcuts (Right Amiga and the
; key), toggle items with a check mark, items that exclude each other,
; SubItem, MenuState to switch an item off, SetMenu, and the menu events
; with MenuHit, ItemHit, SubHit and MenuChecked.
; Pick Draw and a shape (or press Right Amiga and B, C or L) to draw it.
; From the Shell: menus [SECONDS] ends by itself after SECONDS.
;
; This example may be used, copied and changed without restriction.

; window flags: sizing, dragging, depth and close gadget, active at once,
; and GIMMEZEROZERO
; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

#flags=$1+$2+$4+$8+$1000+$400

endafter=0 : If NumPars>0 Then endafter=Val(Par$(1))

; menu list 0; the flags: 0 a plain item, 1 a toggle, 3 a toggle that
; starts checked, 2 and 4 the same but excluding the other items
; the longest item ends in spaces: the width of a menu is that of its longest
; text, and the shortcut (Amiga key and letter) is drawn over its right end
MenuTitle 0,0,"Project"
MenuItem 0,0,0,0,"Clear window     ","K"
MenuItem 0,0,0,1,"------------"
MenuItem 0,0,0,2,"Quit","Q"
MenuTitle 0,1,"Draw"
MenuItem 0,0,1,0,"Shapes    "
; the longest subitem ends in spaces, as the item "Clear window" above
SubItem 0,0,1,0,0,"Box","B"
SubItem 0,0,1,0,1,"Circle     ","C"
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
End
