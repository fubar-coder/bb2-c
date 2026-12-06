; expr-limits.test/minus64.bas: 64 times a minus sign and a parenthesis,
; one parenthesis more than the precedence stack takes (the original: "Precedence
; Stack Overflow"; the 32 KB stack of the compiler is exhausted first, #1267:
; "Expression too Complex" at the same line)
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
