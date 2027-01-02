; defer-places-main (OpenSpec change defer-block-heads, #1477) - what
; defer-places checks, for the code of the main program that no Gosub can run:
; in front of its first label, or in a program without a Gosub.  The test
; library calls its cases by Gosub, so each is a child of its own that prints
; its order when the program ends (also procend.bas, a procedure left by End).
; Correct: the lines the children print (a digit or capital for each deferred
; statement, a small letter or H for the rest) and their return code.
DEFTYPE .l
Function.l dm_count{a$,c$}
  n=0
  For k=1 To Len(a$)
    If Mid$(a$,k,1)=c$ Then n+1
  Next
  Function Return n
End Function

!TestCase{ifs}
  *r.TLRun=!RunProgram{"@TESTDIR@/ifs","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"ab3c4d2e5f1g"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{loop}
  *r.TLRun=!RunProgram{"@TESTDIR@/loop","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"1.W2.SW3cI.We"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{handler}
  *r.TLRun=!RunProgram{"@TESTDIR@/handler","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"aH1/bHc43d"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{back}
  *r.TLRun=!RunProgram{"@TESTDIR@/back","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"a12bc34"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{forleft}
  *r.TLRun=!RunProgram{"@TESTDIR@/forleft","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{Left$(a$,1),".","jump"}
  !CheckEq{dm_count{a$,"1"},1,"first"}
  !CheckEq{dm_count{a$,"2"},1,"second"}
  !CheckEq{Len(a$),5,"length"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{outside}
  *r.TLRun=!RunProgram{"@TESTDIR@/outside","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"a2b431"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{front}
  *r.TLRun=!RunProgram{"@TESTDIR@/front","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"aFbIaFsSc1d"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{procend}
  *r.TLRun=!RunProgram{"@TESTDIR@/procend","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"a1"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{only}
  *r.TLRun=!RunProgram{"@TESTDIR@/only","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"1"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{leftend}
  *r.TLRun=!RunProgram{"@TESTDIR@/leftend","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"hO"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{leftdirect}
  *r.TLRun=!RunProgram{"@TESTDIR@/leftdirect","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"hO"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{passon}
  *r.TLRun=!RunProgram{"@TESTDIR@/passon","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"hdO"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{wendout}
  *r.TLRun=!RunProgram{"@TESTDIR@/wendout","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"dO"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase

!TestCase{popproc}
  *r.TLRun=!RunProgram{"@TESTDIR@/popproc","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,".o1b"+Chr$(10),"way"}
  !CheckEq{c,0,"rc"}
!EndTestCase
