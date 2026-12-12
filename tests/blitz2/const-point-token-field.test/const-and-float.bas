; const-point-token-field.test/const-and-float.bas: a constant with a point beyond
; the Quick range as the right operand of AND in a # constant: "Illegal
; Constant Expression", as in the originals (#1355; before: "Illegal Operator for Type")
#c=$c003 AND 65535.0
End
