; expr-quick-cmp-whole-point-const (#1318) - as
; bug-orig/compiler/compiler-quick-cmp-whole-const, for a whole constant
; beyond the Long range written with a point (2147483648.0): the port
; compared a lone Quick with the low 32 bits of its value as a Long
; (2147483648.0 as -2147483648).  blitz2 1.95 and 2.10 refuse these
; literals ("Numeric Over Flow"), so the test runs in the port only.
; Each check adds one bit per true comparison, for q=1, -1, 32767.5 and
; -32768: 1 q<C, 2 q<=C, 4 q>C, 8 q>=C, 16 q=C, 32 q<>C, 64 C<q, 128
; C<=q, 256 C>q, 512 C>=q, 1024 C=q, 2048 C<>q.
; Correct: the mathematical result of the written values.

!TestCase{k2147483648p0}
  q.q=1 : c.l=0
  If q<2147483648.0 Then c=c+1
  If q<=2147483648.0 Then c=c+2
  If q>2147483648.0 Then c=c+4
  If q>=2147483648.0 Then c=c+8
  If q=2147483648.0 Then c=c+16
  If q<>2147483648.0 Then c=c+32
  If 2147483648.0<q Then c=c+64
  If 2147483648.0<=q Then c=c+128
  If 2147483648.0>q Then c=c+256
  If 2147483648.0>=q Then c=c+512
  If 2147483648.0=q Then c=c+1024
  If 2147483648.0<>q Then c=c+2048
  !CheckEq{c,2851,"q1"}
  q=-1 : c=0
  If q<2147483648.0 Then c=c+1
  If q<=2147483648.0 Then c=c+2
  If q>2147483648.0 Then c=c+4
  If q>=2147483648.0 Then c=c+8
  If q=2147483648.0 Then c=c+16
  If q<>2147483648.0 Then c=c+32
  If 2147483648.0<q Then c=c+64
  If 2147483648.0<=q Then c=c+128
  If 2147483648.0>q Then c=c+256
  If 2147483648.0>=q Then c=c+512
  If 2147483648.0=q Then c=c+1024
  If 2147483648.0<>q Then c=c+2048
  !CheckEq{c,2851,"qm1"}
  q=32767.5 : c=0
  If q<2147483648.0 Then c=c+1
  If q<=2147483648.0 Then c=c+2
  If q>2147483648.0 Then c=c+4
  If q>=2147483648.0 Then c=c+8
  If q=2147483648.0 Then c=c+16
  If q<>2147483648.0 Then c=c+32
  If 2147483648.0<q Then c=c+64
  If 2147483648.0<=q Then c=c+128
  If 2147483648.0>q Then c=c+256
  If 2147483648.0>=q Then c=c+512
  If 2147483648.0=q Then c=c+1024
  If 2147483648.0<>q Then c=c+2048
  !CheckEq{c,2851,"q32767p5"}
  q=-32768 : c=0
  If q<2147483648.0 Then c=c+1
  If q<=2147483648.0 Then c=c+2
  If q>2147483648.0 Then c=c+4
  If q>=2147483648.0 Then c=c+8
  If q=2147483648.0 Then c=c+16
  If q<>2147483648.0 Then c=c+32
  If 2147483648.0<q Then c=c+64
  If 2147483648.0<=q Then c=c+128
  If 2147483648.0>q Then c=c+256
  If 2147483648.0>=q Then c=c+512
  If 2147483648.0=q Then c=c+1024
  If 2147483648.0<>q Then c=c+2048
  !CheckEq{c,2851,"qm32768"}
!EndTestCase

!TestCase{k4294967296p0}
  q.q=1 : c.l=0
  If q<4294967296.0 Then c=c+1
  If q<=4294967296.0 Then c=c+2
  If q>4294967296.0 Then c=c+4
  If q>=4294967296.0 Then c=c+8
  If q=4294967296.0 Then c=c+16
  If q<>4294967296.0 Then c=c+32
  If 4294967296.0<q Then c=c+64
  If 4294967296.0<=q Then c=c+128
  If 4294967296.0>q Then c=c+256
  If 4294967296.0>=q Then c=c+512
  If 4294967296.0=q Then c=c+1024
  If 4294967296.0<>q Then c=c+2048
  !CheckEq{c,2851,"q1"}
  q=-1 : c=0
  If q<4294967296.0 Then c=c+1
  If q<=4294967296.0 Then c=c+2
  If q>4294967296.0 Then c=c+4
  If q>=4294967296.0 Then c=c+8
  If q=4294967296.0 Then c=c+16
  If q<>4294967296.0 Then c=c+32
  If 4294967296.0<q Then c=c+64
  If 4294967296.0<=q Then c=c+128
  If 4294967296.0>q Then c=c+256
  If 4294967296.0>=q Then c=c+512
  If 4294967296.0=q Then c=c+1024
  If 4294967296.0<>q Then c=c+2048
  !CheckEq{c,2851,"qm1"}
  q=32767.5 : c=0
  If q<4294967296.0 Then c=c+1
  If q<=4294967296.0 Then c=c+2
  If q>4294967296.0 Then c=c+4
  If q>=4294967296.0 Then c=c+8
  If q=4294967296.0 Then c=c+16
  If q<>4294967296.0 Then c=c+32
  If 4294967296.0<q Then c=c+64
  If 4294967296.0<=q Then c=c+128
  If 4294967296.0>q Then c=c+256
  If 4294967296.0>=q Then c=c+512
  If 4294967296.0=q Then c=c+1024
  If 4294967296.0<>q Then c=c+2048
  !CheckEq{c,2851,"q32767p5"}
  q=-32768 : c=0
  If q<4294967296.0 Then c=c+1
  If q<=4294967296.0 Then c=c+2
  If q>4294967296.0 Then c=c+4
  If q>=4294967296.0 Then c=c+8
  If q=4294967296.0 Then c=c+16
  If q<>4294967296.0 Then c=c+32
  If 4294967296.0<q Then c=c+64
  If 4294967296.0<=q Then c=c+128
  If 4294967296.0>q Then c=c+256
  If 4294967296.0>=q Then c=c+512
  If 4294967296.0=q Then c=c+1024
  If 4294967296.0<>q Then c=c+2048
  !CheckEq{c,2851,"qm32768"}
!EndTestCase

!TestCase{km2147483649p0}
  q.q=1 : c.l=0
  If q<-2147483649.0 Then c=c+1
  If q<=-2147483649.0 Then c=c+2
  If q>-2147483649.0 Then c=c+4
  If q>=-2147483649.0 Then c=c+8
  If q=-2147483649.0 Then c=c+16
  If q<>-2147483649.0 Then c=c+32
  If -2147483649.0<q Then c=c+64
  If -2147483649.0<=q Then c=c+128
  If -2147483649.0>q Then c=c+256
  If -2147483649.0>=q Then c=c+512
  If -2147483649.0=q Then c=c+1024
  If -2147483649.0<>q Then c=c+2048
  !CheckEq{c,2284,"q1"}
  q=-1 : c=0
  If q<-2147483649.0 Then c=c+1
  If q<=-2147483649.0 Then c=c+2
  If q>-2147483649.0 Then c=c+4
  If q>=-2147483649.0 Then c=c+8
  If q=-2147483649.0 Then c=c+16
  If q<>-2147483649.0 Then c=c+32
  If -2147483649.0<q Then c=c+64
  If -2147483649.0<=q Then c=c+128
  If -2147483649.0>q Then c=c+256
  If -2147483649.0>=q Then c=c+512
  If -2147483649.0=q Then c=c+1024
  If -2147483649.0<>q Then c=c+2048
  !CheckEq{c,2284,"qm1"}
  q=32767.5 : c=0
  If q<-2147483649.0 Then c=c+1
  If q<=-2147483649.0 Then c=c+2
  If q>-2147483649.0 Then c=c+4
  If q>=-2147483649.0 Then c=c+8
  If q=-2147483649.0 Then c=c+16
  If q<>-2147483649.0 Then c=c+32
  If -2147483649.0<q Then c=c+64
  If -2147483649.0<=q Then c=c+128
  If -2147483649.0>q Then c=c+256
  If -2147483649.0>=q Then c=c+512
  If -2147483649.0=q Then c=c+1024
  If -2147483649.0<>q Then c=c+2048
  !CheckEq{c,2284,"q32767p5"}
  q=-32768 : c=0
  If q<-2147483649.0 Then c=c+1
  If q<=-2147483649.0 Then c=c+2
  If q>-2147483649.0 Then c=c+4
  If q>=-2147483649.0 Then c=c+8
  If q=-2147483649.0 Then c=c+16
  If q<>-2147483649.0 Then c=c+32
  If -2147483649.0<q Then c=c+64
  If -2147483649.0<=q Then c=c+128
  If -2147483649.0>q Then c=c+256
  If -2147483649.0>=q Then c=c+512
  If -2147483649.0=q Then c=c+1024
  If -2147483649.0<>q Then c=c+2048
  !CheckEq{c,2284,"qm32768"}
!EndTestCase

!TestCase{shapes_2147483648p0}
  q.q=1 : r.l=0
  r=(q<2147483648.0)
  !CheckEq{r,-1,"assign_long"}
  rq.q=(q<2147483648.0)
  !CheckQEq{rq,-1,"assign_quick"}
  Dim a2147483648p0.q(1) : a2147483648p0(0)=1
  r=(a2147483648p0(0)<2147483648.0)
  !CheckEq{r,-1,"array_element"}
  n.l=0
  While q<2147483648.0 AND n<3 : n=n+1 : Wend
  !CheckEq{n,3,"while"}
  r=(q<2147483648.0) AND 1
  !CheckEq{r,1,"and_mask"}
  r=0 : If q<2147483648.0 OR q>5 Then r=1
  !CheckEq{r,1,"if_or"}
  r=(q+0<2147483648.0)
  !CheckEq{r,-1,"sum_left"}
  r=(q*1<2147483648.0)
  !CheckEq{r,-1,"product_left"}
  r=(-q<2147483648.0)
  !CheckEq{r,-1,"negated_left"}
!EndTestCase
