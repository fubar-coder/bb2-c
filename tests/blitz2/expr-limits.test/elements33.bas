; expr-limits.test/elements33.bas: the case elements_32 with one element
; more (fl{v} in place of the last v): 33 pending elements, one more than
; the compiler takes
Function.l fl{x.l}
  Function Return x
End Function
Macro pk
v And v=v+v*v&v LSL v BitTst fl{
End Macro
v.l = 1
r.l = !pk!pk!pk v And v=v+v*v&v LSL v BitTst fl{v}}}}
NPrint r
End
