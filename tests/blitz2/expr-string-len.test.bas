; expr-string-len - Len and Asc of a string field, an array element, a field
; of an element of a NewType array and of the current element of a List,
; each also through a pointer (change string-direct-paths,
; specs/compiler/intrinsics), and of an expression, a function result and a
; literal.  Len is the length, Asc the first character (-1 for an empty
; string), as with the library.
DEFTYPE .l
NEWTYPE .rec
  n.w
  s$
End NEWTYPE
NEWTYPE .box
  n.w
  nst.rec
End NEWTYPE

!TestBatchInit
  Dim sa$(4),za$(4)
  Dim va.rec(4),na.rec(4)
  Dim List sl.rec(4)
  Dim List zl.rec(4)
  fv.rec\n=0 : nf.rec\n=0 : pv.rec\n=0 : nq.rec\n=0
  tn.box\n=0 : zn.box\n=0
  *sp.rec=&pv : *zp.rec=&nq
  i2=2
  !Require{AddItem(sl()),"item"}
  !Require{AddItem(zl()),"never_item"}
!EndTestBatchInit

Function.l two{}
  Function Return 2
End Function

!TestCase{field}
  fv\s="Hello" : !CheckEq{Len(fv\s),5,"len"}
  !CheckEq{Asc(fv\s),72,"asc"}
  fv\s=Chr$(200)+"bc" : !CheckEq{Len(fv\s),3,"len_high"}
  !CheckEq{Asc(fv\s),200,"asc_high"}
  fv\s=String$("q",10000) : !CheckEq{Len(fv\s),10000,"len_long"}
  !CheckEq{Asc(fv\s),113,"asc_long"}
  fv\s="z" : !CheckEq{Len(fv\s),1,"len_shorter"}
  !CheckEq{Asc(fv\s),122,"asc_shorter"}
  fv\s="" : !CheckEq{Len(fv\s),0,"len_empty"}
  !CheckEq{Asc(fv\s),-1,"asc_empty"}
  w.w=Asc(fv\s) : !CheckEq{w,-1,"asc_word"}
  !CheckEq{Len(nf\s),0,"len_never"}
  !CheckEq{Asc(nf\s),-1,"asc_never"}
  fv\s="ab"
  b$="<"+Chr$(Len(fv\s)+64)+Chr$(Asc(fv\s))+">"
  !CheckStrEq{b$,"<Ba>","in_expression"}
  c=Len(fv\s)*100+Asc(fv\s) : !CheckEq{c,297,"with_partial"}
!EndTestCase

!TestCase{nested}
  tn\nst\s="Hello" : !CheckEq{Len(tn\nst\s),5,"len"}
  !CheckEq{Asc(tn\nst\s),72,"asc"}
  tn\nst\s=Chr$(200)+"bc" : !CheckEq{Len(tn\nst\s),3,"len_high"}
  !CheckEq{Asc(tn\nst\s),200,"asc_high"}
  tn\nst\s=String$("q",10000) : !CheckEq{Len(tn\nst\s),10000,"len_long"}
  !CheckEq{Asc(tn\nst\s),113,"asc_long"}
  tn\nst\s="z" : !CheckEq{Len(tn\nst\s),1,"len_shorter"}
  !CheckEq{Asc(tn\nst\s),122,"asc_shorter"}
  tn\nst\s="" : !CheckEq{Len(tn\nst\s),0,"len_empty"}
  !CheckEq{Asc(tn\nst\s),-1,"asc_empty"}
  w.w=Asc(tn\nst\s) : !CheckEq{w,-1,"asc_word"}
  !CheckEq{Len(zn\nst\s),0,"len_never"}
  !CheckEq{Asc(zn\nst\s),-1,"asc_never"}
  tn\nst\s="ab"
  b$="<"+Chr$(Len(tn\nst\s)+64)+Chr$(Asc(tn\nst\s))+">"
  !CheckStrEq{b$,"<Ba>","in_expression"}
  c=Len(tn\nst\s)*100+Asc(tn\nst\s) : !CheckEq{c,297,"with_partial"}
!EndTestCase

!TestCase{through_pointer}
  *sp\s="Hello" : !CheckEq{Len(*sp\s),5,"len"}
  !CheckEq{Asc(*sp\s),72,"asc"}
  *sp\s=Chr$(200)+"bc" : !CheckEq{Len(*sp\s),3,"len_high"}
  !CheckEq{Asc(*sp\s),200,"asc_high"}
  *sp\s=String$("q",10000) : !CheckEq{Len(*sp\s),10000,"len_long"}
  !CheckEq{Asc(*sp\s),113,"asc_long"}
  *sp\s="z" : !CheckEq{Len(*sp\s),1,"len_shorter"}
  !CheckEq{Asc(*sp\s),122,"asc_shorter"}
  *sp\s="" : !CheckEq{Len(*sp\s),0,"len_empty"}
  !CheckEq{Asc(*sp\s),-1,"asc_empty"}
  w.w=Asc(*sp\s) : !CheckEq{w,-1,"asc_word"}
  !CheckEq{Len(*zp\s),0,"len_never"}
  !CheckEq{Asc(*zp\s),-1,"asc_never"}
  *sp\s="ab"
  b$="<"+Chr$(Len(*sp\s)+64)+Chr$(Asc(*sp\s))+">"
  !CheckStrEq{b$,"<Ba>","in_expression"}
  c=Len(*sp\s)*100+Asc(*sp\s) : !CheckEq{c,297,"with_partial"}
!EndTestCase

!TestCase{element}
  sa$(2)="Hello" : !CheckEq{Len(sa$(2)),5,"len"}
  !CheckEq{Asc(sa$(2)),72,"asc"}
  sa$(2)=Chr$(200)+"bc" : !CheckEq{Len(sa$(2)),3,"len_high"}
  !CheckEq{Asc(sa$(2)),200,"asc_high"}
  sa$(2)=String$("q",10000) : !CheckEq{Len(sa$(2)),10000,"len_long"}
  !CheckEq{Asc(sa$(2)),113,"asc_long"}
  sa$(2)="z" : !CheckEq{Len(sa$(2)),1,"len_shorter"}
  !CheckEq{Asc(sa$(2)),122,"asc_shorter"}
  sa$(2)="" : !CheckEq{Len(sa$(2)),0,"len_empty"}
  !CheckEq{Asc(sa$(2)),-1,"asc_empty"}
  w.w=Asc(sa$(2)) : !CheckEq{w,-1,"asc_word"}
  !CheckEq{Len(za$(2)),0,"len_never"}
  !CheckEq{Asc(za$(2)),-1,"asc_never"}
  sa$(2)="ab"
  b$="<"+Chr$(Len(sa$(2))+64)+Chr$(Asc(sa$(2)))+">"
  !CheckStrEq{b$,"<Ba>","in_expression"}
  c=Len(sa$(2))*100+Asc(sa$(2)) : !CheckEq{c,297,"with_partial"}
!EndTestCase

!TestCase{index_call}
  sa$(2)="Hello" : !CheckEq{Len(sa$(two{})),5,"len"}
  !CheckEq{Asc(sa$(two{})),72,"asc"}
  sa$(2)=Chr$(200)+"bc" : !CheckEq{Len(sa$(two{})),3,"len_high"}
  !CheckEq{Asc(sa$(two{})),200,"asc_high"}
  sa$(2)=String$("q",10000) : !CheckEq{Len(sa$(two{})),10000,"len_long"}
  !CheckEq{Asc(sa$(two{})),113,"asc_long"}
  sa$(2)="z" : !CheckEq{Len(sa$(two{})),1,"len_shorter"}
  !CheckEq{Asc(sa$(two{})),122,"asc_shorter"}
  sa$(2)="" : !CheckEq{Len(sa$(two{})),0,"len_empty"}
  !CheckEq{Asc(sa$(two{})),-1,"asc_empty"}
  w.w=Asc(sa$(two{})) : !CheckEq{w,-1,"asc_word"}
  !CheckEq{Len(za$(two{})),0,"len_never"}
  !CheckEq{Asc(za$(two{})),-1,"asc_never"}
  sa$(2)="ab"
  b$="<"+Chr$(Len(sa$(two{}))+64)+Chr$(Asc(sa$(two{})))+">"
  !CheckStrEq{b$,"<Ba>","in_expression"}
  c=Len(sa$(two{}))*100+Asc(sa$(two{})) : !CheckEq{c,297,"with_partial"}
!EndTestCase

!TestCase{arrayfield}
  va(i2)\s="Hello" : !CheckEq{Len(va(i2)\s),5,"len"}
  !CheckEq{Asc(va(i2)\s),72,"asc"}
  va(i2)\s=Chr$(200)+"bc" : !CheckEq{Len(va(i2)\s),3,"len_high"}
  !CheckEq{Asc(va(i2)\s),200,"asc_high"}
  va(i2)\s=String$("q",10000) : !CheckEq{Len(va(i2)\s),10000,"len_long"}
  !CheckEq{Asc(va(i2)\s),113,"asc_long"}
  va(i2)\s="z" : !CheckEq{Len(va(i2)\s),1,"len_shorter"}
  !CheckEq{Asc(va(i2)\s),122,"asc_shorter"}
  va(i2)\s="" : !CheckEq{Len(va(i2)\s),0,"len_empty"}
  !CheckEq{Asc(va(i2)\s),-1,"asc_empty"}
  w.w=Asc(va(i2)\s) : !CheckEq{w,-1,"asc_word"}
  !CheckEq{Len(na(i2)\s),0,"len_never"}
  !CheckEq{Asc(na(i2)\s),-1,"asc_never"}
  va(i2)\s="ab"
  b$="<"+Chr$(Len(va(i2)\s)+64)+Chr$(Asc(va(i2)\s))+">"
  !CheckStrEq{b$,"<Ba>","in_expression"}
  c=Len(va(i2)\s)*100+Asc(va(i2)\s) : !CheckEq{c,297,"with_partial"}
!EndTestCase

!TestCase{list_element}
  sl()\s="Hello" : !CheckEq{Len(sl()\s),5,"len"}
  !CheckEq{Asc(sl()\s),72,"asc"}
  sl()\s=Chr$(200)+"bc" : !CheckEq{Len(sl()\s),3,"len_high"}
  !CheckEq{Asc(sl()\s),200,"asc_high"}
  sl()\s=String$("q",10000) : !CheckEq{Len(sl()\s),10000,"len_long"}
  !CheckEq{Asc(sl()\s),113,"asc_long"}
  sl()\s="z" : !CheckEq{Len(sl()\s),1,"len_shorter"}
  !CheckEq{Asc(sl()\s),122,"asc_shorter"}
  sl()\s="" : !CheckEq{Len(sl()\s),0,"len_empty"}
  !CheckEq{Asc(sl()\s),-1,"asc_empty"}
  w.w=Asc(sl()\s) : !CheckEq{w,-1,"asc_word"}
  !CheckEq{Len(zl()\s),0,"len_never"}
  !CheckEq{Asc(zl()\s),-1,"asc_never"}
  sl()\s="ab"
  b$="<"+Chr$(Len(sl()\s)+64)+Chr$(Asc(sl()\s))+">"
  !CheckStrEq{b$,"<Ba>","in_expression"}
  c=Len(sl()\s)*100+Asc(sl()\s) : !CheckEq{c,297,"with_partial"}
!EndTestCase

; the library's cases: an expression, a function result, a literal
!TestCase{expressions}
  a$="ab" : b$="cde"
  !CheckEq{Len(a$+b$),5,"len_join"}
  !CheckEq{Asc(a$+b$),97,"asc_join"}
  !CheckEq{Len(Left$(b$,2)),2,"len_result"}
  !CheckEq{Asc(Right$(b$,1)),101,"asc_result"}
  !CheckEq{Len("lit"),3,"len_literal"}
  !CheckEq{Asc("lit"),108,"asc_literal"}
  !CheckEq{Len(""),0,"len_empty_literal"}
  !CheckEq{Asc(""),-1,"asc_empty_literal"}
!EndTestCase
