; expr-string-for - a string as the variable of a For: its start value is
; assigned by the same code as any assignment, also one string read without
; a call or two of them joined (change string-direct-paths), and For then
; refuses the variable.
; Correct: each data source ends with "Bad Type for For...Next" (literal.bas
; a literal, local.bas a variable to a local one, joined.bas two strings);
; the case compiles and runs a For behind such assignments.
!TestCase{plain}
  a$="x" : b$=a$+"y" : n=0
  For i=1 To 3
    b$=a$ : n+1
  Next
  !CheckStrEq{b$,"x","string"}
  !CheckEq{n,3,"passes"}
!EndTestCase
