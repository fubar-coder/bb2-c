; expr-quick-cmp-fraction-const (#1317) - a lone Quick (a variable, an
; array element) compared with a constant with a point of 32768 or more,
; or of -32768 or less, compares its exact value (spec
; compiler/expression-types, "A constant with a point beyond the Quick
; range beside a Quick is a 48.16 constant", "Comparisons compare the full
; value").  The port compared the low 32 bits of the constant's 48.16
; value: q<40000.5 as q<-25535.5, q<100000.5 as q<-31071.5, q>-32768.5 as
; q>32767.5, so If q<100000.5 was false for q=1.  blitz2 1.95 and 2.10
; compare these constants as Floats and give the right answers; the
; constants from 2^31 on, which they refuse, are in
; expr-quick-cmp-fraction-const-big.
; Each check adds one bit per true comparison, for q=1, -1, 32767.5 and
; -32768: 1 q<C, 2 q<=C, 4 q>C, 8 q>=C, 16 q=C, 32 q<>C, 64 C<q, 128
; C<=q, 256 C>q, 512 C>=q, 1024 C=q, 2048 C<>q.  The shapes cases take
; the comparison in an assignment, an array element, While, AND and OR,
; and with an operation on the Quick side (right before the fix too).
; Correct: the mathematical result of the written values.

!TestCase{k40000p5}
  q.q=1 : c.l=0
  If q<40000.5 Then c=c+1
  If q<=40000.5 Then c=c+2
  If q>40000.5 Then c=c+4
  If q>=40000.5 Then c=c+8
  If q=40000.5 Then c=c+16
  If q<>40000.5 Then c=c+32
  If 40000.5<q Then c=c+64
  If 40000.5<=q Then c=c+128
  If 40000.5>q Then c=c+256
  If 40000.5>=q Then c=c+512
  If 40000.5=q Then c=c+1024
  If 40000.5<>q Then c=c+2048
  !CheckEq{c,2851,"q1"}
  q=-1 : c=0
  If q<40000.5 Then c=c+1
  If q<=40000.5 Then c=c+2
  If q>40000.5 Then c=c+4
  If q>=40000.5 Then c=c+8
  If q=40000.5 Then c=c+16
  If q<>40000.5 Then c=c+32
  If 40000.5<q Then c=c+64
  If 40000.5<=q Then c=c+128
  If 40000.5>q Then c=c+256
  If 40000.5>=q Then c=c+512
  If 40000.5=q Then c=c+1024
  If 40000.5<>q Then c=c+2048
  !CheckEq{c,2851,"qm1"}
  q=32767.5 : c=0
  If q<40000.5 Then c=c+1
  If q<=40000.5 Then c=c+2
  If q>40000.5 Then c=c+4
  If q>=40000.5 Then c=c+8
  If q=40000.5 Then c=c+16
  If q<>40000.5 Then c=c+32
  If 40000.5<q Then c=c+64
  If 40000.5<=q Then c=c+128
  If 40000.5>q Then c=c+256
  If 40000.5>=q Then c=c+512
  If 40000.5=q Then c=c+1024
  If 40000.5<>q Then c=c+2048
  !CheckEq{c,2851,"q32767p5"}
  q=-32768 : c=0
  If q<40000.5 Then c=c+1
  If q<=40000.5 Then c=c+2
  If q>40000.5 Then c=c+4
  If q>=40000.5 Then c=c+8
  If q=40000.5 Then c=c+16
  If q<>40000.5 Then c=c+32
  If 40000.5<q Then c=c+64
  If 40000.5<=q Then c=c+128
  If 40000.5>q Then c=c+256
  If 40000.5>=q Then c=c+512
  If 40000.5=q Then c=c+1024
  If 40000.5<>q Then c=c+2048
  !CheckEq{c,2851,"qm32768"}
!EndTestCase

!TestCase{k100000p5}
  q.q=1 : c.l=0
  If q<100000.5 Then c=c+1
  If q<=100000.5 Then c=c+2
  If q>100000.5 Then c=c+4
  If q>=100000.5 Then c=c+8
  If q=100000.5 Then c=c+16
  If q<>100000.5 Then c=c+32
  If 100000.5<q Then c=c+64
  If 100000.5<=q Then c=c+128
  If 100000.5>q Then c=c+256
  If 100000.5>=q Then c=c+512
  If 100000.5=q Then c=c+1024
  If 100000.5<>q Then c=c+2048
  !CheckEq{c,2851,"q1"}
  q=-1 : c=0
  If q<100000.5 Then c=c+1
  If q<=100000.5 Then c=c+2
  If q>100000.5 Then c=c+4
  If q>=100000.5 Then c=c+8
  If q=100000.5 Then c=c+16
  If q<>100000.5 Then c=c+32
  If 100000.5<q Then c=c+64
  If 100000.5<=q Then c=c+128
  If 100000.5>q Then c=c+256
  If 100000.5>=q Then c=c+512
  If 100000.5=q Then c=c+1024
  If 100000.5<>q Then c=c+2048
  !CheckEq{c,2851,"qm1"}
  q=32767.5 : c=0
  If q<100000.5 Then c=c+1
  If q<=100000.5 Then c=c+2
  If q>100000.5 Then c=c+4
  If q>=100000.5 Then c=c+8
  If q=100000.5 Then c=c+16
  If q<>100000.5 Then c=c+32
  If 100000.5<q Then c=c+64
  If 100000.5<=q Then c=c+128
  If 100000.5>q Then c=c+256
  If 100000.5>=q Then c=c+512
  If 100000.5=q Then c=c+1024
  If 100000.5<>q Then c=c+2048
  !CheckEq{c,2851,"q32767p5"}
  q=-32768 : c=0
  If q<100000.5 Then c=c+1
  If q<=100000.5 Then c=c+2
  If q>100000.5 Then c=c+4
  If q>=100000.5 Then c=c+8
  If q=100000.5 Then c=c+16
  If q<>100000.5 Then c=c+32
  If 100000.5<q Then c=c+64
  If 100000.5<=q Then c=c+128
  If 100000.5>q Then c=c+256
  If 100000.5>=q Then c=c+512
  If 100000.5=q Then c=c+1024
  If 100000.5<>q Then c=c+2048
  !CheckEq{c,2851,"qm32768"}
!EndTestCase

!TestCase{km32768p5}
  q.q=1 : c.l=0
  If q<-32768.5 Then c=c+1
  If q<=-32768.5 Then c=c+2
  If q>-32768.5 Then c=c+4
  If q>=-32768.5 Then c=c+8
  If q=-32768.5 Then c=c+16
  If q<>-32768.5 Then c=c+32
  If -32768.5<q Then c=c+64
  If -32768.5<=q Then c=c+128
  If -32768.5>q Then c=c+256
  If -32768.5>=q Then c=c+512
  If -32768.5=q Then c=c+1024
  If -32768.5<>q Then c=c+2048
  !CheckEq{c,2284,"q1"}
  q=-1 : c=0
  If q<-32768.5 Then c=c+1
  If q<=-32768.5 Then c=c+2
  If q>-32768.5 Then c=c+4
  If q>=-32768.5 Then c=c+8
  If q=-32768.5 Then c=c+16
  If q<>-32768.5 Then c=c+32
  If -32768.5<q Then c=c+64
  If -32768.5<=q Then c=c+128
  If -32768.5>q Then c=c+256
  If -32768.5>=q Then c=c+512
  If -32768.5=q Then c=c+1024
  If -32768.5<>q Then c=c+2048
  !CheckEq{c,2284,"qm1"}
  q=32767.5 : c=0
  If q<-32768.5 Then c=c+1
  If q<=-32768.5 Then c=c+2
  If q>-32768.5 Then c=c+4
  If q>=-32768.5 Then c=c+8
  If q=-32768.5 Then c=c+16
  If q<>-32768.5 Then c=c+32
  If -32768.5<q Then c=c+64
  If -32768.5<=q Then c=c+128
  If -32768.5>q Then c=c+256
  If -32768.5>=q Then c=c+512
  If -32768.5=q Then c=c+1024
  If -32768.5<>q Then c=c+2048
  !CheckEq{c,2284,"q32767p5"}
  q=-32768 : c=0
  If q<-32768.5 Then c=c+1
  If q<=-32768.5 Then c=c+2
  If q>-32768.5 Then c=c+4
  If q>=-32768.5 Then c=c+8
  If q=-32768.5 Then c=c+16
  If q<>-32768.5 Then c=c+32
  If -32768.5<q Then c=c+64
  If -32768.5<=q Then c=c+128
  If -32768.5>q Then c=c+256
  If -32768.5>=q Then c=c+512
  If -32768.5=q Then c=c+1024
  If -32768.5<>q Then c=c+2048
  !CheckEq{c,2284,"qm32768"}
!EndTestCase

!TestCase{km40000p5}
  q.q=1 : c.l=0
  If q<-40000.5 Then c=c+1
  If q<=-40000.5 Then c=c+2
  If q>-40000.5 Then c=c+4
  If q>=-40000.5 Then c=c+8
  If q=-40000.5 Then c=c+16
  If q<>-40000.5 Then c=c+32
  If -40000.5<q Then c=c+64
  If -40000.5<=q Then c=c+128
  If -40000.5>q Then c=c+256
  If -40000.5>=q Then c=c+512
  If -40000.5=q Then c=c+1024
  If -40000.5<>q Then c=c+2048
  !CheckEq{c,2284,"q1"}
  q=-1 : c=0
  If q<-40000.5 Then c=c+1
  If q<=-40000.5 Then c=c+2
  If q>-40000.5 Then c=c+4
  If q>=-40000.5 Then c=c+8
  If q=-40000.5 Then c=c+16
  If q<>-40000.5 Then c=c+32
  If -40000.5<q Then c=c+64
  If -40000.5<=q Then c=c+128
  If -40000.5>q Then c=c+256
  If -40000.5>=q Then c=c+512
  If -40000.5=q Then c=c+1024
  If -40000.5<>q Then c=c+2048
  !CheckEq{c,2284,"qm1"}
  q=32767.5 : c=0
  If q<-40000.5 Then c=c+1
  If q<=-40000.5 Then c=c+2
  If q>-40000.5 Then c=c+4
  If q>=-40000.5 Then c=c+8
  If q=-40000.5 Then c=c+16
  If q<>-40000.5 Then c=c+32
  If -40000.5<q Then c=c+64
  If -40000.5<=q Then c=c+128
  If -40000.5>q Then c=c+256
  If -40000.5>=q Then c=c+512
  If -40000.5=q Then c=c+1024
  If -40000.5<>q Then c=c+2048
  !CheckEq{c,2284,"q32767p5"}
  q=-32768 : c=0
  If q<-40000.5 Then c=c+1
  If q<=-40000.5 Then c=c+2
  If q>-40000.5 Then c=c+4
  If q>=-40000.5 Then c=c+8
  If q=-40000.5 Then c=c+16
  If q<>-40000.5 Then c=c+32
  If -40000.5<q Then c=c+64
  If -40000.5<=q Then c=c+128
  If -40000.5>q Then c=c+256
  If -40000.5>=q Then c=c+512
  If -40000.5=q Then c=c+1024
  If -40000.5<>q Then c=c+2048
  !CheckEq{c,2284,"qm32768"}
!EndTestCase

!TestCase{km100000p5}
  q.q=1 : c.l=0
  If q<-100000.5 Then c=c+1
  If q<=-100000.5 Then c=c+2
  If q>-100000.5 Then c=c+4
  If q>=-100000.5 Then c=c+8
  If q=-100000.5 Then c=c+16
  If q<>-100000.5 Then c=c+32
  If -100000.5<q Then c=c+64
  If -100000.5<=q Then c=c+128
  If -100000.5>q Then c=c+256
  If -100000.5>=q Then c=c+512
  If -100000.5=q Then c=c+1024
  If -100000.5<>q Then c=c+2048
  !CheckEq{c,2284,"q1"}
  q=-1 : c=0
  If q<-100000.5 Then c=c+1
  If q<=-100000.5 Then c=c+2
  If q>-100000.5 Then c=c+4
  If q>=-100000.5 Then c=c+8
  If q=-100000.5 Then c=c+16
  If q<>-100000.5 Then c=c+32
  If -100000.5<q Then c=c+64
  If -100000.5<=q Then c=c+128
  If -100000.5>q Then c=c+256
  If -100000.5>=q Then c=c+512
  If -100000.5=q Then c=c+1024
  If -100000.5<>q Then c=c+2048
  !CheckEq{c,2284,"qm1"}
  q=32767.5 : c=0
  If q<-100000.5 Then c=c+1
  If q<=-100000.5 Then c=c+2
  If q>-100000.5 Then c=c+4
  If q>=-100000.5 Then c=c+8
  If q=-100000.5 Then c=c+16
  If q<>-100000.5 Then c=c+32
  If -100000.5<q Then c=c+64
  If -100000.5<=q Then c=c+128
  If -100000.5>q Then c=c+256
  If -100000.5>=q Then c=c+512
  If -100000.5=q Then c=c+1024
  If -100000.5<>q Then c=c+2048
  !CheckEq{c,2284,"q32767p5"}
  q=-32768 : c=0
  If q<-100000.5 Then c=c+1
  If q<=-100000.5 Then c=c+2
  If q>-100000.5 Then c=c+4
  If q>=-100000.5 Then c=c+8
  If q=-100000.5 Then c=c+16
  If q<>-100000.5 Then c=c+32
  If -100000.5<q Then c=c+64
  If -100000.5<=q Then c=c+128
  If -100000.5>q Then c=c+256
  If -100000.5>=q Then c=c+512
  If -100000.5=q Then c=c+1024
  If -100000.5<>q Then c=c+2048
  !CheckEq{c,2284,"qm32768"}
!EndTestCase

!TestCase{shapes_100000p5}
  q.q=1 : r.l=0
  r=(q<100000.5)
  !CheckEq{r,-1,"assign_long"}
  rq.q=(q<100000.5)
  !CheckQEq{rq,-1,"assign_quick"}
  Dim a100000p5.q(1) : a100000p5(0)=1
  r=(a100000p5(0)<100000.5)
  !CheckEq{r,-1,"array_element"}
  n.l=0
  While q<100000.5 AND n<3 : n=n+1 : Wend
  !CheckEq{n,3,"while"}
  r=(q<100000.5) AND 1
  !CheckEq{r,1,"and_mask"}
  r=0 : If q<100000.5 OR q>5 Then r=1
  !CheckEq{r,1,"if_or"}
  r=(q+0<100000.5)
  !CheckEq{r,-1,"sum_left"}
  r=(q*1<100000.5)
  !CheckEq{r,-1,"product_left"}
  r=(-q<100000.5)
  !CheckEq{r,-1,"negated_left"}
!EndTestCase

!TestCase{shapes_m100000p5}
  q.q=1 : r.l=0
  r=(q<-100000.5)
  !CheckEq{r,0,"assign_long"}
  rq.q=(q<-100000.5)
  !CheckQEq{rq,0,"assign_quick"}
  Dim am100000p5.q(1) : am100000p5(0)=1
  r=(am100000p5(0)<-100000.5)
  !CheckEq{r,0,"array_element"}
  n.l=0
  While q<-100000.5 AND n<3 : n=n+1 : Wend
  !CheckEq{n,0,"while"}
  r=(q<-100000.5) AND 1
  !CheckEq{r,0,"and_mask"}
  r=0 : If q<-100000.5 OR q>5 Then r=1
  !CheckEq{r,0,"if_or"}
  r=(q+0<-100000.5)
  !CheckEq{r,0,"sum_left"}
  r=(q*1<-100000.5)
  !CheckEq{r,0,"product_left"}
  r=(-q<-100000.5)
  !CheckEq{r,0,"negated_left"}
!EndTestCase
