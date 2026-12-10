; compiler-whole-cmp-beyond-long (#1327) - a lone whole literal written in
; decimal beyond the Long range, compared with a Byte, Word or Long, is
; compared as the Long of its low 32 bits: with l.l=1, If l<2147483648 is
; false (compared with -2147483648), If l>-2147483649 false (compared with
; 2147483647), If w<2147483648 false for every Word; with w.w=-1,
; w=4294967295 is true (compared with -1); l<4294967296 is "Numeric Over
; Flow" in the port and 0 in the originals (the literal wraps when it is
; read, #1248).  blitz2 1.95 and 2.10 agree.
; Correct (spec compiler/expression-types, "A lone decimal whole constant
; beyond the Long range compared with a Byte, Word or Long is compared
; with its written value"): the ordering comparisons compare the written
; value (l<2147483648 is true for every Long); =, <> and the Case of a
; Select compare exactly when the literal is outside the unsigned range of
; the other operand's width (beside a Long beyond 4294967295 or below
; -2147483648, beside a Word or a Byte every such literal: never equal);
; a literal beyond 4294967295 there compiles (the child of
; compiler-whole-cmp-beyond-long.test/, started by the case beyond_2e32).
; Agreement cases, the same in the originals and the port before and
; after the fix: =, <> and Case beside a Long with a literal from
; 2147483648 to 4294967295 compare the Long of its bit pattern (D-057:
; l=4294967295 is true for l.l=-1); a $ or % literal and a # constant are
; the Long of their bit pattern (l<$80000000 is false for l.l=1); the
; ordering comparisons with a lone $ constant compare its typed value,
; signed (a>$90 is false for every Byte, w<$9000 true for every Word).
; Each comparison is stored as r.l: -1 true, 0 false.
#k=2147483648

; an ordering comparison beside a Long: the written value
!TestCase{long_order}
  l.l=1 : r.l=0
  r=(l<2147483648)
  !CheckEq{r,-1,"less"}
  r=(2147483648>l)
  !CheckEq{r,-1,"greater_left"}
  r=(l>=2147483648)
  !CheckEq{r,0,"greater_equal"}
  r=(l>-2147483649)
  !CheckEq{r,-1,"greater_negative"}
  r=(-2147483649<l)
  !CheckEq{r,-1,"less_negative_left"}
  r=(l<=2147483648)
  !CheckEq{r,-1,"less_equal"}
!EndTestCase

; an ordering comparison beside a Word and a Byte: the written value
!TestCase{word_byte_order}
  w.w=1 : a.b=1 : r.l=0
  r=(w<2147483648)
  !CheckEq{r,-1,"word_less"}
  r=(2147483648>w)
  !CheckEq{r,-1,"word_greater_left"}
  r=(w>-2147483649)
  !CheckEq{r,-1,"word_greater_negative"}
  r=(a<2147483648)
  !CheckEq{r,-1,"byte_less"}
  r=(a>-2147483649)
  !CheckEq{r,-1,"byte_greater_negative"}
!EndTestCase

; the shapes: If, While, inside AND and OR
!TestCase{shapes}
  l.l=1 : r.l=0
  If l<2147483648 Then r=1
  !CheckEq{r,1,"if"}
  n.l=0
  While l<2147483648 AND n<3 : n=n+1 : Wend
  !CheckEq{n,3,"while_and"}
  r=0 : If l>2147483648 OR l>5 Then r=1
  !CheckEq{r,0,"if_or"}
  r=(l<2147483648) AND 1
  !CheckEq{r,1,"and_mask"}
!EndTestCase

; agreement: =, <> and Case beside a Long with a literal from 2147483648
; to 4294967295: the Long of its bit pattern (D-057).  rc: 1 the Case
; taken, 2 Default
!TestCase{long_pattern}
  l.l=-1 : r.l=0
  r=(l=4294967295)
  !CheckEq{r,-1,"equal"}
  r=(l<>4294967295)
  !CheckEq{r,0,"not_equal"}
  rc.l=0
  Select l
    Case 4294967295 : rc=1
    Default : rc=2
  End Select
  !CheckEq{rc,1,"case"}
!EndTestCase

; =, <> and Case with a literal outside the unsigned range of the width:
; compared exactly, never equal
!TestCase{outside}
  l.l=2147483647 : r.l=0
  r=(l=-2147483649)
  !CheckEq{r,0,"long_equal_negative"}
  w.w=-1
  r=(w=4294967295)
  !CheckEq{r,0,"word_equal"}
  r=(w<>4294967295)
  !CheckEq{r,-1,"word_not_equal"}
  a.b=-1
  r=(a=4294967295)
  !CheckEq{r,0,"byte_equal"}
  rc.l=0
  Select w
    Case 4294967295 : rc=1
    Default : rc=2
  End Select
  !CheckEq{rc,2,"word_case"}
!EndTestCase

; a literal beyond 4294967295 (the child): l<4294967296 with l.l=1;
; l=4294967296, l<>4294967296 and Case 4294967296 with l.l=0
!TestCase{beyond_2e32}
  *r.TLRun=!RunProgram{"@TESTDIR@/beyond-2e32","child"}
  n$=Chr$(10)
  !CheckStrEq{*r\printed,"-1"+n$+"0"+n$+"-1"+n$+"2"+n$,"printed"}
!EndTestCase

; agreement: a $ or % literal and a # constant are the Long of their bit
; pattern; an ordering comparison with a lone $ constant compares its
; typed value, signed
!TestCase{controls}
  l.l=1 : r.l=0
  r=(l<$80000000)
  !CheckEq{r,0,"long_less_hex"}
  r=(l<%10000000000000000000000000000000)
  !CheckEq{r,0,"long_less_binary"}
  r=(l<#k)
  !CheckEq{r,0,"long_less_hash"}
  m.l=-1
  r=(m=$FFFFFFFF)
  !CheckEq{r,-1,"long_equal_hex"}
  a.b=127
  r=(a>$90)
  !CheckEq{r,0,"byte_greater_hex_max"}
  a=-1
  r=(a>$90)
  !CheckEq{r,0,"byte_greater_hex_m1"}
  w.w=32767
  r=(w<$9000)
  !CheckEq{r,-1,"word_less_hex"}
!EndTestCase
