; warn_divfrac - the warning divfrac (change type-system-rework, spec
; compiler/warnings, "The type exceptions warn"): a whole division under a
; Quick destination keeps its fraction (the whole-division exception), at
; each place, also where the value is the same (4/2) and at a typed Quick
; parameter; the values are those of the exception.
Statement wdf_pq{x.q}
  SHARED wdf_p.q
  wdf_p=x
End Statement
; the case divfrac
  w.w=200
  x.q=w/9
  y.q=4/2
  wdf_pq{1/16}
  NPrint x
  NPrint y
  NPrint wdf_p
End
