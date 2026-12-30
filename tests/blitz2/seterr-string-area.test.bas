; seterr-string-area (OpenSpec change seterr-scope, #1466) - at the first
; statement of a handler A3 holds the start of the string work area, for
; inline assembler, also when a library routine raised the error in the
; middle of a string; a program without strings has no area
; (nostring.bas, which prints a number only).
; Correct: the checks, and the child prints 5.
DEFTYPE .l
.sa_boom
  Dc.b "Boom",0
  Even
Function$ sa_text{}
  MOVE.l #sa_boom,d0:TRAP #0
  Function Return "ok"
End Function

!TestCase{start_of_the_area}
  w=0:a$=""
  k=Len("x"+Str$(41)):PutReg a3,p     ; Len takes its string off the area
  SetErr
    PutReg a3,h
    Goto st_on
  End SetErr
  a$="abc"+sa_text{}
  w=1
.st_on
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{h-p,0,"a3"}
!EndTestCase

!TestCase{no_strings}
  *r.TLRun=!RunProgram{"@TESTDIR@/nostring","child"}
  !CheckStrEq{*r\printed,"5"+Chr$(10),"printed"}
!EndTestCase
