; const-eval-errors.test/over-moveq-point.bas: an operand of MOVEQ with a point beyond a
; Byte: its value is not whole, "Illegal Constant Expression" as in the
; originals (#1297)
MOVEQ #100000.5,d0
End
