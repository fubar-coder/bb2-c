; scratch: what the originals do at a divisor 0 in the forms of the CD lines
!TestCase{for_step}
  sp.w=0 : n.l=0
  For a.q=1 To 0 Step -1/sp
    n+1
  Next
  !CheckEq{n,-999,"n"}
  !CheckEq{Peek.l(&a),-999,"a"}
!EndTestCase

!TestCase{quick_neg}
  q.q=-1 : z.q=0
  r.q=q/z
  !CheckEq{Peek.l(&r),-999,"r"}
  r.q=0/z
  !CheckEq{Peek.l(&r),-999,"r00"}
!EndTestCase

!TestCase{word_dest}
  xs.q=3 : zs.q=425
  x.w=160+(xs ASL 7)/(425-zs)
  !CheckEq{x,-999,"x"}
!EndTestCase

!TestCase{idx0}
  i.q=0
  d.q=100/i
  !CheckEq{Peek.l(&d),-999,"d"}
!EndTestCase

!TestCase{narrow_fc}
  fc.q=3 : lr.w=0 : iw.w=0
  t.w=(fc*(lr-iw)+fc*iw)/lr
  !CheckEq{t,-999,"t"}
!EndTestCase

!TestCase{mod_int}
  am.w=0
  t2.w=(Int(Rnd(3)+5) MOD am)
  !CheckEq{t2,-999,"t"}
!EndTestCase

!TestCase{wq_dest}
  b.w=0 : c.w=0 : xd.q=5
  xd=xd/(b-c)
  !CheckEq{Peek.l(&xd),-999,"xd"}
!EndTestCase
