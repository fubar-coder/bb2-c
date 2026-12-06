; warn_shift - the warnings shiftfrac and shiftwrap (change
; type-system-rework, spec compiler/warnings, scenario "A shift under a
; Quick destination"): a whole right shift under a Quick destination keeps
; 16 fraction bits (1 LSR 7 .0078125: shiftfrac), also reached through an
; addition (qa+3 LSR 3); a left shift of a Quick at the top under a Quick
; destination wraps (qa LSL 16 0: shiftwrap); one of a whole operand
; wraps as any whole value (Q15): w LSL 4 gives no warning, 1 LSL 16 only
; quickwrap.
; the case shift
  qa.q=1 : w.w=$1000
  a.q=1 LSR 7
  b.q=qa LSL 16
  c.q=qa+3 LSR 3
  d.q=w LSL 4
  e.q=1 LSL 16
  NPrint a
  NPrint b
  NPrint c
  NPrint d
  NPrint e
End
