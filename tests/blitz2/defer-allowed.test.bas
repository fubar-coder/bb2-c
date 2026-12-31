; defer-allowed (OpenSpec change scope-cleanup, #1477) - what a Defer holds
; and where it stands: the data sources of defer-allowed.test/ compile
; (calls: each kind of call; places: each block, a procedure, a handler;
; words: names that begin like the word).  The cases run a Defer and check
; the program around it, the stack, the strings and the results; when its
; statement runs is tested elsewhere.
; Correct: the program is not disturbed.
DEFTYPE .l
Statement da_nop{a.l,b$}
  c.l=Len(b$)+a
End Statement
Statement da_empty{}
  Defer da_nop{1,"x"}
End Statement
Function.l da_num{a.l}
  Defer da_nop{a,"num"}
  Function Return a*2
End Function
Function$ da_str{a.l}
  l$="l"+Str$(a)
  Defer da_nop{a,l$}
  Function Return l$+"!"
End Function

!TestCase{jumped_over}
  n=0
  Defer da_nop{n,"main"}
  Repeat
    n+1
    Defer Chr$(65)
    Defer Peek.l(4)
    Defer da_nop{n,"a"+Str$(n)}
    a$="b"+Str$(n)
  Until n=3
  !CheckEq{n,3,"passes"}
  !CheckStrEq{a$,"b3","string"}
!EndTestCase

!TestCase{stack_in_blocks}
  s=0:k=3
  For i=1 To k Step k-2
    Select i
      Defer da_nop{i,"select"}
      Case 1
        Defer da_nop{i,"case"}
        s+1
      Default
        If i=2 Then Defer da_nop{i,"two"}:s+10 Else Defer da_nop{i,"three"}:s+100
    End Select
  Next
  !CheckEq{s,111,"sum"}
!EndTestCase

!TestCase{procedures}
  da_empty{}
  !CheckEq{da_num{21},42,"number"}
  a$="abc"+da_str{7}+"d"
  !CheckStrEq{a$,"abcl7!d","string"}
!EndTestCase

!TestCase{subroutine}
  n=5
  Gosub da_sub
  !CheckEq{n,0,"calls"}
  Goto da_on
.da_sub
  n-1
  Defer da_nop{n,"sub"}
  If n Then Gosub da_sub
  Return
.da_on
!EndTestCase
