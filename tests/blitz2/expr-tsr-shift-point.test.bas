; expr-tsr-shift-point (#1235, type-system-rework) - a constant with a
; point as the shifted operand is a Quick of its value (spec compiler/
; expression-types, "A shift count is a whole number", scenario "A
; constant with a point as the shifted operand"): 1.5 LSL 2 is 6 under a
; Byte and a Long, 1.5 LSR 1 is .75, 2.0 LSL 1 is 4, 1.5 LSL qh with a
; Quick count 2.5 is 6.  Such a shift of constants is folded as its Quick
; variable form computes it (the user's answer of 2026-12-08, "Diese
; Ausnahme kann also raus"; spec scenario "A shift of a constant with a
; point is folded like a Quick variable"): rb.b=1.5 LSL 2 is 6 as x.b=hq
; LSL 2 with hq=1.5, (1.5 LSL 2)+3 is 9, and the code of each loads the
; Quick constant it folds to (move.l #$60000,d0 and move.l #$90000,d0, no
; shift; its conversion to the Long destination follows at run time, as
; for every 48.16 result).  The original refuses the constant as the left
; operand of a shift ("Illegal Operator for Type"): its compile result is
; the declared deviation of its cells.
; Correct: the values of the spec's scenarios.
!TestCase{a_constant_with_a_point_as_the_shifted_operand}
  rb.b=1.5 LSL 2
  !CheckEq{rb,6,"rb_byte"}
  rl.l=1.5 LSL 2
  !CheckEq{rl,6,"r_long"}
!EndTestCase

!TestCase{print_a_constant_with_a_point_shifted}
  qh=2.5
  NPrint 1.5 LSR 1
  NPrint 2.0 LSL 1
  NPrint 1.5 LSL qh
!EndTestCase

!TestCase{folded_like_its_quick_variable_form}
  hq.q=1.5 : x.b=0 : rl.l=0 : r.l=0
  x=hq LSL 2
  !CheckEq{x,6,"x_variable"}
.f1
  rl=1.5 LSL 2
.f2
  r=(1.5 LSL 2)+3
  !CheckEq{rl,6,"rl_long"}
  !CheckEq{r,9,"r_sum"}
  !CheckEq{Peek.w(?f1),$203C,"shift_move"}
  !CheckEq{Peek.l(?f1+2),$60000,"shift_constant"}
  !CheckEq{Peek.w(?f2),$203C,"sum_move"}
  !CheckEq{Peek.l(?f2+2),$90000,"sum_constant"}
!EndTestCase
