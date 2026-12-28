; expr-string-select - a string Select whose Cases are strings read without
; a call (a literal, a variable, an array element, a field, through a
; pointer, of a NewType array element and of a List element) and a
; Function, with bodies and a Function that assign to the Select's variable
; (change string-direct-paths, specs/compiler/fast-paths).  The Select's
; string is what it was at the Select.  hit: a digit per body that ran.
DEFTYPE .l
NEWTYPE .rec
  n.w
  s$
End NEWTYPE

!TestBatchInit
  Dim c$(4)
  Dim va.rec(4)
  Dim List sl.rec(4)
  fv.rec\n=0 : pv.rec\n=0
  *sp.rec=&pv
  i2=2
  !Require{AddItem(sl()),"item"}
!EndTestBatchInit

; fcase$: assigns the Select's variable and gives "eff"
Function$ fcase{}
  Shared a$,calls
  calls=calls+1
  a$="bee"
  Function Return "eff"
End Function
; sources: the values of the Cases, each with a character of its own
Statement sources{}
  Shared b$,c$(),fv,pv,va(),sl()
  b$="bee" : c$(2)="cee" : fv\s="vee" : pv\s="pee"
  va(2)\s="a"+Chr$(200) : sl()\s="ell"
End Statement
; run{subject}: the body that runs, every body assigns to a$
Function.l run{v$}
  Shared a$,b$,c$(),fv,pv,*sp,va(),sl(),i2
  sources{}
  a$=v$
  hit=0
  Select a$
    Case "x" : hit=hit*10+1 : a$="bee"
    Case b$ : hit=hit*10+2 : a$="cee"
    Case c$(i2) : hit=hit*10+3 : a$="vee"
    Case fv\s : hit=hit*10+4 : a$="pee"
    Case *sp\s : hit=hit*10+5 : a$="ell"
    Case va(i2)\s : hit=hit*10+6 : a$="x"
    Case sl()\s : hit=hit*10+7 : a$="eff"
    Case fcase{} : hit=hit*10+8 : a$="x"
    Default : hit=hit*10+9 : a$="x"
  End Select
  Function Return hit
End Function

!TestCase{cases}
  !CheckEq{run{"x"},1,"literal"}
  !CheckStrEq{a$,"bee","literal_assigned"}
  !CheckEq{run{"bee"},2,"variable"}
  !CheckStrEq{a$,"cee","variable_assigned"}
  !CheckEq{run{"cee"},3,"element"}
  !CheckEq{run{"vee"},4,"field"}
  !CheckEq{run{"pee"},5,"pointer"}
  !CheckEq{run{"a"+Chr$(200)},6,"arrayfield"}
  !CheckEq{run{"ell"},7,"list"}
  !CheckStrEq{a$,"eff","list_assigned"}
  calls=0
  !CheckEq{run{"eff"},8,"function"}
  !CheckEq{calls,1,"function_calls"}
  !CheckEq{run{"e"},9,"prefix"}
  !CheckEq{run{"elll"},9,"longer"}
  !CheckEq{run{""},9,"empty"}
  !CheckEq{run{"a"+Chr$(201)},9,"other_high"}
!EndTestCase

; a Case's Function assigns the variable: the Cases behind it compare the
; Select's string
!TestCase{function_assigns}
  sources{}
  a$="cee" : hit=0 : calls=0
  Select a$
    Case fcase{} : hit=1
    Case b$ : hit=2
    Case c$(i2) : hit=3
  End Select
  !CheckEq{hit,3,"old_string"}
  !CheckEq{calls,1,"called"}
  !CheckStrEq{a$,"bee","assigned"}
!EndTestCase

; a body that assigns the variable and selects it again
!TestCase{nested}
  sources{}
  a$="bee" : hit=0
  Select a$
    Case b$
      a$="vee"
      Select a$
        Case b$ : hit=1
        Case fv\s : hit=2
      End Select
      a$="x"
      hit=hit+10
    Case "x" : hit=100
  End Select
  !CheckEq{hit,12,"inner"}
  !CheckStrEq{a$,"x","assigned"}
!EndTestCase

; empty and never assigned operands
!TestCase{empty}
  a$="" : hit=0
  Select a$
    Case "x" : hit=1
    Case nv$ : hit=2
    Case "" : hit=3
  End Select
  !CheckEq{hit,2,"never_assigned"}
  e$="" : hit=0
  Select a$
    Case c$(1) : hit=1
    Case e$ : hit=2
  End Select
  !CheckEq{hit,1,"never_element"}
  a$="x" : hit=0
  Select a$
    Case e$ : hit=1
    Case "" : hit=2
    Case "x" : hit=3
  End Select
  !CheckEq{hit,3,"empty_cases"}
!EndTestCase
