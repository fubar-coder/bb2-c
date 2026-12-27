; select-default-last (#1441) - Default is the last part of its Select.  The
; errors are in the data sources: a Case or a second Default behind it.  The
; cases run what stays allowed, a Select inside Default, and the two ways to
; share the body of Default with a Case.
DEFTYPE .l

Statement sd_default{}
  SHARED out$
  out$=out$+"default "
End Statement

!TestCase{inside_default}              ; a Select inside Default has its own parts
  out$=""
  For x=1 To 4
    Select x
      Case 1
        out$=out$+"one "
      Default
        out$=out$+"default "
        Select x
          Case 2
            out$=out$+"two "
          Default
            Select x
              Case 3
                out$=out$+"three "
              Default
                out$=out$+"other "
            End Select
        End Select
    End Select
  Next
  !CheckStrEq{out$,"one default two default three default other ","bodies"}
!EndTestCase

!TestCase{behind_a_select}             ; the Default of an inner Select ends with it
  out$=""
  For x=1 To 3
    Select x
      Case 1
        Select x
          Default
            out$=out$+"inner "
        End Select
      Case 2
        out$=out$+"two "
      Default
        out$=out$+"default "
    End Select
  Next
  !CheckStrEq{out$,"inner two default ","bodies"}
!EndTestCase

!TestCase{shared_body}                 ; the body of Default as a Statement
  out$=""
  For x=1 To 3
    Select x
      Case 1
        out$=out$+"one "
      Case 2
        sd_default{}
        out$=out$+"two "
      Default
        sd_default{}
    End Select
  Next
  !CheckStrEq{out$,"one default two default ","bodies"}
!EndTestCase
