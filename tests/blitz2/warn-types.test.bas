; warn-types - one place of each type warning in the editor (change
; type-system-rework, spec compiler/warnings): the editor shows none (no
; requesters; the console prints each: compiler-cli/typewarn_r).
; divfrac (a whole
; division under a Quick destination), divquick (beside a Quick, without a
; destination), floattop (the top operation with a Quick under a Float
; destination), shiftfrac (a whole right shift under a Quick
; destination), shiftwrap (a left shift of a Quick at the top under a
; Quick destination), longwrap (a Float constant beyond the Long range under a
; Long destination; 1e15, beyond 2^47-1: 1e10 gives decwrap, #1328), datafrac (a Data.b value with a fraction), quickwrap
; (a whole constant beyond 16 bits under a Quick destination), constfrac
; (the fraction of a constant cut as a bit operand), decwrap (a decimal
; calculation beyond the Long range under a Long destination), decpattern
; (a decimal constant compared with a Word as the word it stands for). The
; values are the exceptions' (the original's, which gives no warning).
!TestCase{types}
  w.w=200 : q.q=20.875
  x.q=w/9
  NPrint q+w/2
  f1.f=q/100
  a.q=1 LSR 7
  qs.q=1 : b.q=qs LSL 16
  r.l=1e15
  fl.q=$10000
  b3.b=3 : cf.b=b3 AND 1.5
  dw.l=2147483647+1
  wp.w=$9000 : dp.l=(wp=36864) AND 0  ; decpattern; AND 0: the original never matched (#1298)
  Restore wty_d
  Read c.b
  !CheckFltNear{x,22.2222,0.0001,"divfrac"}
  !CheckFltNear{f1,0.20875,0.0000001,"floattop"}
  !CheckFltNear{a,0.0078125,0,"shiftfrac"}
  !CheckFltNear{b,0,0,"shiftwrap"}
  !CheckEq{c,-1,"datafrac"}
  !CheckEq{Peek.l(&fl),0,"quickwrap"}
  !CheckEq{cf,1,"constfrac"}
  !CheckEq{dw,-2147483648,"decwrap"}
  !CheckEq{dp,0,"decpattern"}
!EndTestCase
.wty_d
Data.b -1.5
