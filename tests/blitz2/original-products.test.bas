; original-products - the functions LMulBB2 and QMulBB2 (#1036, spec
; libs/original-products): the Long and Quick products of the original
; lmullib, whose cross products were added SWAPped (#199), while the
; operator * gives the product modulo 2^32.  Checked against the values of
; the original (196608*30000, 300*300, the generator seed*69069+1 from
; 4711) and against the Blitz functions OldMul{} and OldQMul{} of
; docs/libs/bb2-readme.md (exact with either library: every product in
; them has factors below 65536), over the edge values 0, -1, $7FFFFFFF,
; $80000000 and 2^k (every pair, both orders) and 3000 pairs of mixed
; sizes and signs; the checksums are those of a model of the original
; routines (cs=cs*31+product over the pairs in order).
DEFTYPE .l

; the product as the original lmullib gave it (Long)
Function.l OldMul{a.l,b.l}
  n.l=0
  If a<0 Then a=-a : n=1-n
  If b<0 Then b=-b : n=1-n
  ah.l=(a LSR 16) AND $FFFF : al.l=a AND $FFFF
  bh.l=(b LSR 16) AND $FFFF : bl.l=b AND $FFFF
  c1.l=ah*bl : c2.l=al*bh
  p.l=al*bl+(((c1+c2) AND $FFFF) LSL 16)+((c1 LSR 16) AND $FFFF)+((c2 LSR 16) AND $FFFF)
  If n Then p=-p
  Function Return p
End Function

; the same for Quick
Function.q OldQMul{a.q,b.q}
  ra.l=Peek.l(&a) : rb.l=Peek.l(&b) : n.l=0
  If ra<0 Then ra=-ra : n=1-n
  If rb<0 Then rb=-rb : n=1-n
  ah.l=(ra LSR 16) AND $FFFF : al.l=ra AND $FFFF
  bh.l=(rb LSR 16) AND $FFFF : bl.l=rb AND $FFFF
  hh.l=ah*bh
  p.l=(((al*bl) LSR 16) AND $FFFF)+ah*bl+al*bh+(hh LSL 16)+((hh LSR 16) AND $FFFF)
  If n Then p=-p
  r.q=0 : Poke.l &r,p
  Function Return r
End Function

!TestBatchInit
  Dim ev(35)
  qa.q=0 : qb.q=0 : rq.q=0 : oq.q=0
!EndTestBatchInit

!TestCase{long_values}
  !CheckEq{LMulBB2(196608,30000),1603272705,"positive"}
  !CheckEq{LMulBB2(-196608,30000),-1603272705,"negative"}
  !CheckEq{LMulBB2(123456,789),97406784,"fits"}
  !CheckEq{LMulBB2(-123456,789),-97406784,"fits_negative"}
!EndTestCase

!TestCase{quick_values}
  e.q=QMulBB2(300,300)
  !CheckEq{Peek.l(&e),$5F900001,"positive"}
  c.q=-300 : d.q=300 : e=QMulBB2(c,d)
  !CheckEq{Peek.l(&e),$A06FFFFF,"negative"}
  c=12.5 : d=3.25 : e=QMulBB2(c,d)
  !CheckEq{Peek.l(&e),$0028A000,"fits"}
!EndTestCase

; the generator of the proposal: the original's seed*69069+1
!TestCase{generator}
  seed=4711
  seed=LMulBB2(seed,69069)+1
  !CheckEq{seed,325384060,"n1"}
  seed=LMulBB2(seed,69069)+1
  !CheckEq{seed,-1612219560,"n2"}
  seed=LMulBB2(seed,69069)+1
  !CheckEq{seed,1224292427,"n3"}
  seed=LMulBB2(seed,69069)+1
  !CheckEq{seed,1337517823,"n4"}
  seed=LMulBB2(seed,69069)+1
  !CheckEq{seed,566948224,"n5"}
!EndTestCase

; every pair of the edge values, both orders: the functions against
; OldMul{}/OldQMul{} (differ: the pairs that do not agree) and the
; checksums of both against the model's
!TestCase{edges}
  ev(0)=0 : ev(1)=-1 : ev(2)=$7FFFFFFF : ev(3)=$80000000
  For k=0 To 31 : ev(4+k)=1 LSL k : Next
  cl=0 : col=0 : cq=0 : coq=0 : dl=0 : dq=0
  For i=0 To 35
    For j=0 To 35
      a=ev(i) : b=ev(j)
      r=LMulBB2(a,b) : o=OldMul{a,b}
      If r<>o Then dl=dl+1
      cl=cl*31+r : col=col*31+o
      Poke.l &qa,a : Poke.l &qb,b
      rq=QMulBB2(qa,qb) : oq=OldQMul{qa,qb}
      If Peek.l(&rq)<>Peek.l(&oq) Then dq=dq+1
      cq=cq*31+Peek.l(&rq) : coq=coq*31+Peek.l(&oq)
    Next
  Next
  !CheckEq{dl,0,"long_differ"}
  !CheckEq{dq,0,"quick_differ"}
  !CheckEq{cl,$8B65E211,"long_sum"}
  !CheckEq{col,$8B65E211,"long_sum_oldmul"}
  !CheckEq{cq,$C873BFC3,"quick_sum"}
  !CheckEq{coq,$C873BFC3,"quick_sum_oldqmul"}
!EndTestCase

; 3000 pairs of mixed sizes and signs: a and b from a generator, shifted
; right by 0 to 31 bits, each negated or not
!TestCase{pairs}
  s=12345 : cl=0 : col=0 : cq=0 : coq=0 : dl=0 : dq=0
  For i=1 To 3000
    s=s*1103515245+12345 : a=s
    s=s*1103515245+12345 : b=s
    s=s*1103515245+12345 : m=s
    a=a LSR (m AND 31) : b=b LSR ((m LSR 5) AND 31)
    If (m AND $400)<>0 Then a=-a
    If (m AND $800)<>0 Then b=-b
    r=LMulBB2(a,b) : o=OldMul{a,b}
    If r<>o Then dl=dl+1
    cl=cl*31+r : col=col*31+o
    Poke.l &qa,a : Poke.l &qb,b
    rq=QMulBB2(qa,qb) : oq=OldQMul{qa,qb}
    If Peek.l(&rq)<>Peek.l(&oq) Then dq=dq+1
    cq=cq*31+Peek.l(&rq) : coq=coq*31+Peek.l(&oq)
  Next
  !CheckEq{dl,0,"long_differ"}
  !CheckEq{dq,0,"quick_differ"}
  !CheckEq{cl,$895B47B4,"long_sum"}
  !CheckEq{col,$895B47B4,"long_sum_oldmul"}
  !CheckEq{cq,$89201200,"quick_sum"}
  !CheckEq{coq,$89201200,"quick_sum_oldqmul"}
!EndTestCase
