; compiler-resident-const-redefine (#1361) - a constant of a resident that
; the source redefines (#rk=5 where the resident has #rk=1) was overwritten
; in the resident in memory, and freelabels keeps the residents' nodes
; between the passes: Create Executable (two passes, "Make Smallest Code")
; compiled its second pass, the one that writes the executable, with the
; value the first pass ended with. A use before the redefinition got the
; new value, a self-reference (#rw=#rw+1) counted twice, and a CNIF block
; before it was compiled only in the first pass. COMPILE/RUN (one pass)
; got the values at the line.
; Correct: the value at the line in both passes, so Create Executable and
; COMPILE/RUN build the same program; the redefinition holds from its line
; on, as for a constant of the source. The resident (#rk=1, #rw=320,
; #rs=1, #rc=1) is compiler-resident-const-redefine.res.src.
DEFTYPE .l

!TestCase{values}
  z1 = #rk
  z5 = #rw
  #rw = #rw+1
  z4 = #rw
  #rk = 5
  z3 = #rk
  !CheckEq{z1,1,"before"}
  !CheckEq{z5,320,"rw_before"}
  !CheckEq{z4,321,"rw_after"}
  !CheckEq{z3,5,"after"}
  !CheckEq{#rs,1,"untouched"}
!EndTestCase

!TestCase{cnifblock}
  z1 = 0
  CNIF #rc=1
  z1 = z1+1 : z1 = z1+1 : z1 = z1+1 : z1 = z1+1
  z1 = z1+1 : z1 = z1+1 : z1 = z1+1 : z1 = z1+1
  CEND
  z2 = 7
  #rc = 2
  !CheckEq{z1,8,"block"}
  !CheckEq{z2,7,"flow"}
  !CheckEq{#rc,2,"after"}
!EndTestCase
