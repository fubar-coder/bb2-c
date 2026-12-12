; const-eval-errors.test/type-shift.bas: a shift by a constant that is a
; Float (0.1; a constant with a point that is a Quick is the Quick
; variable of its value: const-eval, #p11): "Illegal Constant
; Expression", as in the originals (#1355; before: "Illegal Operator for
; Type")
#c=1 LSL 0.1
End
