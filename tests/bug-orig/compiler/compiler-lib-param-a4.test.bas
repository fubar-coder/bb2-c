; compiler-lib-param-a4 (#1443) - a library command whose register list
; loads a4 (Window with GadgetList# and BitMap#: the BitMap object) leaves
; it there: after the call a4 is no longer the base of the local variables.
; Here: that form in a Statement with a local variable, which is read after
; it, and in the main program; a4 is compared before and after.  In a
; second Statement the arguments come from parameters, local variables and
; a Function: they are read before a4 is loaded.  In the
; Statements a4 is put back before its end (GetReg): with the changed a4 the
; UNLK would take the stack pointer out of the BitMap object.
; Correct: the local keeps its value, a4 is the same before and after.
DEFTYPE .l

Statement openit{}
  Shared before,after,seen
  l=7
  PutReg a4,before
  Window 0,10,20,100,50,$008E,"Statement",1,2,0,0
  PutReg a4,after
  seen=l
  GetReg a4,before
End Statement

Function twice{v}
  r=v*2
  Function Return r
End Function

Statement openlocals{n,x,bm}
  Shared before,after,seen
  y=20:w=100:h=50:f=$008E:gl=0:dp=1:t$="Locals"
  PutReg a4,before
  Window n,x,y,twice{w},h,f,t$,dp,dp+1,gl,bm
  PutReg a4,after
  seen=w
  GetReg a4,before
End Statement

!TestCase{in_procedure}
  before=0:after=0:seen=0
  Screen 0,0,0,320,200,3,0,"lpa",1,2
  BitMap 0,320,200,3
  TextGadget 0,10,10,0,1,"G"
  openit{}
  CloseWindow 0
  CloseScreen 0
  !CheckEq{seen,7,"local"}
  !Check{after=before,"a4_kept"}
!EndTestCase

!TestCase{local_arguments}
  before=0:after=0:seen=0
  Screen 0,0,0,320,200,3,0,"lpa",1,2
  BitMap 0,320,200,3
  BitMap 1,320,200,3
  TextGadget 0,10,10,0,1,"G"
  openlocals{1,10,1}
  w1=Peek.l(Addr Window(1))
  xp=Peek.w(w1+4):yp=Peek.w(w1+6):wp=Peek.w(w1+8):hp=Peek.w(w1+10)
  sb=Peek.l(Peek.l(Peek.l(w1+50))+32)
  CloseWindow 1
  CloseScreen 0
  !CheckEq{xp,10,"x"}
  !CheckEq{yp,20,"y"}
  !CheckEq{wp,200,"width"}
  !CheckEq{hp,50,"height"}
  !Check{sb=Addr BitMap(1),"bitmap"}
  !CheckEq{seen,100,"local"}
  !Check{after=before,"a4_kept"}
!EndTestCase

!TestCase{in_main}
  before=0:after=0
  Screen 0,0,0,320,200,3,0,"lpa",1,2
  BitMap 0,320,200,3
  TextGadget 0,10,10,0,1,"G"
  PutReg a4,before
  Window 0,10,20,100,50,$008E,"Main",1,2,0,0
  PutReg a4,after
  CloseWindow 0
  CloseScreen 0
  !Check{after=before,"a4_kept"}
!EndTestCase
