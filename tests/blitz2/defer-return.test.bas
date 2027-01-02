; defer-return (OpenSpec change defer-block-heads, #1477) - a Return at which nothing of its
; subroutine can wait is an RTS, as in a program without a Defer: read at a label
; in front of it.  Each subroutine has a Return with the test for the contrast.
; Correct: the checks.
DEFTYPE .l
Statement dr_run{a$}
  Shared t$
  t$=t$+a$
End Statement

!TestCase{another_has_it}             ; two subroutines, the first has the Defer
  t$=""
  Gosub ra_a
  Gosub ra_b
  !CheckEq{Peek.w(?ra_b1),$4e75,"rts"}
  !Check{Peek.w(?ra_a1)<>$4e75,"test"}
  !CheckStrEq{t$,".1b","order"}
  Goto ra_on
.ra_a
  Defer dr_run{"1"}
  t$=t$+"."
.ra_a1
  Return
.ra_b
  t$=t$+"b"
.ra_b1
  Return
.ra_on
!EndTestCase

!TestCase{in_front}                   ; a Return in front of the only Defer
  t$=""
  For i=1 To 2
    Gosub rb_sub
  Next
  !CheckEq{Peek.w(?rb_1),$4e75,"rts"}
  !Check{Peek.w(?rb_3)<>$4e75,"test"}
  !CheckStrEq{t$,"a.1","order"}
  Goto rb_on
.rb_sub
  If i=2 Then Goto rb_2
  t$=t$+"a"
.rb_1
  Return
.rb_2
  Defer dr_run{"1"}
  t$=t$+"."
.rb_3
  Return
.rb_on
!EndTestCase

!TestCase{behind_a_block}             ; the statement runs at the End If
  t$=""
  Gosub rc_sub
  !CheckEq{Peek.w(?rc_1),$4e75,"rts"}
  !CheckStrEq{t$,".1a","order"}
  Goto rc_on
.rc_sub
  If 1
    Defer dr_run{"1"}
    t$=t$+"."
  EndIf
  t$=t$+"a"
.rc_1
  Return
.rc_on
!EndTestCase

!TestCase{goto_back}                  ; the Return is further up, and the Goto leads to it
  t$="":n=0
  Gosub rd_sub
  !Check{Peek.w(?rd_1)<>$4e75,"test"}
  !CheckStrEq{t$,"a.a1","order"}
  Goto rd_on
.rd_sub
.rd_back
  t$=t$+"a"
  If n
.rd_1
    Return
  EndIf
  n=1
  Defer dr_run{"1"}
  t$=t$+"."
  Goto rd_back
.rd_on
!EndTestCase

!TestCase{only_at_the_start}          ; no Gosub can run the only SetErr: also Pop Gosub stays
  *r.TLRun=!RunProgram{"@TESTDIR@/atstart","child"}
  a$=*r\printed
  c=*r\rc
  !CheckStrEq{a$,"rts"+Chr$(10)+"addq.w #4,a7"+Chr$(10),"code"}
  !CheckEq{c,0,"rc"}
!EndTestCase
