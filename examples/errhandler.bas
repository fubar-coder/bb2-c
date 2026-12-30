; errhandler - catching runtime errors with SetErr
;
; Shows: an error handler (SetErr ... End SetErr) that runs instead of
; the error requester when a runtime error happens, how a program goes on
; after one, ClrErr to remove the handler, and checks that avoid errors
; in the first place (the result of ReadFile, the bounds of an array).
; Runtime errors are only found with runtime error checking: keep
; "Runtime Error Debugger" switched on in the compiler options.
; Runs in the Shell window (Amiga mode).
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

Dim table(9)                         ; the elements 0 to 9
stage=0 : errors=0

; The handler: it runs when a runtime error happens, with the program's
; stack as it was here. It leaves with Goto to the place where the program
; goes on. A handler that reaches End SetErr passes the error on: to the
; handler around it or, as here without one, to the error requester.
SetErr
  errors+1
  NPrint "   ...caught a runtime error, going on with the next step"
  stage+1
  Goto nextstep
End SetErr

; after an error the handler comes back here: the steps go on
.nextstep
While stage<5
  Select stage
    Case 0
      NPrint "1. Writing table(5): fine"
      table(5)=42
    Case 1
      NPrint "2. Writing table(12): the index is too large"
      i=12
      table(i)=1                     ; a runtime error
      NPrint "   (not printed)"
    Case 2
      NPrint "3. The width of shape 5, which was never made"
      w=ShapeWidth(5)                ; a runtime error
      NPrint "   (not printed)"
    Case 3
      NPrint "4. Checking first: reading a file that is not there"
      If ReadFile(0,"RAM:no such file")
        CloseFile 0
      Else
        NPrint "   ReadFile said no; no error, the program decides"
      EndIf
    Case 4
      NPrint "5. Checking the index before using it"
      i=12
      If i>=0 AND i<=9 Then table(i)=1 Else NPrint "   index ",i," is out of range"
  End Select
  stage+1
Wend

ClrErr                               ; no handler from here on
NPrint "table(5) is ",table(5)
NPrint errors," runtime errors were caught"
End
