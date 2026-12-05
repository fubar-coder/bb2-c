; expr-stack.test/minus32-mid15.bas: 32 times "-(" around 15 times
; "Asc(Mid$(s$," around a sum of 64 constants: within every limit of the
; original's tables, but the deepest expression known, about 61 KB of the
; compiler's stack with the typing pass of the sum
Macro no
-(-(-(-(-(-(-(-(
End Macro
Macro nc
))))))))
End Macro
Macro mo
Asc(Mid$(s$,Asc(Mid$(s$,Asc(Mid$(s$,
End Macro
Macro mc
,1)),1)),1))
End Macro
Macro t1
1+1+1+1+1+1+1+1
End Macro
b.l = 3 : s$="ab"
b = !no!no!no!no !mo!mo!mo!mo!mo!t1+!t1+!t1+!t1+!t1+!t1+!t1+!t1!mc!mc!mc!mc!mc!nc!nc!nc!nc
NPrint b
End
