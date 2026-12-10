; warn_decwrap - the warning decwrap (spec compiler/warnings, "A decimal
; constant that wraps to 32 bits warns"; the user's decisions of
; 2026-12-09, "Low 32 bits + warning (Recommended)", "decwrap
; (Recommended)"): a decimal calculation of whole constants beyond the Long
; range keeps its low 32 bits where a whole value is needed and warns, one
; warning per expression: a Long or Word destination, a # constant, a shift
; and a bit operand, an operand beside a Long under a Long destination, a
; typed parameter, an operand of the inline assembler, a CNIF value, under
; an even run of minus signs, one with a point of a whole value under a
; Long or Word destination and as a shift operand (4294967295.5+0.5,
; 4294967296.0*1, #1334), one of Quick class not whole (4294967295.5+0.25).
; None for a $ or % number (also a mixed one, a # constant from a mixed
; definition), one inside the Long range, a Float destination, a quotient folded inside the
; Long range, a Quick destination (quickwrap), an equality (the bit
; pattern), no type wanted (NPrint: the exact value), a run-time value
#tag=$80080000
#x=$8000+12
#c=65536*65536
Statement s{p.l}
  NPrint p
End Statement
  k.l=1 : l.l=0
  l=2147483647+1
  w.w=100000*100000
  t.l=(2147483647+1) LSR 1
  u.l=(65536*65536+5) AND 7
  r.l=k+(2147483647+1)
  s{2147483647+1}
  MOVE.l #196608*30000,d0
  CNIF 65536*65536
  NPrint "n"
  CEND
  l=$7FFFFFFF+$1
  l=$7FFFFFFF+1
  t=#tag+11
  u=#x*100000
  r=2147483647+1-1
  f.f=2147483647+1
  r=(2147483647+1)/2
  r=k+1
  q.q=2147483647+1
  r=(l=2147483647+1)
  l=--(2147483647+1)
  l=4294967295.5+0.5
  l=2147483647.5+0.5
  l=4294967295.5+0.25
  l=4294967296.0*1
  t=(4294967295.5+0.5) LSR 1
  w=4294967297.0*1
  NPrint 100000*100000
  NPrint l,w,t,u,r,f,q,#c
End
