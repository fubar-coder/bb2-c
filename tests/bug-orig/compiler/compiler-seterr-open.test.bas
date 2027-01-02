; compiler-seterr-open (#1479) - errchx (blitz2.s 1.95 :2719), the check for
; open blocks at the end of the source and at a Statement or Function, does
; not look for an open SetErr.  Without End SetErr the compile gives no
; message, and the jump at the SetErr keeps an address that was never filled
; in; a procedure can be defined in a SetErr, which every other block refuses.
; blitz2 1.95 and 2.10 compile the data sources of compiler-seterr-open.test/.
; Correct: noend.bas ends the compile at the line of its SetErr, statement.bas
; and function.bas at the line of the procedure.  A SetInt in a SetErr
; (setint.bas) compiles.  The case runs a SetErr with its End SetErr.
DEFTYPE .l

!TestCase{closed}
  n=0
  SetErr
    n=n+10:Goto cl_on
  End SetErr
  n+1
cl_on:
  ClrErr
  !CheckEq{n,1,"goes_on"}
!EndTestCase
