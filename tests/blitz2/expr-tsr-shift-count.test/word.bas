; expr-tsr-shift-count.test/word.bas: a count with a point, a Word shifted
; (compiles: the count the Quick 2.0; the original refuses it)
x.w=3
x.w=x LSL 2.0
NPrint x
End
