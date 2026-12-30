; compiler-local-array-leak (#1467) - the memory of an array dimensioned in a
; Statement or Function: a procedure gets a memory list of its own only if
; memlib is marked as used while it is compiled.  Dim marks it only when it
; brings in arrayslib, so in the first procedure with a Dim; the arrays of the
; next ones go into the list of the caller and stay allocated until the
; program ends.
; Correct: after every call as much memory is free as before.
DEFTYPE .l
Statement la_first{n}
  Dim a(5000)
  a(1)=n
End Statement
Statement la_second{n}                ; the same body
  Dim a(5000)
  a(1)=n
End Statement
Function la_func{n}
  Dim a(5000)
  a(1)=n
  Function Return a(1)
End Function
Statement la_string{n}                ; the string gives it a list
  Dim a(5000)
  u$="x"+Str$(n)
  a(1)=n
End Statement

!TestCase{one_call}
  la_first{1}:la_second{1}:x=la_func{1}:la_string{1}
  a=AvailMem_(0)
  la_first{1}
  b=AvailMem_(0)
  la_second{1}
  c=AvailMem_(0)
  x=la_func{7}
  d=AvailMem_(0)
  la_string{1}
  e=AvailMem_(0)
  !CheckEq{a-b,0,"first"}
  !CheckEq{b-c,0,"second"}
  !CheckEq{c-d,0,"function"}
  !CheckEq{d-e,0,"with_string"}
  !CheckEq{x,7,"result"}
!EndTestCase
