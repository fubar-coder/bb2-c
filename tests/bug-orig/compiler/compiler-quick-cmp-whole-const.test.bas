; compiler-quick-cmp-whole-const (#1318) - a lone Quick (a variable, an
; array element) compared with a whole constant beyond the Long range
; takes the constant's low 32 bits as a Long: with q=1, If q<2147483648 is
; false (compared with -2147483648), If q<4294967296 false (compared with
; 0), If q>-2147483649 false (compared with 2147483647).  The literal
; wraps silently when it is read (the #1248 family); the same with an
; operation on the Quick side (q+0<2147483648).  Run-time error checking
; makes no difference.
; Correct: the constant is a 48.16 constant of its written value (spec
; compiler/expression-types, "A whole constant beyond the Long range
; beside a Quick is a 48.16 constant", "Comparisons compare the full
; value"); the comparison gives the mathematical result.  A # constant
; stays the Long of its bit pattern (case long_bit_pattern); a decimal sum
; (2147483648+0) is a 48.16 constant of its exact value too since #1321
; (spec "A decimal constant calculation beyond the Long range keeps its
; exact value"), and so is the decimal literal beside a Long or a Word in
; an ordering comparison since #1327 (spec "A lone decimal whole constant
; beyond the Long range compared with a Byte, Word or Long is compared
; with its written value"; the originals' values are declared).
; Each check adds one bit per true comparison, for q=1, -1, 32767.5 and
; -32768: 1 q<C, 2 q<=C, 4 q>C, 8 q>=C, 16 q=C, 32 q<>C, 64 C<q, 128
; C<=q, 256 C>q, 512 C>=q, 1024 C=q, 2048 C<>q.

!TestCase{k2147483648}
  q.q=1 : c.l=0
  If q<2147483648 Then c=c+1
  If q<=2147483648 Then c=c+2
  If q>2147483648 Then c=c+4
  If q>=2147483648 Then c=c+8
  If q=2147483648 Then c=c+16
  If q<>2147483648 Then c=c+32
  If 2147483648<q Then c=c+64
  If 2147483648<=q Then c=c+128
  If 2147483648>q Then c=c+256
  If 2147483648>=q Then c=c+512
  If 2147483648=q Then c=c+1024
  If 2147483648<>q Then c=c+2048
  !CheckEq{c,2851,"q1"}
  q=-1 : c=0
  If q<2147483648 Then c=c+1
  If q<=2147483648 Then c=c+2
  If q>2147483648 Then c=c+4
  If q>=2147483648 Then c=c+8
  If q=2147483648 Then c=c+16
  If q<>2147483648 Then c=c+32
  If 2147483648<q Then c=c+64
  If 2147483648<=q Then c=c+128
  If 2147483648>q Then c=c+256
  If 2147483648>=q Then c=c+512
  If 2147483648=q Then c=c+1024
  If 2147483648<>q Then c=c+2048
  !CheckEq{c,2851,"qm1"}
  q=32767.5 : c=0
  If q<2147483648 Then c=c+1
  If q<=2147483648 Then c=c+2
  If q>2147483648 Then c=c+4
  If q>=2147483648 Then c=c+8
  If q=2147483648 Then c=c+16
  If q<>2147483648 Then c=c+32
  If 2147483648<q Then c=c+64
  If 2147483648<=q Then c=c+128
  If 2147483648>q Then c=c+256
  If 2147483648>=q Then c=c+512
  If 2147483648=q Then c=c+1024
  If 2147483648<>q Then c=c+2048
  !CheckEq{c,2851,"q32767p5"}
  q=-32768 : c=0
  If q<2147483648 Then c=c+1
  If q<=2147483648 Then c=c+2
  If q>2147483648 Then c=c+4
  If q>=2147483648 Then c=c+8
  If q=2147483648 Then c=c+16
  If q<>2147483648 Then c=c+32
  If 2147483648<q Then c=c+64
  If 2147483648<=q Then c=c+128
  If 2147483648>q Then c=c+256
  If 2147483648>=q Then c=c+512
  If 2147483648=q Then c=c+1024
  If 2147483648<>q Then c=c+2048
  !CheckEq{c,2851,"qm32768"}
!EndTestCase

!TestCase{k4294967295}
  q.q=1 : c.l=0
  If q<4294967295 Then c=c+1
  If q<=4294967295 Then c=c+2
  If q>4294967295 Then c=c+4
  If q>=4294967295 Then c=c+8
  If q=4294967295 Then c=c+16
  If q<>4294967295 Then c=c+32
  If 4294967295<q Then c=c+64
  If 4294967295<=q Then c=c+128
  If 4294967295>q Then c=c+256
  If 4294967295>=q Then c=c+512
  If 4294967295=q Then c=c+1024
  If 4294967295<>q Then c=c+2048
  !CheckEq{c,2851,"q1"}
  q=-1 : c=0
  If q<4294967295 Then c=c+1
  If q<=4294967295 Then c=c+2
  If q>4294967295 Then c=c+4
  If q>=4294967295 Then c=c+8
  If q=4294967295 Then c=c+16
  If q<>4294967295 Then c=c+32
  If 4294967295<q Then c=c+64
  If 4294967295<=q Then c=c+128
  If 4294967295>q Then c=c+256
  If 4294967295>=q Then c=c+512
  If 4294967295=q Then c=c+1024
  If 4294967295<>q Then c=c+2048
  !CheckEq{c,2851,"qm1"}
  q=32767.5 : c=0
  If q<4294967295 Then c=c+1
  If q<=4294967295 Then c=c+2
  If q>4294967295 Then c=c+4
  If q>=4294967295 Then c=c+8
  If q=4294967295 Then c=c+16
  If q<>4294967295 Then c=c+32
  If 4294967295<q Then c=c+64
  If 4294967295<=q Then c=c+128
  If 4294967295>q Then c=c+256
  If 4294967295>=q Then c=c+512
  If 4294967295=q Then c=c+1024
  If 4294967295<>q Then c=c+2048
  !CheckEq{c,2851,"q32767p5"}
  q=-32768 : c=0
  If q<4294967295 Then c=c+1
  If q<=4294967295 Then c=c+2
  If q>4294967295 Then c=c+4
  If q>=4294967295 Then c=c+8
  If q=4294967295 Then c=c+16
  If q<>4294967295 Then c=c+32
  If 4294967295<q Then c=c+64
  If 4294967295<=q Then c=c+128
  If 4294967295>q Then c=c+256
  If 4294967295>=q Then c=c+512
  If 4294967295=q Then c=c+1024
  If 4294967295<>q Then c=c+2048
  !CheckEq{c,2851,"qm32768"}
!EndTestCase

!TestCase{k4294967296}
  q.q=1 : c.l=0
  If q<4294967296 Then c=c+1
  If q<=4294967296 Then c=c+2
  If q>4294967296 Then c=c+4
  If q>=4294967296 Then c=c+8
  If q=4294967296 Then c=c+16
  If q<>4294967296 Then c=c+32
  If 4294967296<q Then c=c+64
  If 4294967296<=q Then c=c+128
  If 4294967296>q Then c=c+256
  If 4294967296>=q Then c=c+512
  If 4294967296=q Then c=c+1024
  If 4294967296<>q Then c=c+2048
  !CheckEq{c,2851,"q1"}
  q=-1 : c=0
  If q<4294967296 Then c=c+1
  If q<=4294967296 Then c=c+2
  If q>4294967296 Then c=c+4
  If q>=4294967296 Then c=c+8
  If q=4294967296 Then c=c+16
  If q<>4294967296 Then c=c+32
  If 4294967296<q Then c=c+64
  If 4294967296<=q Then c=c+128
  If 4294967296>q Then c=c+256
  If 4294967296>=q Then c=c+512
  If 4294967296=q Then c=c+1024
  If 4294967296<>q Then c=c+2048
  !CheckEq{c,2851,"qm1"}
  q=32767.5 : c=0
  If q<4294967296 Then c=c+1
  If q<=4294967296 Then c=c+2
  If q>4294967296 Then c=c+4
  If q>=4294967296 Then c=c+8
  If q=4294967296 Then c=c+16
  If q<>4294967296 Then c=c+32
  If 4294967296<q Then c=c+64
  If 4294967296<=q Then c=c+128
  If 4294967296>q Then c=c+256
  If 4294967296>=q Then c=c+512
  If 4294967296=q Then c=c+1024
  If 4294967296<>q Then c=c+2048
  !CheckEq{c,2851,"q32767p5"}
  q=-32768 : c=0
  If q<4294967296 Then c=c+1
  If q<=4294967296 Then c=c+2
  If q>4294967296 Then c=c+4
  If q>=4294967296 Then c=c+8
  If q=4294967296 Then c=c+16
  If q<>4294967296 Then c=c+32
  If 4294967296<q Then c=c+64
  If 4294967296<=q Then c=c+128
  If 4294967296>q Then c=c+256
  If 4294967296>=q Then c=c+512
  If 4294967296=q Then c=c+1024
  If 4294967296<>q Then c=c+2048
  !CheckEq{c,2851,"qm32768"}
!EndTestCase

!TestCase{km2147483649}
  q.q=1 : c.l=0
  If q<-2147483649 Then c=c+1
  If q<=-2147483649 Then c=c+2
  If q>-2147483649 Then c=c+4
  If q>=-2147483649 Then c=c+8
  If q=-2147483649 Then c=c+16
  If q<>-2147483649 Then c=c+32
  If -2147483649<q Then c=c+64
  If -2147483649<=q Then c=c+128
  If -2147483649>q Then c=c+256
  If -2147483649>=q Then c=c+512
  If -2147483649=q Then c=c+1024
  If -2147483649<>q Then c=c+2048
  !CheckEq{c,2284,"q1"}
  q=-1 : c=0
  If q<-2147483649 Then c=c+1
  If q<=-2147483649 Then c=c+2
  If q>-2147483649 Then c=c+4
  If q>=-2147483649 Then c=c+8
  If q=-2147483649 Then c=c+16
  If q<>-2147483649 Then c=c+32
  If -2147483649<q Then c=c+64
  If -2147483649<=q Then c=c+128
  If -2147483649>q Then c=c+256
  If -2147483649>=q Then c=c+512
  If -2147483649=q Then c=c+1024
  If -2147483649<>q Then c=c+2048
  !CheckEq{c,2284,"qm1"}
  q=32767.5 : c=0
  If q<-2147483649 Then c=c+1
  If q<=-2147483649 Then c=c+2
  If q>-2147483649 Then c=c+4
  If q>=-2147483649 Then c=c+8
  If q=-2147483649 Then c=c+16
  If q<>-2147483649 Then c=c+32
  If -2147483649<q Then c=c+64
  If -2147483649<=q Then c=c+128
  If -2147483649>q Then c=c+256
  If -2147483649>=q Then c=c+512
  If -2147483649=q Then c=c+1024
  If -2147483649<>q Then c=c+2048
  !CheckEq{c,2284,"q32767p5"}
  q=-32768 : c=0
  If q<-2147483649 Then c=c+1
  If q<=-2147483649 Then c=c+2
  If q>-2147483649 Then c=c+4
  If q>=-2147483649 Then c=c+8
  If q=-2147483649 Then c=c+16
  If q<>-2147483649 Then c=c+32
  If -2147483649<q Then c=c+64
  If -2147483649<=q Then c=c+128
  If -2147483649>q Then c=c+256
  If -2147483649>=q Then c=c+512
  If -2147483649=q Then c=c+1024
  If -2147483649<>q Then c=c+2048
  !CheckEq{c,2284,"qm32768"}
!EndTestCase

!TestCase{km4294967296}
  q.q=1 : c.l=0
  If q<-4294967296 Then c=c+1
  If q<=-4294967296 Then c=c+2
  If q>-4294967296 Then c=c+4
  If q>=-4294967296 Then c=c+8
  If q=-4294967296 Then c=c+16
  If q<>-4294967296 Then c=c+32
  If -4294967296<q Then c=c+64
  If -4294967296<=q Then c=c+128
  If -4294967296>q Then c=c+256
  If -4294967296>=q Then c=c+512
  If -4294967296=q Then c=c+1024
  If -4294967296<>q Then c=c+2048
  !CheckEq{c,2284,"q1"}
  q=-1 : c=0
  If q<-4294967296 Then c=c+1
  If q<=-4294967296 Then c=c+2
  If q>-4294967296 Then c=c+4
  If q>=-4294967296 Then c=c+8
  If q=-4294967296 Then c=c+16
  If q<>-4294967296 Then c=c+32
  If -4294967296<q Then c=c+64
  If -4294967296<=q Then c=c+128
  If -4294967296>q Then c=c+256
  If -4294967296>=q Then c=c+512
  If -4294967296=q Then c=c+1024
  If -4294967296<>q Then c=c+2048
  !CheckEq{c,2284,"qm1"}
  q=32767.5 : c=0
  If q<-4294967296 Then c=c+1
  If q<=-4294967296 Then c=c+2
  If q>-4294967296 Then c=c+4
  If q>=-4294967296 Then c=c+8
  If q=-4294967296 Then c=c+16
  If q<>-4294967296 Then c=c+32
  If -4294967296<q Then c=c+64
  If -4294967296<=q Then c=c+128
  If -4294967296>q Then c=c+256
  If -4294967296>=q Then c=c+512
  If -4294967296=q Then c=c+1024
  If -4294967296<>q Then c=c+2048
  !CheckEq{c,2284,"q32767p5"}
  q=-32768 : c=0
  If q<-4294967296 Then c=c+1
  If q<=-4294967296 Then c=c+2
  If q>-4294967296 Then c=c+4
  If q>=-4294967296 Then c=c+8
  If q=-4294967296 Then c=c+16
  If q<>-4294967296 Then c=c+32
  If -4294967296<q Then c=c+64
  If -4294967296<=q Then c=c+128
  If -4294967296>q Then c=c+256
  If -4294967296>=q Then c=c+512
  If -4294967296=q Then c=c+1024
  If -4294967296<>q Then c=c+2048
  !CheckEq{c,2284,"qm32768"}
!EndTestCase

!TestCase{shapes_2147483648}
  q.q=1 : r.l=0
  r=(q<2147483648)
  !CheckEq{r,-1,"assign_long"}
  rq.q=(q<2147483648)
  !CheckQEq{rq,-1,"assign_quick"}
  Dim a2147483648.q(1) : a2147483648(0)=1
  r=(a2147483648(0)<2147483648)
  !CheckEq{r,-1,"array_element"}
  n.l=0
  While q<2147483648 AND n<3 : n=n+1 : Wend
  !CheckEq{n,3,"while"}
  r=(q<2147483648) AND 1
  !CheckEq{r,1,"and_mask"}
  r=0 : If q<2147483648 OR q>5 Then r=1
  !CheckEq{r,1,"if_or"}
  r=(q+0<2147483648)
  !CheckEq{r,-1,"sum_left"}
  r=(q*1<2147483648)
  !CheckEq{r,-1,"product_left"}
  r=(-q<2147483648)
  !CheckEq{r,-1,"negated_left"}
!EndTestCase

!TestCase{shapes_m2147483649}
  q.q=1 : r.l=0
  r=(q<-2147483649)
  !CheckEq{r,0,"assign_long"}
  rq.q=(q<-2147483649)
  !CheckQEq{rq,0,"assign_quick"}
  Dim am2147483649.q(1) : am2147483649(0)=1
  r=(am2147483649(0)<-2147483649)
  !CheckEq{r,0,"array_element"}
  n.l=0
  While q<-2147483649 AND n<3 : n=n+1 : Wend
  !CheckEq{n,0,"while"}
  r=(q<-2147483649) AND 1
  !CheckEq{r,0,"and_mask"}
  r=0 : If q<-2147483649 OR q>5 Then r=1
  !CheckEq{r,0,"if_or"}
  r=(q+0<-2147483649)
  !CheckEq{r,0,"sum_left"}
  r=(q*1<-2147483649)
  !CheckEq{r,0,"product_left"}
  r=(-q<-2147483649)
  !CheckEq{r,0,"negated_left"}
!EndTestCase

#k=2147483648
!TestCase{long_bit_pattern}
  ; not 48.16 constants: a # constant (a Long) and whole constants inside
  ; the Long range; a decimal sum beyond the Long range is one (#1321), and
  ; so is a decimal literal beside a Long or a Word (#1327)
  q.q=1 : r.l=0
  r=(q<#k)
  !CheckEq{r,0,"hash_less"}
  r=(q>#k)
  !CheckEq{r,-1,"hash_greater"}
  l.l=1
  r=(l<2147483648)
  !CheckEq{r,-1,"long_less"}
  w.w=1
  r=(w<2147483648)
  !CheckEq{r,-1,"word_less"}
  r=(q<2147483648+0)
  !CheckEq{r,-1,"sum_right"}
  r=(q>2147483648+0)
  !CheckEq{r,0,"sum_right_greater"}
  r=(q<40000)
  !CheckEq{r,-1,"in_range_40000"}
  r=(q>-40000)
  !CheckEq{r,-1,"in_range_m40000"}
  r=(q<2147483647)
  !CheckEq{r,-1,"in_range_max"}
  r=(q>-2147483648)
  !CheckEq{r,-1,"in_range_min"}
!EndTestCase
