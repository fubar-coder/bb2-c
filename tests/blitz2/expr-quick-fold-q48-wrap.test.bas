; expr-quick-fold-q48-wrap (#1324) - a constant fold of Quick class whose
; 48.16 value is beyond 32 bits and wraps (a + or - chain or a minus sign
; of Quick class at the top, a left shift) keeps the low 32 bits of its
; exact 48.16 value, as its variable form computes it ("a classed fold
; converts as its class's value"). The port computed the 48.16 value as
; n*65536/d, n/d the Quick-class value; from 2^47 on the product n*65536
; overflowed, the value was saturated to the int64 limits first, and the
; wrap wrote their low 32 bits: -1 or 0. r.q is read as Peek.l(&r).
; blitz2 1.95 folds and computes the first rows alike by its own rule
; (32767.5*32767.5*32767.5+0.5 is 2147450882, -(32767.5*32767.5*32767.5)
; -2147418114, 16383.25*16383.25*16383.25+0.5 1879027714, in the fold and
; in the variable form) and refuses the literals with a point from 8388608
; on, so the test runs in the port only. The controls (.5 beside a whole
; part below 2^46, the saturated product without a wrap) never overflowed.

!TestCase{product}
  qv.q=32767.5 : qw.q=16383.25
  r.q=32767.5*32767.5*32767.5+0.5
  !CheckEq{Peek.l(&r),1610637312,"add"}
  s.q=qv*qv*qv+0.5
  !CheckEq{Peek.l(&r),Peek.l(&s),"add_variable"}
  r=-(32767.5*32767.5*32767.5)
  !CheckEq{Peek.l(&r),-1610604544,"negated"}
  s=-(qv*qv*qv)
  !CheckEq{Peek.l(&r),Peek.l(&s),"negated_variable"}
  r=32767.5*32767.5*32767.5-0.25
  !CheckEq{Peek.l(&r),1610588160,"sub"}
  s=qv*qv*qv-0.25
  !CheckEq{Peek.l(&r),Peek.l(&s),"sub_variable"}
  r=16383.25*16383.25*16383.25+0.5
  !CheckEq{Peek.l(&r),1811944448,"quarter"}
  s=qw*qw*qw+0.5
  !CheckEq{Peek.l(&r),Peek.l(&s),"quarter_variable"}
  r=32767.5*32767.5*32767.5
  !CheckEq{Peek.l(&r),2147483647,"saturated"}
!EndTestCase

!TestCase{literal}
  h.q=0.5
  r.q=0.5+2147483648.00002
  !CheckEq{Peek.l(&r),32769,"fine"}
  s.q=h+2147483648.00002
  !CheckEq{Peek.l(&r),Peek.l(&s),"fine_variable"}
  r=-(0.5+2147483648.0000152587890625)
  !CheckEq{Peek.l(&r),-32769,"negated"}
  s=-(h+2147483648.0000152587890625)
  !CheckEq{Peek.l(&r),Peek.l(&s),"negated_variable"}
  r=(0.5+2147483648.0000152587890625) LSL 1
  !CheckEq{Peek.l(&r),65538,"shifted"}
  r=1.25+70368744177664.25
  !CheckEq{Peek.l(&r),98304,"quarter"}
  s=h+h+0.25+70368744177664.25
  !CheckEq{Peek.l(&r),Peek.l(&s),"quarter_variable"}
  r=0.25+70368744177664.5
  !CheckEq{Peek.l(&r),49152,"half"}
  s=h-0.25+70368744177664.5
  !CheckEq{Peek.l(&r),Peek.l(&s),"half_variable"}
  r=0.5+2147483648.5
  !CheckEq{Peek.l(&r),65536,"half_control"}
  r=1.5+70368744177664.5
  !CheckEq{Peek.l(&r),131072,"half_control_2_46"}
!EndTestCase
