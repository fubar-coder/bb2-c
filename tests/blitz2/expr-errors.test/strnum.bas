; expr-errors.test/strnum.bas: a number added to a String in a numeric
; expression (one error)
a$ = "x"
x.l = a$ + 1
NPrint x
End
