; warn_constfrac - the warning constfrac (spec compiler/warnings, "A
; fraction cut from a constant warns"; the user's decisions of 2026-12-08,
; "Wie Quick-Variable. ABER: Wenn der Nachkommateil nicht 0 ist, dann soll
; eine Warnung ausgegeben werden" and "Nur wo etwas wegfällt"): a constant
; with a point, or a constant expression with a fraction, taken as its
; whole part as a shift count (b LSL 1.5, l ASR (3/2.0)), an operand of a
; bit operator or NOT (b AND 2.5, 1.5 AND 3, Not 1.5, also under a Float
; destination) or a bit number (a BitSet 1.5) warns, also one whose whole
; part is beyond the Long range (l AND (1073741824.5*4.5), its low 32 bits;
; #1350), one warning per expression (b AND 1.5 OR 2.5); a fraction of 0
; (b LSL 2.0; the 48.16 value -2^47 of 0.5 LSL 48), the shifted operand
; (1.5 LSL b, it keeps its fraction bits), a Quick variable (b AND q), a
; count known only at run time (q LSR (1.5*q)) and a constant inside an
; operand that is not constant (vw AND (q+0.5)) do not; one beyond the
; Long range also gives decwrap, losing its bits beyond 32 too (the user's
; decision of 2026-12-10, "#1350 warnings"; spec compiler/warnings, "A
; decimal constant that wraps to 32 bits warns"), also one with a $ number
; ($80000000-1.5; the decision of 2026-12-11, "decwrap beside constfrac
; also with a `$`/`%` number"), not one inside the Long range
; (1073741824.5*1.5)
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
  s=l AND (1073741824.5*4.5)
  s=Not ($80000000-1.5)
  s=l LSL (1073741824.5*4.5)
  If l AND (1073741824.5*4.5) Then s=1
  rf=l AND (30000.5*30000.5*30000.5)
  u.l=b LSL 2.0
  u=1.5 LSL b
  u=b AND q
  rf=q LSR (1.5*q)
  rf=vw AND (q+0.5)
  u=l AND (0.5 LSL 48)
  s=l AND (1073741824.5*1.5)
  NPrint r
  NPrint s
  NPrint t
  NPrint rb
  NPrint rf
  NPrint u
End
