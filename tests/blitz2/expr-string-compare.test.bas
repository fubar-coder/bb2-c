; expr-string-compare - the six comparisons of two strings that are read
; without a call (a literal, a variable, an array element, a field, a field
; of an element of a NewType array and of a List, each also through a
; pointer) and of UCase$, in If, While, Until and as a value, and the order
; of the operands where one of them calls a Function (change
; string-direct-paths, specs/compiler/fast-paths).
; tx$() holds nine strings in ascending order (the empty one, prefixes,
; characters from $80, compared unsigned); the key of tx$(i) is 2*i, so the
; expected result of a comparison follows from the keys of its operands.
; The literals "AB", "ABC" and "B" are tx$(2), (3) and (4), the literal
; with the two bytes $C3 $A9 lies between tx$(7) and tx$(8).  The six
; operators are the bits 1 (=), 2 (<>), 4 (<), 8 (<=), 16 (>) and 32 (>=)
; of a mask; bad holds the number of the last pair that failed (0: none).
; The pairs of a loop stand in a subroutine behind it: a For ... Next
; block is at most 32K.  A macro's lines are one statement list, so a macro holds no If with Then.
DEFTYPE .l
NEWTYPE .rec
  n.w
  s$
End NEWTYPE
; flag{condition, number}: note the number of a failed pair
Statement flag{c,id}
  Shared bad
  If c Then bad=id
End Statement
; mask{left key, right key}: the operators that are true
Function.l mask{a,b}
  If a=b Then Function Return 41
  If a<b Then Function Return 14
  Function Return 50
End Function
; op{left, right, operator, bit}: the bit in v (value), m (If), h (While)
; and u (Until) where the comparison is true
Macro op
  t=(`1`3`2)
  v=v+(t AND `4)
  If `1`3`2
    m+`4
  EndIf
  While `1`3`2
    h+`4 : Goto w`@
  Wend
  w`@:
  n=0
  Repeat
    n+1
    If n=2 : Goto u`@ : EndIf
  Until `1`3`2
  u`@:
  If n=1 : u+`4 : EndIf
End Macro
; pair{left, right, number}: all operators, expected in ex
Macro pair
  v=0 : m=0 : h=0 : u=0
  !op{`1,`2,=,1}
  !op{`1,`2,<>,2}
  !op{`1,`2,<,4}
  !op{`1,`2,<=,8}
  !op{`1,`2,>,16}
  !op{`1,`2,>=,32}
  flag{v<>ex,`3} : flag{m<>ex,`3} : flag{h<>ex,`3} : flag{u<>ex,`3}
End Macro
; the left and the right operand of every source kind, set to tx$(i) and
; tx$(j)
Macro setleft
  a$=tx$(i)+"" : sa$(i1)=a$ : fv\s=a$ : va(i2)\s=a$ : *sp\s=a$ : sl()\s=a$
End Macro
Macro setright
  b$=tx$(j)+"" : sa$(i3)=b$ : gv\s=b$ : va(i4)\s=b$ : *sq\s=b$ : sm()\s=b$
End Macro

!TestBatchInit
  Dim tx$(8),sa$(6)
  Dim va.rec(6)
  Dim List sl.rec(4)
  Dim List sm.rec(4)
  fv.rec\n=0 : gv.rec\n=0 : pv.rec\n=0 : qv.rec\n=0
  *sp.rec=&pv : *sq.rec=&qv
  i1=1 : i2=2 : i3=3 : i4=4
  tx$(0)="" : tx$(1)="A" : tx$(2)="AB" : tx$(3)="ABC" : tx$(4)="B"
  tx$(5)=Chr$(127) : tx$(6)=Chr$(128) : tx$(7)=Chr$(128)+"A"
  tx$(8)=Chr$(255)
  !Require{AddItem(sl()),"left_item"}
  !Require{AddItem(sm()),"right_item"}
!EndTestBatchInit
!TestCase{var_left}
  For i=0 To 8
    !setleft
    For j=0 To 8
      !setright
      ex=mask{i*2,j*2}
      Gosub p_var_left
    Next
  Next
  Goto d_var_left
.p_var_left
  !pair{a$,b$,1}
  !pair{a$,sa$(i3),2}
  !pair{a$,gv\s,3}
  !pair{a$,va(i4)\s,4}
  !pair{a$,*sq\s,5}
  !pair{a$,sm()\s,6}
  !pair{a$,UCase$(b$),7}
  Return
.d_var_left
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{element_left}
  For i=0 To 8
    !setleft
    For j=0 To 8
      !setright
      ex=mask{i*2,j*2}
      Gosub p_element_left
    Next
  Next
  Goto d_element_left
.p_element_left
  !pair{sa$(i1),b$,8}
  !pair{sa$(i1),sa$(i3),9}
  !pair{sa$(i1),gv\s,10}
  !pair{sa$(i1),va(i4)\s,11}
  !pair{sa$(i1),*sq\s,12}
  !pair{sa$(i1),sm()\s,13}
  !pair{sa$(i1),UCase$(b$),14}
  Return
.d_element_left
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{field_left}
  For i=0 To 8
    !setleft
    For j=0 To 8
      !setright
      ex=mask{i*2,j*2}
      Gosub p_field_left
    Next
  Next
  Goto d_field_left
.p_field_left
  !pair{fv\s,b$,15}
  !pair{fv\s,sa$(i3),16}
  !pair{fv\s,gv\s,17}
  !pair{fv\s,va(i4)\s,18}
  !pair{fv\s,*sq\s,19}
  !pair{fv\s,sm()\s,20}
  !pair{fv\s,UCase$(b$),21}
  Return
.d_field_left
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{arrayfield_left}
  For i=0 To 8
    !setleft
    For j=0 To 8
      !setright
      ex=mask{i*2,j*2}
      Gosub p_arrayfield_left
    Next
  Next
  Goto d_arrayfield_left
.p_arrayfield_left
  !pair{va(i2)\s,b$,22}
  !pair{va(i2)\s,sa$(i3),23}
  !pair{va(i2)\s,gv\s,24}
  !pair{va(i2)\s,va(i4)\s,25}
  !pair{va(i2)\s,*sq\s,26}
  !pair{va(i2)\s,sm()\s,27}
  !pair{va(i2)\s,UCase$(b$),28}
  Return
.d_arrayfield_left
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{pointer_left}
  For i=0 To 8
    !setleft
    For j=0 To 8
      !setright
      ex=mask{i*2,j*2}
      Gosub p_pointer_left
    Next
  Next
  Goto d_pointer_left
.p_pointer_left
  !pair{*sp\s,b$,29}
  !pair{*sp\s,sa$(i3),30}
  !pair{*sp\s,gv\s,31}
  !pair{*sp\s,va(i4)\s,32}
  !pair{*sp\s,*sq\s,33}
  !pair{*sp\s,sm()\s,34}
  !pair{*sp\s,UCase$(b$),35}
  Return
.d_pointer_left
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{list_left}
  For i=0 To 8
    !setleft
    For j=0 To 8
      !setright
      ex=mask{i*2,j*2}
      Gosub p_list_left
    Next
  Next
  Goto d_list_left
.p_list_left
  !pair{sl()\s,b$,36}
  !pair{sl()\s,sa$(i3),37}
  !pair{sl()\s,gv\s,38}
  !pair{sl()\s,va(i4)\s,39}
  !pair{sl()\s,*sq\s,40}
  !pair{sl()\s,sm()\s,41}
  !pair{sl()\s,UCase$(b$),42}
  Return
.d_list_left
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{ucase_left}
  For i=0 To 8
    !setleft
    For j=0 To 8
      !setright
      ex=mask{i*2,j*2}
      Gosub p_ucase_left
    Next
  Next
  Goto d_ucase_left
.p_ucase_left
  !pair{UCase$(a$),b$,43}
  !pair{UCase$(a$),sa$(i3),44}
  !pair{UCase$(a$),gv\s,45}
  !pair{UCase$(a$),va(i4)\s,46}
  !pair{UCase$(a$),*sq\s,47}
  !pair{UCase$(a$),sm()\s,48}
  !pair{UCase$(a$),UCase$(b$),49}
  Return
.d_ucase_left
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{literal_empty}
  For i=0 To 8
    !setleft
    j=i : !setright
    Gosub p_literal_empty
  Next
  Goto d_literal_empty
.p_literal_empty
  ex=mask{0,i*2} : !pair{"",b$,50}
  ex=mask{i*2,0} : !pair{a$,"",51}
  ex=mask{0,i*2} : !pair{"",sa$(i3),52}
  ex=mask{i*2,0} : !pair{sa$(i1),"",53}
  ex=mask{0,i*2} : !pair{"",gv\s,54}
  ex=mask{i*2,0} : !pair{fv\s,"",55}
  ex=mask{0,i*2} : !pair{"",va(i4)\s,56}
  ex=mask{i*2,0} : !pair{va(i2)\s,"",57}
  ex=mask{0,i*2} : !pair{"",*sq\s,58}
  ex=mask{i*2,0} : !pair{*sp\s,"",59}
  ex=mask{0,i*2} : !pair{"",sm()\s,60}
  ex=mask{i*2,0} : !pair{sl()\s,"",61}
  ex=mask{0,i*2} : !pair{"",UCase$(b$),62}
  ex=mask{i*2,0} : !pair{UCase$(a$),"",63}
  Return
.d_literal_empty
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{literal_ab}
  For i=0 To 8
    !setleft
    j=i : !setright
    Gosub p_literal_ab
  Next
  Goto d_literal_ab
.p_literal_ab
  ex=mask{4,i*2} : !pair{"AB",b$,64}
  ex=mask{i*2,4} : !pair{a$,"AB",65}
  ex=mask{4,i*2} : !pair{"AB",sa$(i3),66}
  ex=mask{i*2,4} : !pair{sa$(i1),"AB",67}
  ex=mask{4,i*2} : !pair{"AB",gv\s,68}
  ex=mask{i*2,4} : !pair{fv\s,"AB",69}
  ex=mask{4,i*2} : !pair{"AB",va(i4)\s,70}
  ex=mask{i*2,4} : !pair{va(i2)\s,"AB",71}
  ex=mask{4,i*2} : !pair{"AB",*sq\s,72}
  ex=mask{i*2,4} : !pair{*sp\s,"AB",73}
  ex=mask{4,i*2} : !pair{"AB",sm()\s,74}
  ex=mask{i*2,4} : !pair{sl()\s,"AB",75}
  ex=mask{4,i*2} : !pair{"AB",UCase$(b$),76}
  ex=mask{i*2,4} : !pair{UCase$(a$),"AB",77}
  Return
.d_literal_ab
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{literal_abc}
  For i=0 To 8
    !setleft
    j=i : !setright
    Gosub p_literal_abc
  Next
  Goto d_literal_abc
.p_literal_abc
  ex=mask{6,i*2} : !pair{"ABC",b$,78}
  ex=mask{i*2,6} : !pair{a$,"ABC",79}
  ex=mask{6,i*2} : !pair{"ABC",sa$(i3),80}
  ex=mask{i*2,6} : !pair{sa$(i1),"ABC",81}
  ex=mask{6,i*2} : !pair{"ABC",gv\s,82}
  ex=mask{i*2,6} : !pair{fv\s,"ABC",83}
  ex=mask{6,i*2} : !pair{"ABC",va(i4)\s,84}
  ex=mask{i*2,6} : !pair{va(i2)\s,"ABC",85}
  ex=mask{6,i*2} : !pair{"ABC",*sq\s,86}
  ex=mask{i*2,6} : !pair{*sp\s,"ABC",87}
  ex=mask{6,i*2} : !pair{"ABC",sm()\s,88}
  ex=mask{i*2,6} : !pair{sl()\s,"ABC",89}
  ex=mask{6,i*2} : !pair{"ABC",UCase$(b$),90}
  ex=mask{i*2,6} : !pair{UCase$(a$),"ABC",91}
  Return
.d_literal_abc
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{literal_b}
  For i=0 To 8
    !setleft
    j=i : !setright
    Gosub p_literal_b
  Next
  Goto d_literal_b
.p_literal_b
  ex=mask{8,i*2} : !pair{"B",b$,92}
  ex=mask{i*2,8} : !pair{a$,"B",93}
  ex=mask{8,i*2} : !pair{"B",sa$(i3),94}
  ex=mask{i*2,8} : !pair{sa$(i1),"B",95}
  ex=mask{8,i*2} : !pair{"B",gv\s,96}
  ex=mask{i*2,8} : !pair{fv\s,"B",97}
  ex=mask{8,i*2} : !pair{"B",va(i4)\s,98}
  ex=mask{i*2,8} : !pair{va(i2)\s,"B",99}
  ex=mask{8,i*2} : !pair{"B",*sq\s,100}
  ex=mask{i*2,8} : !pair{*sp\s,"B",101}
  ex=mask{8,i*2} : !pair{"B",sm()\s,102}
  ex=mask{i*2,8} : !pair{sl()\s,"B",103}
  ex=mask{8,i*2} : !pair{"B",UCase$(b$),104}
  ex=mask{i*2,8} : !pair{UCase$(a$),"B",105}
  Return
.d_literal_b
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{literal_high}
  For i=0 To 8
    !setleft
    j=i : !setright
    Gosub p_literal_high
  Next
  Goto d_literal_high
.p_literal_high
  ex=mask{15,i*2} : !pair{"é",b$,106}
  ex=mask{i*2,15} : !pair{a$,"é",107}
  ex=mask{15,i*2} : !pair{"é",sa$(i3),108}
  ex=mask{i*2,15} : !pair{sa$(i1),"é",109}
  ex=mask{15,i*2} : !pair{"é",gv\s,110}
  ex=mask{i*2,15} : !pair{fv\s,"é",111}
  ex=mask{15,i*2} : !pair{"é",va(i4)\s,112}
  ex=mask{i*2,15} : !pair{va(i2)\s,"é",113}
  ex=mask{15,i*2} : !pair{"é",*sq\s,114}
  ex=mask{i*2,15} : !pair{*sp\s,"é",115}
  ex=mask{15,i*2} : !pair{"é",sm()\s,116}
  ex=mask{i*2,15} : !pair{sl()\s,"é",117}
  ex=mask{15,i*2} : !pair{"é",UCase$(b$),118}
  ex=mask{i*2,15} : !pair{UCase$(a$),"é",119}
  Return
.d_literal_high
  !CheckEq{bad,0,"pairs"}
!EndTestCase

!TestCase{literals}
  !CheckEq{Len("é"),2,"bytes"}
  ex=mask{0,0} : !pair{"","",120}
  ex=mask{0,4} : !pair{"","AB",121}
  ex=mask{0,6} : !pair{"","ABC",122}
  ex=mask{0,8} : !pair{"","B",123}
  ex=mask{0,15} : !pair{"","é",124}
  ex=mask{4,0} : !pair{"AB","",125}
  ex=mask{4,4} : !pair{"AB","AB",126}
  ex=mask{4,6} : !pair{"AB","ABC",127}
  ex=mask{4,8} : !pair{"AB","B",128}
  ex=mask{4,15} : !pair{"AB","é",129}
  ex=mask{6,0} : !pair{"ABC","",130}
  ex=mask{6,4} : !pair{"ABC","AB",131}
  ex=mask{6,6} : !pair{"ABC","ABC",132}
  ex=mask{6,8} : !pair{"ABC","B",133}
  ex=mask{6,15} : !pair{"ABC","é",134}
  ex=mask{8,0} : !pair{"B","",135}
  ex=mask{8,4} : !pair{"B","AB",136}
  ex=mask{8,6} : !pair{"B","ABC",137}
  ex=mask{8,8} : !pair{"B","B",138}
  ex=mask{8,15} : !pair{"B","é",139}
  ex=mask{15,0} : !pair{"é","",140}
  ex=mask{15,4} : !pair{"é","AB",141}
  ex=mask{15,6} : !pair{"é","ABC",142}
  ex=mask{15,8} : !pair{"é","B",143}
  ex=mask{15,15} : !pair{"é","é",144}
  !CheckEq{bad,0,"pairs"}
!EndTestCase
