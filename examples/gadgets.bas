; gadgets - buttons, a cycle gadget, toggles, a string and a slider
;
; Shows: a gadget list with TextGadget (a button, a gadget that cycles
; through its texts, a toggle and a button group), StringGadget and
; PropGadget, the window that holds them, and the events they send:
; GadgetHit, GadgetStatus, ButtonId, StringText$, HPropPot; and
; SetString, SetHProp and Redraw to change a gadget from the program.
; From the Shell: gadgets [SECONDS] ends by itself after SECONDS.
;
; This example may be used, copied and changed without restriction.

; window flags: dragging, depth and close gadget, active at once
; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

#flags=$2+$4+$8+$1000

endafter=0 : If NumPars>0 Then endafter=Val(Par$(1))
Dim colours$(2) : colours$(0)="red" : colours$(1)="green" : colours$(2)="blue"
Dim size$(2) : size$(0)="small" : size$(1)="medium" : size$(2)="large"

; the gadgets: GadgetList 0, each with an Id of its own
TextGadget 0,16,20,0,1,"  Hello  "         ; a plain button
; the cycling texts have one length: a shorter text drawn over a longer
; one leaves the end of the longer
TextGadget 0,104,20,0,2," Red |Green|Blue "   ; cycles through its texts
TextGadget 0,216,20,1,3," Bold "           ; flag 1: a toggle
ButtonGroup 1                              ; flag 512: in button group 1
TextGadget 0,16,40,512+1,4,"Small"
TextGadget 0,80,40,512+1,5,"Medium"
TextGadget 0,152,40,512+1,6,"Large"
StringGadget 0,72,62,0,7,40,200            ; at most 39 characters
PropGadget 0,72,82,64,8,200,10             ; flag 64: horizontal
TextGadget 0,16,102,0,9,"Reset"

FindScreen 0
Window 0,30,20,300,150,#flags,"Gadgets",1,2,0
; without GIMMEZEROZERO, WLocate counts from the top left corner of
; the window, and Print writes below that point
WLocate 16,53 : Print "Text"
WLocate 16,72 : Print "Value"
Toggle 0,4,On : Redraw 0,4                 ; "Small" selected at the start
SetHProp 0,8,0,0.09 : Redraw 0,8         ; a knob for 11 positions, 0-10

; the state line at the bottom of the window
Statement state{t$}
  WLocate 16,112 : Print LSet$(t$,34)
End Statement
state{"Click a gadget"}

done=False : ticks=0 : clicks=0
Repeat
  ev.l=Event
  Select ev
    Case $40                              ; a gadget released
      g=GadgetHit
      If g>4 AND g<=6 Then g=4            ; one Case for the button group
      Select g
        Case 1
          clicks+1 : state{"Hello number "+Str$(clicks)}
        Case 2
          state{"Colour "+colours$(GadgetStatus(0,2)-1)}
        Case 3
          If GadgetStatus(0,3) Then state{"Bold on"} Else state{"Bold off"}
        Case 4
          state{"Size "+size$(ButtonId(0,1)-4)}
        Case 7
          state{"Text: "+StringText$(0,7)}
        Case 8
          state{"Value "+Str$(Int(HPropPot(0,8)*11))}
        Case 9                            ; the program changes gadgets
          SetString 0,7,"" : Redraw 0,7
          SetHProp 0,8,0,0.09 : Redraw 0,8
          state{"Reset"}
      End Select
    Case $200
      done=True
    Case 0
      VWait : ticks+1
  End Select
  If endafter>0 AND ticks>=endafter*50 Then done=True
Until done

; what the gadgets say at the end
t$=StringText$(0,7) : v=Int(HPropPot(0,8)*11)
c$=colours$(GadgetStatus(0,2)-1) : s$=size$(ButtonId(0,1)-4)
CloseWindow 0
DefaultOutput
NPrint "Hello clicked ",clicks," times, colour ",c$,", size ",s$
NPrint "Text '",t$,"', value ",v
End
