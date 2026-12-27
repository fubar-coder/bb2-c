; for-values (#1440) - what a For loop computes: the values of the counter,
; the number of passes and the counter behind the loop, for every type of
; counter and with the end value and the step as constants and as
; variables, with runtime error checking and without it.
; The macro forforms runs the forms of For with one counter; every form that
; goes wrong adds its bit to bad (blocks If ... EndIf: an If ... Then in a
; macro reaches to the end of the macro).  Loops that never end by themselves are
; left with Pop For after some passes.
DEFTYPE .l

Macro forforms                         ; the counter
  bad=0
  e=3:s=1
  t=0:For `1=1 To 3:t=t*10+`1:Next
  If t<>123 OR `1<>4:bad+1:EndIf
  t=0:For `1=1 To e:t=t*10+`1:Next
  If t<>123 OR `1<>4:bad+2:EndIf
  t=0:For `1=1 To 3 Step s:t=t*10+`1:Next
  If t<>123 OR `1<>4:bad+4:EndIf
  t=0:For `1=1 To e Step s:t=t*10+`1:Next
  If t<>123 OR `1<>4:bad+8:EndIf
  e=1:s=-2
  t=0:For `1=5 To 1 Step -2:t=t*10+`1:Next
  If t<>531 OR `1<>-1:bad+16:EndIf
  t=0:For `1=5 To e Step -2:t=t*10+`1:Next
  If t<>531 OR `1<>-1:bad+32:EndIf
  t=0:For `1=5 To 1 Step s:t=t*10+`1:Next
  If t<>531 OR `1<>-1:bad+64:EndIf
  t=0:For `1=5 To e Step s:t=t*10+`1:Next
  If t<>531 OR `1<>-1:bad+128:EndIf
  t=0:For `1=5 To 1:t+1:Next            ; no pass
  If t<>0 OR `1<>5:bad+256:EndIf
  t=0:For `1=5 To e:t+1:Next
  If t<>0 OR `1<>5:bad+512:EndIf
  e=5
  t=0:For `1=1 To 5 Step -2:t+1:Next
  If t<>0 OR `1<>1:bad+1024:EndIf
  t=0:For `1=1 To e Step s:t+1:Next
  If t<>0 OR `1<>1:bad+2048:EndIf
  t=0:For `1=5 To e Step s:t+1:Next     ; start = end
  If t<>1 OR `1<>3:bad+4096:EndIf
  t=0:For `1=-2 To 1 Step 3:t=t*10+`1:Next
  If t<>-19 OR `1<>4:bad+8192:EndIf
End Macro

Statement local_forms{}                ; the counters in the frame
  Shared rb,rw,rl,rq,rf
  !forforms{lb.b}
  rb=bad
  !forforms{lw.w}
  rw=bad
  !forforms{ll.l}
  rl=bad
  !forforms{lq.q}
  rq=bad
  !forforms{lf.f}
  rf=bad
End Statement

Function.l note{v}                     ; writes down the order of the calls
  Shared order
  order=order*10+v
  Function Return v
End Function

NEWTYPE .forrec
  a.w
  x.l
  y.b
  z.q
End NEWTYPE

!TestCase{forms_global}
  !forforms{gb.b}
  !CheckEq{bad,0,"byte"}
  !forforms{gw.w}
  !CheckEq{bad,0,"word"}
  !forforms{gl.l}
  !CheckEq{bad,0,"long"}
  !forforms{gq.q}
  !CheckEq{bad,0,"quick"}
  !forforms{gf.f}
  !CheckEq{bad,0,"float"}
!EndTestCase

!TestCase{forms_local}
  local_forms{}
  !CheckEq{rb,0,"byte"}
  !CheckEq{rw,0,"word"}
  !CheckEq{rl,0,"long"}
  !CheckEq{rq,0,"quick"}
  !CheckEq{rf,0,"float"}
!EndTestCase

!TestCase{forms_computed}              ; an address computed at the For
  Dim ab.b(3),aw.w(3),al.l(3),aq.q(3),af.f(3)
  k=2
  !forforms{ab(k)}
  !CheckEq{bad,0,"byte"}
  !forforms{aw(k)}
  !CheckEq{bad,0,"word"}
  !forforms{al(k)}
  !CheckEq{bad,0,"long"}
  !forforms{aq(k)}
  !CheckEq{bad,0,"quick"}
  !forforms{af(k)}
  !CheckEq{bad,0,"float"}
  !CheckEq{al(1)+al(3)+aw(1)+aw(3),0,"neighbours"}
!EndTestCase

!TestCase{forms_fields}                ; a field of a NewType, through a pointer
  DEFTYPE .forrec r
  DEFTYPE .forrec *p
  *p=r
  !forforms{r\x}
  !CheckEq{bad,0,"long"}
  !forforms{r\y}
  !CheckEq{bad,0,"byte"}
  !forforms{*p\a}
  !CheckEq{bad,0,"pointer_word"}
  !forforms{*p\z}
  !CheckEq{bad,0,"pointer_quick"}
!EndTestCase

!TestCase{same_type_values}            ; end and step of the counter's type
  be.b=1:bs.b=-1
  t=0:For b.b=3 To be Step bs:t=t*10+b:Next
  !CheckEq{t,321,"byte"}
  be=-1
  t=0:For b=-3 To be:t+1:Next
  !CheckEq{t,3,"byte_negative_end"}
  we.w=1:ws.w=-1
  t=0:For w.w=3 To we Step ws:t=t*10+w:Next
  !CheckEq{t,321,"word"}
  qe.q=1:qs.q=-1
  t=0:For q.q=3 To qe Step qs:t=t*10+q:Next
  !CheckEq{t,321,"quick"}
  fe.f=1:fs.f=-1
  t=0:For f.f=3 To fe Step fs:t=t*10+f:Next
  !CheckEq{t,321,"float"}
!EndTestCase

!TestCase{fractions}
  qh.q=0.5:fh.f=0.25
  n=0:For q.q=0 To 1 Step 0.5:n+1:Next
  !CheckEq{n,3,"quick_passes"}
  !CheckQEq{q,1.5,"quick_after"}
  n=0:For q=1 To 0 Step -qh:n+1:Next
  !CheckEq{n,3,"quick_step_passes"}
  !CheckQEq{q,-0.5,"quick_step_after"}
  n=0:For f.f=0 To 1 Step 0.25:n+1:Next
  !CheckEq{n,5,"float_passes"}
  !CheckFltNear{f,1.25,0,"float_after"}
  n=0:For f=0.5 To -0.5 Step -fh:n+1:Next
  !CheckEq{n,5,"float_step_passes"}
  !CheckFltNear{f,-0.75,0,"float_step_after"}
  n=0:For l=1 To 2.5:n+1:Next
  !CheckEq{n,2,"long_end_constant"}
  q=2.5
  n=0:For l=1 To q:n+1:Next
  !CheckEq{n,2,"long_end_variable"}
!EndTestCase

!TestCase{step_zero}                   ; 0 counts as positive
  z=0
  n=0
  For i=1 To 3 Step 0
    n+1
    If n=5 Then Pop For:Goto sz_1
  Next
.sz_1
  !CheckEq{n,5,"constant"}
  !CheckEq{i,1,"constant_counter"}
  n=0
  For w.w=1 To 3 Step z
    n+1
    If n=5 Then Pop For:Goto sz_2
  Next
.sz_2
  !CheckEq{n,5,"variable"}
  n=0
  For i=3 To 1 Step 0:n+1:Next
  For w=3 To 1 Step z:n+1:Next
  For q.q=3 To 1 Step z:n+1:Next
  For f.f=3 To 1 Step z:n+1:Next
  !CheckEq{n,0,"no_pass"}
  n=0
  For i=1 To 3 Step z:n+1:i+1:Next
  !CheckEq{n,3,"counted_by_body"}
!EndTestCase

!TestCase{wrap}                        ; the counter wraps at its limits
  t=0:n=0
  For b.b=126 To 127
    n+1:t=b
    If n=4 Then Pop For:Goto wr_1
  Next
.wr_1
  !CheckEq{t,-127,"byte_up"}
  e=-128:n=0
  For b=-127 To e Step -1
    n+1:t=b
    If n=4 Then Pop For:Goto wr_2
  Next
.wr_2
  !CheckEq{t,126,"byte_down"}
  e=32767:n=0
  For w.w=32766 To e
    n+1:t=w
    If n=4 Then Pop For:Goto wr_3
  Next
.wr_3
  !CheckEq{t,-32767,"word_up"}
  n=0
  For w=-32767 To -32768 Step -1
    n+1:t=w
    If n=4 Then Pop For:Goto wr_4
  Next
.wr_4
  !CheckEq{t,32766,"word_down"}
!EndTestCase

!TestCase{changed_in_body}
  n=3:c=0
  For i=1 To n:c+1:n=100:Next
  !CheckEq{c,3,"end"}
  s=1:c=0
  For i=1 To 3 Step s:c+1:s=5:Next
  !CheckEq{c,3,"step"}
  c=0
  For i=1 To 10:c+1:i+1:Next
  !CheckEq{c,5,"counter"}
  !CheckEq{i,11,"counter_after"}
!EndTestCase

!TestCase{uses_counter}                ; the start value is stored first
  i=5:c=0
  For i=1 To i+5:c+1:Next
  !CheckEq{c,6,"end"}
  i=5:t=0
  For i=2 To 6 Step i:t=t*10+i:Next
  !CheckEq{t,246,"step"}
!EndTestCase

!TestCase{order}                       ; each expression once
  Dim oa(5)
  order=0:c=0
  For i=note{1} To note{5} Step note{2}:c+1:Next
  !CheckEq{order,152,"simple"}
  !CheckEq{c,3,"simple_passes"}
  order=0:c=0
  For oa(note{3})=note{1} To note{5} Step note{2}:c+1:Next
  !CheckEq{order,1352,"computed"}
  !CheckEq{c,3,"computed_passes"}
  !CheckEq{oa(3),7,"computed_after"}
!EndTestCase

!TestCase{index_changes}
  Dim ia(5)
  k=2:c=0
  For ia(k)=1 To 3:c+1:k=4:Next
  !CheckEq{c,3,"passes"}
  !CheckEq{ia(2),4,"element"}
  !CheckEq{ia(4),0,"other"}
!EndTestCase

!TestCase{next_names}
  t=0
  For i=1 To 2
    For j.w=1 To 3
      t=t*10+j
  Next j,i
  !CheckEq{t,123123,"list"}
  !CheckEq{i*10+j,34,"list_after"}
  t=0
  For q.q=1 To 2
    For b.b=2 To 1 Step -1
      For al=5 To 6
        t=t*10+al
      Next al
    Next b
  Next q
  !CheckEq{t,56565656,"named"}
!EndTestCase
