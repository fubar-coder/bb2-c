; expr-limits.test/minus64.bas: 64 times a minus sign and a parenthesis,
; one parenthesis more than the precedence stack takes: "Precedence Stack Overflow"
; as in the original (its stack lies within a few dozen bytes of the bound of
; the stack check, #1267, which would end it with "Expression too Complex")
Macro mb
-(-(-(-(-(-(-(-(
End Macro
Macro c
))))))))
End Macro
b.l = 3
r.l = !mb!mb!mb!mb!mb!mb!mb!mb b!c!c!c!c!c!c!c!c
NPrint r
End
