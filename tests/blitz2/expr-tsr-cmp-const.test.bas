; expr-tsr-cmp-const (type-system-rework, review 2 option A) - the whole
; constant, with its minus signs, that is the right operand of a
; comparison with a Quick or a Float is compiled in the compared type: its
; code is the constant of that type (a Quick's move.l #k<<16, a Float's
; move.l of its FFP value), not the constant as a Word or Long negated
; and converted at run time (neg.w, ext.l and mathffp's SPFlt, or swap
; and clr.w, each time the comparison runs).  The values are those of the
; comparison of the converted constant.
; spflts{a,b}: the calls of SPFlt ($4EAE $FFDC, jsr -36(a6)) in the code
; from label a to label b
Function.l spflts{a.l,b.l}
  n.l=0
  While a<b
    If Peek.w(a)=$4EAE
      If Peek.w(a+2)=-36 Then n=n+1
    EndIf
    a=a+2
  Wend
  Function Return n
End Function
; consts{a,b,k}: the move.l #k,Dn ($203C|n<<9 and the long k) in the code
; from label a to label b
Function.l consts{a.l,b.l,k.l}
  n.l=0
  While a<b
    If (Peek.w(a) AND $F1FF)=$203C
      If Peek.l(a+2)=k Then n=n+1
    EndIf
    a=a+2
  Wend
  Function Return n
End Function
; wordconsts{a,b}: the move.w #k,Dn ($303C|n<<9) in the code from label a
; to label b
Function.l wordconsts{a.l,b.l}
  n.l=0
  While a<b
    If (Peek.w(a) AND $F1FF)=$303C Then n=n+1
    a=a+2
  Wend
  Function Return n
End Function

; negws{a,b}: the neg.w Dn ($4440|n) in the code from label a to label b
Function.l negws{a.l,b.l}
  n.l=0
  While a<b
    If (Peek.w(a) AND $FFF8)=$4440 Then n=n+1
    a=a+2
  Wend
  Function Return n
End Function

; a Float compared with a Word constant, 0 and a Long constant: the FFP
; value of the constant (5 is $A0000043, 100000 $C3500051), no SPFlt
!TestCase{float}
  f.f=12.5 : g.f=0 : r.l=0
.a1
  If f>5 Then r+1
  If g=0 Then r+2
  If f<100000 Then r+4
  If f<=12 Then r+8
.a2
  !CheckEq{r,7,"value"}
  !CheckEq{spflts{?a1,?a2},0,"spflt_calls"}
  !CheckEq{consts{?a1,?a2,$A0000043},1,"ffp_5"}
  !CheckEq{consts{?a1,?a2,$C3500051},1,"ffp_100000"}
  !CheckEq{wordconsts{?a1,?a2},0,"word_constants"}
!EndTestCase

; the comparison as a value: the same constant
!TestCase{float_value}
  f.f=-3.5 : rw.w=0
.b1
  rw=(f<5)
.b2
  !CheckEq{rw,-1,"value"}
  !CheckEq{spflts{?b1,?b2},0,"spflt_calls"}
  !CheckEq{consts{?b1,?b2,$A0000043},1,"ffp_5"}
!EndTestCase

; a Quick compared with a Word constant and 0: the constant as a Quick
; ($50000), no move.w
!TestCase{quick}
  q.q=12.5 : p.q=0 : r.l=0
.c1
  If q>5 Then r+1
  If p=0 Then r+2
  If q<=12 Then r+4
.c2
  !CheckEq{r,3,"value"}
  !CheckEq{consts{?c1,?c2,$50000},1,"quick_5"}
  !CheckEq{consts{?c1,?c2,$C0000},1,"quick_12"}
  !CheckEq{wordconsts{?c1,?c2},0,"word_constants"}
!EndTestCase

; a Long constant beside a Float beyond the 24 bits of the mantissa:
; SPFlt's value at compile time (16777217 rounds to 16777218)
!TestCase{float_long}
  f.f=16777216 : r.l=0
.d1
  If f<16777217 Then r=1
.d2
  !CheckEq{r,1,"value"}
  !CheckEq{spflts{?d1,?d2},0,"spflt_calls"}
!EndTestCase

; a constant with minus signs: their negation in the constant ($A00000C3
; is -5.0, $FFFB0000 the Quick -5), no neg.w ($4440|n) and no SPFlt
!TestCase{negative}
  f.f=-4.5 : q.q=-4.5 : r.l=0
.e1
  If f>-5 Then r+1
  If f<--5 Then r+2
  If q>-5 Then r+4
.e2
  !CheckEq{r,7,"value"}
  !CheckEq{spflts{?e1,?e2},0,"spflt_calls"}
  !CheckEq{consts{?e1,?e2,$A00000C3},1,"ffp_minus_5"}
  !CheckEq{consts{?e1,?e2,$A0000043},1,"ffp_5"}
  !CheckEq{consts{?e1,?e2,$FFFB0000},1,"quick_minus_5"}
  !CheckEq{negws{?e1,?e2},0,"neg_w"}
!EndTestCase
