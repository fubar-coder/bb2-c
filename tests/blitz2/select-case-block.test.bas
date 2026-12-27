; select-case-block (#1441) - a Case and the Default stand in the block of their
; Select.  The errors are in the data sources: one inside an If, While, Repeat,
; For or SetErr that began behind the Select.  The cases run Selects with
; blocks in their bodies and around them.
DEFTYPE .l

!TestCase{blocks_in_a_body}            ; closed in front of the next Case
  t=0
  For x=1 To 5
    Select x
      If x=3 Then t+1000
      Case 1
        If t=0 Then t+1
      Case 2
        For i=1 To 3
          If i=2 Then t+10
        Next
      Case 3
        n=0
        While n<3
          n+1
        Wend
        t+n*100
      Case 4
        n=0
        Repeat
          n+1
        Until n=2
        If n=2
          t+n*10000
        Else
          t=0
        End If
      Default
        t+100000
    End Select
  Next
  !CheckEq{t,121311,"bodies"}
!EndTestCase

!TestCase{blocks_around}               ; around a Select and between two
  t=0
  For x=1 To 3
    If x<3 Then Select x : Case 1 : t+1 : Default : t+10 : End Select
    Select x
      Case 3
        n=2
        Repeat
          If n>0
            Select n
              Case 1
                t+100
              Case 2
                t+1000
            End Select
          End If
          n-1
        Until n=0
      Default
        t+10000
    End Select
  Next
  !CheckEq{t,21111,"bodies"}
!EndTestCase
