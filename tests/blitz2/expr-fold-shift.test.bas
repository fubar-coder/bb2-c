; expr-fold-shift (#1233) - the fold of a constant shift is the 68000's
; shift.  The typing pass's own value of a constant shift shifted LSR
; arithmetically (as ASR) on the 64-bit value and gave 0 for a count of 32
; or more also for ASR, where the compiled shift takes the count modulo 64
; and an ASR of a negative number by 32 to 63 is -1: NPrint (-8 ASR 40)+qh
; printed .5, its variable form -.5.
; Correct (spec compiler/expression-types, "A constant expression gives
; the value of its variable form", the scenario "Shifts (#1233, the
; constant shift beside a Quick)"; "A shift keeps the type of its left
; operand"): the constant form gives its variable form's value (each
; constant a variable of its smallest type, the minus before 8 the unary
; minus, -8 a Word): -8 ASR 40 is -1, -8 LSR 1 2147483644 (the Word
; shifted as a Long, #1244; beside the Quick 0.5 printed as the Float
; 2.147483E+9), -8 LSR 40 is 0, 1 LSL 40 is 0 and 1 LSL 64 is 1 (the count
; modulo 64).
!TestCase{printed}
  qh=0.5 : b8.b=8 : b1.b=1 : b40.b=40
  NPrint (-8 ASR 40)+qh
  NPrint (-b8 ASR b40)+qh
  NPrint (-8 LSR 1)+qh
  NPrint (-b8 LSR b1)+qh
  NPrint (-8 LSR 40)+qh
  NPrint (-b8 LSR b40)+qh
!EndTestCase

!TestCase{under_a_long}
  b8.b=8 : b1.b=1 : b40.b=40 : b64.b=64
  xl.l=-8 ASR 40
  !CheckEq{xl,-1,"x_asr_constants"}
  yl.l=-b8 ASR b40
  !CheckEq{yl,-1,"y_asr_variables"}
  xl=-8 LSR 1
  !CheckEq{xl,2147483644,"x_lsr_constants"}
  yl=-b8 LSR b1
  !CheckEq{yl,2147483644,"y_lsr_variables"}
  xl=1 LSL 40
  !CheckEq{xl,0,"x_lsl40_constants"}
  yl=b1 LSL b40
  !CheckEq{yl,0,"y_lsl40_variables"}
  xl=1 LSL 64
  !CheckEq{xl,1,"x_lsl64_constants"}
  yl=b1 LSL b64
  !CheckEq{yl,1,"y_lsl64_variables"}
!EndTestCase
