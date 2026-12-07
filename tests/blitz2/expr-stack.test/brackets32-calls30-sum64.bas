; expr-stack.test/brackets32-calls30-sum64.bas: 32 parentheses around 30
; nested calls of Abs around a sum of 64 constants (about 57 KB of the
; compiler's stack before single-expression-emitter tasks 5.2 and 5.4; it
; compiles now)
Macro ko
Abs(Abs(Abs(Abs(Abs(Abs(Abs(Abs(
End Macro
Macro kc
))))))))
End Macro
Macro t1
1+1+1+1+1+1+1+1
End Macro
Macro po
((((((((
End Macro
Macro pc
))))))))
End Macro
b.l = 3
b = !po!po!po!po !ko!ko!ko Abs(Abs(Abs(Abs(Abs(Abs(!t1+!t1+!t1+!t1+!t1+!t1+!t1+!t1))))))!kc!kc!kc!pc!pc!pc!pc
NPrint b
End
