; expr-stack.test/calls31-brackets32.bas: 31 nested calls of Abs around 32
; parentheses (the #1080 case): within the original's tables, which
; compile it; the port too since single-expression-emitter task 5.4
; (refused by the 32 KB stack before: about 33 KB)
Macro o
((((((((
End Macro
Macro c
))))))))
End Macro
Macro a
Abs(Abs(Abs(Abs(Abs(Abs(Abs(Abs(
End Macro
b.l = -3
b = !a!a!a Abs(Abs(Abs(Abs(Abs(Abs(Abs(!o!o!o!o b!c!c!c!c)))))))!c!c!c
NPrint b
End
