; warn_for - the warnings of the jumps out of and into For loops (spec
; compiler/warnings): forenter (a Goto or On Goto into a loop), popforstay (a
; block that goes on behind its Pop For), forleave (a Goto out of a loop that
; has something on the stack, without Pop For; the constant loops only with
; runtime error checking: warn_for_checks).  A warning about a line whose label
; or block end stands further down comes at the end, in the order of the lines.
  Goto main
.fore
  n=3:i=0
  For i=1 To n
    If i=2 Then Goto out1               ; forleave, forward
.back1
  Next
  Goto over1
.out1
  Goto back1                            ; forenter, back
.over1
  For i=1 To n
    If i=1 Then Goto over1b             ; none: in the loop
    If i=2
      Pop For                           ; popforstay
    EndIf
    If i=3
      Pop For
    Else                                ; popforstay: the branch ends
      n=n
    EndIf
    While i=4
      Pop For                           ; popforstay
    Wend
    Repeat
      If i=5 Then Pop For               ; popforstay
    Until 1
    Select i
      Case 6
        Pop For                         ; popforstay
      Default
        Pop For                         ; none: a jump behind it
        n=n+0
        Goto out2
    End Select
.over1b
  Next
.out2
  For j=1 To n
    For k=1 To n
      If k=1 Then Pop For:Goto nextj    ; none
      If k=2 Then Pop For:Goto out3     ; forleave: j is left over
      If k=3 Then Pop For:Pop For:Goto out3 ; none
      On k Goto nextj,nextj             ; forleave, once
      On k Goto k1,k2                   ; none
.k1
.k2
    Next
.nextj
  Next
.out3
  For c=1 To 3                          ; constant, nothing on the stack
    Goto out4                           ; forleave with checks only
  Next
.out4
  For j=1 To n
    For c=1 To 3
      If c=1 Then Goto nextj2           ; forleave with checks only
      If c=2 Then Goto fore             ; forleave, back
    Next
.nextj2
  Next
  For j=1 To n
    Goto the_for                        ; forleave, not forenter
  Next
.the_for:For j=1 To 2
    Gosub insub                         ; none
    Goto over2
.insub
    Return
.over2
  Next
  Gosub insub                           ; none
  Goto main
  On n Goto in1,in2,in1                 ; forenter, once
  For c=1 To 3
.in1
.in2
  Next
.main
  NPrint "ok"
  End
