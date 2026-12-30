; warn_handler - the warnings of the SetErr handlers (change seterr-scope):
; clrerrscope, a ClrErr in a block without a SetErr, and seterrreturn, a
; Return right behind the SetErr of its subroutine
  ready=1
  SetErr
    Goto over
  End SetErr
  If ready
    ClrErr                              ; clrerrscope
  End If
  For i=1 To 3
    SetErr
      ClrErr
      If ready Then ClrErr              ; clrerrscope: a block of its own
      Goto skip
    End SetErr
    ClrErr
.skip
  Next
  While ready
    ClrErr                              ; the SetErr stands behind it
    ready=0
    SetErr
      Goto over
    End SetErr
  Wend
  If ready
    SetErr
      Goto over
    End SetErr
  Else
    ClrErr                              ; clrerrscope: another branch
  End If
  Repeat
    If ready
      SetErr
        Goto over
      End SetErr
    End If
    ClrErr                              ; clrerrscope: the SetErr is in the If
  Until ready=0
  ClrErr
  Goto over
.helper
  SetErr
    End
  End SetErr
  Return                                ; seterrreturn
.sameline
  SetErr:End:End SetErr:Return          ; seterrreturn
.guard
  SetErr
    End
  End SetErr
  ready=2
  Return
.between
  SetErr
    End
  End SetErr
.there
  Return
.inblock
  If ready
    SetErr
      End
    End SetErr
  End If
  Return
.empty
  SetErr
  End SetErr
  Return
Statement endit{}
  If ready
    ClrErr                              ; clrerrscope
  End If
  ClrErr
End Statement
.over
  NPrint "ok"
  End
