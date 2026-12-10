; warn_longwrap - the warning longwrap (change type-system-rework, spec
; compiler/warnings, "A Float conversion that wraps warns"): a Float
; constant beyond the Long range under a Long destination or a typed Long
; parameter, a negative one (-3e9) and a calculation with a point that is
; not whole (4294967296.5*1), gives the warning; a Float variable (s.l=f),
; known only at run time, and a Float within the range give none; a
; calculation with a point whose exact value is whole (1e5*1e5) gives
; decwrap instead (#1334). The wrapped values are the
; conversion's (spec compiler/expression-types, "Beyond the range"), not
; checked here.
Statement wlw_pl{x.l}
  SHARED wlw_p.l
  wlw_p=x
End Statement
; the case longwrap
  f.f=1e10 : g.f=1.5
  r.l=1e10
  r=1e5*1e5
  r=-3e9
  wlw_pl{1e10}
  s.l=f
  t.l=g
  u.l=2e9
  s2.l=4294967296.5*1
  NPrint t
  NPrint u
End
