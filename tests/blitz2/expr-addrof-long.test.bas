; expr-addrof-long (#1271) - the address of a variable, &var, is a Long
; whatever the variable's type.  The typing pass typed the leaf of &var
; with the variable's type: in arithmetic the address of a Float variable
; was added in Float (a.l=&f+2 gave &f), that of a Quick variable (also a
; default-typed one) cut as a Quick (a.l=&q+2 gave &q+1, b.l=&q the
; address shifted by 16 bits); Word and Long variables gave the right
; value.  A port bug: BB2 2.10's ampersand returns a Long.
; Correct: the address read through Peek is the variable, and &var under
; each consumer - assignment to a Long, arithmetic, comparison, a library
; argument, a procedure parameter - equals the address taken alone, for
; variables of every type (Byte, Word, Long, Quick, Float, String, default
; type), array elements, NewType fields, a NewType variable, a pointer and
; procedure-local variables.
NEWTYPE.amprec
  bx.b
  wx.w
  lx.l
  qx.q
  fx.f
End NEWTYPE

Function.l amp_pass{a.l}
  Function Return a
End Function

; the locals' values read through their addresses (each must be its own
; value) and the distances of arithmetic on the addresses
Function.l amp_local{k.l}
  lb.b=$12 : lw.w=$1234 : ll.l=$12345678 : lq.q=2.5 : lf.f=1.5
  Select k
  Case 1
    x.l=&lb : Function Return Peek.b(x)
  Case 2
    x.l=&lw+2 : Function Return Peek.w(x-2)
  Case 3
    x.l=&ll+2 : Function Return Peek.l(x-2)
  Case 4
    x.l=&lq+2 : Function Return Peek.l(x-2)
  Case 5
    x.l=&lf+2 : Function Return Peek.l(x-2)
  Case 6
    y.l=&lq : x.l=&lq+6 : Function Return x-y
  Case 7
    y.l=&lf : r.l=0 : If &lf=y Then r=-1
    Function Return r
  Case 8
    y.l=&lq : Function Return amp_pass{&lq+3}-y
  End Select
  Function Return 0
End Function

!TestBatchInit
  vb.b=0 : vw.w=0 : vl.l=0 : vq.q=0 : vf.f=0 : vs$="" : vd=0
  x.l=0 : y.l=0 : r.l=0
  Dim aw.w(3) : Dim aq.q(3) : Dim af.f(3)
  DEFTYPE.amprec vr
  DEFTYPE.amprec *pr
!EndTestBatchInit

; the address alone into a Long: what it points to is the variable
!TestCase{assign_long}
  vb=$12 : vw=$1234 : vl=$12345678 : vq=2.5 : vf=1.5 : vs$="AB" : vd=3
  x=&vb : !CheckEq{Peek.b(x),$12,"byte"}
  x=&vw : !CheckEq{Peek.w(x),$1234,"word"}
  x=&vl : !CheckEq{Peek.l(x),$12345678,"long"}
  x=&vq : !CheckEq{Peek.l(x),$28000,"quick"}
  x=&vf : !CheckEq{Peek.l(x),$C0000041,"float"}
  x=&vs$ : !CheckEq{Peek.b(x),65,"string"}
  x=&vd : !CheckEq{Peek.l(x),$30000,"default_type"}
!EndTestCase

; arithmetic on the address under a Long destination
!TestCase{arithmetic}
  vb=$12 : vw=$1234 : vl=$12345678 : vq=2.5 : vf=1.5 : vs$="AB" : vd=3
  x=&vb+2 : !CheckEq{Peek.b(x-2),$12,"byte_plus"}
  x=&vw+2 : !CheckEq{Peek.w(x-2),$1234,"word_plus"}
  x=&vl+2 : !CheckEq{Peek.l(x-2),$12345678,"long_plus"}
  x=&vq+2 : !CheckEq{Peek.l(x-2),$28000,"quick_plus"}
  x=&vf+2 : !CheckEq{Peek.l(x-2),$C0000041,"float_plus"}
  x=&vs$+1 : !CheckEq{Peek.b(x),66,"string_plus"}
  x=&vd+2 : !CheckEq{Peek.l(x-2),$30000,"default_plus"}
  y=&vq : x=&vq-2 : !CheckEq{y-x,2,"quick_minus"}
  y=&vf : x=&vf*1 : !CheckEq{x-y,0,"float_times"}
  y=&vq : x=4+&vq : !CheckEq{x-y,4,"quick_right"}
  y=&vb : x=&vb-y : !CheckEq{x,0,"byte_minus_long"}
  y=&vw : x=&vw+&vw-y : !CheckEq{x-y,0,"word_twice"}
  y=&vf : x=(&vf+8)/2 : !CheckEq{x,(y+8)/2,"float_bracket"}
!EndTestCase

; arrays, NewType fields, a NewType variable and a pointer
!TestCase{elements}
  aw(2)=$1234 : aq(2)=2.5 : af(2)=1.5
  vr\bx=$12 : vr\wx=$1234 : vr\lx=$12345678 : vr\qx=2.5 : vr\fx=1.5
  x=&aw(2)+2 : !CheckEq{Peek.w(x-2),$1234,"array_word"}
  x=&aq(2)+2 : !CheckEq{Peek.l(x-2),$28000,"array_quick"}
  x=&af(2)+2 : !CheckEq{Peek.l(x-2),$C0000041,"array_float"}
  x=&vr\bx+2 : !CheckEq{Peek.b(x-2),$12,"field_byte"}
  x=&vr\wx+2 : !CheckEq{Peek.w(x-2),$1234,"field_word"}
  x=&vr\lx+2 : !CheckEq{Peek.l(x-2),$12345678,"field_long"}
  x=&vr\qx+2 : !CheckEq{Peek.l(x-2),$28000,"field_quick"}
  x=&vr\fx+2 : !CheckEq{Peek.l(x-2),$C0000041,"field_float"}
  y=&vr : x=&vr+2 : !CheckEq{x-y,2,"newtype_var"}
  y=&vr\qx : x=&vr\qx-&vr : !CheckEq{x,y-&vr,"field_offset"}
  *pr=&vr
  x=&*pr+4 : !CheckEq{Peek.l(x-4),&vr,"pointer"}
!EndTestCase

; comparisons with the address on either side
!TestCase{comparison}
  y=&vq : r=0 : If &vq=y Then r=-1
  !CheckEq{r,-1,"quick_left"}
  y=&vq : r=0 : If y=&vq Then r=-1
  !CheckEq{r,-1,"quick_right"}
  y=&vf : r=0 : If &vf=y Then r=-1
  !CheckEq{r,-1,"float_left"}
  y=&vf : r=0 : If &vf+2>y Then r=-1
  !CheckEq{r,-1,"float_plus_greater"}
  y=&vb : r=0 : If &vb<>y Then r=-1
  !CheckEq{r,0,"byte_unequal"}
  y=&vd : r=(&vd=y)
  !CheckEq{r,-1,"default_value"}
  y=&vw : r=(y<&vw+1)
  !CheckEq{r,-1,"word_value_right"}
!EndTestCase

; as a parameter: a library function's, a procedure's, the check's own
!TestCase{parameter}
  vb=$12 : vw=$1234 : vl=$12345678 : vq=2.5 : vf=1.5 : vd=3
  !CheckEq{Peek.l(&vq),$28000,"library_quick"}
  !CheckEq{Peek.l(&vf+0),$C0000041,"library_float_plus"}
  !CheckEq{Peek.w(&vw),$1234,"library_word"}
  !CheckEq{Peek.l(&vd),$30000,"library_default"}
  y=&vq : !CheckEq{amp_pass{&vq}-y,0,"procedure_quick"}
  y=&vf : !CheckEq{amp_pass{&vf+2}-y,2,"procedure_float_plus"}
  y=&vb : !CheckEq{amp_pass{&vb+2}-y,2,"procedure_byte_plus"}
  y=&vq : !CheckEq{&vq+2-y,2,"check_quick_plus"}
  y=&vf : !CheckEq{&vf,y,"check_float"}
!EndTestCase

; procedure-local variables
!TestCase{local}
  !CheckEq{amp_local{1},$12,"byte"}
  !CheckEq{amp_local{2},$1234,"word_plus"}
  !CheckEq{amp_local{3},$12345678,"long_plus"}
  !CheckEq{amp_local{4},$28000,"quick_plus"}
  !CheckEq{amp_local{5},$C0000041,"float_plus"}
  !CheckEq{amp_local{6},6,"quick_distance"}
  !CheckEq{amp_local{7},-1,"float_compare"}
  !CheckEq{amp_local{8},3,"quick_parameter"}
!EndTestCase
