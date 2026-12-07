; expr-q16-narrow - an operation of Quick class at the top of an
; expression whose operands' ranges are known (a Byte or Word variable, a
; comparison's -1 or 0, also of strings, a constant) and whose every value
; is exact in 16.16 and in the Quick range is computed as a 16.16 Quick
; operation (OpenSpec change single-expression-emitter, task 5.3, the
; user's decision of 2026-12-07): the values and their printed form are
; those of the 48.16 operation, without the run-time choice of the
; printed type or the saturation.  At the edges of the ranges: a Byte of
; -128, a Word of 32767 plus 0.5 (32767.5 still a Quick), a Word times
; 1.5 and -32768 minus 0.5 (beyond the Quick range: 48.16 as before, the
; difference under a Quick destination wrapped, H(a)).
; Correct: the values and strings of the checks.
!TestCase{string_compare}
  a$ = "a" : b$ = "b"
  q.q = (a$<b$)*1.5
  !CheckStrEq{Str$(q),"-1.5","lt"}
  q = (a$>b$)*1.5
  !CheckEq{q,0,"gt"}
  !CheckStrEq{Str$((a$<b$)*1.5),"-1.5","str"}
  !CheckStrEq{Str$((a$<>b$)*0.25+(a$=a$)),"-1.25","sum"}
!EndTestCase

!TestCase{ranges}
  bb.b = -128 : ww.w = 32767 : wn.w = -32768
  q.q = bb*1.25
  !CheckEq{q,-160,"byte_mul"}
  q = ww+0.5
  !CheckStrEq{Str$(q),"32767.5","word_plus"}
  q = wn-0.5
  !CheckStrEq{Str$(q),"32767.5","word_minus_wrapped"}
  !CheckStrEq{Str$(bb*1.25),"-160","byte_str"}
  !CheckStrEq{Str$(ww*1.5),"49150.5","word_mul_wide"}
  !CheckStrEq{Str$(wn-0.5),"-32768.5","word_minus_wide"}
!EndTestCase
