; expr-divpow2 - a whole division by a constant power of two (OpenSpec
; change single-expression-emitter, task 3.2, #1285; spec
; compiler/fast-paths, "Whole division by a constant power of two"): the
; quotient of a Byte, Word or Long dividend by a constant 2^k is truncated
; towards zero (-3/2 is -1, -7/4 is -1), under a Word, a Long and a Quick
; destination; a Word dividend by a constant of the Word range under a
; Long destination likewise.  Every value equals the same division by a
; variable divisor of the same value (the general path), the scenarios
; their exact values; k = 1 and larger k up to the type's range, also -2^k
; and constants that are no power of two beside them.
; Correct: every check passes.
; calls{a,b}: the library calls of the code from label a to label b: JSR
; with an absolute address ($4EB9, the routines of the libraries)
DEFTYPE .l

Function.l calls{a.l,b.l}
  n.l=0
  While a<b
    If (Peek.w(a) AND $FFFF)=$4EB9
      n=n+1 : a=a+4
    EndIf
    a=a+2
  Wend
  Function Return n
End Function

; the spec's scenario: the values, and no library call (ldivlib's
; division) in their code
!TestCase{calls}
  l.l=-3 : w.w=-7 : b.b=-128 : lm.l=-2147483647
.ca
  r1.l=l/2
  r2.l=w/4
  r3.w=b/64
  r4.l=lm/65536
  r5.l=w/3
.cb
  !CheckEq{r1,-1,"long_2"}
  !CheckEq{r2,-1,"word_4"}
  !CheckEq{r3,-2,"byte_64"}
  !CheckEq{r4,-32767,"long_65536"}
  !CheckEq{r5,-2,"word_3"}
  !CheckEq{calls{?ca,?cb},0,"calls"}
!EndTestCase

!TestCase{scenarios}
  l.l=-3 : w.w=-7 : b.b=-128 : lm.l=-2147483647 : wm.w=-32768
  r1.l=l/2
  !CheckEq{r1,-1,"long_minus3_2"}
  r2.l=w/4
  !CheckEq{r2,-1,"word_minus7_4"}
  r3.w=b/64
  !CheckEq{r3,-2,"byte_minus128_64"}
  r4.l=lm/65536
  !CheckEq{r4,-32767,"long_min_65536"}
  r5.l=wm/2
  !CheckEq{r5,-16384,"word_min_2"}
  r6.w=wm/16384
  !CheckEq{r6,-2,"word_min_16384"}
  r7.l=1+l/2
  !CheckEq{r7,0,"long_in_sum"}
  r8.l=w/3
  !CheckEq{r8,-2,"word_by_3"}
  r9.q=w/2
  !CheckQEq{r9,-3.5,"quick_word_2"}
!EndTestCase

; a Long dividend: under a Long, a Word and a Quick destination
!TestCase{long}
  bad.l=0 : al.l=0 : cl.l=0 : el.l=0 : cw.w=0 : cq.q=0 : dl.l=0 : dw.w=0 : dq.q=0
  Restore datal
  For i=0 To 15
    Read al
    cl=al/2 : el=2 : dl=al/el : If cl<>dl Then bad=bad+1
    cl=al/16 : el=16 : dl=al/el : If cl<>dl Then bad=bad+1
    cl=al/256 : el=256 : dl=al/el : If cl<>dl Then bad=bad+1
    cl=al/65536 : el=65536 : dl=al/el : If cl<>dl Then bad=bad+1
    cl=al/1073741824 : el=1073741824 : dl=al/el : If cl<>dl Then bad=bad+1
    cl=al/-4 : el=-4 : dl=al/el : If cl<>dl Then bad=bad+1
    cl=al/12 : el=12 : dl=al/el : If cl<>dl Then bad=bad+1
    cw=al/2 : el=2 : dw=al/el : If cw<>dw Then bad=bad+1
    cw=al/65536 : el=65536 : dw=al/el : If cw<>dw Then bad=bad+1
    cq=al/2 : el=2 : dq=al/el : If cq<>dq Then bad=bad+1
    cq=al/65536 : el=65536 : dq=al/el : If cq<>dq Then bad=bad+1
  Next
  !CheckEq{bad,0,"differences"}
!EndTestCase

; a Word dividend: under a Word, a Long and a Quick destination
!TestCase{word}
  bad.l=0 : aw.w=0 : cw.w=0 : ew.w=0 : cl.l=0 : cq.q=0 : dl.l=0 : dw.w=0 : dq.q=0
  Restore dataw
  For i=0 To 15
    Read aw
    cw=aw/2 : ew=2 : dw=aw/ew : If cw<>dw Then bad=bad+1
    cw=aw/8 : ew=8 : dw=aw/ew : If cw<>dw Then bad=bad+1
    cw=aw/16384 : ew=16384 : dw=aw/ew : If cw<>dw Then bad=bad+1
    cl=aw/2 : ew=2 : dl=aw/ew : If cl<>dl Then bad=bad+1
    cl=aw/256 : ew=256 : dl=aw/ew : If cl<>dl Then bad=bad+1
    cl=aw/16384 : ew=16384 : dl=aw/ew : If cl<>dl Then bad=bad+1
    cl=aw/-2 : ew=-2 : dl=aw/ew : If cl<>dl Then bad=bad+1
    cl=aw/10 : ew=10 : dl=aw/ew : If cl<>dl Then bad=bad+1
    cl=aw/-32768 : ew=-32768 : dl=aw/ew : If cl<>dl Then bad=bad+1
    cq=aw/2 : ew=2 : dq=aw/ew : If cq<>dq Then bad=bad+1
    cq=aw/256 : ew=256 : dq=aw/ew : If cq<>dq Then bad=bad+1
  Next
  !CheckEq{bad,0,"differences"}
!EndTestCase

; a Byte dividend: under a Word, a Long and a Quick destination
!TestCase{byte}
  bad.l=0 : ab.b=0 : eb.b=0 : cw.w=0 : cl.l=0 : cq.q=0 : dl.l=0 : dw.w=0 : dq.q=0
  Restore datab
  For i=0 To 15
    Read ab
    cw=ab/2 : eb=2 : dw=ab/eb : If cw<>dw Then bad=bad+1
    cw=ab/64 : eb=64 : dw=ab/eb : If cw<>dw Then bad=bad+1
    cl=ab/2 : eb=2 : dl=ab/eb : If cl<>dl Then bad=bad+1
    cl=ab/4 : eb=4 : dl=ab/eb : If cl<>dl Then bad=bad+1
    cl=ab/64 : eb=64 : dl=ab/eb : If cl<>dl Then bad=bad+1
    cq=ab/2 : eb=2 : dq=ab/eb : If cq<>dq Then bad=bad+1
    cq=ab/16 : eb=16 : dq=ab/eb : If cq<>dq Then bad=bad+1
  Next
  !CheckEq{bad,0,"differences"}
!EndTestCase

.datal
Data.l 0,1,-1,2147483647,$80000000,-2147483647,3,-3,255,-256,65535,-65537,1073741823,-1073741825,123456789,-987654321
.dataw
Data.w 0,1,-1,32767,-32768,-32767,3,-3,255,-256,16383,-16385,1000,-1000,12345,-12345
.datab
Data.b 0,1,-1,127,-128,-127,3,-3,63,-64,15,-17,100,-100,33,-33
