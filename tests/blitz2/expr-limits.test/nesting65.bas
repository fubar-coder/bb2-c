; expr-limits.test/nesting65.bas: 32 times NOT and a minus sign around b,
; an operand nested 65 levels deep, one more than the typing pass takes:
; "Expression too Complex"
Macro nm
NOT -NOT -NOT -NOT -NOT -NOT -NOT -NOT -
End Macro
b.l = 3
r.l = !nm!nm!nm!nm b
NPrint r
End
