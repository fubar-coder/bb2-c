; in a subroutine only a handler calls
SetErr
  Gosub fail
End SetErr
End
fail:
ErrFail
Return
