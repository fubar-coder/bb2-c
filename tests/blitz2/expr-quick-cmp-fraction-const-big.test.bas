; expr-quick-cmp-fraction-const-big (#1317) - as
; expr-quick-cmp-fraction-const, for constants with a point from 2^31 on
; and from -2^31 down: a lone Quick compared with them compares their
; exact value (spec compiler/expression-types, "A constant with a point
; beyond the Quick range beside a Quick is a 48.16 constant").  The port
; compared the low 32 bits of the constant's 48.16 value: 2147483647.5 as
; -0.5, 2147483648.5 and 4294967296.5 as 0.5, 2147483648.00002 as
; 1/65536, -2147483648.5 as -0.5 (If q>-2147483648.5 was true for q=1 by
; accident, false for q=-1).  blitz2 1.95 and 2.10 refuse these literals
; ("Numeric Over Flow"), except 4294967296.5, whose reading they wrap
; (compared as 0.5 there too), so the test runs in the port only.
; Each check adds one bit per true comparison, for q=1, -1, 32767.5 and
; -32768: 1 q<C, 2 q<=C, 4 q>C, 8 q>=C, 16 q=C, 32 q<>C, 64 C<q, 128
; C<=q, 256 C>q, 512 C>=q, 1024 C=q, 2048 C<>q.
; Correct: the mathematical result of the written values.

!TestCase{k2147483647p5}
  q.q=1 : c.l=0
  If q<2147483647.5 Then c=c+1
  If q<=2147483647.5 Then c=c+2
  If q>2147483647.5 Then c=c+4
  If q>=2147483647.5 Then c=c+8
  If q=2147483647.5 Then c=c+16
  If q<>2147483647.5 Then c=c+32
  If 2147483647.5<q Then c=c+64
  If 2147483647.5<=q Then c=c+128
  If 2147483647.5>q Then c=c+256
  If 2147483647.5>=q Then c=c+512
  If 2147483647.5=q Then c=c+1024
  If 2147483647.5<>q Then c=c+2048
  !CheckEq{c,2851,"q1"}
  q=-1 : c=0
  If q<2147483647.5 Then c=c+1
  If q<=2147483647.5 Then c=c+2
  If q>2147483647.5 Then c=c+4
  If q>=2147483647.5 Then c=c+8
  If q=2147483647.5 Then c=c+16
  If q<>2147483647.5 Then c=c+32
  If 2147483647.5<q Then c=c+64
  If 2147483647.5<=q Then c=c+128
  If 2147483647.5>q Then c=c+256
  If 2147483647.5>=q Then c=c+512
  If 2147483647.5=q Then c=c+1024
  If 2147483647.5<>q Then c=c+2048
  !CheckEq{c,2851,"qm1"}
  q=32767.5 : c=0
  If q<2147483647.5 Then c=c+1
  If q<=2147483647.5 Then c=c+2
  If q>2147483647.5 Then c=c+4
  If q>=2147483647.5 Then c=c+8
  If q=2147483647.5 Then c=c+16
  If q<>2147483647.5 Then c=c+32
  If 2147483647.5<q Then c=c+64
  If 2147483647.5<=q Then c=c+128
  If 2147483647.5>q Then c=c+256
  If 2147483647.5>=q Then c=c+512
  If 2147483647.5=q Then c=c+1024
  If 2147483647.5<>q Then c=c+2048
  !CheckEq{c,2851,"q32767p5"}
  q=-32768 : c=0
  If q<2147483647.5 Then c=c+1
  If q<=2147483647.5 Then c=c+2
  If q>2147483647.5 Then c=c+4
  If q>=2147483647.5 Then c=c+8
  If q=2147483647.5 Then c=c+16
  If q<>2147483647.5 Then c=c+32
  If 2147483647.5<q Then c=c+64
  If 2147483647.5<=q Then c=c+128
  If 2147483647.5>q Then c=c+256
  If 2147483647.5>=q Then c=c+512
  If 2147483647.5=q Then c=c+1024
  If 2147483647.5<>q Then c=c+2048
  !CheckEq{c,2851,"qm32768"}
!EndTestCase

!TestCase{k2147483648p5}
  q.q=1 : c.l=0
  If q<2147483648.5 Then c=c+1
  If q<=2147483648.5 Then c=c+2
  If q>2147483648.5 Then c=c+4
  If q>=2147483648.5 Then c=c+8
  If q=2147483648.5 Then c=c+16
  If q<>2147483648.5 Then c=c+32
  If 2147483648.5<q Then c=c+64
  If 2147483648.5<=q Then c=c+128
  If 2147483648.5>q Then c=c+256
  If 2147483648.5>=q Then c=c+512
  If 2147483648.5=q Then c=c+1024
  If 2147483648.5<>q Then c=c+2048
  !CheckEq{c,2851,"q1"}
  q=-1 : c=0
  If q<2147483648.5 Then c=c+1
  If q<=2147483648.5 Then c=c+2
  If q>2147483648.5 Then c=c+4
  If q>=2147483648.5 Then c=c+8
  If q=2147483648.5 Then c=c+16
  If q<>2147483648.5 Then c=c+32
  If 2147483648.5<q Then c=c+64
  If 2147483648.5<=q Then c=c+128
  If 2147483648.5>q Then c=c+256
  If 2147483648.5>=q Then c=c+512
  If 2147483648.5=q Then c=c+1024
  If 2147483648.5<>q Then c=c+2048
  !CheckEq{c,2851,"qm1"}
  q=32767.5 : c=0
  If q<2147483648.5 Then c=c+1
  If q<=2147483648.5 Then c=c+2
  If q>2147483648.5 Then c=c+4
  If q>=2147483648.5 Then c=c+8
  If q=2147483648.5 Then c=c+16
  If q<>2147483648.5 Then c=c+32
  If 2147483648.5<q Then c=c+64
  If 2147483648.5<=q Then c=c+128
  If 2147483648.5>q Then c=c+256
  If 2147483648.5>=q Then c=c+512
  If 2147483648.5=q Then c=c+1024
  If 2147483648.5<>q Then c=c+2048
  !CheckEq{c,2851,"q32767p5"}
  q=-32768 : c=0
  If q<2147483648.5 Then c=c+1
  If q<=2147483648.5 Then c=c+2
  If q>2147483648.5 Then c=c+4
  If q>=2147483648.5 Then c=c+8
  If q=2147483648.5 Then c=c+16
  If q<>2147483648.5 Then c=c+32
  If 2147483648.5<q Then c=c+64
  If 2147483648.5<=q Then c=c+128
  If 2147483648.5>q Then c=c+256
  If 2147483648.5>=q Then c=c+512
  If 2147483648.5=q Then c=c+1024
  If 2147483648.5<>q Then c=c+2048
  !CheckEq{c,2851,"qm32768"}
!EndTestCase

!TestCase{k2147483648p00002}
  q.q=1 : c.l=0
  If q<2147483648.00002 Then c=c+1
  If q<=2147483648.00002 Then c=c+2
  If q>2147483648.00002 Then c=c+4
  If q>=2147483648.00002 Then c=c+8
  If q=2147483648.00002 Then c=c+16
  If q<>2147483648.00002 Then c=c+32
  If 2147483648.00002<q Then c=c+64
  If 2147483648.00002<=q Then c=c+128
  If 2147483648.00002>q Then c=c+256
  If 2147483648.00002>=q Then c=c+512
  If 2147483648.00002=q Then c=c+1024
  If 2147483648.00002<>q Then c=c+2048
  !CheckEq{c,2851,"q1"}
  q=-1 : c=0
  If q<2147483648.00002 Then c=c+1
  If q<=2147483648.00002 Then c=c+2
  If q>2147483648.00002 Then c=c+4
  If q>=2147483648.00002 Then c=c+8
  If q=2147483648.00002 Then c=c+16
  If q<>2147483648.00002 Then c=c+32
  If 2147483648.00002<q Then c=c+64
  If 2147483648.00002<=q Then c=c+128
  If 2147483648.00002>q Then c=c+256
  If 2147483648.00002>=q Then c=c+512
  If 2147483648.00002=q Then c=c+1024
  If 2147483648.00002<>q Then c=c+2048
  !CheckEq{c,2851,"qm1"}
  q=32767.5 : c=0
  If q<2147483648.00002 Then c=c+1
  If q<=2147483648.00002 Then c=c+2
  If q>2147483648.00002 Then c=c+4
  If q>=2147483648.00002 Then c=c+8
  If q=2147483648.00002 Then c=c+16
  If q<>2147483648.00002 Then c=c+32
  If 2147483648.00002<q Then c=c+64
  If 2147483648.00002<=q Then c=c+128
  If 2147483648.00002>q Then c=c+256
  If 2147483648.00002>=q Then c=c+512
  If 2147483648.00002=q Then c=c+1024
  If 2147483648.00002<>q Then c=c+2048
  !CheckEq{c,2851,"q32767p5"}
  q=-32768 : c=0
  If q<2147483648.00002 Then c=c+1
  If q<=2147483648.00002 Then c=c+2
  If q>2147483648.00002 Then c=c+4
  If q>=2147483648.00002 Then c=c+8
  If q=2147483648.00002 Then c=c+16
  If q<>2147483648.00002 Then c=c+32
  If 2147483648.00002<q Then c=c+64
  If 2147483648.00002<=q Then c=c+128
  If 2147483648.00002>q Then c=c+256
  If 2147483648.00002>=q Then c=c+512
  If 2147483648.00002=q Then c=c+1024
  If 2147483648.00002<>q Then c=c+2048
  !CheckEq{c,2851,"qm32768"}
!EndTestCase

!TestCase{k4294967296p5}
  q.q=1 : c.l=0
  If q<4294967296.5 Then c=c+1
  If q<=4294967296.5 Then c=c+2
  If q>4294967296.5 Then c=c+4
  If q>=4294967296.5 Then c=c+8
  If q=4294967296.5 Then c=c+16
  If q<>4294967296.5 Then c=c+32
  If 4294967296.5<q Then c=c+64
  If 4294967296.5<=q Then c=c+128
  If 4294967296.5>q Then c=c+256
  If 4294967296.5>=q Then c=c+512
  If 4294967296.5=q Then c=c+1024
  If 4294967296.5<>q Then c=c+2048
  !CheckEq{c,2851,"q1"}
  q=-1 : c=0
  If q<4294967296.5 Then c=c+1
  If q<=4294967296.5 Then c=c+2
  If q>4294967296.5 Then c=c+4
  If q>=4294967296.5 Then c=c+8
  If q=4294967296.5 Then c=c+16
  If q<>4294967296.5 Then c=c+32
  If 4294967296.5<q Then c=c+64
  If 4294967296.5<=q Then c=c+128
  If 4294967296.5>q Then c=c+256
  If 4294967296.5>=q Then c=c+512
  If 4294967296.5=q Then c=c+1024
  If 4294967296.5<>q Then c=c+2048
  !CheckEq{c,2851,"qm1"}
  q=32767.5 : c=0
  If q<4294967296.5 Then c=c+1
  If q<=4294967296.5 Then c=c+2
  If q>4294967296.5 Then c=c+4
  If q>=4294967296.5 Then c=c+8
  If q=4294967296.5 Then c=c+16
  If q<>4294967296.5 Then c=c+32
  If 4294967296.5<q Then c=c+64
  If 4294967296.5<=q Then c=c+128
  If 4294967296.5>q Then c=c+256
  If 4294967296.5>=q Then c=c+512
  If 4294967296.5=q Then c=c+1024
  If 4294967296.5<>q Then c=c+2048
  !CheckEq{c,2851,"q32767p5"}
  q=-32768 : c=0
  If q<4294967296.5 Then c=c+1
  If q<=4294967296.5 Then c=c+2
  If q>4294967296.5 Then c=c+4
  If q>=4294967296.5 Then c=c+8
  If q=4294967296.5 Then c=c+16
  If q<>4294967296.5 Then c=c+32
  If 4294967296.5<q Then c=c+64
  If 4294967296.5<=q Then c=c+128
  If 4294967296.5>q Then c=c+256
  If 4294967296.5>=q Then c=c+512
  If 4294967296.5=q Then c=c+1024
  If 4294967296.5<>q Then c=c+2048
  !CheckEq{c,2851,"qm32768"}
!EndTestCase

!TestCase{km2147483648p5}
  q.q=1 : c.l=0
  If q<-2147483648.5 Then c=c+1
  If q<=-2147483648.5 Then c=c+2
  If q>-2147483648.5 Then c=c+4
  If q>=-2147483648.5 Then c=c+8
  If q=-2147483648.5 Then c=c+16
  If q<>-2147483648.5 Then c=c+32
  If -2147483648.5<q Then c=c+64
  If -2147483648.5<=q Then c=c+128
  If -2147483648.5>q Then c=c+256
  If -2147483648.5>=q Then c=c+512
  If -2147483648.5=q Then c=c+1024
  If -2147483648.5<>q Then c=c+2048
  !CheckEq{c,2284,"q1"}
  q=-1 : c=0
  If q<-2147483648.5 Then c=c+1
  If q<=-2147483648.5 Then c=c+2
  If q>-2147483648.5 Then c=c+4
  If q>=-2147483648.5 Then c=c+8
  If q=-2147483648.5 Then c=c+16
  If q<>-2147483648.5 Then c=c+32
  If -2147483648.5<q Then c=c+64
  If -2147483648.5<=q Then c=c+128
  If -2147483648.5>q Then c=c+256
  If -2147483648.5>=q Then c=c+512
  If -2147483648.5=q Then c=c+1024
  If -2147483648.5<>q Then c=c+2048
  !CheckEq{c,2284,"qm1"}
  q=32767.5 : c=0
  If q<-2147483648.5 Then c=c+1
  If q<=-2147483648.5 Then c=c+2
  If q>-2147483648.5 Then c=c+4
  If q>=-2147483648.5 Then c=c+8
  If q=-2147483648.5 Then c=c+16
  If q<>-2147483648.5 Then c=c+32
  If -2147483648.5<q Then c=c+64
  If -2147483648.5<=q Then c=c+128
  If -2147483648.5>q Then c=c+256
  If -2147483648.5>=q Then c=c+512
  If -2147483648.5=q Then c=c+1024
  If -2147483648.5<>q Then c=c+2048
  !CheckEq{c,2284,"q32767p5"}
  q=-32768 : c=0
  If q<-2147483648.5 Then c=c+1
  If q<=-2147483648.5 Then c=c+2
  If q>-2147483648.5 Then c=c+4
  If q>=-2147483648.5 Then c=c+8
  If q=-2147483648.5 Then c=c+16
  If q<>-2147483648.5 Then c=c+32
  If -2147483648.5<q Then c=c+64
  If -2147483648.5<=q Then c=c+128
  If -2147483648.5>q Then c=c+256
  If -2147483648.5>=q Then c=c+512
  If -2147483648.5=q Then c=c+1024
  If -2147483648.5<>q Then c=c+2048
  !CheckEq{c,2284,"qm32768"}
!EndTestCase

!TestCase{km2147483648p00002}
  q.q=1 : c.l=0
  If q<-2147483648.00002 Then c=c+1
  If q<=-2147483648.00002 Then c=c+2
  If q>-2147483648.00002 Then c=c+4
  If q>=-2147483648.00002 Then c=c+8
  If q=-2147483648.00002 Then c=c+16
  If q<>-2147483648.00002 Then c=c+32
  If -2147483648.00002<q Then c=c+64
  If -2147483648.00002<=q Then c=c+128
  If -2147483648.00002>q Then c=c+256
  If -2147483648.00002>=q Then c=c+512
  If -2147483648.00002=q Then c=c+1024
  If -2147483648.00002<>q Then c=c+2048
  !CheckEq{c,2284,"q1"}
  q=-1 : c=0
  If q<-2147483648.00002 Then c=c+1
  If q<=-2147483648.00002 Then c=c+2
  If q>-2147483648.00002 Then c=c+4
  If q>=-2147483648.00002 Then c=c+8
  If q=-2147483648.00002 Then c=c+16
  If q<>-2147483648.00002 Then c=c+32
  If -2147483648.00002<q Then c=c+64
  If -2147483648.00002<=q Then c=c+128
  If -2147483648.00002>q Then c=c+256
  If -2147483648.00002>=q Then c=c+512
  If -2147483648.00002=q Then c=c+1024
  If -2147483648.00002<>q Then c=c+2048
  !CheckEq{c,2284,"qm1"}
  q=32767.5 : c=0
  If q<-2147483648.00002 Then c=c+1
  If q<=-2147483648.00002 Then c=c+2
  If q>-2147483648.00002 Then c=c+4
  If q>=-2147483648.00002 Then c=c+8
  If q=-2147483648.00002 Then c=c+16
  If q<>-2147483648.00002 Then c=c+32
  If -2147483648.00002<q Then c=c+64
  If -2147483648.00002<=q Then c=c+128
  If -2147483648.00002>q Then c=c+256
  If -2147483648.00002>=q Then c=c+512
  If -2147483648.00002=q Then c=c+1024
  If -2147483648.00002<>q Then c=c+2048
  !CheckEq{c,2284,"q32767p5"}
  q=-32768 : c=0
  If q<-2147483648.00002 Then c=c+1
  If q<=-2147483648.00002 Then c=c+2
  If q>-2147483648.00002 Then c=c+4
  If q>=-2147483648.00002 Then c=c+8
  If q=-2147483648.00002 Then c=c+16
  If q<>-2147483648.00002 Then c=c+32
  If -2147483648.00002<q Then c=c+64
  If -2147483648.00002<=q Then c=c+128
  If -2147483648.00002>q Then c=c+256
  If -2147483648.00002>=q Then c=c+512
  If -2147483648.00002=q Then c=c+1024
  If -2147483648.00002<>q Then c=c+2048
  !CheckEq{c,2284,"qm32768"}
!EndTestCase

!TestCase{shapes_2147483648p5}
  q.q=1 : r.l=0
  r=(q<2147483648.5)
  !CheckEq{r,-1,"assign_long"}
  rq.q=(q<2147483648.5)
  !CheckQEq{rq,-1,"assign_quick"}
  Dim a2147483648p5.q(1) : a2147483648p5(0)=1
  r=(a2147483648p5(0)<2147483648.5)
  !CheckEq{r,-1,"array_element"}
  n.l=0
  While q<2147483648.5 AND n<3 : n=n+1 : Wend
  !CheckEq{n,3,"while"}
  r=(q<2147483648.5) AND 1
  !CheckEq{r,1,"and_mask"}
  r=0 : If q<2147483648.5 OR q>5 Then r=1
  !CheckEq{r,1,"if_or"}
  r=(q+0<2147483648.5)
  !CheckEq{r,-1,"sum_left"}
  r=(q*1<2147483648.5)
  !CheckEq{r,-1,"product_left"}
  r=(-q<2147483648.5)
  !CheckEq{r,-1,"negated_left"}
!EndTestCase

!TestCase{shapes_m2147483648p5}
  q.q=1 : r.l=0
  r=(q<-2147483648.5)
  !CheckEq{r,0,"assign_long"}
  rq.q=(q<-2147483648.5)
  !CheckQEq{rq,0,"assign_quick"}
  Dim am2147483648p5.q(1) : am2147483648p5(0)=1
  r=(am2147483648p5(0)<-2147483648.5)
  !CheckEq{r,0,"array_element"}
  n.l=0
  While q<-2147483648.5 AND n<3 : n=n+1 : Wend
  !CheckEq{n,0,"while"}
  r=(q<-2147483648.5) AND 1
  !CheckEq{r,0,"and_mask"}
  r=0 : If q<-2147483648.5 OR q>5 Then r=1
  !CheckEq{r,0,"if_or"}
  r=(q+0<-2147483648.5)
  !CheckEq{r,0,"sum_left"}
  r=(q*1<-2147483648.5)
  !CheckEq{r,0,"product_left"}
  r=(-q<-2147483648.5)
  !CheckEq{r,0,"negated_left"}
!EndTestCase
