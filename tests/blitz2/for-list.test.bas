; for-list (#1440) - with runtime error checking every open For loop has an
; entry in a list of its invocation, whose head is at -8(a4).  An entry is a
; long holding the previous head; the end value, the step and the counter's
; address that are not part of the instructions lie on top of it.  The head
; is read with MOVE.l -8(a4),d0:PutReg d0,v and a7 through d0 (PutReg a7
; would give a7-60).
DEFTYPE .l

Macro head                             ; the head of the list into `1
  MOVE.l -8(a4),d0:PutReg d0,`1
End Macro
Macro entry                            ; the For line; its bytes above the entry in sd
  sd=-1
  For `1
    MOVE.l a7,d0:PutReg d0,sp1
    !head{h1}
    sd=h1-sp1:pv=Peek.l(h1)
  Next
  !head{h2}
  If pv<>h0 OR h2<>h0 Then bad+1
End Macro

Function.l caller_head{}               ; the head of the calling code's list
  PutReg a4,fr
  Function Return Peek.l(Peek.l(fr)-8)
End Function

Statement in_procedure{n}              ; a list of its own
  Shared ph0,ph1,ph2,pc1
  !head{ph0}
  For i=1 To n
    !head{ph1}
    pc1=caller_head{}
    If i=2 Then Statement Return
  Next
End Statement

!TestCase{nested}
  !head{h0}
  For i=1 To 2
    !head{h1}
    For w.w=1 To 2
      !head{h2}
      n2=Peek.l(h2):n1=Peek.l(h1)
    Next
    !head{h3}
  Next
  !head{h4}
  !CheckEq{h0,0,"empty_before"}
  !Check{h1<>0 AND h2<>h1,"entries"}
  !CheckEq{n2,h1,"inner_first"}
  !CheckEq{n1,0,"outer_last"}
  !CheckEq{h3,h1,"inner_removed"}
  !CheckEq{h4,0,"empty_behind"}
!EndTestCase

!TestCase{values_on_top}               ; what lies on the entry
  Dim al(3),aw.w(3)
  n=2:s=1:k=1:bad=0
  !head{h0}
  !entry{i=1 To 2}:!CheckEq{sd,0,"constant"}
  !entry{i=2 To 1 Step -1}:!CheckEq{sd,0,"down"}
  !entry{b.b=1 To 2}:!CheckEq{sd,0,"byte"}
  !entry{f.f=1 To 2}:!CheckEq{sd,0,"float"}
  !entry{i=1 To n}:!CheckEq{sd,4,"end"}
  !entry{w.w=1 To n}:!CheckEq{sd,2,"word_end"}
  !entry{i=1 To n Step s}:!CheckEq{sd,8,"both"}
  !entry{w.w=1 To n Step s}:!CheckEq{sd,4,"word_both"}
  !entry{f.f=1 To n Step s}:!CheckEq{sd,8,"float_both"}
  !entry{al(k)=1 To 2}:!CheckEq{sd,4,"address"}
  !entry{al(k)=1 To n Step s}:!CheckEq{sd,12,"all"}
  !entry{aw(k)=1 To n Step s}:!CheckEq{sd,8,"word_all"}
  !CheckEq{bad,0,"lists"}
!EndTestCase

!TestCase{while_for_runs}              ; the values are computed: not yet open
  !head{h0}
  For o=1 To 1
    !head{h1}
    For i=caller_head{} To i Step 1+caller_head{}*0
      hs=i
    Next
    For i=1 To caller_head{}
      he=he+1
      Pop For
      Goto wf_two
    Next
.wf_two
    he=1
    For i=h1 To caller_head{}
      he=2
    Next
  Next
  !CheckEq{hs,h1,"start"}
  !CheckEq{he,2,"end"}
!EndTestCase

!TestCase{procedures}
  !head{h0}
  For m=1 To 3
    !head{h1}
    in_procedure{5}
    !head{h2}
  Next
  !head{h3}
  !CheckEq{ph0,0,"empty_at_start"}
  !Check{ph1<>0 AND ph1<>h1,"entry"}
  !CheckEq{pc1,ph1,"caller"}
  !CheckEq{h2,h1,"unchanged"}
  !CheckEq{h3,h0,"empty_behind"}
!EndTestCase

!TestCase{pop_for}
  n=9
  !head{h0}
  For w.w=1 To 3
    !head{h1}
    For i=1 To n
      If w=1 Then Pop For:Goto pf_one
      Pop For:Pop For
      Goto pf_out
    Next
.pf_one
    !head{h2}
  Next
.pf_out
  !head{h3}
  !CheckEq{h2,h1,"one"}
  !CheckEq{h3,h0,"two"}
!EndTestCase

!TestCase{unchecked_section}           ; the list is kept in every section
  n=3:t=0
  !head{h0}
  For i=1 To n
    RunErrsOff
    !head{h1}
    For w.w=1 To 3
      !head{h2}
      RunErrsOn
      t+1
      For q.q=1 To n
        RunErrsOff
        If q=2 Then Pop For:Goto rf_pop
      Next
.rf_pop
      !head{h3}
      RunErrsOn
    Next
    RunErrsOff
    !head{h4}
  Next
  RunErrsOn
  !head{h5}
  !CheckEq{t,9,"passes"}
  !Check{h2<>h1,"unchecked_entry"}
  !CheckEq{h3,h2,"unchecked_pop"}
  !CheckEq{h4,h1,"checked_next"}
  !CheckEq{h5,h0,"unchecked_next"}
!EndTestCase

!TestCase{seterr_in_loop}              ; the handler gets the list of its SetErr
  n=5:t=0
  !head{h0}
  For i=1 To n
    !head{h1}
    If i=2
      SetErr
        !head{h2}
        For k=1 To 3:t+1:Next
        ClrErr
        Goto si_next
      End SetErr
      For w.w=1 To 3
        For j=1 To n
          MOVE.l #0,d0:TRAP #0
        Next
      Next
    EndIf
.si_next
    t+10
  Next
  !head{h3}
  !CheckEq{h2,h1,"handler"}
  !CheckEq{t,53,"passes"}
  !CheckEq{h3,h0,"empty_behind"}
!EndTestCase

!TestCase{interrupt}                   ; the routine's own list
  ic=0:ibad=0:c=0:ih0=-1:ih1=0
  SetInt 5
    !head{ih}
    If ih<>0 Then ibad+1
    For ii.w=1 To 3
      For ij=5 To 1 Step -2
        ic+1
      Next
    Next
    !head{ih}
    If ih<>0 Then ibad+1
  End SetInt
  !head{h0}
  For i=1 To 5
    !head{h1}
    For jw.w=3 To 1 Step -1
      VWait
      c+1
    Next
    !head{h2}
    If h2<>h1 Then ibad+100
  Next
  ClrInt 5
  !head{h3}
  !Check{ic>8,"interrupts"}
  !CheckEq{ibad,0,"lists"}
  !CheckEq{c,15,"passes"}
  !CheckEq{h3,h0,"empty_behind"}
!EndTestCase
