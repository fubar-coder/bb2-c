; a label behind a jump in the code of a SetInt routine and of a handler begins no subroutine
Defer CloseFile 0
SetInt 5
  Goto i2
.i1
  Goto i3
.i2
  Goto i1
.i3
End SetInt
Defer CloseFile 1
SetErr
  End
.h1
  End
End SetErr
Defer CloseFile 2
End
