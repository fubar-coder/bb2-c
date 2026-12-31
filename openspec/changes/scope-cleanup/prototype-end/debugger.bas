DEFTYPE .l
Macro defer
  MOVEQ #1,d0
  LEA `1(pc),a0
  TokeJsr $d803
End Macro
Macro ends
  PEA (a7)
  TokeJsr $d808
  ADDQ.l #4,a7
End Macro
Statement note{k}
  Shared ran
  ran=ran*10+k
End Statement
Statement mark{k}
  If WriteFile(0,"TEST:ran"+Str$(k))
    CloseFile 0
  EndIf
End Statement
Dim q(5)
j=9
BRA go
.d1
note{1}
RTS
.d2
note{2}
RTS
.d3
mark{part}
RTS
.go
Stop
For i=1 To 1
  !defer{d1}
  !defer{d2}
  q(j)=1
  a=1
  !ends
  b=1
Next
part=2
j=9
Stop
For i=1 To 1
  !defer{d3}
  !defer{d1}
  q(j)=1
  a=2
  !ends
  b=2
Next
Stop
SetErr
  h=ran
  Goto past
End SetErr
!defer{d1}
q(j)=1
a=3
.past
ClrErr
part=4
Stop
!defer{d3}
!defer{d1}
q(j)=1
a=4
End
