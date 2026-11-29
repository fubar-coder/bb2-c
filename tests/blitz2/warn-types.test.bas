; warn-types - one place of each type warning in the editor (change
; type-system-rework, spec compiler/warnings): the editor shows none (no
; requesters; the console prints each: tests/ab3/cli/typewarn_r).
; divfrac (a whole
; division under a Quick destination), divquick (beside a Quick, without a
; destination), floattop (the top operation with a Quick under a Float
; destination), shiftfrac (a whole right shift under a Quick
; destination), shiftwrap (a left shift at the top under a Quick
; destination), longwrap (a Float constant beyond the Long range under a
; Long destination), datafrac (a Data.b value with a fraction). The values
; are the exceptions' (the original's, which gives no warning).
!TestCase{types}
  w.w=200 : q.q=20.875
  x.q=w/9
  NPrint q+w/2
  f1.f=q/100
  a.q=1 LSR 7
  b.q=1 LSL 16
  r.l=1e10
  Restore wty_d
  Read c.b
  !CheckFltNear{x,22.2222,0.0001,"divfrac"}
  !CheckFltNear{f1,0.20875,0.0000001,"floattop"}
  !CheckFltNear{a,0.0078125,0,"shiftfrac"}
  !CheckFltNear{b,0,0,"shiftwrap"}
  !CheckEq{c,-1,"datafrac"}
!EndTestCase
.wty_d
Data.b -1.5
