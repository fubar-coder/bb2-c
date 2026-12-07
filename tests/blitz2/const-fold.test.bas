; const-fold - the folded constants of an expression whose value the
; build's fold gives (OpenSpec change single-expression-emitter, task 4.1,
; reports/constants.md: the constant evaluations and the fold, whose code
; the compiler runs today): a Float operation of constants computed by
; mathffp's routines one operation after the other (0.1*3 is not the FFP
; value of 0.3), a whole operand converted to Float by SPFlt; a constant
; of Float class under a Quick read by its digits as the build reads it
; (0.1*3 is $4CCB, 30000.3+0 $75304CCC, #1250); a Float under a whole
; destination cut towards zero (1.0/3*3 is 0); a Word product wrapped;
; Not of a constant folded.  The code of the Float folds calls no library
; routine.
; calls{a,b}: the library calls of the code from label a to label b: JSR
; with an absolute address ($4EB9, the routines of the libraries) and
; JSR d16(a6) ($4EAE, mathffp's)
; Correct: the values of the checks, those of the previous compiler.
Function.l calls{a.l,b.l}
  n.l=0
  While a<b
    w.l=Peek.w(a) AND $FFFF
    If w=$4EB9
      n=n+1 : a=a+4
    EndIf
    If w=$4EAE
      n=n+1 : a=a+2
    EndIf
    a=a+2
  Wend
  Function Return n
End Function

!TestCase{float}
.fa
  f1.f=0.1*3 : f2.f=1.5*3 : f3.f=1/3 : f4.f=2.5-0.5*3 : f5.f=-0.1*3
  f6.f=1/3.0 : f7.f=100000*3 : f8.f=0.1*3*10 : f9.f=1.0/3+1.0/3
.fb
  !CheckEq{Peek.l(&f1),$99999A3F,"f1"}
  !CheckEq{Peek.l(&f2),$90000043,"f2"}
  !CheckEq{Peek.l(&f3),$AAAAAB3F,"f3"}
  !CheckEq{Peek.l(&f4),$80000041,"f4"}
  !CheckEq{Peek.l(&f5),$99999ABF,"f5"}
  !CheckEq{Peek.l(&f6),$AAAAAB3F,"f6"}
  !CheckEq{Peek.l(&f7),$927C0053,"f7"}
  !CheckEq{Peek.l(&f8),$C0000142,"f8"}
  !CheckEq{Peek.l(&f9),$AAAAAB40,"f9"}
  !CheckEq{calls{?fa,?fb},0,"calls"}
!EndTestCase

!TestCase{quick}
  q1.q=0.1*3 : q2.q=30000.3+0 : q3.q=1-32767.9999
  q4.q=1.5*3 : q5.q=1/3.0 : q6.q=0.5*0.5
  !CheckEq{Peek.l(&q1),$00004CCB,"q1"}
  !CheckEq{Peek.l(&q2),$75304CCC,"q2"}
  !CheckEq{Peek.l(&q3),$80010007,"q3"}
  !CheckEq{Peek.l(&q4),$00048000,"q4"}
  !CheckEq{Peek.l(&q5),$00005555,"q5"}
  !CheckEq{Peek.l(&q6),$00004000,"q6"}
!EndTestCase

!TestCase{whole}
  l1.l=0.1*30 : l2.l=7.5/2 : l3.l=1.0/3*3 : l4.l=-0.1*30 : l5.l=3-Not 0
  w1.w=1.5*3 : w2.w=0.1*30 : w3.w=100*1000
  !CheckEq{l1,3,"l1"}
  !CheckEq{l2,3,"l2"}
  !CheckEq{l3,0,"l3"}
  !CheckEq{l4,-3,"l4"}
  !CheckEq{l5,4,"l5"}
  !CheckEq{w1,4,"w1"}
  !CheckEq{w2,3,"w2"}
  !CheckEq{w3,-31072,"w3"}
!EndTestCase

!TestCase{comparisons}
  b1.l=0.1*3>0.3 : b2.l=Pi>3.14 : b3.l=1.0/3*3=1
  !CheckEq{b1,0,"b1"}
  !CheckEq{b2,-1,"b2"}
  !CheckEq{b3,0,"b3"}
!EndTestCase
