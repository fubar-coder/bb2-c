; const-point-token-field.test/const-float-and.bas: a constant with a point beyond
; the Quick range as the left operand of AND in a # constant: "Illegal
; Operator for Type", as before and in the originals
#c=65535.0 AND $c003
End
