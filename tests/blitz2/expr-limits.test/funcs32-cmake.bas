; expr-limits.test/funcs32-cmake.bas: 32 nested Function calls with a
; ~constant~ as the innermost parameter: the 32nd call's evaluation and
; the constant's are begun (34 evaluations open) before the constant's
; element is the 33rd pending element, one more than the compiler takes
; (the last eight calls are written out: with all 32 from the macro the
; ~constant~ is computed earlier, and only 33 evaluations are open)
Function.l g{x.l}
  Function Return x
End Function
Macro gg
g{g{g{g{g{g{g{g{
End Macro
b.l = 3
b = !gg!gg!gg g{g{g{g{g{g{g{g{ ~1~}}}}}}}}}}}}}}}}}}}}}}}}}}}}}}}}
NPrint b
End
