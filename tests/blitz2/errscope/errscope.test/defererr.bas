; beside a SetErr: in its block, in its handler, beside an empty one
While x
  Defer CloseFile 0
  SetErr
    Defer CloseFile 1
    Goto out
  End SetErr
  SetErr
  End SetErr
  ClrErr
Wend
.out
