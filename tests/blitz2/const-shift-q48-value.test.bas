; const-shift-q48-value (#1364) - a constant left shift of Quick class whose
; value is beyond -(2^47-1) to 2^47-1 used as a value: 0.5 LSL 48 (2^47,
; its 48.16 value wraps to -2^63, -2^47) and 1.5 LSL 47 (3*2^46, wraps to
; -2^62, -2^46), under a Long, Quick and Float destination, in Str$ (as
; NPrint, no wanted type), as an operand of + and as a typed parameter.
; The user's decision of 2026-12-10 ("#1364: a warning and the variable
; form's value, not an error"): each has the value of its variable form
; (h LSL 48 with h.q=0.5, k LSL 47 with k.q=1.5), with the warning
; shiftwrap (compiler-cli warn_shift); the case variable checks that the
; variable form gives these values.  The case negated takes them under a
; minus sign (the user's decision of 2026-12-11, "#1364 after the rework:
; shiftwrap, the wrap, a negated shift": "Zu 3: Beheben"; -(0.5 LSL 48) was
; "Numeric Over Flow"): -(0.5 LSL 48) wraps to -2^47 again, as -(h LSL 48),
; -(1.5 LSL 47) is 2^46.  As a bit operand or a count 0.5 LSL 48 is 0
; (#1350).
; Correct: the Long and Quick 0, the Float and Str$ -2^47 and -2^46 (negated
; -2^47 and 2^46), the sum with l.l=1 1, as the variable form.
Function.l cfl{x.l}
  Function Return x
End Function
Function.q cfq{x.q}
  Function Return x
End Function
Function.f cff{x.f}
  Function Return x
End Function
!TestCase{destinations}
  r.l=0.5 LSL 48
  !CheckEq{r,0,"long48"}
  r.l=1.5 LSL 47
  !CheckEq{r,0,"long47"}
  q.q=0.5 LSL 48
  !CheckQEq{q,0,"quick48"}
  q.q=1.5 LSL 47
  !CheckQEq{q,0,"quick47"}
  f.f=0.5 LSL 48
  g.f=f/65536/65536
  !CheckEq{g,-32768,"float48"}
  f.f=1.5 LSL 47
  g.f=f/65536/65536
  !CheckEq{g,-16384,"float47"}
  a$=Str$(0.5 LSL 48)
  !CheckStrEq{a$,"-1.407374E+14","nprint48"}
  a$=Str$(1.5 LSL 47)
  !CheckStrEq{a$,"-7.036874E+13","nprint47"}
  l.l=1
  r.l=l+(0.5 LSL 48)
  !CheckEq{r,1,"sum48"}
  r.l=l+(1.5 LSL 47)
  !CheckEq{r,1,"sum47"}
!EndTestCase
!TestCase{parameters}
  r.l=cfl{0.5 LSL 48}
  !CheckEq{r,0,"long48"}
  r.l=cfl{1.5 LSL 47}
  !CheckEq{r,0,"long47"}
  q.q=cfq{0.5 LSL 48}
  !CheckQEq{q,0,"quick48"}
  q.q=cfq{1.5 LSL 47}
  !CheckQEq{q,0,"quick47"}
  f.f=cff{0.5 LSL 48}
  g.f=f/65536/65536
  !CheckEq{g,-32768,"float48"}
  f.f=cff{1.5 LSL 47}
  g.f=f/65536/65536
  !CheckEq{g,-16384,"float47"}
!EndTestCase
!TestCase{variable}
  h.q=0.5 : k.q=1.5 : l.l=1
  r.l=h LSL 48
  !CheckEq{r,0,"long48"}
  r.l=k LSL 47
  !CheckEq{r,0,"long47"}
  q.q=h LSL 48
  !CheckQEq{q,0,"quick48"}
  q.q=k LSL 47
  !CheckQEq{q,0,"quick47"}
  f.f=h LSL 48
  g.f=f/65536/65536
  !CheckEq{g,-32768,"float48"}
  f.f=k LSL 47
  g.f=f/65536/65536
  !CheckEq{g,-16384,"float47"}
  a$=Str$(h LSL 48)
  !CheckStrEq{a$,"-1.407374E+14","nprint48"}
  a$=Str$(k LSL 47)
  !CheckStrEq{a$,"-7.036874E+13","nprint47"}
  r.l=l+(h LSL 48)
  !CheckEq{r,1,"sum48"}
  r.l=l+(k LSL 47)
  !CheckEq{r,1,"sum47"}
!EndTestCase
!TestCase{negated}
  h.q=0.5 : k.q=1.5 : l.l=1
  r.l=-(0.5 LSL 48)
  !CheckEq{r,0,"long48"}
  r.l=-(1.5 LSL 47)
  !CheckEq{r,0,"long47"}
  q.q=-(0.5 LSL 48)
  !CheckQEq{q,0,"quick48"}
  q.q=-(1.5 LSL 47)
  !CheckQEq{q,0,"quick47"}
  f.f=-(0.5 LSL 48)
  g.f=f/65536/65536
  !CheckEq{g,-32768,"float48"}
  f.f=-(1.5 LSL 47)
  g.f=f/65536/65536
  !CheckEq{g,16384,"float47"}
  f.f=-(h LSL 48)
  g.f=f/65536/65536
  !CheckEq{g,-32768,"float48_variable"}
  f.f=-(k LSL 47)
  g.f=f/65536/65536
  !CheckEq{g,16384,"float47_variable"}
  a$=Str$(-(0.5 LSL 48))
  !CheckStrEq{a$,"-1.407374E+14","nprint48"}
  a$=Str$(-(1.5 LSL 47))
  !CheckStrEq{a$,"7.036874E+13","nprint47"}
  r.l=l+(-(0.5 LSL 48))
  !CheckEq{r,1,"sum48"}
  r.l=l+(-(1.5 LSL 47))
  !CheckEq{r,1,"sum47"}
  r.l=cfl{-(0.5 LSL 48)}
  !CheckEq{r,0,"param48"}
!EndTestCase
!TestCase{neighbours}
  l.l=-1 : m.l=-1
  f.f=0.5 LSL 47
  g.f=f/65536/65536
  !CheckEq{g,16384,"value_2e46"}
  r.l=l AND (0.5 LSL 48)
  !CheckEq{r,0,"bit_operand"}
  r=m LSR (0.5 LSL 48)
  !CheckEq{r,-1,"count"}
!EndTestCase
