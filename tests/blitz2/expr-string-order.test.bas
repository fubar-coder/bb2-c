; expr-string-order - the order of the operands of a string comparison where
; one of them calls a Function of the program or moves a List's current
; element (change string-direct-paths, specs/compiler/fast-paths): a left
; operand is what it was before the call of the right one, a right operand
; what it is after the call of the left one, an index and the current
; element of a List are evaluated in their place.  The same for the other
; calls that can write a variable: an AmigaOS call, and a library function
; that takes a variable by its address (FileRequest$ needs a user: compiled
; behind "If never" and not run, its code is compared with the previous
; commit's).
DEFTYPE .l
NEWTYPE .rec
  n.w
  s$
End NEWTYPE

!TestBatchInit
  Dim sa$(6)
  Dim va.rec(6)
  Dim List sl.rec(4)
  Dim List nl.rec(4)
  fv.rec\n=0 : pv.rec\n=0
  *sp.rec=&pv
  n=1
  !Require{AddItem(sl()),"item"}
  !Require{AddItem(nl()),"first_item"}
  !Require{AddItem(nl()),"second_item"}
!EndTestBatchInit

; every source holds "ab"; chg$ gives "ab" too and sets every source to a
; long string (which moves its memory), so a comparison that reads the
; source behind the call is not equal
Statement fresh{}
  Shared a$,sa$(),fv,va(),pv,sl(),n
  n=1
  a$="ab" : sa$(1)="ab" : sa$(2)="zz" : fv\s="ab" : va(1)\s="ab" : va(2)\s="zz"
  pv\s="ab" : sl()\s="ab"
End Statement
Function$ chg{}
  Shared a$,sa$(),fv,va(),pv,sl()
  l$=String$("x",300)
  a$=l$ : sa$(1)=l$ : fv\s=l$ : va(1)\s=l$ : pv\s=l$ : sl()\s=l$
  Function Return "ab"
End Function
; idx: changes every source like chg$ and gives the index 3, whose
; elements hold "ab"
Function.l idx{}
  Shared sa$(),va()
  c$=chg{}
  sa$(3)=c$ : va(3)\s=c$
  Function Return 3
End Function
; bump: the index of the second element; the first index n is changed
Function.l bump{}
  Shared n
  n=2
  Function Return 1
End Function

!TestCase{var_left}
  fresh{} : r=(a$=chg{}) : !CheckEq{r,-1,"equal"}
  !CheckEq{Len(a$),300,"changed"}
  fresh{} : r=(a$<>chg{}) : !CheckEq{r,0,"unequal"}
  fresh{} : r=(a$<=chg{}) : !CheckEq{r,-1,"at_most"}
  fresh{} : r=(a$>chg{}) : !CheckEq{r,0,"greater"}
  fresh{} : c=0
  If a$=chg{}
    c=1
  EndIf
  !CheckEq{c,1,"if"}
  fresh{} : c=0
  While a$=chg{}
    c=c+1
  Wend
  !CheckEq{c,1,"while"}
  fresh{} : c=0
  Repeat
    c=c+1
  Until a$=chg{} OR c=3
  !CheckEq{c,1,"until"}
!EndTestCase

!TestCase{var_right}
  fresh{} : r=(chg{}=a$) : !CheckEq{r,0,"changed"}
  fresh{} : r=(chg{}<a$) : !CheckEq{r,-1,"less"}
  fresh{} : c=1
  If chg{}=a$
    c=0
  EndIf
  !CheckEq{c,1,"if"}
!EndTestCase

!TestCase{element_left}
  fresh{} : r=(sa$(n)=chg{}) : !CheckEq{r,-1,"equal"}
  !CheckEq{Len(sa$(n)),300,"changed"}
  fresh{} : r=(sa$(n)<>chg{}) : !CheckEq{r,0,"unequal"}
  fresh{} : r=(sa$(n)<=chg{}) : !CheckEq{r,-1,"at_most"}
  fresh{} : r=(sa$(n)>chg{}) : !CheckEq{r,0,"greater"}
  fresh{} : c=0
  If sa$(n)=chg{}
    c=1
  EndIf
  !CheckEq{c,1,"if"}
  fresh{} : c=0
  While sa$(n)=chg{}
    c=c+1
  Wend
  !CheckEq{c,1,"while"}
  fresh{} : c=0
  Repeat
    c=c+1
  Until sa$(n)=chg{} OR c=3
  !CheckEq{c,1,"until"}
!EndTestCase

!TestCase{element_right}
  fresh{} : r=(chg{}=sa$(n)) : !CheckEq{r,0,"changed"}
  fresh{} : r=(chg{}<sa$(n)) : !CheckEq{r,-1,"less"}
  fresh{} : c=1
  If chg{}=sa$(n)
    c=0
  EndIf
  !CheckEq{c,1,"if"}
!EndTestCase

!TestCase{field_left}
  fresh{} : r=(fv\s=chg{}) : !CheckEq{r,-1,"equal"}
  !CheckEq{Len(fv\s),300,"changed"}
  fresh{} : r=(fv\s<>chg{}) : !CheckEq{r,0,"unequal"}
  fresh{} : r=(fv\s<=chg{}) : !CheckEq{r,-1,"at_most"}
  fresh{} : r=(fv\s>chg{}) : !CheckEq{r,0,"greater"}
  fresh{} : c=0
  If fv\s=chg{}
    c=1
  EndIf
  !CheckEq{c,1,"if"}
  fresh{} : c=0
  While fv\s=chg{}
    c=c+1
  Wend
  !CheckEq{c,1,"while"}
  fresh{} : c=0
  Repeat
    c=c+1
  Until fv\s=chg{} OR c=3
  !CheckEq{c,1,"until"}
!EndTestCase

!TestCase{field_right}
  fresh{} : r=(chg{}=fv\s) : !CheckEq{r,0,"changed"}
  fresh{} : r=(chg{}<fv\s) : !CheckEq{r,-1,"less"}
  fresh{} : c=1
  If chg{}=fv\s
    c=0
  EndIf
  !CheckEq{c,1,"if"}
!EndTestCase

!TestCase{arrayfield_left}
  fresh{} : r=(va(n)\s=chg{}) : !CheckEq{r,-1,"equal"}
  !CheckEq{Len(va(n)\s),300,"changed"}
  fresh{} : r=(va(n)\s<>chg{}) : !CheckEq{r,0,"unequal"}
  fresh{} : r=(va(n)\s<=chg{}) : !CheckEq{r,-1,"at_most"}
  fresh{} : r=(va(n)\s>chg{}) : !CheckEq{r,0,"greater"}
  fresh{} : c=0
  If va(n)\s=chg{}
    c=1
  EndIf
  !CheckEq{c,1,"if"}
  fresh{} : c=0
  While va(n)\s=chg{}
    c=c+1
  Wend
  !CheckEq{c,1,"while"}
  fresh{} : c=0
  Repeat
    c=c+1
  Until va(n)\s=chg{} OR c=3
  !CheckEq{c,1,"until"}
!EndTestCase

!TestCase{arrayfield_right}
  fresh{} : r=(chg{}=va(n)\s) : !CheckEq{r,0,"changed"}
  fresh{} : r=(chg{}<va(n)\s) : !CheckEq{r,-1,"less"}
  fresh{} : c=1
  If chg{}=va(n)\s
    c=0
  EndIf
  !CheckEq{c,1,"if"}
!EndTestCase

!TestCase{pointer_left}
  fresh{} : r=(*sp\s=chg{}) : !CheckEq{r,-1,"equal"}
  !CheckEq{Len(*sp\s),300,"changed"}
  fresh{} : r=(*sp\s<>chg{}) : !CheckEq{r,0,"unequal"}
  fresh{} : r=(*sp\s<=chg{}) : !CheckEq{r,-1,"at_most"}
  fresh{} : r=(*sp\s>chg{}) : !CheckEq{r,0,"greater"}
  fresh{} : c=0
  If *sp\s=chg{}
    c=1
  EndIf
  !CheckEq{c,1,"if"}
  fresh{} : c=0
  While *sp\s=chg{}
    c=c+1
  Wend
  !CheckEq{c,1,"while"}
  fresh{} : c=0
  Repeat
    c=c+1
  Until *sp\s=chg{} OR c=3
  !CheckEq{c,1,"until"}
!EndTestCase

!TestCase{pointer_right}
  fresh{} : r=(chg{}=*sp\s) : !CheckEq{r,0,"changed"}
  fresh{} : r=(chg{}<*sp\s) : !CheckEq{r,-1,"less"}
  fresh{} : c=1
  If chg{}=*sp\s
    c=0
  EndIf
  !CheckEq{c,1,"if"}
!EndTestCase

!TestCase{list_left}
  fresh{} : r=(sl()\s=chg{}) : !CheckEq{r,-1,"equal"}
  !CheckEq{Len(sl()\s),300,"changed"}
  fresh{} : r=(sl()\s<>chg{}) : !CheckEq{r,0,"unequal"}
  fresh{} : r=(sl()\s<=chg{}) : !CheckEq{r,-1,"at_most"}
  fresh{} : r=(sl()\s>chg{}) : !CheckEq{r,0,"greater"}
  fresh{} : c=0
  If sl()\s=chg{}
    c=1
  EndIf
  !CheckEq{c,1,"if"}
  fresh{} : c=0
  While sl()\s=chg{}
    c=c+1
  Wend
  !CheckEq{c,1,"while"}
  fresh{} : c=0
  Repeat
    c=c+1
  Until sl()\s=chg{} OR c=3
  !CheckEq{c,1,"until"}
!EndTestCase

!TestCase{list_right}
  fresh{} : r=(chg{}=sl()\s) : !CheckEq{r,0,"changed"}
  fresh{} : r=(chg{}<sl()\s) : !CheckEq{r,-1,"less"}
  fresh{} : c=1
  If chg{}=sl()\s
    c=0
  EndIf
  !CheckEq{c,1,"if"}
!EndTestCase

; the index counts as part of its operand: an index that calls a Function
; which changes the left operand
!TestCase{index_call}
  fresh{} : r=(a$=sa$(idx{})) : !CheckEq{r,-1,"element"}
  fresh{} : r=(a$=va(idx{})\s) : !CheckEq{r,-1,"arrayfield"}
  fresh{} : r=(fv\s=sa$(idx{})) : !CheckEq{r,-1,"field"}
  fresh{} : r=(*sp\s=sa$(idx{})) : !CheckEq{r,-1,"pointer"}
  fresh{} : r=(sa$(idx{})=a$) : !CheckEq{r,0,"left_index"}
  fresh{} : r=(va(idx{})\s=*sp\s) : !CheckEq{r,0,"left_index_field"}
  fresh{} : r=(sa$(idx{})="ab") : !CheckEq{r,-1,"literal"}
!EndTestCase

; an index is evaluated in its place: the left one before a Function in the
; right operand changes it
!TestCase{index_order}
  fresh{} : sa$(2)="ab" : sa$(1)="ab"
  sa$(2)="zz" : r=(sa$(n)=sa$(bump{})) : !CheckEq{r,-1,"element"}
  !CheckEq{n,2,"index_changed"}
  fresh{} : r=(va(n)\s=va(bump{})\s) : !CheckEq{r,-1,"arrayfield"}
  fresh{} : r=(sa$(n)>va(bump{})\s) : !CheckEq{r,0,"not_greater"}
  fresh{} : r=(sa$(bump{})=sa$(n)) : !CheckEq{r,0,"right_after"}
!EndTestCase

; the element before NextItem on the left, the one behind it on the right
Statement items{first$,second$}
  Shared nl()
  ResetList nl()
  If NextItem(nl()) Then nl()\s=first$
  If NextItem(nl()) Then nl()\s=second$
  ResetList nl()
  If NextItem(nl()) Then Statement Return
End Statement

!TestCase{next_item}
  items{"-1","x"} : r=(nl()\s=Str$(NextItem(nl()))) : !CheckEq{r,-1,"before"}
  !CheckStrEq{nl()\s,"x","moved"}
  items{"x","-1"} : r=(nl()\s=Str$(NextItem(nl()))) : !CheckEq{r,0,"before_other"}
  items{"x","-1"} : r=(Str$(NextItem(nl()))=nl()\s) : !CheckEq{r,-1,"behind"}
  items{"-1","x"} : r=(Str$(NextItem(nl()))=nl()\s) : !CheckEq{r,0,"behind_other"}
  items{"-1","x"} : c=0
  If nl()\s=Str$(NextItem(nl()))
    c=1
  EndIf
  !CheckEq{c,1,"if_before"}
  items{"x","-1"} : c=0
  If Str$(NextItem(nl()))=nl()\s
    c=1
  EndIf
  !CheckEq{c,1,"if_behind"}
!EndTestCase

; an AmigaOS call that writes into the characters of an operand: CopyMem_
; returns a value of no meaning, which AND 0 makes 0
!TestCase{os_call}
  z$=Str$(0) : x$=Right$("zzzz",Len(z$)) : l=Len(z$)
  a$=z$ : r=(a$=Str$(CopyMem_(&x$,&a$,l) AND 0)) : !CheckEq{r,-1,"var_left"}
  !CheckStrEq{a$,x$,"var_written"}
  a$=z$ : r=(Str$(CopyMem_(&x$,&a$,l) AND 0)=a$) : !CheckEq{r,0,"var_right"}
  a$=z$ : c=0
  If a$=Str$(CopyMem_(&x$,&a$,l) AND 0) Then c=1
  !CheckEq{c,1,"var_if"}
  sa$(1)=z$ : r=(sa$(1)=Str$(CopyMem_(&x$,&sa$(1),l) AND 0)) : !CheckEq{r,-1,"element_left"}
  !CheckStrEq{sa$(1),x$,"element_written"}
  sa$(1)=z$ : r=(Str$(CopyMem_(&x$,&sa$(1),l) AND 0)=sa$(1)) : !CheckEq{r,0,"element_right"}
  fv\s=z$ : r=(fv\s=Str$(CopyMem_(&x$,&fv\s,l) AND 0)) : !CheckEq{r,-1,"field_left"}
  fv\s=z$ : r=(Str$(CopyMem_(&x$,&fv\s,l) AND 0)=fv\s) : !CheckEq{r,0,"field_right"}
!EndTestCase

!TestCase{var_address}
  MaxLen pa$=192 : MaxLen fi$=192
  pa$="ab" : r=7
  If never=1 Then r=(pa$=FileRequest$("title",pa$,fi$))
  If never=1 Then r=(FileRequest$("title",pa$,fi$)=pa$)
  If never=1 Then r=(pa$=UCase$(FileRequest$("title",pa$,fi$)))
  !CheckEq{r,7,"compiled"}
!EndTestCase
