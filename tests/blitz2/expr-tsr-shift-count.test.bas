; expr-tsr-shift-count (#1235, type-system-rework) - a shift count is a
; whole number (spec compiler/expression-types, "A shift count is a whole
; number", modified): the count of LSL, ASL, LSR and ASR is a constant
; or a variable or expression of a Byte, Word, Long or Quick type; a Quick
; count is its whole part, rounded down.  A constant with a point as a
; count is the Quick variable of its value (the user's decision of
; 2026-12-08, "Wie Quick-Variable"): b LSL 2.0 is 12 and b LSL 1.5 6 as
; with a Quick variable 2.0 or 1.5 in the place of the count, also under
; a Word destination (the data source expr-tsr-shift-count.test/word.bas,
; x.w=x LSL 2.0; the original refuses it), and a count with a fraction
; gives the warning constfrac (compiler-cli, warn_constfrac).  A constant
; with a point as the shifted operand is expr-tsr-shift-point.
; The original's values, where they differ, are the declared deviations.
; Correct: the values of the spec's scenarios.
!TestCase{print_quick_variables_as_count}
  x.w=3 : q2=2.0 : qh=2.5 : qn=2.99
  NPrint x LSL q2
  NPrint x LSL qh
  NPrint x LSL qn
!EndTestCase

!TestCase{print_a_quick_count_beside_a_whole_operand}
  x.w=3 : qh=2.5
  NPrint x LSR qh
!EndTestCase

!TestCase{a_quick_count_beside_a_quick_operand}
  q=1.5 : qh=2.5
  rl.l=q LSL qh
  !CheckEq{rl,6,"rl_long"}
!EndTestCase

; the spec's scenario "A constant with a point as count": b LSL 2.0 12,
; b LSL 1.5 6, q LSL 2.5 6 (the Quick 1.5 shifted by 2)
!TestCase{print_constants_with_a_point_as_count}
  b.b=3 : q=1.5
  NPrint b LSL 2.0
  NPrint b LSL 1.5
  NPrint q LSL 2.5
!EndTestCase

; each constant count beside its Quick variable form: the same value
!TestCase{a_constant_count_like_its_quick_variable}
  b.b=3 : q=1.5 : qc=2.0 : qh=1.5 : qk=2.5
  rb.b=b LSL 2.0
  !CheckEq{rb,12,"rb_const"}
  rb=b LSL qc
  !CheckEq{rb,12,"rb_var"}
  rq.q=3 LSL 2.5
  !CheckQEq{rq,12,"rq_const"}
  rq=3 LSL qk
  !CheckQEq{rq,12,"rq_var"}
  rq=q LSL 1.5
  !CheckQEq{rq,3,"rq_quick_const"}
  rq=q LSL qh
  !CheckQEq{rq,3,"rq_quick_var"}
!EndTestCase
