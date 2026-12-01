; expr-nosave - compilerlib's entries without the register save (OpenSpec
; change perf-fastpaths, task 2.1; spec compiler/fast-paths, "The compiler
; calls an entry without the save only where d2 to d5 are free"): blitz2
; calls qmx, qmw, qqmult and q16mod without their save of d2-d5 where
; nothing above D(regat+1) is live (regat 0 to 2), the existing tokens
; deeper (regat 3 on: a pending value in d2).  The shapes of
; openspec/changes/perf-fastpaths/reports/nosave-liveness.md, section 8:
; each product and Mod at regat 0 to 4 (a + chain nested to the right, the
; parameters of a procedure), a Long product (qqmult) under a Long, a Mod
; by a run-time divisor and by a constant with a fraction, the pending
; values different from each other and the operands with fractions and of
; both signs (the routines' general paths), so that a lost value shows;
; the same computation through temporary variables in the same program,
; and the exact value.  Then commands and statements around a product:
; Poke.l (the address in d1 while the value is computed at regat 2),
; array indexes and Dim, a call inside a deep expression, For, Select, If,
; Str$, a Word destination.  Case registers: a product near the top
; changes d5 (the deviation of docs/libs/deviations.md: a statement may
; change d2-d5), one at regat 3 keeps it.
; Correct: every check passes.
DEFTYPE .q
Function.q f6{a.q,b.q,c.q,d.q,e.q,g.q}
  Function Return a+b*2+c*4+d*8+e*16+g*32
End Function
Function.l h4{a.l,b.l,c.l,d.l}
  Function Return a+b*10+c*100+d*1000
End Function

; qmx at the top, qmw as a term at regat 1 to 4
!TestCase{qmul}
  q1.q=1.5 : q2.q=2.25 : q4.q=3.5 : q5.q=-4.75 : q6.q=5.125 : r.q=0 : t.q=0 : u.q=0
  r=q1*q2
  !CheckQEq{r,3.375,"r0"}
  r=q5*q6
  !CheckQEq{r,-24.34375,"r0_negative"}
  r=q1+q2*q4
  t=q2*q4 : u=q1+t
  !CheckQEq{r,9.375,"r1"}
  !CheckQEq{r,u,"r1_temp"}
  r=q1+(q2+q4*q5)
  t=q4*q5 : u=q1+(q2+t)
  !CheckQEq{r,-12.875,"r2"}
  !CheckQEq{r,u,"r2_temp"}
  r=q1+(q2+(q4+q5*q6))
  t=q5*q6 : u=q1+(q2+(q4+t))
  !CheckQEq{r,-17.09375,"r3"}
  !CheckQEq{r,u,"r3_temp"}
  r=q1+(q2+(q4+(q6+q5*q6)))
  t=q5*q6 : u=q1+(q2+(q4+(q6+t)))
  !CheckQEq{r,-11.96875,"r4"}
  !CheckQEq{r,u,"r4_temp"}
!EndTestCase

; qqmult: two Quicks under a Long at regat 0 to 4
!TestCase{qqmul}
  q1.q=1.5 : q2.q=2.25 : q5.q=-4.75 : q6.q=5.125
  l1.l=0 : l2.l=1000 : l3.l=200 : l4.l=30 : l5.l=4 : tl.l=0 : ul.l=0
  l1=q1*q2
  !CheckEq{l1,3,"r0"}
  l1=l2+q1*q2
  !CheckEq{l1,1003,"r1"}
  l1=l2+(l3+q5*q6)
  tl=q5*q6 : ul=l2+(l3+tl)
  !CheckEq{l1,1175,"r2"}
  !CheckEq{l1,ul,"r2_temp"}
  l1=l2+(l3+(l4+q5*q6))
  !CheckEq{l1,1205,"r3"}
  l1=l2+(l3+(l4+(l5+q5*q1)))
  tl=q5*q1 : ul=l2+(l3+(l4+(l5+tl)))
  !CheckEq{l1,1226,"r4"}
  !CheckEq{l1,ul,"r4_temp"}
!EndTestCase

; q16mod: a run-time divisor with a fraction and a constant one at regat
; 0 to 4
!TestCase{qmod}
  q1.q=1.5 : q2.q=2.25 : q4.q=3.5 : q5.q=-4.75 : q6.q=5.125 : r.q=0 : t.q=0 : u.q=0
  r=q6 Mod q2
  !CheckQEq{r,0.625,"r0"}
  r=q5 Mod q2
  !CheckQEq{r,2,"r0_negative"}
  r=q6 Mod -q2
  !CheckQEq{r,-1.625,"r0_divisor_negative"}
  r=q1+q6 Mod q2
  !CheckQEq{r,2.125,"r1"}
  r=q1+(q2+(q6 Mod q2))
  t=q6 Mod q2 : u=q1+(q2+t)
  !CheckQEq{r,4.375,"r2"}
  !CheckQEq{r,u,"r2_temp"}
  r=q1+(q2+(q4+(q6 Mod q2)))
  !CheckQEq{r,7.875,"r3"}
  r=q1+(q2+(q4+(q5 Mod q2)))
  !CheckQEq{r,9.25,"r3_negative"}
  r=q1+(q2+(q4+(q6+(q6 Mod q2))))
  !CheckQEq{r,13,"r4"}
  r=q6 Mod 2.25
  !CheckQEq{r,0.625,"const_r0"}
  r=q1+(q2+(q6 Mod 2.25))
  !CheckQEq{r,4.375,"const_r2"}
  r=q1+(q2+(q4+(q6 Mod 2.25)))
  !CheckQEq{r,7.875,"const_r3"}
  r=q1+(q2+(q4+(q6+(q6 Mod 2.25))))
  !CheckQEq{r,13,"const_r4"}
!EndTestCase

; the parameters 1 to 6 of a procedure at regat 0 to 5 (qmx, q16mod), of
; a Long procedure (qqmult); a weighted sum shows an exchanged or lost one
!TestCase{params}
  q1.q=1.5 : q2.q=2.25 : q4.q=3.5 : q5.q=-4.75 : q6.q=5.125 : r.q=0 : l.l=0
  r=f6{q1*q2,q1*q4,q1*q6,q2*q4,q2*q6,q4*q6}
  !CheckQEq{r,866.125,"products"}
  r=f6{q5*q1,q5*q2,q5*q4,q5*q6,q6*q5,q5*q5}
  !CheckQEq{r,42.75,"products_negative"}
  r=f6{q6 Mod q2,q6 Mod q1,q4 Mod q2,q4 Mod q1,q6 Mod q4,q5 Mod q2}
  !CheckQEq{r,100.875,"mods"}
  l=h4{q1*q2,q2*q4,q4*q6,q6*q6}
  !CheckEq{l,27773,"long"}
  l=h4{q5*q1,q5*q2,q5*q4,q5*q6}
  !CheckEq{l,-26818,"long_negative"}
!EndTestCase

; statements around a product
!TestCase{statements}
  q1.q=1.5 : q2.q=2.25 : q4.q=3.5 : q5.q=-4.75 : q6.q=5.125 : r.q=0 : t.q=0 : u.q=0
  pk.l=0 : n.l=0 : w1.w=0
  Poke.l &pk,q1*q4
  !CheckEq{pk,5,"poke"}
  Dim ar.q(3,3,3)
  ar(q1*q2-2.375,q2*q4-5.875,q4*q6-14.9375)=q1*q2
  !CheckQEq{ar(1,2,3),3.375,"array_left"}
  r=ar(q1*q2-2.375,q2*q4-5.875,q4*q6-14.9375)
  !CheckQEq{r,3.375,"array_right"}
  Dim bl.l(q1*q2,q2*q4)
  bl(3,7)=12
  !CheckEq{bl(3,7),12,"dim"}
  r=q1+(q2+(q4+Abs(q5*q6)))
  !CheckQEq{r,31.59375,"call"}
  r=q1+(q2+(q4+f6{q5*q6,q1*q2,q1,q2,q4,q6}))
  !CheckQEq{r,233.65625,"procedure"}
  For r=q1*q2 To q4*q6 Step q1*q4
    n=n+1
  Next
  !CheckEq{n,3,"for"}
  n=0
  Select q1*q2
    Case q4*q6
      n=1
    Case q1*q2
      n=2
  End Select
  !CheckEq{n,2,"select"}
  n=0
  If q1*q2<q4*q6 Then n=1
  !CheckEq{n,1,"if"}
  s1$=Str$(q1*q2)+Str$(q4*q6)
  t=q1*q2 : u=q4*q6 : s2$=Str$(t)+Str$(u)
  !CheckStrEq{s1$,s2$,"str"}
  w1=q1*q2+q4*q6
  !CheckEq{w1,21,"word"}
!EndTestCase

; the registers: q16mod by a constant with a fraction (no inline code
; around the call) uses d5; near the top the entry without the save
; changes it, at regat 3 the existing token keeps it
!TestCase{registers}
  q1.q=1.5 : q2.q=2.25 : q4.q=3.5 : q6.q=5.125 : r.q=0 : rr.l=0
  MOVE.l #$5A5A0005,d5
  r=q6 Mod 2.25
  PutReg d5,rr
  !Check{rr<>$5A5A0005,"top_changes_d5"}
  !CheckQEq{r,0.625,"top"}
  MOVE.l #$5A5A0005,d5
  r=q1+(q2+(q4+(q6 Mod 2.25)))
  PutReg d5,rr
  !CheckEq{rr,$5A5A0005,"deep_keeps_d5"}
  !CheckQEq{r,7.875,"deep"}
!EndTestCase
