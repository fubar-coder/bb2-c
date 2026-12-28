; expr-string-copied - the comparisons of strings that keep the code of the
; string work area (change string-direct-paths, design 2a): both operands
; are evaluated there, because neither is read without a call, or because
; the right one holds a call that can write a variable (a Function of the
; program, AmigaOS, a library function that takes a variable by its address
; or a whole array or List), at any depth.  No other comparison is in this
; file, so that its executable can be compared with one of a compiler
; without the direct comparisons.
; Correct: every case gives the values of its checks.
DEFTYPE .l
NEWTYPE .rec
  n.w
  s$
End NEWTYPE
!TestBatchInit
  Dim sa$(4)
  Dim List ll.rec(3)
  a$="ab" : sa$(1)="ab" : i=1
  !Require{AddItem(ll()),"first"}
  ll()\s="-1"
  !Require{AddItem(ll()),"second"}
  ll()\s="x"
!EndTestBatchInit
Function$ gives{}
  Shared a$,sa$()
  a$=String$("x",300) : sa$(1)=a$
  Function Return "ab"
End Function
!TestCase{by_function}
  r=(a$=gives{}) : !CheckEq{r,-1,"var"}
  a$="ab" : sa$(1)="ab"
  r=(sa$(i)=gives{}) : !CheckEq{r,-1,"element"}
  a$="ab" : sa$(1)="ab"
  r=(a$<=LCase$(Left$(gives{},2))) : !CheckEq{r,-1,"nested"}
  a$="ab" : sa$(1)="ab"
!EndTestCase
!TestCase{list_moved}
  ResetList ll() : r=NextItem(ll())
  r=(ll()\s=Str$(NextItem(ll()))) : !CheckEq{r,-1,"before"}
!EndTestCase
!TestCase{os_call}
  z$=Str$(0) : x$=Right$("zzzz",Len(z$))
  r=(z$=Str$(CopyMem_(&x$,&z$,Len(x$)) AND 0)) : !CheckEq{r,-1,"var"}
!EndTestCase
!TestCase{both_evaluated}
  r=(UCase$(a$)=UCase$(sa$(1))) : !CheckEq{r,-1,"calls"}
  r=(a$+"c">a$+"b") : !CheckEq{r,-1,"joined"}
  If a$+a$=a$+sa$(1) Then r=5
  !CheckEq{r,5,"if"}
!EndTestCase
!TestCase{var_address}
  MaxLen pa$=192 : MaxLen fi$=192
  r=7
  If never=1 Then r=(pa$=FileRequest$("title",pa$,fi$))
  !CheckEq{r,7,"compiled"}
!EndTestCase
