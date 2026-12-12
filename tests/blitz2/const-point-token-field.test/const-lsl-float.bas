; const-point-token-field.test/const-lsl-float.bas: a constant with a point beyond
; the Quick range as the count of LSL in a # constant: "Illegal Constant
; Expression", as in the originals (#1355; before: "Illegal Operator for Type")
#c=1 LSL 65535.0
End
