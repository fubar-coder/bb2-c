; select-leave (#1441) - the code between a Select and its first Case, and
; the ways out of a Select: Pop Select with Goto and with Return, and the
; stack and the memory after many of them.  A case measures a7 before and
; behind the act (through d0: PutReg a7 would give a7-60) and puts it back,
; so a wrong one does not disturb the next check.
DEFTYPE .l

!TestCase{code_before}                 ; it runs whatever matches
  t=0
  For x=1 To 3
    y=x
    Select y
      y=2:t+100
      t+1000
      Case 1:t+1
      Case 2:t+20
    End Select
  Next
  !CheckEq{t,3321,"number"}
  x$="one":t=0
  Select x$
    x$="two"
    Case "two":t=2
    Case "one":t=1
  End Select
  !CheckEq{t,1,"string"}
  q.q=1.5:n=2:t=0
  Select q*n
    q=2:n=4
    Case q*n:t=2
    Case 3:t=1
  End Select
  !CheckEq{t,1,"wide"}
  y=1:t=0
  Select y
    y=2
    Default:t=y
  End Select
  !CheckEq{t,2,"default"}
  Select y
    y=3
  End Select
  !CheckEq{y,3,"end_select"}
!EndTestCase

!TestCase{types_before}                ; code before the first Case, every type
  bad=0
  Macro before1
    r=0:v=`1
    Select `2
      v=9:u=v*one
      Case v:r=1
      Case `1:r=2
    End Select
    If r<>2:bad+`3:EndIf
  End Macro
  one=1:vb.b=5:vw.w=5:vl=5:vq.q=5:vf.f=5
  !before1{5,vb,1}
  !before1{5,vw,2}
  !before1{5,vl,4}
  !before1{5,vq,8}
  !before1{5,vf,16}
  !before1{5,vq*one,32}
  !CheckEq{bad,0,"values"}
!EndTestCase

!TestCase{gosub_recursion}             ; the same Select entered again there
  half.q=0.5
  Goto gr_go
.gr_number
  Select n
    If n>1
      n-1
      Gosub gr_number
      n+1
    EndIf
    Case 1:o$=o$+"a"
    Case 2:o$=o$+"b"
    Case 3:o$=o$+"c"
    Default:o$=o$+"x"
  End Select
  Return
.gr_wide
  Select half*n
    If n>1
      n-1
      Gosub gr_wide
      n+1
    EndIf
    Case half*n+1:o$=o$+"x"
    Case 0.5:o$=o$+"d"
    Case 1:o$=o$+"e"
    Case 1.5:o$=o$+"f"
  End Select
  Return
.gr_string
  Select Str$(n)
    If n>1
      n-1
      Gosub gr_string
      n+1
    EndIf
    Case Str$(1):o$=o$+"g"
    Case Str$(2):o$=o$+"h"
    Case Str$(3):o$=o$+"i"
    Default:o$=o$+"x"
  End Select
  Return
.gr_go
  MOVE.l a7,d0:PutReg d0,sp0
  o$="":n=3
  Gosub gr_number
  a$=o$:o$="":n=3
  Gosub gr_wide
  b$=o$:o$="":n=3
  Gosub gr_string
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckStrEq{a$,"abc","number"}
  !CheckStrEq{b$,"def","wide"}
  !CheckStrEq{o$,"ghi","string"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_before}                  ; Pop Select : Goto out of that code
  bad=0:one=1:out=1:v=0
  vb.b=5:vw.w=5:vl=5:vq.q=5:vf.f=5:vs$="five"
  Macro popped                         ; value, label, bit
    MOVE.l a7,d0:PutReg d0,sp0
    Select `1
      If out=1
        Pop Select
        Goto `2
      EndIf
      Case 9:v+1
      Default:v+1
    End Select
.`2
    MOVE.l a7,d0:PutReg d0,sp1
    GetReg d0,sp0:MOVE.l d0,a7
    If sp1<>sp0:bad+`3:EndIf
  End Macro
  !popped{vb,pb_1,1}
  !popped{vw,pb_2,2}
  !popped{vl,pb_3,4}
  !popped{vq,pb_4,8}
  !popped{vf,pb_5,16}
  !popped{vq*one,pb_6,32}
  !CheckEq{bad,0,"stack"}
  !CheckEq{v,0,"bodies"}
  MOVE.l a7,d0:PutReg d0,sp0
  Select vs$
    If out=1 Then Pop Select:Goto pb_7
    Case "five":v+1
  End Select
.pb_7
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{sp1-sp0,0,"string_stack"}
  !CheckEq{v,0,"string_body"}
!EndTestCase

!TestCase{pop_in_body}                 ; Pop Select in a body, every type
  bad=0:one=1:v=0
  vb.b=5:vw.w=5:vl=5:vq.q=5:vf.f=5
  Macro leftbody                       ; value, label, bit
    MOVE.l a7,d0:PutReg d0,sp0
    Select `1
      Case one:v+100
      Case 5
        Pop Select
        Goto `2
      Default:v+100
    End Select
    v+100
.`2
    MOVE.l a7,d0:PutReg d0,sp1
    GetReg d0,sp0:MOVE.l d0,a7
    v+1
    If sp1<>sp0:bad+`3:EndIf
  End Macro
  !leftbody{vb,pi_1,1}
  !leftbody{vw,pi_2,2}
  !leftbody{vl,pi_3,4}
  !leftbody{vq,pi_4,8}
  !leftbody{vf,pi_5,16}
  !leftbody{vq*one,pi_6,32}
  !CheckEq{bad,0,"stack"}
  !CheckEq{v,6,"bodies"}
  MOVE.l a7,d0:PutReg d0,sp0
  Select vb                            ; three open, the inner two left; both a
    Case 5                             ; Long: Pop Select counts the innermost
      Select vl                        ; Select each time
        Case 5
          Select vq
            Case 5:Pop Select:Pop Select:Goto pi_7
          End Select
      End Select
      v=0
.pi_7
      v+10
  End Select
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{v,16,"nested"}
  !CheckEq{sp1-sp0,0,"nested_stack"}
!EndTestCase

!TestCase{pop_return}                  ; Return out of a body, from Default too
  Goto pr_go
.pr_sub
  Select n
    Case one:r=1:Pop Select:Return
    Case 2
      r=2
      Select n*10
        Case 20
          Pop Select:Pop Select
          Return
      End Select
    Default
      r=3
      Pop Select
      Return
  End Select
  r=9
  Return
.pr_go
  one=1:t=0
  MOVE.l a7,d0:PutReg d0,sp0
  For n=1 To 3
    Gosub pr_sub
    t=t*10+r
  Next
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{t,123,"bodies"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{string_loops}                ; a leak of 1000 strings is over 16000 bytes
  a$="a string of some length":n=0
  Select a$:Case "x":n=1:End Select    ; what the first one allocates stays
  MOVE.l a7,d0:PutReg d0,sp0
  m0=AvailMem_(0)
  For i=1 To 1000
    Select a$
      Case "x":n+1
      Case a$+"x":n+1
    End Select
  Next
  m1=AvailMem_(0)
  MOVE.l a7,d0:PutReg d0,sp1
  For i=1 To 1000
    Select a$
      Case "x":n+1
      Case a$:Pop Select:Goto sl_out
    End Select
    n+1
.sl_out
  Next
  m2=AvailMem_(0)
  MOVE.l a7,d0:PutReg d0,sp2
  For i=1 To 1000
    Select a$
      Case "x":n+1
      Case a$
      Default:n+1
    End Select
  Next
  m3=AvailMem_(0)
  MOVE.l a7,d0:PutReg d0,sp3
  For i=1 To 1000
    Select a$
      If i>0 Then Pop Select:Goto sl_before
      Default:n+1
    End Select
.sl_before
  Next
  m4=AvailMem_(0)
  MOVE.l a7,d0:PutReg d0,sp4
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,0,"bodies"}
  !CheckEq{sp1-sp0,0,"no_match_stack"}
  !CheckEq{sp2-sp1,0,"left_stack"}
  !CheckEq{sp3-sp2,0,"match_stack"}
  !CheckEq{sp4-sp3,0,"before_stack"}
  !Check{m0-m1<4000,"no_match_memory"}
  !Check{m1-m2<4000,"left_memory"}
  !Check{m2-m3<4000,"match_memory"}
  !Check{m3-m4<4000,"before_memory"}
!EndTestCase

!TestCase{seterr_before}               ; an error in a Case and before it
  h=0:o$=""
  Goto sb_go
.sb_out
  ClrErr
  !CheckEq{h,2,"handler"}
  !CheckStrEq{o$,"ab","selects"}
  Goto sb_end
.sb_go
  MOVE.l a7,d0:PutReg d0,sp0
  SetErr
    h+1
    GetReg d0,sp0:MOVE.l d0,a7
    If h=1 Then Goto sb_again
    Goto sb_out
  End SetErr
  Select 5
    o$=o$+"a"
    MOVE.l #0,d0:TRAP #0
    Case 5:o$=o$+"x"
  End Select
.sb_again
  Select Str$(5)
    Case "x":o$=o$+"x"
    Case Str$(5)
      o$=o$+"b"
      MOVE.l #0,d0:TRAP #0
      o$=o$+"x"
  End Select
.sb_end
!EndTestCase
