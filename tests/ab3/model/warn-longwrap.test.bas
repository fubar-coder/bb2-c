; warn-longwrap - the warning longwrap (change type-system-rework, spec
; compiler/warnings, "A Float conversion that wraps warns"): a Float
; constant beyond the Long range under a Long destination or a typed Long
; parameter, also a constant expression (1e5*1e5) and a negative one
; (-3e9), gives the warning; a Float variable (s.l=f), known only at run
; time, and a Float within the range give none. The wrapped values are the
; conversion's (spec compiler/expression-types, "Beyond the range"), not
; checked here.
Statement wlw_pl{x.l}
  SHARED wlw_p.l
  wlw_p=x
End Statement
!TestCase{longwrap}
  f.f=1e10 : g.f=1.5
  r.l=1e10
  r=1e5*1e5
  r=-3e9
  wlw_pl{1e10}
  s.l=f
  t.l=g
  u.l=2e9
  !CheckEq{t,1,"variable"}
  !CheckEq{u,2000000000,"in_range"}
!EndTestCase
