; cond-branch - the conditions of If, While and Until (perf-fastpaths
; group 3, spec compiler/fast-paths: "A condition whose last operation is a
; comparison branches on the condition codes" and "Other conditions keep
; their code"). Values only: each case sets one bit of r per condition that
; is true, on the true and on the false side of every comparison operator
; with Byte, Word, Long, Quick, Long with Quick, 48.16, Float and string
; operands; the statements and blocks; the conditions that keep the Scc
; (And, Or, Not, a value, a folded constant comparison, a comparison as a
; value). The same values with the Scc and with the branch on the
; condition codes; without and with runtime error checking.
!TestBatchInit
  Dim t.l(10)
!EndTestBatchInit
Function.l fq{a.w}
  Function Return a*2
End Function
DEFTYPE .l
#k=1

; the six operators on a<b, b<a and a=c: the bits of the true ones
!TestCase{byte}
  b1.b=-3 : b2.b=5 : b3.b=-3 : r=0
  If b1<b2 Then r+1
  If b2<b1 Then r+2
  If b1<b3 Then r+4
  If b1>b2 Then r+8
  If b2>b1 Then r+16
  If b1<=b3 Then r+32
  If b2<=b1 Then r+64
  If b1>=b3 Then r+128
  If b1>=b2 Then r+256
  If b1=b3 Then r+512
  If b1=b2 Then r+1024
  If b1<>b2 Then r+2048
  If b1<>b3 Then r+4096
  !CheckEq{r,1+16+32+128+512+2048,"ops"}
!EndTestCase

!TestCase{word}
  w1.w=-300 : w2.w=500 : w3.w=-300 : r=0
  If w1<w2 Then r+1
  If w2<w1 Then r+2
  If w1<w3 Then r+4
  If w1>w2 Then r+8
  If w2>w1 Then r+16
  If w1<=w3 Then r+32
  If w2<=w1 Then r+64
  If w1>=w3 Then r+128
  If w1>=w2 Then r+256
  If w1=w3 Then r+512
  If w1=w2 Then r+1024
  If w1<>w2 Then r+2048
  If w1<>w3 Then r+4096
  !CheckEq{r,1+16+32+128+512+2048,"ops"}
!EndTestCase

!TestCase{long}
  l1.l=-100000 : l2.l=200000 : l3.l=-100000 : r=0
  If l1<l2 Then r+1
  If l2<l1 Then r+2
  If l1<l3 Then r+4
  If l1>l2 Then r+8
  If l2>l1 Then r+16
  If l1<=l3 Then r+32
  If l2<=l1 Then r+64
  If l1>=l3 Then r+128
  If l1>=l2 Then r+256
  If l1=l3 Then r+512
  If l1=l2 Then r+1024
  If l1<>l2 Then r+2048
  If l1<>l3 Then r+4096
  !CheckEq{r,1+16+32+128+512+2048,"ops"}
!EndTestCase

!TestCase{quick}
  q1.q=-1.5 : q2.q=2.25 : q3.q=-1.5 : r=0
  If q1<q2 Then r+1
  If q2<q1 Then r+2
  If q1<q3 Then r+4
  If q1>q2 Then r+8
  If q2>q1 Then r+16
  If q1<=q3 Then r+32
  If q2<=q1 Then r+64
  If q1>=q3 Then r+128
  If q1>=q2 Then r+256
  If q1=q3 Then r+512
  If q1=q2 Then r+1024
  If q1<>q2 Then r+2048
  If q1<>q3 Then r+4096
  !CheckEq{r,1+16+32+128+512+2048,"ops"}
!EndTestCase

; a Long with a Quick: the Quick with a fraction (1000.5) and without
; (1000), on both sides
!TestCase{long_quick}
  l.l=1000 : m.l=999 : x.q=1000.5 : y.q=1000 : r=0
  If m<x Then r+1
  If x<m Then r+2
  If l<y Then r+4
  If x>l Then r+8
  If l>x Then r+16
  If l<=y Then r+32
  If x<=l Then r+64
  If l>=y Then r+128
  If l>=x Then r+256
  If l=y Then r+512
  If l=x Then r+1024
  If x<>l Then r+2048
  If y<>l Then r+4096
  If y=l Then r+8192
  If x=l Then r+16384
  !CheckEq{r,1+8+32+128+512+2048+8192,"ops"}
!EndTestCase

; 48.16: the comparisons computed exactly (n/2 beside the Long of Int, a
; product beyond the Quick range)
!TestCase{exact}
  nq.q=8 : oq.q=7 : x.q=1000.5 : y.q=1000 : r=0
  If nq/2=Int(nq/2) Then r+1
  If oq/2=Int(oq/2) Then r+2
  If oq/2<>Int(oq/2) Then r+4
  If nq/2<>Int(nq/2) Then r+8
  If nq*y<x*y Then r+16
  If x*y<nq*y Then r+32
  If x*y>=nq*y Then r+64
  If nq*y>=x*y Then r+128
  If x*y>nq*y Then r+256
  If nq*y>x*y Then r+512
  If nq*y<=x*y Then r+1024
  If x*y<=nq*y Then r+2048
  !CheckEq{r,1+4+16+64+256+1024,"ops"}
!EndTestCase

!TestCase{float}
  f.f=-1.5 : g.f=2.25 : h.f=-1.5 : w.w=2 : a$="0" : r=0
  If f<g Then r+1
  If g<f Then r+2
  If f>g Then r+4
  If g>f Then r+8
  If f<=h Then r+16
  If g<=f Then r+32
  If f>=h Then r+64
  If f>=g Then r+128
  If f=h Then r+256
  If f=g Then r+512
  If f<>g Then r+1024
  If f<>h Then r+2048
  If g>=w Then r+4096
  If f>=w Then r+8192
  If Val(a$)=0 Then r+16384
  !CheckEq{r,1+8+16+64+256+1024+4096+16384,"ops"}
!EndTestCase

!TestCase{string}
  a$="abc" : b$="abd" : c$="abc" : r=0
  If a$<b$ Then r+1
  If b$<a$ Then r+2
  If a$>b$ Then r+4
  If b$>a$ Then r+8
  If a$<=c$ Then r+16
  If b$<=a$ Then r+32
  If a$>=c$ Then r+64
  If a$>=b$ Then r+128
  If a$=c$ Then r+256
  If a$=b$ Then r+512
  If a$<>b$ Then r+1024
  If a$<>c$ Then r+2048
  If a$<"abc"+b$ Then r+4096
  If Mid$(a$,2,1)="b" Then r+8192
  If Left$(a$,2)=Right$(b$,2) Then r+16384
  !CheckEq{r,1+8+16+64+256+1024+4096+8192,"ops"}
!EndTestCase

; operands with calls, array elements, functions; in parentheses; a
; comparison of two comparisons
!TestCase{operands}
  a.w=-3 : b.w=5 : l.l=2 : a$="abc" : r=0
  t(3)=7 : t(5)=4
  If Abs(a)<b Then r+1
  If Abs(a)>b Then r+2
  If t(3)<t(5) Then r+4
  If t(5)<t(3) Then r+8
  If fq{b}>b Then r+16
  If fq{a}>a Then r+32
  If Len(a$)>2 Then r+64
  If Instr(a$,"x")>0 Then r+128
  If (a<b) Then r+256
  If (b<a) Then r+512
  If (a<b)=(l>1) Then r+1024
  If (a<b)=(l<1) Then r+2048
  If (a<b)<>(l<1) Then r+4096
  !CheckEq{r,1+8+16+64+256+1024+4096,"ops"}
!EndTestCase

; block If with Else, nested blocks, one-line If with Else, If a Then If b
!TestCase{blocks}
  a.w=1 : b.w=2 : l.l=5 : r=0
  If a<b
    r+1
  Else
    r+2
  EndIf
  If b<a
    r+4
  Else
    r+8
  EndIf
  If a<b
    If l>4
      r+16
    Else
      r+32
    EndIf
    If l<4
      r+64
    EndIf
  Else
    r+128
  EndIf
  If a<b Then r+256 Else r+512
  If b<a Then r+1024 Else r+2048
  If a<b Then If l>4 Then r+4096
  If a<b Then If l<4 Then r+8192
  If b<a Then If l>4 Then r+16384
  !CheckEq{r,1+8+16+256+2048+4096,"blocks"}
!EndTestCase

; While with a body, a While that does not run, Repeat/Until; with Long
; and Quick, Float and string conditions
!TestCase{loops}
  cnt=0 : x.q=10.5
  While cnt<x
    cnt+1
  Wend
  !CheckEq{cnt,11,"while_lq"}
  cnt=0
  While cnt>x
    cnt+1
  Wend
  !CheckEq{cnt,0,"while_none"}
  cnt=0 : f.f=0
  Repeat
    cnt+1 : f+0.5
  Until f>=3
  !CheckEq{cnt,6,"until_float"}
  cnt=0 : a$=""
  Repeat
    cnt+1 : a$+"x"
  Until a$="xxxx"
  !CheckEq{cnt,4,"until_string"}
  cnt=0 : w.w=0
  While w<>7
    cnt+1 : w+1
    If w>3 Then cnt+10
  Wend
  !CheckEq{cnt,47,"while_nested_if"}
!EndTestCase

; the conditions that keep the Scc: And, Or, Not, a value, folded constant
; comparisons alone and beside other operands, a constant whose words look
; like a comparison ($57C04880: seq d0 : ext.w d0)
!TestCase{kept}
  a.w=1 : b.w=2 : l.l=5 : r=0
  t(1)=0 : t(2)=9
  If a<b AND l>1 Then r+1
  If a<b AND l<1 Then r+2
  If b<a OR l>1 Then r+4
  If b<a OR l<1 Then r+8
  If NOT a<b Then r+16
  If NOT b<a Then r+32
  If a Then r+64
  If a-1 Then r+128
  If 1<2 Then r+256
  If 2<1 Then r+512
  If #k=1 Then r+1024
  If #k=2 Then r+2048
  If (1<2) AND a Then r+4096
  If (70000<80000) OR t(a) Then r+8192
  If (3<4)+a<b Then r+16384
  If (3<4)+b<a Then r+32768
  If $57C04880 Then r+65536
  If (2<1) OR t(a) Then r+131072
  If (2<1) OR t(b) Then r+262144
  !CheckEq{r,1+4+32+64+256+1024+4096+8192+16384+65536+262144,"kept"}
!EndTestCase

; a comparison as a value: true is -1, false 0
!TestCase{values}
  a.w=1 : b.w=2 : x.q=1.5 : c=0 : cw.w=0
  c=a<b : !CheckEq{c,-1,"long_true"}
  c=b<a : !CheckEq{c,0,"long_false"}
  cw=a<b : !CheckEq{cw,-1,"word_true"}
  c=x>a : !CheckEq{c,-1,"quick_true"}
  c=(a<b)+(x>a) : !CheckEq{c,-2,"sum"}
!EndTestCase
