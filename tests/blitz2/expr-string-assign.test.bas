; expr-string-assign - a string that is read without a call (a literal, a
; variable, a field, an array element, a field of an element of a NewType
; array and of a List, each also through a pointer) assigned to a string
; variable or field, two of them joined, and the targets that are operands
; of their own concatenation through a pointer (change string-direct-paths,
; specs/compiler/fast-paths).  Every value is that of the general path.
; bad holds the number of the last pair that failed (0: none).
DEFTYPE .l
NEWTYPE .rec
  n.w
  s$
End NEWTYPE
NEWTYPE .box
  n.w
  in.rec
End NEWTYPE
NEWTYPE .two
  a$
  b$
  n.w
  c$
End NEWTYPE
NEWTYPE .node
  s$
  *nx.node
End NEWTYPE
; 1 if the two strings differ (both are parameters: copied first)
Function.l differs{a$,b$}
  Function Return a$<>b$
End Function
; flag{condition, number}: note the number of a failed pair.  A macro's
; lines are one statement list, so a macro holds no If with Then.
Statement flag{c,id}
  Shared bad
  If c Then bad=id
End Statement
; asg{target, source, value, number}: the target holds 10 characters before,
; then the source; it has to hold the value, the source is unchanged, and
; a value that fits keeps the target's memory
Macro asg
  `1="0123456789"
  ad=&`1
  `1=`2
  ap=&`1
  flag{differs{`1,`3},`4}
  flag{Len(`1)<>Len(`3),`4}
  flag{differs{`2,`3},`4}
  flag{Len(`3)<11 AND ap<>ad,`4}
End Macro
; cat{target, first, second, value, number}: the target holds 10 characters
; before, then first+second
Macro cat
  `1="0123456789"
  `1=`2+`3
  flag{differs{`1,`4},`5}
  flag{Len(`1)<>Len(`4),`5}
End Macro
; set every source but the list element to v$
Macro setsrc
  sv$=v$ : sa$(1)=v$ : fv\s=v$ : va(2)\s=v$ : pv\s=v$
End Macro
; every source kind but the list element into the target `1, from number `2
; on (the list element: !asg{..,sl()\s,..} beside it)
Macro allsrc
  !asg{`1,sv$,ex$,`2+1}
  !asg{`1,sa$(1),ex$,`2+2}
  !asg{`1,fv\s,ex$,`2+3}
  !asg{`1,va(2)\s,ex$,`2+4}
  !asg{`1,*sp\s,ex$,`2+5}
End Macro
; every never assigned source kind but the list element into the target `1
Macro allnone
  !asg{`1,zv$,ex$,`2+1}
  !asg{`1,za$(1),ex$,`2+2}
  !asg{`1,nf\s,ex$,`2+3}
  !asg{`1,na(2)\s,ex$,`2+4}
  !asg{`1,*zp\s,ex$,`2+5}
End Macro
; the value under test: k=1 empty, 2 short, 3 longer than any target's memory
; before it (ln grows), 4 a literal (not set here)
Macro value
  If k=1 : v$="" : EndIf
  If k=2 : v$="Ab"+Chr$(200) : EndIf
  If k=3 : ln=ln+10 : v$=String$("L",ln) : EndIf
  ex$=v$+""
End Macro
; the targets of a procedure: a local, a Shared global and the parameter,
; with the sources local (without the list element: a procedure's own List
; takes no item)
Statement procedure_targets{p$}
  Shared sg$,bad
  Dim sa$(3),za$(3)
  fv.rec\n=0 : nf.rec\n=0 : pv.rec\n=0 : nq.rec\n=0
  Dim va.rec(3),na.rec(3)
  *sp.rec=&pv : *zp.rec=&nq
  For k=1 To 3
    !value
    !setsrc
    !allsrc{l$,100}
    !allsrc{sg$,110}
    !allsrc{p$,120}
  Next
  ex$=""
  !allnone{l$,130}
  !allnone{sg$,140}
  !allnone{p$,150}
  !asg{l$,"",ex$,161}
  ex$="S" : !asg{sg$,"S",ex$,162}
  ex$="0123456789ABCDEFGHIJ" : !asg{p$,"0123456789ABCDEFGHIJ",ex$,163}
End Statement

; assignments through a pointer parameter, which points to a global variable:
; the memory list is chosen as for any target in a procedure (#1455), so the
; results fit the memory the field has
Statement pointer_target{*q.rec,x$,y$}
  Shared sg$,bad
  *q\s=x$ : flag{differs{*q\s,x$},171}
  *q\s=*q\s : flag{differs{*q\s,x$},172}
  *q\s=x$+y$ : flag{differs{*q\s,"abcd"},173}
  *q\s=*q\s+y$ : flag{differs{*q\s,"abcdcd"},174}
  *q\s=x$+*q\s : flag{differs{*q\s,"ababcdcd"},175}
  *q\s="q"+y$ : flag{differs{*q\s,"qcd"},176}
End Statement
; an operand through a pointer, the target is none: local, Shared, parameter
Statement pointer_operand{*q.rec,x$}
  Shared sg$,bad
  For k=1 To 3
    l$=*q\s+x$ : flag{differs{l$,"PQab"},181}
    l$=x$+*q\s : flag{differs{l$,"abPQ"},182}
    sg$=*q\s+x$ : flag{differs{sg$,"PQab"},183}
    sg$=x$+*q\s : flag{differs{sg$,"abPQ"},184}
    x$=*q\s+"ab" : flag{differs{x$,"PQab"},185}
    x$="a"+l$ : flag{differs{x$,"aabPQ"},186}
    x$="ab"
  Next
End Statement
; the target of a Shared name is the global one, also as an operand
Statement shared_operand{y$}
  Shared sg$,bad
  sg$="g" : sg$=sg$+y$ : flag{differs{sg$,"gy"},191}
  sg$=y$+sg$ : flag{differs{sg$,"ygy"},192}
End Statement
; a comma list whose variable is local, and through a pointer parameter
Statement comma_target{*q.two,x$}
  Shared bad
  lt.two\a=x$,"b",7,x$+"c"
  flag{differs{lt\a+lt\b+lt\c,"xbxc"},195}
  flag{lt\n<>7,196}
  *q\a=x$,"b",8
  flag{differs{*q\a+*q\b,"xb"},197}
  flag{*q\n<>8,198}
End Statement

; the sources of the cases: s* are set to the value under test, z* are
; never assigned; the pointers point at variables of their own
!TestBatchInit
  Dim sa$(3),za$(3)
  fv.rec\n=0 : nf.rec\n=0 : pv.rec\n=0 : nq.rec\n=0
  tv.rec\n=0 : tv2.rec\n=0 : rr.rec\n=0
  Dim va.rec(3),na.rec(3)
  Dim List sl.rec(4)
  Dim List zl.rec(4)
  tn.box\n=0
  n1.node\s="" : n2.node\s=""
  *sp.rec=&pv : *zp.rec=&nq : *tp.rec=&tv2
  *p.rec=&rr
  n1\nx=&n2 : *np.node=&n1
  !Require{AddItem(sl()),"item"}
  !Require{AddItem(zl()),"none_item"}
!EndTestBatchInit

!TestCase{sources}                     ; global and field targets
  For k=1 To 3
    !value
    !setsrc
    sl()\s=v$
    !asg{g$,sl()\s,ex$,7}
    !asg{tv\s,sl()\s,ex$,17}
    !asg{tn\in\s,sl()\s,ex$,27}
    !asg{*tp\s,sl()\s,ex$,37}
    !asg{n1\nx\s,sl()\s,ex$,47}
    !allsrc{g$,0}
    !allsrc{tv\s,10}
    !allsrc{tn\in\s,20}
    !allsrc{*tp\s,30}
    !allsrc{n1\nx\s,40}
  Next
  !CheckEq{bad,0,"values"}
  ex$=""
  !asg{g$,zl()\s,ex$,57}
  !asg{tv\s,zl()\s,ex$,67}
  !asg{tn\in\s,zl()\s,ex$,77}
  !asg{*tp\s,zl()\s,ex$,87}
  !asg{n1\nx\s,zl()\s,ex$,97}
  !allnone{g$,50}
  !allnone{tv\s,60}
  !allnone{tn\in\s,70}
  !allnone{*tp\s,80}
  !allnone{n1\nx\s,90}
  !CheckEq{bad,0,"never_assigned"}
  ex$="" : !asg{g$,"",ex$,91}
  ex$="S" : !asg{tv\s,"S",ex$,92}
  ex$="0123456789ABCDEFGHIJ" : !asg{*tp\s,"0123456789ABCDEFGHIJ",ex$,93}
  ex$="odd" : !asg{tn\in\s,"odd",ex$,94}
  !CheckEq{bad,0,"literals"}
  !CheckStrEq{sv$,v$,"source_unchanged"}
!EndTestCase

!TestCase{procedure}                   ; local, Shared and parameter targets
  procedure_targets{"start"}
  !CheckEq{bad,0,"values"}
!EndTestCase

!TestCase{procedure_pointer}           ; a pointer in a path in a procedure
  gp.rec\s="0123456789"
  pointer_target{&gp,"ab","cd"}
  !CheckEq{bad,0,"target"}
  !CheckStrEq{gp\s,"qcd","target_value"}
  gp\s="PQ"
  pointer_operand{&gp,"ab"}
  !CheckEq{bad,0,"operand"}
  !CheckStrEq{gp\s,"PQ","operand_unchanged"}
  shared_operand{"y"}
  !CheckEq{bad,0,"shared"}
!EndTestCase

!TestCase{comma}                       ; the further targets of a comma list
  sv$="src" : sa$(1)="elem" : va(2)\s="fld"
  c1.two\a="lit",sv$,5,sa$(1)
  !CheckStrEq{c1\a,"lit","literal"}
  !CheckStrEq{c1\b,"src","variable"}
  !CheckEq{c1\n,5,"number_between"}
  !CheckStrEq{c1\c,"elem","element"}
  *c2.two=&c1
  *c2\a=va(2)\s,*c2\a,6,"last"      ; the second reads the first
  !CheckStrEq{c1\a,"fld","pointer_first"}
  !CheckStrEq{c1\b,"fld","pointer_second"}
  !CheckEq{c1\n,6,"pointer_number"}
  !CheckStrEq{c1\c,"last","pointer_last"}
  c1\a=sv$+"1",sv$+"2",7,sv$+sv$+"3"  ; joined: the first and the others
  !CheckStrEq{c1\a,"src1","joined_first"}
  !CheckStrEq{c1\b,"src2","joined_second"}
  !CheckStrEq{c1\c,"srcsrc3","joined_three"}
  c1\a=UCase$(sv$),sv$,8,UCase$(sv$)  ; a call beside a direct one
  !CheckStrEq{c1\a+c1\b+c1\c,"SRCsrcSRC","with_calls"}
  c1\a="" : c1\a=c1\b,zv$
  !CheckStrEq{c1\a,"src","from_field"}
  !CheckEq{Len(c1\b),0,"never_assigned"}
  comma_target{&c1,"x"}
  !CheckEq{bad,0,"procedure"}
!EndTestCase

!TestCase{new_targets}                 ; a target without memory yet
  sv$="source" : va(2)\s="element"
  n1$=sv$ : !CheckStrEq{n1$,"source","variable"}
  n2$="lit" : !CheckStrEq{n2$,"lit","literal"}
  n3$=za$(1) : !CheckEq{Len(n3$),0,"never_from_never"}
  nv.rec\s=va(2)\s : !CheckStrEq{nv\s,"element","field"}
  nw.rec\s=sv$+"x" : !CheckStrEq{nw\s,"sourcex","concat_field"}
  n4$=""+"" : !CheckEq{Len(n4$),0,"empty_parts"}
  n5$=zv$+za$(1) : !CheckEq{Len(n5$),0,"never_parts"}
!EndTestCase

!TestCase{self}                        ; the field itself through a pointer
  rr\s="itself" : ad=&rr\s
  *p\s=rr\s : !CheckStrEq{rr\s,"itself","from_variable"}
  !CheckEq{Len(rr\s),6,"from_variable_len"}
  rr\s=*p\s : !CheckStrEq{rr\s,"itself","to_variable"}
  !CheckEq{Len(rr\s),6,"to_variable_len"}
  *p\s=*p\s : !CheckStrEq{rr\s,"itself","both_pointer"}
  !CheckEq{&rr\s,ad,"memory_kept"}
!EndTestCase

!TestCase{concat}
  sv$="Ab" : b$="cde" : e$="" : sa$(1)="12" : va(2)\s="345"
  For k=1 To 2
    If k=1
      !cat{g$,sv$,b$,"Abcde",1}
      !cat{g$,"x",sv$,"xAb",2}
      !cat{g$,sv$,"x","Abx",3}
      !cat{g$,sa$(1),va(2)\s,"12345",4}
      !cat{g$,e$,b$,"cde",5}
      !cat{g$,sv$,e$,"Ab",6}
      !cat{g$,e$,e$,"",7}
      !cat{g$,zv$,"q",  "q",8}
      !cat{tv\s,sv$,b$,"Abcde",9}
      !cat{tv\s,sa$(1),va(2)\s,"12345",10}
      !cat{tn\in\s,"x",sv$,"xAb",11}
      !cat{*tp\s,sv$,b$,"Abcde",12}
      !cat{n1\nx\s,sv$,"x","Abx",13}
      !cat{g$,*sp\s,sl()\s,*sp\s+sl()\s,14}
    Else                               ; a result longer than the target
      sv$=String$("a",30) : b$=String$("b",31)
      !cat{g2$,sv$,b$,String$("a",30)+String$("b",31),21}
      !cat{tv\s,sv$,"x",String$("a",30)+"x",22}
      !cat{*tp\s,"x",b$,"x"+String$("b",31),23}
      !cat{tn\in\s,b$,sv$,String$("b",31)+String$("a",30),24}
    EndIf
  Next
  !CheckEq{bad,0,"values"}
  !CheckStrEq{sv$,String$("a",30),"first_unchanged"}
  !CheckStrEq{b$,String$("b",31),"second_unchanged"}
  !CheckStrEq{sa$(1),"12","element_unchanged"}
  !CheckStrEq{va(2)\s,"345","field_unchanged"}
!EndTestCase

!TestCase{named_operand}               ; the target is named as an operand
  a$="left" : b$="right"
  a$=a$+b$ : !CheckStrEq{a$,"leftright","first"}
  a$="left" : a$=b$+a$ : !CheckStrEq{a$,"rightleft","second"}
  a$="ab" : a$=a$+a$ : !CheckStrEq{a$,"abab","both"}
  a$="ab" : a$=b$+a$+b$ : !CheckStrEq{a$,"rightabright","three"}
  sa$(1)="12" : sa$(1)=sa$(1)+b$ : !CheckStrEq{sa$(1),"12right","element"}
!EndTestCase

; alias{target, first, second, value, number}: rr\s is set to "ab" before,
; x$ is the other part
Macro alias
  rr\s="ab"
  `1=`2+`3
  flag{differs{rr\s,`4},`5}
  flag{Len(rr\s)<>Len(`4),`5}
End Macro
Macro aliases
  !alias{*p\s,rr\s,x$,"ab"+x$,`1+1}
  !alias{*p\s,x$,rr\s,x$+"ab",`1+2}
  !alias{rr\s,*p\s,x$,"ab"+x$,`1+3}
  !alias{rr\s,x$,*p\s,x$+"ab",`1+4}
  !alias{*p\s,*p\s,x$,"ab"+x$,`1+5}
  !alias{*p\s,rr\s,rr\s,"abab",`1+6}
End Macro
; the same with a pointer field in the path (n1\nx is n2)
Macro nalias
  n2\s="ab"
  `1=`2+`3
  flag{differs{n2\s,`4},`5}
  flag{Len(n2\s)<>Len(`4),`5}
End Macro
Macro naliases
  !nalias{n1\nx\s,n2\s,x$,"ab"+x$,`1+1}
  !nalias{n1\nx\s,x$,n2\s,x$+"ab",`1+2}
  !nalias{n2\s,n1\nx\s,x$,"ab"+x$,`1+3}
  !nalias{n2\s,x$,n1\nx\s,x$+"ab",`1+4}
  !nalias{*np\nx\s,n2\s,x$,"ab"+x$,`1+5}
  !nalias{n2\s,*np\nx\s,*np\nx\s,"abab",`1+6}
End Macro

!TestCase{alias_fits}                  ; the result fits the old memory
  rr\s=String$("m",40) : n2\s=String$("m",40)
  x$="X"
  !aliases{100}
  !naliases{110}
  x$=""
  !aliases{120}
  !naliases{130}
  !CheckEq{bad,0,"values"}
!EndTestCase

!TestCase{alias_grows}                 ; the result does not fit
  x$=String$("y",100)
  !aliases{200}
  x$=String$("y",300)
  !naliases{210}
  !CheckEq{bad,0,"values"}
!EndTestCase

!TestCase{no_memory_lost}
  a$=String$("a",30) : b$=String$("b",30)
  *p\s=a$+b$                           ; the first pass
  *tp\s=a$+b$ : rr\s="ab" : *p\s=rr\s+a$
  m0=AvailMem_(0)
  For i=1 To 1000
    *p\s=a$+b$
  Next
  m1=AvailMem_(0)
  !CheckStrEq{rr\s,a$+b$,"value"}
  !Check{m0-m1<4000,"memory"}
  For i=1 To 1000
    rr\s="ab" : *p\s=rr\s+a$
  Next
  m2=AvailMem_(0)
  !CheckStrEq{rr\s,"ab"+a$,"operand_value"}
  !Check{m1-m2<4000,"memory_operand"}
!EndTestCase
