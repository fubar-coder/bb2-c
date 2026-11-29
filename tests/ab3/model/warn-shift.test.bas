; warn-shift - the warnings shiftfrac and shiftwrap (change
; type-system-rework, spec compiler/warnings, scenario "A shift under a
; Quick destination"): a whole right shift under a Quick destination keeps
; 16 fraction bits (1 LSR 7 .0078125: shiftfrac), also reached through an
; addition (qa+3 LSR 3); a left shift at the top under a Quick destination
; wraps (1 LSL 16 0: shiftwrap).
!TestCase{shift}
  qa.q=1
  a.q=1 LSR 7
  b.q=1 LSL 16
  c.q=qa+3 LSR 3
  !CheckFltNear{a,0.0078125,0,"shiftfrac"}
  !CheckFltNear{b,0,0,"shiftwrap"}
  !CheckFltNear{c,1.375,0,"through_add"}
!EndTestCase
