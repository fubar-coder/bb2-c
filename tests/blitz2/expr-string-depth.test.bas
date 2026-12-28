; expr-string-depth - a comparison of strings read in their own memory at
; every register it can be compiled to, d0 to d6 (change
; string-direct-paths, design 2d): both operands read directly, the left or
; the right one evaluated into the work area (UCase$), where the operand
; beside it is a variable, a literal, an array element, a field through a
; pointer and the current element of a List.  At d6 the right operand is
; evaluated with d6 saved on the stack.  The same inside a string
; expression, whose own characters are in the work area, and the values of
; the enclosing expression behind a comparison.
; Two evaluated operands at d6 are #1457 (bug-orig compiler-strcmp-d6).
DEFTYPE .l
NEWTYPE .rec
  n.w
  s$
End NEWTYPE

!TestBatchInit
  Dim sa$(6)
  Dim List ll.rec(3)
  pv.rec\n=0
  *sp.rec=&pv
  a$="AB" : b$="AB" : c$="AC" : la$="ab" : lc$="ac"
  sa$(1)="AB" : sa$(2)="AC" : pv\s="AB"
  i=1 : j=2
  !Require{AddItem(ll()),"item"}
  ll()\s="AB"
  bad=0
!EndTestBatchInit

; check{value, base, expected, number}: a failed comparison noted
Statement check{v,o,e,id}
  Shared bad
  If v<>o+e Then bad=id
End Statement
Statement checks{v$,o,e,id}
  Shared bad
  If v$<>"<"+Str$(o+e)+">" Then bad=id
End Statement
; at{comparison, its value, number}: at d0 to d6, plain and in a string
Macro at
  check{(`1),0,`2,`3}
  r=1+(`1) : check{r,1,`2,`3+1}
  r=1+(2+(`1)) : check{r,3,`2,`3+2}
  r=1+(2+(3+(`1))) : check{r,6,`2,`3+3}
  r=1+(2+(3+(4+(`1)))) : check{r,10,`2,`3+4}
  r=1+(2+(3+(4+(5+(`1))))) : check{r,15,`2,`3+5}
  r=1+(2+(3+(4+(5+(6+(`1)))))) : check{r,21,`2,`3+6}
  t$="<"+Str$(`1)+">" : checks{t$,0,`2,`3+10}
  t$="<"+Str$(1+(2+(3+(`1))))+">" : checks{t$,6,`2,`3+13}
  t$="<"+Str$(1+(2+(3+(4+(5+(6+(`1)))))))+">" : checks{t$,21,`2,`3+16}
End Macro

!TestCase{var_direct}
  bad=0
  !at{a$=b$,-1,100}
  !at{a$=sa$(i),-1,200}
  !at{a$=*sp\s,-1,300}
  !at{a$<c$,-1,400}
  !at{a$>c$,0,500}
  !at{a$<"AC",-1,600}
  !at{a$>"AC",0,700}
  !at{a$<sa$(j),-1,800}
  !at{a$>sa$(j),0,900}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{var_right_evaluated}
  bad=0
  !at{a$=UCase$(la$),-1,100}
  !at{a$=UCase$(lc$),0,200}
  !at{a$<>UCase$(la$),0,300}
  !at{a$<>UCase$(lc$),-1,400}
  !at{a$<UCase$(la$),0,500}
  !at{a$<UCase$(lc$),-1,600}
  !at{a$<=UCase$(la$),-1,700}
  !at{a$<=UCase$(lc$),-1,800}
  !at{a$>UCase$(la$),0,900}
  !at{a$>UCase$(lc$),0,1000}
  !at{a$>=UCase$(la$),-1,1100}
  !at{a$>=UCase$(lc$),0,1200}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{var_left_evaluated}
  bad=0
  !at{UCase$(la$)=a$,-1,100}
  !at{UCase$(lc$)=a$,0,200}
  !at{UCase$(la$)<>a$,0,300}
  !at{UCase$(lc$)<>a$,-1,400}
  !at{UCase$(la$)<a$,0,500}
  !at{UCase$(lc$)<a$,0,600}
  !at{UCase$(la$)<=a$,-1,700}
  !at{UCase$(lc$)<=a$,0,800}
  !at{UCase$(la$)>a$,0,900}
  !at{UCase$(lc$)>a$,-1,1000}
  !at{UCase$(la$)>=a$,-1,1100}
  !at{UCase$(lc$)>=a$,-1,1200}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{literal_direct}
  bad=0
  !at{"AB"=b$,-1,100}
  !at{"AB"=sa$(i),-1,200}
  !at{"AB"=*sp\s,-1,300}
  !at{"AB"<c$,-1,400}
  !at{"AB">c$,0,500}
  !at{"AB"<"AC",-1,600}
  !at{"AB">"AC",0,700}
  !at{"AB"<sa$(j),-1,800}
  !at{"AB">sa$(j),0,900}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{literal_right_evaluated}
  bad=0
  !at{"AB"=UCase$(la$),-1,100}
  !at{"AB"=UCase$(lc$),0,200}
  !at{"AB"<>UCase$(la$),0,300}
  !at{"AB"<>UCase$(lc$),-1,400}
  !at{"AB"<UCase$(la$),0,500}
  !at{"AB"<UCase$(lc$),-1,600}
  !at{"AB"<=UCase$(la$),-1,700}
  !at{"AB"<=UCase$(lc$),-1,800}
  !at{"AB">UCase$(la$),0,900}
  !at{"AB">UCase$(lc$),0,1000}
  !at{"AB">=UCase$(la$),-1,1100}
  !at{"AB">=UCase$(lc$),0,1200}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{literal_left_evaluated}
  bad=0
  !at{UCase$(la$)="AB",-1,100}
  !at{UCase$(lc$)="AB",0,200}
  !at{UCase$(la$)<>"AB",0,300}
  !at{UCase$(lc$)<>"AB",-1,400}
  !at{UCase$(la$)<"AB",0,500}
  !at{UCase$(lc$)<"AB",0,600}
  !at{UCase$(la$)<="AB",-1,700}
  !at{UCase$(lc$)<="AB",0,800}
  !at{UCase$(la$)>"AB",0,900}
  !at{UCase$(lc$)>"AB",-1,1000}
  !at{UCase$(la$)>="AB",-1,1100}
  !at{UCase$(lc$)>="AB",-1,1200}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{element_direct}
  bad=0
  !at{sa$(i)=b$,-1,100}
  !at{sa$(i)=sa$(i),-1,200}
  !at{sa$(i)=*sp\s,-1,300}
  !at{sa$(i)<c$,-1,400}
  !at{sa$(i)>c$,0,500}
  !at{sa$(i)<"AC",-1,600}
  !at{sa$(i)>"AC",0,700}
  !at{sa$(i)<sa$(j),-1,800}
  !at{sa$(i)>sa$(j),0,900}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{element_right_evaluated}
  bad=0
  !at{sa$(i)=UCase$(la$),-1,100}
  !at{sa$(i)=UCase$(lc$),0,200}
  !at{sa$(i)<>UCase$(la$),0,300}
  !at{sa$(i)<>UCase$(lc$),-1,400}
  !at{sa$(i)<UCase$(la$),0,500}
  !at{sa$(i)<UCase$(lc$),-1,600}
  !at{sa$(i)<=UCase$(la$),-1,700}
  !at{sa$(i)<=UCase$(lc$),-1,800}
  !at{sa$(i)>UCase$(la$),0,900}
  !at{sa$(i)>UCase$(lc$),0,1000}
  !at{sa$(i)>=UCase$(la$),-1,1100}
  !at{sa$(i)>=UCase$(lc$),0,1200}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{element_left_evaluated}
  bad=0
  !at{UCase$(la$)=sa$(i),-1,100}
  !at{UCase$(lc$)=sa$(i),0,200}
  !at{UCase$(la$)<>sa$(i),0,300}
  !at{UCase$(lc$)<>sa$(i),-1,400}
  !at{UCase$(la$)<sa$(i),0,500}
  !at{UCase$(lc$)<sa$(i),0,600}
  !at{UCase$(la$)<=sa$(i),-1,700}
  !at{UCase$(lc$)<=sa$(i),0,800}
  !at{UCase$(la$)>sa$(i),0,900}
  !at{UCase$(lc$)>sa$(i),-1,1000}
  !at{UCase$(la$)>=sa$(i),-1,1100}
  !at{UCase$(lc$)>=sa$(i),-1,1200}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{pointer_direct}
  bad=0
  !at{*sp\s=b$,-1,100}
  !at{*sp\s=sa$(i),-1,200}
  !at{*sp\s=*sp\s,-1,300}
  !at{*sp\s<c$,-1,400}
  !at{*sp\s>c$,0,500}
  !at{*sp\s<"AC",-1,600}
  !at{*sp\s>"AC",0,700}
  !at{*sp\s<sa$(j),-1,800}
  !at{*sp\s>sa$(j),0,900}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{pointer_right_evaluated}
  bad=0
  !at{*sp\s=UCase$(la$),-1,100}
  !at{*sp\s=UCase$(lc$),0,200}
  !at{*sp\s<>UCase$(la$),0,300}
  !at{*sp\s<>UCase$(lc$),-1,400}
  !at{*sp\s<UCase$(la$),0,500}
  !at{*sp\s<UCase$(lc$),-1,600}
  !at{*sp\s<=UCase$(la$),-1,700}
  !at{*sp\s<=UCase$(lc$),-1,800}
  !at{*sp\s>UCase$(la$),0,900}
  !at{*sp\s>UCase$(lc$),0,1000}
  !at{*sp\s>=UCase$(la$),-1,1100}
  !at{*sp\s>=UCase$(lc$),0,1200}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{pointer_left_evaluated}
  bad=0
  !at{UCase$(la$)=*sp\s,-1,100}
  !at{UCase$(lc$)=*sp\s,0,200}
  !at{UCase$(la$)<>*sp\s,0,300}
  !at{UCase$(lc$)<>*sp\s,-1,400}
  !at{UCase$(la$)<*sp\s,0,500}
  !at{UCase$(lc$)<*sp\s,0,600}
  !at{UCase$(la$)<=*sp\s,-1,700}
  !at{UCase$(lc$)<=*sp\s,0,800}
  !at{UCase$(la$)>*sp\s,0,900}
  !at{UCase$(lc$)>*sp\s,-1,1000}
  !at{UCase$(la$)>=*sp\s,-1,1100}
  !at{UCase$(lc$)>=*sp\s,-1,1200}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{list_direct}
  bad=0
  !at{ll()\s=b$,-1,100}
  !at{ll()\s=sa$(i),-1,200}
  !at{ll()\s=*sp\s,-1,300}
  !at{ll()\s<c$,-1,400}
  !at{ll()\s>c$,0,500}
  !at{ll()\s<"AC",-1,600}
  !at{ll()\s>"AC",0,700}
  !at{ll()\s<sa$(j),-1,800}
  !at{ll()\s>sa$(j),0,900}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{list_right_evaluated}
  bad=0
  !at{ll()\s=UCase$(la$),-1,100}
  !at{ll()\s=UCase$(lc$),0,200}
  !at{ll()\s<>UCase$(la$),0,300}
  !at{ll()\s<>UCase$(lc$),-1,400}
  !at{ll()\s<UCase$(la$),0,500}
  !at{ll()\s<UCase$(lc$),-1,600}
  !at{ll()\s<=UCase$(la$),-1,700}
  !at{ll()\s<=UCase$(lc$),-1,800}
  !at{ll()\s>UCase$(la$),0,900}
  !at{ll()\s>UCase$(lc$),0,1000}
  !at{ll()\s>=UCase$(la$),-1,1100}
  !at{ll()\s>=UCase$(lc$),0,1200}
  !CheckEq{bad,0,"failed"}
!EndTestCase

!TestCase{list_left_evaluated}
  bad=0
  !at{UCase$(la$)=ll()\s,-1,100}
  !at{UCase$(lc$)=ll()\s,0,200}
  !at{UCase$(la$)<>ll()\s,0,300}
  !at{UCase$(lc$)<>ll()\s,-1,400}
  !at{UCase$(la$)<ll()\s,0,500}
  !at{UCase$(lc$)<ll()\s,0,600}
  !at{UCase$(la$)<=ll()\s,-1,700}
  !at{UCase$(lc$)<=ll()\s,0,800}
  !at{UCase$(la$)>ll()\s,0,900}
  !at{UCase$(lc$)>ll()\s,-1,1000}
  !at{UCase$(la$)>=ll()\s,-1,1100}
  !at{UCase$(lc$)>=ll()\s,-1,1200}
  !CheckEq{bad,0,"failed"}
!EndTestCase

; the values of the enclosing expression in the registers below, in a
; Quick or 48.16 expression (a comparison one register higher) and as an
; argument
Function.l plus{x,y}
  Function Return x+y
End Function
!TestCase{values}
  q.q=1.5 : w=7 : x=100000
  r=w+x*(a$=b$) : !CheckEq{r,-99993,"product"}
  r=(w+x)-((a$<c$)*x) : !CheckEq{r,200007,"nested"}
  r=(w+(x+(a$=UCase$(la$)))) : !CheckEq{r,100006,"evaluated"}
  r=(x*q)+((a$=b$)*x) : !CheckEq{r,50000,"wide"}
  r=(x*q)+(1+(2+(3+(sa$(i)=UCase$(la$))))) : !CheckEq{r,150005,"wide_nested"}
  r=(a$=b$)+(a$<c$)+(c$>a$) : !CheckEq{r,-3,"sum"}
  r=(a$=b$) AND (sa$(j)=c$) AND NOT (a$=c$) : !CheckEq{r,-1,"logic"}
  r=plus{plus{1,2+(a$=b$)},3+(a$=UCase$(la$))} : !CheckEq{r,4,"arguments"}
  sa$(2+(a$=b$))="x" : !CheckStrEq{sa$(1),"x","index"}
  sa$(1)="AB"
!EndTestCase

; the empty string, a string never assigned, a NUL and a string that is a
; prefix of the other one
!TestCase{edge}
  e$="" : z$="A"+Chr$(0)+"B" : y$="A"
  r=(e$="") : !CheckEq{r,-1,"empty"}
  r=(nv$="") : !CheckEq{r,-1,"never"}
  r=(""=nw$) : !CheckEq{r,-1,"never_right"}
  r=(nx$=ny$) : !CheckEq{r,-1,"never_both"}
  r=(nv$<a$) : !CheckEq{r,-1,"never_less"}
  r=(nv$=UCase$(e$)) : !CheckEq{r,-1,"never_evaluated"}
  r=(UCase$(la$)>nv$) : !CheckEq{r,-1,"evaluated_never"}
  r=("AB"="AB") : !CheckEq{r,-1,"literals"}
  r=("AB"<"AA") : !CheckEq{r,0,"literals_less"}
  r=(z$=y$) : !CheckEq{r,0,"nul"}
  r=(z$>y$) : !CheckEq{r,-1,"nul_greater"}
  r=((a$)=(b$)) : !CheckEq{r,-1,"brackets"}
  r=(a$+b$="ABAB") : !CheckEq{r,-1,"joined_left"}
  r=("ABAB"=a$+b$) : !CheckEq{r,-1,"joined_right"}
  r=(a$+b$=b$+a$) : !CheckEq{r,-1,"joined_both"}
!EndTestCase

; the locals of a Function and its string parameters
Function.l locals{p$}
  Shared a$
  v$=p$
  Function Return (v$=p$)+(a$=v$)*2+(p$="AB")*4+(v$=UCase$(p$))*8+(UCase$(v$)<p$)
End Function
!TestCase{locals}
  !CheckEq{locals{"AB"},-15,"equal"}
  !CheckEq{locals{"ab"},-2,"unequal"}
!EndTestCase

; a comparison read in its own memory inside an expression whose string is
; copied: a Function's parameter, an index
Function$ letter{n.w}
Function Return Chr$(66+n)
End Function
!TestCase{nested}
  Dim ne$(2)
  x$="abc":a$="q":b$="q"
  ne$(0)="zero":ne$(1)="one"
  r$=x$+letter{(a$=b$)}
  !CheckStrEq{r$,"abcA","parameter"}
  r$=x$+ne$((a$=b$)&1)+x$
  !CheckStrEq{r$,"abconeabc","index"}
  r$=x$+ne$((a$=x$)&1)
  !CheckStrEq{r$,"abczero","index_two_parts"}
  ne$((a$=b$)&1)=x$
  !CheckStrEq{ne$(1),"abc","target_index"}
!EndTestCase
