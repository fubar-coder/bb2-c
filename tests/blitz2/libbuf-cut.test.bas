; libbuf-cut - a libs buffer of 2048 bytes (jobline libbuf=), which the
; first pass of CREATE EXECUTABLE ("make smallest code") overflows: the
; copy of almost every library is cut, and the words the compiler reads
; at the start of a library routine (an inline code prefix $A000 with its
; code, a Blitz mode variant $A001, a plain routine) come from the entry
; table of the library (change acidlibs-on-demand, design D14) instead of
; the library file.  The second pass has a buffer of the size the first
; one needed.  The executable is compared with the previous build's (the
; prev comparison of the test model); the checks are the values.
; Correct: the values below.
DEFTYPE .l

!TestCase{strings}
  a$="Blitz"
  b$=UCase$(a$)+LCase$(a$)+Chr$(66)+Str$(42)
  !CheckStrEq{b$,"BLITZblitzB42","concat"}
  !CheckEq{Instr(b$,"blitz"),6,"instr"}
  !CheckStrEq{Mid$(b$,3,4),"ITZb","mid"}
  !CheckStrEq{Right$(b$,3),"B42","right"}
  !CheckEq{Len(String$("ab",3)),6,"string"}
  !CheckEq{Asc("A"),65,"asc"}
  !CheckEq{Val("123"),123,"val"}
!EndTestCase
!TestCase{maths}
  x.q=2.5
  !CheckEq{Int(x*4),10,"int"}
  !CheckEq{Abs(-7),7,"abs"}
  !CheckEq{Sgn(-3),-1,"sgn"}
  !CheckEq{17 MOD 5,2,"mod"}
  f.f=Sqr(16)
  !CheckEq{Int(f),4,"sqr"}
  !CheckEq{Int(Sin(0)*100),0,"sin"}
!EndTestCase
!TestCase{memory}
  m=AllocMem_(16,1)
  Poke.l m,$12345678
  !CheckEq{Peek.w(m+2),$5678,"peek"}
  FreeMem_ m,16
!EndTestCase
!TestCase{blitzmode}
  VWait
  v=5
  !CheckEq{v,5,"vwait"}
!EndTestCase
