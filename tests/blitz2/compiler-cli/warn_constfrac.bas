; warn_constfrac - the warning constfrac (spec compiler/warnings, "A
; fraction cut from a constant warns"; the user's decisions of 2026-12-08,
; "Wie Quick-Variable. ABER: Wenn der Nachkommateil nicht 0 ist, dann soll
; eine Warnung ausgegeben werden" and "Nur wo etwas wegfällt"): a constant
; with a point, or a constant expression with a fraction, taken as its
; whole part as a shift count (b LSL 1.5, l ASR (3/2.0)), an operand of a
; bit operator or NOT (b AND 2.5, 1.5 AND 3, Not 1.5, also under a Float
; destination) or a bit number (a BitSet 1.5) warns, one warning per
; expression (b AND 1.5 OR 2.5); a fraction of 0 (b LSL 2.0), the shifted
; operand (1.5 LSL b, it keeps its fraction bits), a Quick variable
; (b AND q), a count known only at run time (q LSR (1.5*q)) and a
; constant inside an operand that is not constant (vw AND (q+0.5)) do not
; the case constfrac
  b.b=3 : vw.w=3 : l.l=100000 : a.w=5 : q=1.5
  r.l=b LSL 1.5
  s.l=b AND 2.5
  t.l=l ASR (3/2.0)
  rb.b=1.5 AND 3
  rf.f=Not 1.5
  rf=vw AND 1.5
  rb=a BitSet 1.5
  s=b AND 1.5 OR 2.5
  u.l=b LSL 2.0
  u=1.5 LSL b
  u=b AND q
  rf=q LSR (1.5*q)
  rf=vw AND (q+0.5)
  NPrint r
  NPrint s
  NPrint t
  NPrint rb
  NPrint rf
  NPrint u
End
