; expr-stack.test/after.bas: compiled after the two sources the stack
; check refuses: 14 nested calls of Abs around a sum of 40 constants (some
; KB below the bound of 29,152 bytes) and a sum of 2000 variables
Macro ko
Abs(Abs(Abs(Abs(Abs(Abs(Abs(Abs(
End Macro
Macro kc
))))))))
End Macro
Macro t1
1+1+1+1+1+1+1+1
End Macro
Macro k10
k+k+k+k+k+k+k+k+k+k
End Macro
Macro k100
!k10+!k10+!k10+!k10+!k10+!k10+!k10+!k10+!k10+!k10
End Macro
Macro k1000
!k100+!k100+!k100+!k100+!k100+!k100+!k100+!k100+!k100+!k100
End Macro
b.l = 3 : k.l = 1
b = !ko Abs(Abs(Abs(Abs(Abs(Abs(!t1+!t1+!t1+!t1+!t1))))))!kc
NPrint b
b = !k1000+!k1000
NPrint b
End
