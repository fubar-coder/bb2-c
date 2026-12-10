; expr-errors.test/strpi.bas: Pi added to a String, a Float that has no
; conversion to String (one error)
a$ = "x"
x.l = a$ + Pi
NPrint x
End
