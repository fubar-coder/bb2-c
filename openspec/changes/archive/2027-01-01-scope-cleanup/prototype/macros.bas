; macros.bas - the statement Defer as the compiler would emit it, in the inline assembler
; (prototype.md).  A name is used once.  d and K are written by hand: the number of blocks open
; around the statement, and the bytes they have on the stack.
Macro defer                           ; name, d, K: Defer, its statement up to !enddefer
  MOVEQ #`2,d0
  LEA `3(a7),a1
  LEA r_`1(pc),a0
  TokeJsr $d808
  JMP x_`1
.r_`1
End Macro
Macro enddefer                        ; name
  RTS
.x_`1
End Macro
Macro blockend                        ; d, K: the end of a block with a Defer and no SetErr
  MOVE.w #`2,-(a7)
  MOVE.w #`1,-(a7)
  TokeJsr $d80b
  ADDQ.l #4,a7
End Macro
Macro clrerrd                         ; d, K: ClrErr in a program with a Defer
  MOVE.w #`2,-(a7)
  MOVE.w #`1,-(a7)
  TokeJsr $d803
  ADDQ.l #4,a7
End Macro
Macro procend                         ; the end of a procedure, without the test in front
  TokeJsr $d809
End Macro
Macro programend                      ; End
  TokeJsr $d80a
End Macro
