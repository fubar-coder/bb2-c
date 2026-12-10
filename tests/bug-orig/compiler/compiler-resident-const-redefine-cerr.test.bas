; compiler-resident-const-redefine-cerr (#1361) - a constant of a resident
; that the source redefines kept the new value in the resident in memory:
; the second pass of Create Executable started with it, so a CNIF ... CERR
; that guards the resident's value before the redefinition stopped the
; compile, and so did every later compile until the residents were loaded
; again (TED compiling the source again, another source).
; Correct: the resident's value at the start of every pass and compile;
; the driver compiles, and so do the jobs "again" (the driver) and "other"
; (compiler-resident-const-redefine-other.src), compiled after it without
; loading the options and residents again (tedstub's job=...|keep).
DEFTYPE .l
CNIF #rk<>1
CERR "rk is not 1 at its first use"
CEND
CNIF #rw<>320
CERR "rw is not 320 at its first use"
CEND

!TestCase{t}
  z1 = #rk
  #rk = 5
  #rw = #rw+1
  !CheckEq{z1,1,"before"}
  !CheckEq{#rk,5,"rk_after"}
  !CheckEq{#rw,321,"rw_after"}
!EndTestCase
