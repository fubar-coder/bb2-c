; select-order (#1441) - what a Select does, in which order: its value is
; computed once, the Cases from the first one to the match and none behind
; it, one body runs; nested Selects and Selects in procedures, subroutines
; and an interrupt routine.
DEFTYPE .l

Function.l note{v}                     ; writes down the order of the calls
  Shared order
  order=order*10+v
  Function Return v
End Function

Function.l set_x{v}
  Shared x
  x=5
  Function Return v
End Function

Function$ set_x_text{}
  Shared x$
  x$="five"
  Function Return "one"
End Function

Function.l level{n}                    ; a Select open in every invocation
  Select n
    Case 0:r=1
    Case level{n-1}-100:r=-1           ; never equal, but calls itself
    Case n:r=n*10
  End Select
  Function Return r
End Function

Function$ level_text{n}
  a$=Str$(n)
  If n=0 Then Function Return "end"
  Select a$
    Case level_text{n-1}:r$="?"
    Case Str$(n):r$=a$+level_text{n-1}
  End Select
  Function Return r$
End Function

Statement in_statement{v.w,q.q}        ; parameters, locals and globals
  Shared res
  lo=v+1
  Select v
    Case lo:res=1
    Case lo-1
      Select q*2
        Case q:res=2
        Case lo:res=3
        Default:res=4
      End Select
      res+10
    Default:res=5
  End Select
End Statement

Function.l leave_function{v}           ; Function Return out of a body
  Select v
    Case 1:Function Return 10
    Case v
      Select Str$(v)
        Case "2":Function Return 20
      End Select
    Default:Function Return 40
  End Select
  Function Return 30
End Function

!TestCase{value_once}
  order=0:r=0
  Select note{4}
    Case 1:r=1
    Case 2:r=2
    Case 3:r=3
  End Select
  !CheckEq{order,4,"no_match"}
  !CheckEq{r,0,"no_body"}
  order=0
  Select note{4}
    Case note{1}:r=1
    Case note{4}:r=2
    Case note{3}:r=3
    Default:r=note{9}
  End Select
  !CheckEq{order,414,"order"}
  !CheckEq{r,2,"body"}
  order=0
  Select note{4}
    Case note{1}:r=1
    Case note{2}:r=2
    Default:r=note{9}
  End Select
  !CheckEq{order,4129,"default_order"}
  !CheckEq{r,9,"default_body"}
!EndTestCase

!TestCase{value_changed}               ; a Case and a body change the variable
  x=2:r=0
  Select x
    Case set_x{1}:r=1
    Case 5:r=5
    Case 2:r=2
  End Select
  !CheckEq{r,2,"by_case"}
  !CheckEq{x,5,"variable"}
  x$="two"
  Select x$
    Case set_x_text{}:r=1
    Case "five":r=5
    Case "two":r=3
  End Select
  !CheckEq{r,3,"string_by_case"}
  !CheckStrEq{x$,"five","string_variable"}
  x=1:r=0
  Select x
    Case 1:x=2:r+1
    Case 2:x=3:r+10
    Default:r+100
  End Select
  !CheckEq{r,1,"by_body"}
!EndTestCase

!TestCase{one_body}
  o$="":x=2
  Select x
    Case 2:o$=o$+"a"
    Case 2:o$=o$+"b"
    Default:o$=o$+"c"
  End Select
  !CheckStrEq{o$,"a","repeated"}
  o$=""
  Select x
    Case 2
    Case 3:o$=o$+"b"
    Default:o$=o$+"c"
  End Select
  !CheckStrEq{o$,"","empty"}
  o$=""
  Select x
    Case 1:o$=o$+"a"
    Case 3:o$=o$+"b"
    Default:o$=o$+"c"
  End Select
  !CheckStrEq{o$,"c","default"}
  o$=""
  Select x
    Default:o$=o$+"d"
  End Select
  Select x
  End Select
  !CheckStrEq{o$,"d","default_only"}
!EndTestCase

!TestCase{nested}                      ; in bodies, of other types, in Default
  o$=""
  For i=1 To 4
    Select i
      Case 1
        Select i*0.5
          Case 0:o$=o$+"x"
          Case 0.5:o$=o$+"a"
        End Select
        o$=o$+"b"
      Case 2
        Select Str$(i)
          Case "1":o$=o$+"x"
          Case "2"
            f.f=i
            Select f
              Case i+0.5:o$=o$+"x"
              Case i:o$=o$+"c"
            End Select
            o$=o$+"d"
          Default:o$=o$+"x"
        End Select
        o$=o$+"e"
      Default
        Select i
          Case 3:o$=o$+"f"
          Default:o$=o$+"g"
        End Select
        o$=o$+"h"
    End Select
  Next
  !CheckStrEq{o$,"abcdefhgh","bodies"}
!EndTestCase

!TestCase{blocks_in_bodies}            ; loops and Ifs with Selects inside
  t=0
  Select 3
    Case 3
      For i=1 To 3
        If i<>2
          Select i
            Case 1:t+1
            Case 3:t+30
          End Select
        Else
          While t<100
            Select t
              Case 1:t=50
              Default:t=200
            End Select
          Wend
        EndIf
      Next
    Case 4:t=0
  End Select
  !CheckEq{t,230,"value"}
!EndTestCase

!TestCase{procedures}
  in_statement{7,4}
  !CheckEq{res,13,"locals"}
  in_statement{7,5}
  !CheckEq{res,14,"default"}
  MOVE.l a7,d0:PutReg d0,sp0
  a=leave_function{1}
  b=leave_function{2}
  c=leave_function{3}
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{a,10,"return_case"}
  !CheckEq{b,20,"return_nested"}
  !CheckEq{c,30,"return_behind"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{recursion}                   ; from a Case and from a body
  !CheckEq{level{4},40,"number"}
  !CheckStrEq{level_text{3},Str$(3)+Str$(2)+Str$(1)+"end","string"}
!EndTestCase

!TestCase{setint_select}               ; in the routine and the main program
  ic=0:ibad=0:c=0:wf=2
  iw.w=3:iq.q=1.5:il=2
  SetInt 5
    ir=0
    Select iw
      Case il:ir=1
      Case il+1
        Select iq*il
          Case il:ir=2
          Case iw:ir=3
        End Select
    End Select
    If ir<>3 Then ibad+1
    ic+1
  End SetInt
  For i=1 To 4000
    mw.w=i AND 3
    Select mw
      Case wf-1:c+1
      Case wf:c+2
      Case wf+1:c+3
    End Select
  Next
  VWait 5
  ClrInt 5
  !Check{ic>3,"interrupts"}
  !CheckEq{ibad,0,"routine"}
  !CheckEq{c,6000,"main"}
!EndTestCase
