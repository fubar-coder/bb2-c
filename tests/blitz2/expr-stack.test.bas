; expr-stack (#1267, a bug of the port) - the compiler's C evaluator
; recurses (the nesting of an expression, the typing pass over it, the
; walks down a chain's operands) and checks its stack where it does: an
; expression that does not fit ends with "Expression too Complex" at its
; line instead of overrunning the stack.  The compiler's stack is 32 KB
; (COMPILERSTACK), the check refuses below 29,152 bytes of it.  The data
; sources of expr-stack.test/ are compiled after the driver by the cell's
; compiler process, in this order: minus32-mid15.bas (about 61 KB of
; stack without the check), brackets32-calls30-sum64.bas (about 57 KB)
; and calls31-brackets32.bas (31 calls with 32 parentheses inside, the
; #1080 case, about 33 KB) end with the error (asserted in
; expr-stack.test.toml).  The last is within the original's tables, which
; compile it, and is refused by the 32 KB stack: a declared limit of the
; port (#1267, decision of 2026-12-06: no real source needs more, the
; deepest check of 1,648 sources is 6,768 bytes).  after.bas, compiled
; after them, has a nesting below the bound (14 calls around a sum of 40
; constants) and a sum of 2000 variables.  The cases here: chains of 3000
; terms, which the walks down their left operands no longer take a stack
; in proportion to their length for (3000 terms needed about 50 KB).
; Correct: every case compiles and gives the values of its checks; after
; prints 40 and 2000.
Macro k10
k+k+k+k+k+k+k+k+k+k
End Macro
Macro k100
!k10+!k10+!k10+!k10+!k10+!k10+!k10+!k10+!k10+!k10
End Macro
Macro k1000
!k100+!k100+!k100+!k100+!k100+!k100+!k100+!k100+!k100+!k100
End Macro
Macro c10
1+1+1+1+1+1+1+1+1+1
End Macro
Macro c100
!c10+!c10+!c10+!c10+!c10+!c10+!c10+!c10+!c10+!c10
End Macro
Macro c1000
!c100+!c100+!c100+!c100+!c100+!c100+!c100+!c100+!c100+!c100
End Macro

!TestCase{chain_3000}
  k.l = 1
  sum.l = !k1000+!k1000+!k1000
  !CheckEq{sum,3000,"variables"}
  sum = !c1000+!c1000+!c1000
  !CheckEq{sum,3000,"constants"}
!EndTestCase

!TestCase{after}
  fh.l=Open_("RAM:expr-stack.out",1006)
  !Require{fh<>0,"open_output"}
  c$="@TESTDIR@/after"
  Execute_ &c$,0,fh
  Close_ fh
  fh=Open_("RAM:expr-stack.out",1005)
  !Require{fh<>0,"open_back"}
  b$=String$(" ",100)
  n.l=Read_(fh,&b$,100)
  Close_ fh
  !CheckStrEq{Left$(b$,n),"40"+Chr$(10)+"2000"+Chr$(10),"output"}
!EndTestCase
