; warn_shift - the warnings shiftfrac and shiftwrap (change
; type-system-rework, spec compiler/warnings, scenario "A shift under a
; Quick destination"): a whole right shift under a Quick destination keeps
; 16 fraction bits (1 LSR 7 .0078125: shiftfrac), also reached through an
; addition (qa+3 LSR 3); a left shift of a Quick at the top under a Quick
; destination wraps (qa LSL 16 0: shiftwrap); one of a whole operand
; wraps as any whole value (Q15): w LSL 4 gives no warning, 1 LSL 16 only
; quickwrap; a constant of Quick class folded to the wrapped value of the
; variable form gives shiftwrap as it (20000.5 LSL 2, (1.5-$FF) ASL 8; #1352).
; A constant left shift of Quick class beyond -(2^47-1) to 2^47-1 taken as a
; value gives shiftwrap under every destination (#1364: 0.5 LSL 48, 1.5 LSL
; 47 under a Quick, Long and Float destination, in NPrint, beside a Long,
; also negated); 0.5 LSL 47 inside that range and 0.5 LSL 48 as a bit
; operand none.
; the case shift
  qa.q=1 : w.w=$1000
  a.q=1 LSR 7
  b.q=qa LSL 16
  c.q=qa+3 LSR 3
  d.q=w LSL 4
  e.q=1 LSL 16
  f.q=20000.5 LSL 2
  g.q=(1.5-$FF) ASL 8
  h.q=0.5 LSL 48
  i.l=1.5 LSL 47
  j.f=0.5 LSL 48
  NPrint 1.5 LSL 47
  k.l=w+(0.5 LSL 48)
  o.f=-(0.5 LSL 48)
  p.l=-(1.5 LSL 47)
  m.l=0.5 LSL 47
  n.l=w AND (0.5 LSL 48)
  NPrint a
  NPrint b
  NPrint c
  NPrint d
  NPrint e
  NPrint f
  NPrint g
End
