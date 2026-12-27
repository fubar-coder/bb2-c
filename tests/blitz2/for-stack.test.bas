; for-stack (#1440) - what an open For loop has on the stack in a program
; compiled without runtime error checking: the end value and the step that
; are not constant, and the address of a counter that is no simple variable.
; Every case reads a7 before the loop, in its body and behind it (through d0:
; PutReg a7 would give a7-60).
DEFTYPE .l

Macro stackloop                        ; the For line; sd the bytes, sr those left behind
  MOVE.l a7,d0:PutReg d0,sp0
  For `1
    MOVE.l a7,d0:PutReg d0,sp1
  Next
  MOVE.l a7,d0:PutReg d0,sp2
  sd=sp0-sp1:sr=sr OR (sp2-sp0)
End Macro

Statement stack_locals{e,s.w}
  Shared sp0,sp1,sp2,sd,sr
  !stackloop{i=1 To 2}:!CheckEq{sd,0,"local_constant"}
  !stackloop{i=1 To e}:!CheckEq{sd,4,"local_end"}
  !stackloop{w.w=1 To e Step s}:!CheckEq{sd,4,"local_both"}
End Statement

!TestCase{constant}
  sr=0
  !stackloop{i=1 To 10}:!CheckEq{sd,0,"long"}
  !stackloop{i=10 To 1 Step -1}:!CheckEq{sd,0,"down"}
  !stackloop{b.b=1 To 5 Step 2}:!CheckEq{sd,0,"byte"}
  !stackloop{w.w=1000 To 3000 Step 500}:!CheckEq{sd,0,"word"}
  !stackloop{q.q=0 To 1 Step 0.25}:!CheckEq{sd,0,"quick"}
  !stackloop{f.f=0 To 1 Step 0.25}:!CheckEq{sd,0,"float"}
  !stackloop{i=1 To 2*5 Step 4-2}:!CheckEq{sd,0,"expression"}
  !stackloop{w=-3 To 65535}:!CheckEq{sd,0,"wrapped"}
  !CheckEq{sr,0,"behind"}
!EndTestCase

!TestCase{variable_end}
  sr=0:n=2
  !stackloop{i=1 To n}:!CheckEq{sd,4,"long"}
  !stackloop{w.w=1 To n}:!CheckEq{sd,2,"word"}
  !stackloop{b.b=1 To n}:!CheckEq{sd,2,"byte"}
  !stackloop{q.q=1 To n Step 0.5}:!CheckEq{sd,4,"quick"}
  !stackloop{f.f=1 To n}:!CheckEq{sd,4,"float"}
  !CheckEq{sr,0,"behind"}
!EndTestCase

!TestCase{variable_step}
  sr=0:n=2:s=1
  !stackloop{i=1 To 2 Step s}:!CheckEq{sd,4,"long"}
  !stackloop{i=1 To n Step s}:!CheckEq{sd,8,"long_both"}
  !stackloop{w.w=1 To n Step s}:!CheckEq{sd,4,"word_both"}
  !stackloop{f.f=1 To n Step s}:!CheckEq{sd,8,"float_both"}
  !CheckEq{sr,0,"behind"}
!EndTestCase

!TestCase{computed_counter}
  Dim al(3),aw.w(3)
  sr=0:n=2:s=1:k=1
  !stackloop{al(k)=1 To 2}:!CheckEq{sd,4,"constant"}
  !stackloop{al(k)=1 To n}:!CheckEq{sd,8,"end"}
  !stackloop{al(k)=1 To n Step s}:!CheckEq{sd,12,"both"}
  !stackloop{aw(k)=1 To n Step s}:!CheckEq{sd,8,"word_both"}
  !CheckEq{sr,0,"behind"}
!EndTestCase

!TestCase{locals}
  sr=0
  stack_locals{2,1}
  !CheckEq{sr,0,"behind"}
!EndTestCase
