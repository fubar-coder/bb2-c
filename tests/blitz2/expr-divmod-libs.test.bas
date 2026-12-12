; expr-divmod-libs - / in Quick and Mod in Quick or Float link no library
; routine they do not call (#1349): the typing pass writes these operations
; itself (compilerlib's q48 routines, the inline Quick and Float Mod), so
; ldivlib (quickdiv, $CB00) and modlib (modquick $D403, modfloat $D404)
; are not linked for them; the compiler linked both libraries for every
; such operation and never called them.
; The data sources: base.bas a common part; div.bas, modq.bas, modf.bas
; that part with q/3, q Mod 3, f Mod 2 on variables; NAME-call.bas and
; base-NAME.bas the same with a call of the library routine that is never
; made (SysJsr in a branch not taken), which links the routine's library
; (modlib with the ldivlib and lmullib its Long Mod calls).  Libraries are
; linked whole, so the size the call adds to base.bas holds the whole
; library; it adds the same to NAME.bas only if NAME.bas does not link
; that library already (else only its own instructions).  The case
; compares the two differences of the executables' sizes; they may differ
; by up to 4 bytes, as the code hunk is a number of longwords.
; Not in the original: it calls these routines (domodq, domodf, dodivq),
; so the test runs on the port only (fixed = 1349).
; Correct: the differences agree, and the three operations give their
; values.

; exesize{n$}: the size in bytes of the executable @TESTDIR@/n$, -1 if it
; cannot be opened
Function.l exesize{n$}
  fh.l=Open_("@TESTDIR@/"+n$,1005)
  If fh=0 Then Function Return -1
  s.l=Seek_(fh,0,1)
  s=Seek_(fh,0,-1)
  Close_ fh
  Function Return s
End Function

!TestCase{not_linked}
  b.l=exesize{"base"}
  !Require{b>0,"base"}
  dq.l=exesize{"div-call"}-exesize{"div"}
  dqb.l=exesize{"base-div"}-b
  !Check{dqb>100,"div_call_links_ldivlib"}
  !Check{Abs(dq-dqb)<=4,"div_ldivlib_not_linked"}
  mq.l=exesize{"modq-call"}-exesize{"modq"}
  mqb.l=exesize{"base-modq"}-b
  !Check{mqb>100,"modq_call_links_modlib"}
  !Check{Abs(mq-mqb)<=4,"modq_modlib_not_linked"}
  mf.l=exesize{"modf-call"}-exesize{"modf"}
  mfb.l=exesize{"base-modf"}-b
  !Check{mfb>100,"modf_call_links_modlib"}
  !Check{Abs(mf-mfb)<=4,"modf_modlib_not_linked"}
!EndTestCase

!TestCase{values}
  q.q=7.5 : f.f=7.5
  vd.q=q/3
  !CheckQEq{vd,2.5,"q_div_3"}
  vm.q=q Mod 3
  !CheckQEq{vm,1.5,"q_mod_3"}
  vf.f=f Mod 2
  !CheckFltNear{vf,1.5,0.000001,"f_mod_2"}
!EndTestCase
