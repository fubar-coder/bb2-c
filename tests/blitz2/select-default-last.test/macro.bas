; macro.bas: the Case comes from a macro, the line is the call's
Macro is
  Case `1 : NPrint "`1"
End Macro
x=2
Select x
  !is{1}
  Default
    NPrint "default"
  !is{2}
End Select
End
