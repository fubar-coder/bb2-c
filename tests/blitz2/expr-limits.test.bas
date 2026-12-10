; expr-limits - the limits of the expression evaluator, at the edge: what
; still compiles is here, what is one step beyond is in the data sources
; of expr-limits.test/ (their compile errors, message and line, are
; asserted in expr-limits.test.toml).  The limits are those of the
; original's tables: 64 entries of the precedence stack (one for the
; expression, one per parenthesis, per NOT and per pending operator:
; "Precedence Stack Overflow"), 32 pending elements ("Expression too
; Complex") and the registers d0-d7 for the operands (an operand beyond
; d7: "Expression too Complex", #1185).  A chain of one precedence and a
; run of minus signs have no limit of their own, and a minus sign is not
; counted (64 times "-(" fail at the 64th parenthesis).  A long chain is
; typed and written by the typing pass as a short one (OpenSpec change
; single-expression-emitter, design D5: its walks loop along the left
; operands): a sum of 3000 Quick terms with a Float factor at its end is
; computed in 48.16 (59,980 beyond the Quick range) and its last term in
; Float (spec compiler/expression-limits, "A long chain of Quick
; terms").  One limit is the typing pass's own (OpenSpec change
; constant-fold-pass-values, design D6): an expression 64 levels deep
; still compiles (the operand is one level, each NOT and each run of minus
; signs around it one more, as is each right operand), one level more is
; "Expression too Complex".  The typing pass's own stack and its nested
; evaluations are bounded by the 32 pending elements (#1340): the case
; elements_32 holds the deepest pass stack an accepted source has (29
; nodes beside 32 pending elements, four evaluations of seven pending
; operators each), one element more is "Expression too Complex"
; (elements33); calls_31 and calls32 nest the most evaluations (32 and
; 33 open), funcs32-cmake one more (a ~constant~ in the 32nd call's
; parameter: 34) before it is refused.
; The long lines are built with macros (a TED line holds 128
; characters); the NOTs stand in the line itself, except in the nesting.
; Correct: every case compiles and gives the values of its checks.
Macro o
((((((((
End Macro
Macro c
))))))))
End Macro
Macro a
Abs(Abs(Abs(Abs(Abs(Abs(Abs(Abs(
End Macro
Macro r
Right$(Right$(Right$(Right$(
End Macro
Macro rc
, 2), 2), 2), 2)
End Macro
Macro t10
kk+kk+kk+kk+kk+kk+kk+kk+kk+kk
End Macro
Macro t100
!t10+!t10+!t10+!t10+!t10+!t10+!t10+!t10+!t10+!t10
End Macro
Macro q10
q+q+q+q+q+q+q+q+q+q
End Macro
Macro q100
!q10+!q10+!q10+!q10+!q10+!q10+!q10+!q10+!q10+!q10
End Macro
Macro q1000
!q100+!q100+!q100+!q100+!q100+!q100+!q100+!q100+!q100+!q100
End Macro
Macro m16
----------------
End Macro
Macro mb
-(-(-(-(-(-(-(-(
End Macro
Macro nm
NOT -NOT -NOT -NOT -NOT -NOT -NOT -NOT -
End Macro
Macro pk
v And v=v+v*v&v LSL v BitTst fl{
End Macro
Function.l fl{x.l}
  Function Return x
End Function

!TestCase{brackets_63}
  b.l = 3
  b = !o!o!o!o!o!o!o(((((((b)))))))!c!c!c!c!c!c!c
  !CheckEq{b,3,"brackets"}
!EndTestCase

!TestCase{pending_64}
  ; the expression, + and *, a parenthesis, NOT and 59 parentheses
  v1.l = 1 : v2.l = 2 : b.l = 3
  r.l = v1 + (v2 * NOT !o!o!o!o!o!o!o(((b)))!c!c!c!c!c!c!c)
  !CheckEq{r,-7,"pending"}
  r = NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT b
  !CheckEq{r,3,"not_24"}
  r = NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT NOT b
  !CheckEq{r,-4,"not_23"}
!EndTestCase

!TestCase{calls_31}
  b.l = -3
  b = !a!a!a Abs(Abs(Abs(Abs(Abs(Abs(Abs(b)))))))!c!c!c
  !CheckEq{b,3,"calls"}
!EndTestCase

!TestCase{operand_d7}
  v1.l=1 : v2.l=2 : v3.l=3 : v4.l=4 : v5.l=5 : v6.l=6 : v7.l=-1 : v8.l=3 : v9.l=2
  r.l=v1+(v2+(v3+(v4+(v5+(v6+(v7+v8+v9))))))
  !CheckEq{r,25,"d7"}
!EndTestCase

!TestCase{chain_1000}
  kk.l = 1
  sum.l = !t100+!t100+!t100+!t100+!t100+!t100+!t100+!t100+!t100+!t100
  !CheckEq{sum,1000,"chain"}
!EndTestCase

!TestCase{quick_chain_3000}
  q.q = 20 : ff.f = 0.5
  qs.f = !q1000+!q1000+!q1000*ff
  !CheckEq{qs,59990,"quick"}
!EndTestCase

!TestCase{right_16}
  b.l = 3
  s$ = ""
  For i.w = 0 To 3
    h$ = !r!r!r!r Hex$(Peek.b(&b + i) & $FF)!rc!rc!rc!rc
    s$ = s$ + h$ + " "
  Next
  !CheckStrEq{s$,"00 00 00 03 ","right"}
!EndTestCase

!TestCase{minus_run}
  b.l = 3 : f.f = 1.5
  r.l = !m16!m16!m16!m16 b
  !CheckEq{r,3,"even"}
  r = !m16!m16!m16--------------- b
  !CheckEq{r,-3,"odd"}
  g.f = !m16!m16!m16--------------- f
  !CheckFltNear{g,-1.5,0.001,"float"}
  r = -(-(-(-(-(-(-(b)))))))
  !CheckEq{r,-3,"brackets"}
  r = !mb!mb!mb!mb!mb!mb!mb-(-(-(-(-(-(-(b)))))))!c!c!c!c!c!c!c
  !CheckEq{r,-3,"brackets_63"}
  r = 10 - -b * - -2
  !CheckEq{r,16,"operands"}
!EndTestCase

!TestCase{nesting_64}
  ; b under 31 times NOT and a minus sign (each pair is b-1) and a NOT,
  ; 64 levels with b
  b.l = 3
  r.l = NOT !nm!nm!nm NOT -NOT -NOT -NOT -NOT -NOT -NOT - b
  !CheckEq{r,27,"nesting"}
!EndTestCase

!TestCase{elements_32}
  ; v And (v = (v + (v * (v & (v LSL (v BitTst x)))))) is 0 for x = v
  ; and 1 (bit 1 of 1 clear), 1 for x = 0 (1 LSL -1 is 0), each fl{} the
  ; value of the one inside it
  v.l = 1
  r.l = !pk!pk!pk v And v=v+v*v&v LSL v BitTst v}}}
  !CheckEq{r,1,"elements"}
!EndTestCase
