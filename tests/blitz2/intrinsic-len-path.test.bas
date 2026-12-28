; intrinsic-len-path - Len and Asc of a string element or field read the
; string's memory (string-direct-paths, compiler/intrinsics): no copy into
; the work area and no library call, only the runtime checks of the access
; are left ("calls").  At every depth of an expression, with the registers
; below in use and spilled ("depth_*"), inside a string expression around
; them, with an index that uses the work area itself, every kind of path.
; The values are the library's.  Without and with runtime error checking
; (the axis runtime-errors of intrinsic-len-path.test.toml).
; jsrs{a,b}: the JSR instructions ($4EB9, every library call and the copy
; copstring) of the code from label a to label b
Function.l jsrs{a.l,b.l}
  n.l=0
  While a<b
    If Peek.w(a)=$4EB9
      n=n+1 : a=a+4
    EndIf
    a=a+2
  Wend
  Function Return n
End Function
; runerrs{a,b}: 1 if the code from label a to label b holds a trap #1
; ($4E41, the debugger's step in front of every statement): the program
; is compiled with runtime error checking; the test is written -1=$4E40 so
; that the code holds no word $4E41 the trap mask of the result comparison
; would take for a trap
Function.l runerrs{a.l,b.l}
  While a<b
    If Peek.w(a)-1=$4E40 Then Function Return 1
    a=a+2
  Wend
  Function Return 0
End Function
NEWTYPE .rec
  n.w
  s$
End NEWTYPE
NEWTYPE .lnk
  b.b
  *r.rec
  *q.s
  f$[3]
  nf.rec[2]
End NEWTYPE
DEFTYPE .l
; rv{a,b}: a without runtime error checking, b with it
Function.l rv{a.l,b.l}
  Shared re
  If re Then Function Return b
  Function Return a
End Function
!TestBatchInit
.re1
  re=0
.re2
  re=runerrs{?re1,?re2}
  Dim sa$(5),sb$(3,4),va.rec(4)
  Dim List ls$(4)
  Dim List sl.rec(4)
  !Require{AddItem(ls$()),"item"}
  !Require{AddItem(sl()),"item_rec"}
  sa$(2)="three" : sb$(2,3)="matrix" : ls$()="item"
  va(2)\s="arrayfield" : sl()\s="lst"
  t.rec\s="field" : *pt.rec=&t
  k.lnk\r=&t : *pk.lnk=&k
  k\f[1]="farr" : k\nf[1]\s="subfield"
  i=2 : j=3 : d=1 : a$="AB" : b$="cde"
!EndTestBatchInit
; two{}: an index with a call that uses the string work area and changes
; the string read
Function.l two{}
  Shared sa$()
  t$="new"+Str$(12) : sa$(2)=t$+"!"
  Function Return Len(t$+"x")-4
End Function
Function.l six{p1.l,p2.l,p3.l,p4.l,p5.l,p6.l}
  Function Return p1+1000*p2+p3+p4+p5+p6
End Function
; locals: an array, a NewType variable, a pointer, a Shared array
Function.l ploc{i.l,p.l}
  Shared sa$()
  Dim lo$(3) : lo$(i)="local"
  lv.rec\s="lv" : *lp.rec=p
  Function Return Len(lo$(i))+10*Len(lv\s)+100*Len(*lp\s)+1000*Len(sa$(i))+10000*Len(lo$(0))
End Function

!TestCase{calls}
.s1
  c=Len(sa$(i))
.e1
  !CheckEq{c,5,"len_element"}
  !CheckEq{jsrs{?s1,?e1},rv{0,2},"len_element_calls"}
.s2
  c=Asc(sa$(i))
.e2
  !CheckEq{c,116,"asc_element"}
  !CheckEq{jsrs{?s2,?e2},rv{0,2},"asc_element_calls"}
.s3
  c=Len(sb$(i,j))
.e3
  !CheckEq{c,6,"len_matrix"}
  !CheckEq{jsrs{?s3,?e3},rv{0,4},"len_matrix_calls"}
.s4
  c=Asc(sb$(i,j))
.e4
  !CheckEq{c,109,"asc_matrix"}
  !CheckEq{jsrs{?s4,?e4},rv{0,4},"asc_matrix_calls"}
.s5
  c=Len(ls$())
.e5
  !CheckEq{c,4,"len_list"}
  !CheckEq{jsrs{?s5,?e5},rv{0,1},"len_list_calls"}
.s6
  c=Asc(ls$())
.e6
  !CheckEq{c,105,"asc_list"}
  !CheckEq{jsrs{?s6,?e6},rv{0,1},"asc_list_calls"}
.s7
  c=Len(sl()\s)
.e7
  !CheckEq{c,3,"len_list_field"}
  !CheckEq{jsrs{?s7,?e7},rv{0,1},"len_list_field_calls"}
.s8
  c=Asc(sl()\s)
.e8
  !CheckEq{c,108,"asc_list_field"}
  !CheckEq{jsrs{?s8,?e8},rv{0,1},"asc_list_field_calls"}
.s9
  c=Len(va(i)\s)
.e9
  !CheckEq{c,10,"len_array_field"}
  !CheckEq{jsrs{?s9,?e9},rv{0,2},"len_array_field_calls"}
.s10
  c=Asc(va(i)\s)
.e10
  !CheckEq{c,97,"asc_array_field"}
  !CheckEq{jsrs{?s10,?e10},rv{0,2},"asc_array_field_calls"}
.s11
  c=Len(t\s)
.e11
  !CheckEq{c,5,"len_field"}
  !CheckEq{jsrs{?s11,?e11},0,"len_field_calls"}
.s12
  c=Asc(t\s)
.e12
  !CheckEq{c,102,"asc_field"}
  !CheckEq{jsrs{?s12,?e12},0,"asc_field_calls"}
.s13
  c=Len(*pt\s)
.e13
  !CheckEq{c,5,"len_pointer"}
  !CheckEq{jsrs{?s13,?e13},0,"len_pointer_calls"}
.s14
  c=Asc(*pt\s)
.e14
  !CheckEq{c,102,"asc_pointer"}
  !CheckEq{jsrs{?s14,?e14},0,"asc_pointer_calls"}
.s15
  c=Len(k\r\s)
.e15
  !CheckEq{c,5,"len_pointer_field"}
  !CheckEq{jsrs{?s15,?e15},0,"len_pointer_field_calls"}
.s16
  c=Asc(k\r\s)
.e16
  !CheckEq{c,102,"asc_pointer_field"}
  !CheckEq{jsrs{?s16,?e16},0,"asc_pointer_field_calls"}
.s17
  c=Len(*pk\r\s)
.e17
  !CheckEq{c,5,"len_two_pointers"}
  !CheckEq{jsrs{?s17,?e17},0,"len_two_pointers_calls"}
.s18
  c=Asc(*pk\r\s)
.e18
  !CheckEq{c,102,"asc_two_pointers"}
  !CheckEq{jsrs{?s18,?e18},0,"asc_two_pointers_calls"}
.s19
  c=Len(k\f[d])
.e19
  !CheckEq{c,4,"len_field_array"}
  !CheckEq{jsrs{?s19,?e19},0,"len_field_array_calls"}
.s20
  c=Asc(k\f[d])
.e20
  !CheckEq{c,102,"asc_field_array"}
  !CheckEq{jsrs{?s20,?e20},0,"asc_field_array_calls"}
.s21
  c=Len(*pk\nf[1]\s)
.e21
  !CheckEq{c,8,"len_field_array_sub"}
  !CheckEq{jsrs{?s21,?e21},0,"len_field_array_sub_calls"}
.s22
  c=Asc(*pk\nf[1]\s)
.e22
  !CheckEq{c,115,"asc_field_array_sub"}
  !CheckEq{jsrs{?s22,?e22},0,"asc_field_array_sub_calls"}
  USEPATH va(i)
.x1
  c=Len(\s)
.x2
  !CheckEq{c,10,"usepath"}
  !CheckEq{jsrs{?x1,?x2},rv{0,2},"usepath_calls"}
!EndTestCase

!TestCase{depth_element}
  c=Len(sa$(i))*2 : !CheckEq{c,10,"len_0"}
  c=Asc(sa$(i))*2 : !CheckEq{c,232,"asc_0"}
  c=(d+Len(sa$(i))*2) : !CheckEq{c,11,"len_1"}
  c=(d+Asc(sa$(i))*2) : !CheckEq{c,233,"asc_1"}
  c=(d+(d+Len(sa$(i))*2)) : !CheckEq{c,12,"len_2"}
  c=(d+(d+Asc(sa$(i))*2)) : !CheckEq{c,234,"asc_2"}
  c=(d+(d+(d+Len(sa$(i))*2))) : !CheckEq{c,13,"len_3"}
  c=(d+(d+(d+Asc(sa$(i))*2))) : !CheckEq{c,235,"asc_3"}
  c=(d+(d+(d+(d+Len(sa$(i))*2)))) : !CheckEq{c,14,"len_4"}
  c=(d+(d+(d+(d+Asc(sa$(i))*2)))) : !CheckEq{c,236,"asc_4"}
  c=(d+(d+(d+(d+(d+Len(sa$(i))*2))))) : !CheckEq{c,15,"len_5"}
  c=(d+(d+(d+(d+(d+Asc(sa$(i))*2))))) : !CheckEq{c,237,"asc_5"}
  c=(d+(d+(d+(d+(d+(d+Len(sa$(i))*2)))))) : !CheckEq{c,16,"len_6"}
  c=(d+(d+(d+(d+(d+(d+Asc(sa$(i))*2)))))) : !CheckEq{c,238,"asc_6"}
  c=(d+(d+(d+(d+(d+(d+(d+Len(sa$(i))))))))) : !CheckEq{c,12,"len_7"}
  c=(d+(d+(d+(d+(d+(d+(d+Asc(sa$(i))))))))) : !CheckEq{c,123,"asc_7"}
!EndTestCase

!TestCase{depth_matrix}
  c=Len(sb$(i,j))*2 : !CheckEq{c,12,"len_0"}
  c=Asc(sb$(i,j))*2 : !CheckEq{c,218,"asc_0"}
  c=(d+Len(sb$(i,j))*2) : !CheckEq{c,13,"len_1"}
  c=(d+Asc(sb$(i,j))*2) : !CheckEq{c,219,"asc_1"}
  c=(d+(d+Len(sb$(i,j))*2)) : !CheckEq{c,14,"len_2"}
  c=(d+(d+Asc(sb$(i,j))*2)) : !CheckEq{c,220,"asc_2"}
  c=(d+(d+(d+Len(sb$(i,j))*2))) : !CheckEq{c,15,"len_3"}
  c=(d+(d+(d+Asc(sb$(i,j))*2))) : !CheckEq{c,221,"asc_3"}
  c=(d+(d+(d+(d+Len(sb$(i,j))*2)))) : !CheckEq{c,16,"len_4"}
  c=(d+(d+(d+(d+Asc(sb$(i,j))*2)))) : !CheckEq{c,222,"asc_4"}
  c=(d+(d+(d+(d+(d+Len(sb$(i,j))*2))))) : !CheckEq{c,17,"len_5"}
  c=(d+(d+(d+(d+(d+Asc(sb$(i,j))*2))))) : !CheckEq{c,223,"asc_5"}
  c=(d+(d+(d+(d+(d+(d+Len(sb$(i,j))*2)))))) : !CheckEq{c,18,"len_6"}
  c=(d+(d+(d+(d+(d+(d+Asc(sb$(i,j))*2)))))) : !CheckEq{c,224,"asc_6"}
  c=(d+(d+(d+(d+(d+(d+(d+Len(sb$(i,j))))))))) : !CheckEq{c,13,"len_7"}
  c=(d+(d+(d+(d+(d+(d+(d+Asc(sb$(i,j))))))))) : !CheckEq{c,116,"asc_7"}
!EndTestCase

!TestCase{depth_list_field}
  c=Len(sl()\s)*2 : !CheckEq{c,6,"len_0"}
  c=Asc(sl()\s)*2 : !CheckEq{c,216,"asc_0"}
  c=(d+Len(sl()\s)*2) : !CheckEq{c,7,"len_1"}
  c=(d+Asc(sl()\s)*2) : !CheckEq{c,217,"asc_1"}
  c=(d+(d+Len(sl()\s)*2)) : !CheckEq{c,8,"len_2"}
  c=(d+(d+Asc(sl()\s)*2)) : !CheckEq{c,218,"asc_2"}
  c=(d+(d+(d+Len(sl()\s)*2))) : !CheckEq{c,9,"len_3"}
  c=(d+(d+(d+Asc(sl()\s)*2))) : !CheckEq{c,219,"asc_3"}
  c=(d+(d+(d+(d+Len(sl()\s)*2)))) : !CheckEq{c,10,"len_4"}
  c=(d+(d+(d+(d+Asc(sl()\s)*2)))) : !CheckEq{c,220,"asc_4"}
  c=(d+(d+(d+(d+(d+Len(sl()\s)*2))))) : !CheckEq{c,11,"len_5"}
  c=(d+(d+(d+(d+(d+Asc(sl()\s)*2))))) : !CheckEq{c,221,"asc_5"}
  c=(d+(d+(d+(d+(d+(d+Len(sl()\s)*2)))))) : !CheckEq{c,12,"len_6"}
  c=(d+(d+(d+(d+(d+(d+Asc(sl()\s)*2)))))) : !CheckEq{c,222,"asc_6"}
  c=(d+(d+(d+(d+(d+(d+(d+Len(sl()\s)))))))) : !CheckEq{c,10,"len_7"}
  c=(d+(d+(d+(d+(d+(d+(d+Asc(sl()\s)))))))) : !CheckEq{c,115,"asc_7"}
!EndTestCase

!TestCase{depth_array_field}
  c=Len(va(i)\s)*2 : !CheckEq{c,20,"len_0"}
  c=Asc(va(i)\s)*2 : !CheckEq{c,194,"asc_0"}
  c=(d+Len(va(i)\s)*2) : !CheckEq{c,21,"len_1"}
  c=(d+Asc(va(i)\s)*2) : !CheckEq{c,195,"asc_1"}
  c=(d+(d+Len(va(i)\s)*2)) : !CheckEq{c,22,"len_2"}
  c=(d+(d+Asc(va(i)\s)*2)) : !CheckEq{c,196,"asc_2"}
  c=(d+(d+(d+Len(va(i)\s)*2))) : !CheckEq{c,23,"len_3"}
  c=(d+(d+(d+Asc(va(i)\s)*2))) : !CheckEq{c,197,"asc_3"}
  c=(d+(d+(d+(d+Len(va(i)\s)*2)))) : !CheckEq{c,24,"len_4"}
  c=(d+(d+(d+(d+Asc(va(i)\s)*2)))) : !CheckEq{c,198,"asc_4"}
  c=(d+(d+(d+(d+(d+Len(va(i)\s)*2))))) : !CheckEq{c,25,"len_5"}
  c=(d+(d+(d+(d+(d+Asc(va(i)\s)*2))))) : !CheckEq{c,199,"asc_5"}
  c=(d+(d+(d+(d+(d+(d+Len(va(i)\s)*2)))))) : !CheckEq{c,26,"len_6"}
  c=(d+(d+(d+(d+(d+(d+Asc(va(i)\s)*2)))))) : !CheckEq{c,200,"asc_6"}
  c=(d+(d+(d+(d+(d+(d+(d+Len(va(i)\s)))))))) : !CheckEq{c,17,"len_7"}
  c=(d+(d+(d+(d+(d+(d+(d+Asc(va(i)\s)))))))) : !CheckEq{c,104,"asc_7"}
!EndTestCase

!TestCase{depth_field}
  c=Len(t\s)*2 : !CheckEq{c,10,"len_0"}
  c=Asc(t\s)*2 : !CheckEq{c,204,"asc_0"}
  c=(d+Len(t\s)*2) : !CheckEq{c,11,"len_1"}
  c=(d+Asc(t\s)*2) : !CheckEq{c,205,"asc_1"}
  c=(d+(d+Len(t\s)*2)) : !CheckEq{c,12,"len_2"}
  c=(d+(d+Asc(t\s)*2)) : !CheckEq{c,206,"asc_2"}
  c=(d+(d+(d+Len(t\s)*2))) : !CheckEq{c,13,"len_3"}
  c=(d+(d+(d+Asc(t\s)*2))) : !CheckEq{c,207,"asc_3"}
  c=(d+(d+(d+(d+Len(t\s)*2)))) : !CheckEq{c,14,"len_4"}
  c=(d+(d+(d+(d+Asc(t\s)*2)))) : !CheckEq{c,208,"asc_4"}
  c=(d+(d+(d+(d+(d+Len(t\s)*2))))) : !CheckEq{c,15,"len_5"}
  c=(d+(d+(d+(d+(d+Asc(t\s)*2))))) : !CheckEq{c,209,"asc_5"}
  c=(d+(d+(d+(d+(d+(d+Len(t\s)*2)))))) : !CheckEq{c,16,"len_6"}
  c=(d+(d+(d+(d+(d+(d+Asc(t\s)*2)))))) : !CheckEq{c,210,"asc_6"}
  c=(d+(d+(d+(d+(d+(d+(d+Len(t\s)))))))) : !CheckEq{c,12,"len_7"}
  c=(d+(d+(d+(d+(d+(d+(d+Asc(t\s)))))))) : !CheckEq{c,109,"asc_7"}
!EndTestCase

!TestCase{depth_pointer}
  c=Len(*pt\s)*2 : !CheckEq{c,10,"len_0"}
  c=Asc(*pt\s)*2 : !CheckEq{c,204,"asc_0"}
  c=(d+Len(*pt\s)*2) : !CheckEq{c,11,"len_1"}
  c=(d+Asc(*pt\s)*2) : !CheckEq{c,205,"asc_1"}
  c=(d+(d+Len(*pt\s)*2)) : !CheckEq{c,12,"len_2"}
  c=(d+(d+Asc(*pt\s)*2)) : !CheckEq{c,206,"asc_2"}
  c=(d+(d+(d+Len(*pt\s)*2))) : !CheckEq{c,13,"len_3"}
  c=(d+(d+(d+Asc(*pt\s)*2))) : !CheckEq{c,207,"asc_3"}
  c=(d+(d+(d+(d+Len(*pt\s)*2)))) : !CheckEq{c,14,"len_4"}
  c=(d+(d+(d+(d+Asc(*pt\s)*2)))) : !CheckEq{c,208,"asc_4"}
  c=(d+(d+(d+(d+(d+Len(*pt\s)*2))))) : !CheckEq{c,15,"len_5"}
  c=(d+(d+(d+(d+(d+Asc(*pt\s)*2))))) : !CheckEq{c,209,"asc_5"}
  c=(d+(d+(d+(d+(d+(d+Len(*pt\s)*2)))))) : !CheckEq{c,16,"len_6"}
  c=(d+(d+(d+(d+(d+(d+Asc(*pt\s)*2)))))) : !CheckEq{c,210,"asc_6"}
  c=(d+(d+(d+(d+(d+(d+(d+Len(*pt\s)))))))) : !CheckEq{c,12,"len_7"}
  c=(d+(d+(d+(d+(d+(d+(d+Asc(*pt\s)))))))) : !CheckEq{c,109,"asc_7"}
!EndTestCase

!TestCase{depth_field_array}
  c=Len(k\f[d])*2 : !CheckEq{c,8,"len_0"}
  c=Asc(k\f[d])*2 : !CheckEq{c,204,"asc_0"}
  c=(d+Len(k\f[d])*2) : !CheckEq{c,9,"len_1"}
  c=(d+Asc(k\f[d])*2) : !CheckEq{c,205,"asc_1"}
  c=(d+(d+Len(k\f[d])*2)) : !CheckEq{c,10,"len_2"}
  c=(d+(d+Asc(k\f[d])*2)) : !CheckEq{c,206,"asc_2"}
  c=(d+(d+(d+Len(k\f[d])*2))) : !CheckEq{c,11,"len_3"}
  c=(d+(d+(d+Asc(k\f[d])*2))) : !CheckEq{c,207,"asc_3"}
  c=(d+(d+(d+(d+Len(k\f[d])*2)))) : !CheckEq{c,12,"len_4"}
  c=(d+(d+(d+(d+Asc(k\f[d])*2)))) : !CheckEq{c,208,"asc_4"}
  c=(d+(d+(d+(d+(d+Len(k\f[d])*2))))) : !CheckEq{c,13,"len_5"}
  c=(d+(d+(d+(d+(d+Asc(k\f[d])*2))))) : !CheckEq{c,209,"asc_5"}
  c=(d+(d+(d+(d+(d+(d+Len(k\f[d])*2)))))) : !CheckEq{c,14,"len_6"}
  c=(d+(d+(d+(d+(d+(d+Asc(k\f[d])*2)))))) : !CheckEq{c,210,"asc_6"}
  c=(d+(d+(d+(d+(d+(d+(d+Len(k\f[d])))))))) : !CheckEq{c,11,"len_7"}
  c=(d+(d+(d+(d+(d+(d+(d+Asc(k\f[d])))))))) : !CheckEq{c,109,"asc_7"}
!EndTestCase

; the index deep itself, and values on both sides of the operand
!TestCase{index_depth}
  c=Len(sa$((d-(d-(d-(d-i)))))) : !CheckEq{c,5,"deep_index_0"}
  c=(d+(d+(d+Len(sa$((d-(d-(d-(d-i))))))))) : !CheckEq{c,8,"deep_index_3"}
  c=(d+(d+(d+(d+(d+Len(sa$((d-(d-(d-(d-i))))))))))) : !CheckEq{c,10,"deep_index_5"}
  c=(d+(d+(d+(d+(d+(d+Len(sa$((d-(d-(d-(d-i)))))))))))) : !CheckEq{c,11,"deep_index_6"}
  c=(d+(d+(d+(d+(d+(d+(d+Len(sa$((d-(d-(d-(d-i))))))))))))) : !CheckEq{c,12,"deep_index_7"}
  c=d*7+Len(sa$(i))*(Asc(va(i)\s)-d*(Len(sb$(i,j))+Len(t\s))) : !CheckEq{c,7+5*(97-11),"mixed"}
!EndTestCase

; a string expression around it (a3 the end of the string being built), an
; index that uses the work area, and one in the other
!TestCase{string_around}
  r$=Str$(Len(sa$(i)))+b$ : !CheckStrEq{r$,"5cde","first"}
  r$=a$+Str$(Len(sa$(i)))+b$ : !CheckStrEq{r$,"AB5cde","middle"}
  r$=a$+Chr$(Asc(va(i)\s))+b$ : !CheckStrEq{r$,"ABacde","asc"}
  r$=a$+Left$(b$+a$,Len(sl()\s)+1)+b$ : !CheckStrEq{r$,"ABcdeAcde","argument"}
  r$=a$+Str$(Len(sa$(Len(a$+b$)-3)))+b$ : !CheckStrEq{r$,"AB5cde","index_workarea"}
  r$=a$+Str$(d+(d+(d+Len(sa$(Len(a$+b$)-3)))))+b$ : !CheckStrEq{r$,"AB8cde","index_workarea_deep"}
  r$=a$+Str$(Len(sa$(Len(sa$(i))-Len(b$))))+b$ : !CheckStrEq{r$,"AB5cde","nested"}
  r$=a$+Str$(Len(sa$(Asc(b$+a$)-97)))+b$ : !CheckStrEq{r$,"AB5cde","nested_library"}
  f=0 : If a$+b$=Left$("ABcdefghij",Len(sa$(i))) Then f=1
  !CheckEq{f,1,"comparison"}
  f=0 : If Len(sa$(i))=5 AND Asc(t\s)=102 Then f=1
  !CheckEq{f,1,"condition"}
!EndTestCase

; the call in the index changes the string before it is read
!TestCase{index_call}
  sa$(2)="three"
  c=Len(sa$(two{})) : !CheckEq{c,6,"len"}
  c=d+(d+(d+(d+(d+(d+(d+Len(sa$(two{})))))))) : !CheckEq{c,13,"len_deep"}
  r$=a$+Str$(Len(sa$(two{})))+b$ : !CheckStrEq{r$,"AB6cde","in_string"}
  sa$(2)="three"
!EndTestCase

; what the text of the argument can hold
!TestCase{texts}
  c=Len( sa$ ( i ) ) : !CheckEq{c,5,"spaces"}
  c=Len( t \s ) : !CheckEq{c,5,"spaces_field"}
  c=Len(sa$(Instr(")(",")")+1)) : !CheckEq{c,5,"bracket_in_quotes"}
  c=Len(sa$(~1+1~)) : !CheckEq{c,5,"constant_maker"}
  c=Len(va.rec(i)\s) : !CheckEq{c,10,"type"}
  c=Len(sa$(i)+b$) : !CheckEq{c,8,"expression"}
  c=Len((sa$(i))) : !CheckEq{c,5,"brackets"}
  c=Asc(t\s+a$) : !CheckEq{c,102,"expression_field"}
  c=Len(sa$(i)+sa$(i)) : !CheckEq{c,10,"two_elements"}
!EndTestCase

!TestCase{string_pointer}               ; a field that is a pointer to a string (offset 6)
  Poke.l &k+6,&a$ : !CheckEq{Len(k\q),2,"len"}
  !CheckEq{Asc(k\q),65,"asc"}
  !CheckEq{Len(*pk\q),2,"len_through_pointer"}
!EndTestCase

; the arguments of a Function, in d0 to d5, and in one deep in an expression
!TestCase{procedure}
  c=six{Len(sa$(i)),Asc(t\s),Len(sb$(i,j)),Len(*pt\s),Asc(sl()\s),Len(va(i)\s)}
  !CheckEq{c,5+1000*102+6+5+108+10,"arguments"}
  c=d+(d+(d+(d+(d+(d+(d+six{d+(d+(d+Len(sa$(i)))),Asc(t\s),1,1,1,d+(d+(d+(d+(d+(d+(d+Len(va(i)\s)))))))}))))))
  !CheckEq{c,7+8+1000*102+3+17,"arguments_deep"}
  c=ploc{2,&t} : !CheckEq{c,5525,"locals"}
!EndTestCase
