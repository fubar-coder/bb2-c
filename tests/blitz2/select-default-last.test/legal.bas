; legal.bas: none of these is an error
x=2
Select x
  Case 1
    Select x                       ; a whole Select in the body of a Case
      Case 1
        NPrint "one"
      Default
        NPrint "other"
    End Select
  Case 2                           ; its Default is not this Select's
    NPrint "two"
  Default
    Select x                       ; Cases and a Default inside Default
      Case 3
        NPrint "three"
      Default
        Select x
          Case 4
            NPrint "four"
        End Select
    End Select
    Select x
      Default
    End Select
End Select
Select x                           ; the next Select begins anew
  Case 2
    NPrint "two"
  Default
End Select
Select x : Default : End Select
Select x : Case 2 : End Select
End
