; probe: after v=Cvi(x) a3 is the start of the argument in the string
; work area; p = its first 4 bytes.  dirty{} fills the work area with "Z".
DEFTYPE .l
NEWTYPE .rec
  n.w
  s$
End NEWTYPE

Statement dirty{}
  d$=String$("Z",60)
End Statement

Function$ fa{}
  Function Return "a"
End Function
Function$ fe{}
  Function Return ""
End Function
Function$ fn{}
End Function
Function$ fp{x$}
  Function Return x$
End Function
Function$ fm{x$}
  Function Return Mid$(x$,2,1)
End Function
Function.l inpar{x$}
  dirty{} : v.l=Cvi(x$) : MOVE.l (a3),d0 : PutReg d0,p.l
  Function Return p
End Function
Statement stpar{x$,*r.rec}
  dirty{} : v.l=Cvi(x$) : MOVE.l (a3),d0 : PutReg d0,p.l
  *r\n=p LSR 16
End Statement

!TestCase{control}
  dirty{} : v=Cvi("a") : MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p,$61005A5A,"lit_a_full"}
  dirty{} : v=Cvi("") : MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p,$005A5A5A,"lit_empty_full"}
  dirty{} : v=Cvi("ab") : MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p,$6162005A,"lit_ab_full"}
  a$="a" : dirty{} : v=Cvi(a$) : MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p,$61005A5A,"var_a_full"}
  dirty{} : v=Cvi(nv$) : MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p,$005A5A5A,"var_nomem_full"}
!EndTestCase

!TestCase{forms}
  Dim sa$(3) : Dim ra.rec(2)
  ez$="WXYZ" : ez$="" : a$="a" : e$="" : t$="WXYZWXYZ" : t$="a" : u$="WXYZWXYZ" : u$=""
  sa$(1)="a" : sa$(2)="WXYZ" : sa$(2)="a" : r.rec\s="a" : ra(1)\s="a" : *pr.rec=&r
  dirty{} : v=Cvi(a$)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"var"}
  !CheckEq{v,$6100,"var_v"}
  dirty{} : v=Cvi(e$)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"var_empty"}
  !CheckEq{v,0,"var_empty_v"}
  dirty{} : v=Cvi(nv$)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"var_nomem"}
  !CheckEq{v,0,"var_nomem_v"}
  dirty{} : v=Cvi(t$)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"var_shorter"}
  !CheckEq{v,$6100,"var_shorter_v"}
  dirty{} : v=Cvi(u$)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"var_shorter_empty"}
  !CheckEq{v,0,"var_shorter_empty_v"}
  dirty{} : v=Cvi(sa$(1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"arr"}
  !CheckEq{v,$6100,"arr_v"}
  dirty{} : v=Cvi(sa$(2))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"arr_shorter"}
  !CheckEq{v,$6100,"arr_shorter_v"}
  dirty{} : v=Cvi(sa$(3))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"arr_nomem"}
  !CheckEq{v,0,"arr_nomem_v"}
  dirty{} : v=Cvi(r\s)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"field"}
  !CheckEq{v,$6100,"field_v"}
  dirty{} : v=Cvi(ra(1)\s)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"field_arr"}
  !CheckEq{v,$6100,"field_arr_v"}
  dirty{} : v=Cvi(ra(2)\s)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"field_nomem"}
  !CheckEq{v,0,"field_nomem_v"}
  dirty{} : v=Cvi(*pr\s)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"field_ptr"}
  !CheckEq{v,$6100,"field_ptr_v"}
  dirty{} : v=Cvi("a"+"")
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"cat_lit"}
  !CheckEq{v,$6100,"cat_lit_v"}
  dirty{} : v=Cvi(e$+a$)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"cat_var"}
  !CheckEq{v,$6100,"cat_var_v"}
  dirty{} : v=Cvi(a$+e$)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"cat_var2"}
  !CheckEq{v,$6100,"cat_var2_v"}
  dirty{} : v=Cvi(e$+""+nv$)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"cat_empty"}
  !CheckEq{v,0,"cat_empty_v"}
  dirty{} : v=Cvi(Chr$(97))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"chr"}
  !CheckEq{v,$6100,"chr_v"}
  dirty{} : v=Cvi(Mid$("xay",2,1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"mid"}
  !CheckEq{v,$6100,"mid_v"}
  dirty{} : v=Cvi(Mid$(t$+"ay",1,1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"midv"}
  !CheckEq{v,$6100,"midv_v"}
  dirty{} : v=Cvi(Mid$("abc",5,1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"mid_empty"}
  !CheckEq{v,0,"mid_empty_v"}
  dirty{} : v=Cvi(Left$("aa",1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"left"}
  !CheckEq{v,$6100,"left_v"}
  dirty{} : v=Cvi(Left$("abc",0))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"left0"}
  !CheckEq{v,0,"left0_v"}
  dirty{} : v=Cvi(Right$("ba",1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"right"}
  !CheckEq{v,$6100,"right_v"}
  dirty{} : v=Cvi(Right$("abc",0))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"right0"}
  !CheckEq{v,0,"right0_v"}
  dirty{} : v=Cvi(UnLeft$("abb",2))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"unleft"}
  !CheckEq{v,$6100,"unleft_v"}
  dirty{} : v=Cvi(UnRight$("bba",2))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"unright"}
  !CheckEq{v,$6100,"unright_v"}
  dirty{} : v=Cvi(StripLead$("  a",32))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"striplead"}
  !CheckEq{v,$6100,"striplead_v"}
  dirty{} : v=Cvi(StripLead$("   ",32))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"striplead_e"}
  !CheckEq{v,0,"striplead_e_v"}
  dirty{} : v=Cvi(StripTrail$("a  ",32))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"striptrail"}
  !CheckEq{v,$6100,"striptrail_v"}
  dirty{} : v=Cvi(LSet$("abc",1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"lset"}
  !CheckEq{v,$6100,"lset_v"}
  dirty{} : v=Cvi(RSet$("a",1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"rset"}
  !CheckEq{v,$6100,"rset_v"}
  dirty{} : v=Cvi(Centre$("a",1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"centre"}
  !CheckEq{v,$6100,"centre_v"}
  dirty{} : v=Cvi(String$("a",1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"string"}
  !CheckEq{v,$6100,"string_v"}
  dirty{} : v=Cvi(String$("a",0))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"string0"}
  !CheckEq{v,0,"string0_v"}
  dirty{} : v=Cvi(LCase$("A"))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"lcase"}
  !CheckEq{v,$6100,"lcase_v"}
  dirty{} : v=Cvi(Chr$(Asc(UCase$("b"))+31))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"ucase"}
  !CheckEq{v,$6100,"ucase_v"}
  dirty{} : v=Cvi(Replace$("bb","bb","a"))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"replace"}
  !CheckEq{v,$6100,"replace_v"}
  dirty{} : v=Cvi(Replace$("a","","ccc"))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"replace_emptyfind"}
  !CheckEq{v,$6100,"replace_emptyfind_v"}
  dirty{} : v=Cvi(Replace$("bb","bb",""))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"replace_toempty"}
  !CheckEq{v,0,"replace_toempty_v"}
  dirty{} : v=Cvi(Left$(Mki$($6162),1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"mki_left"}
  !CheckEq{v,$6100,"mki_left_v"}
  dirty{} : v=Cvi(Left$(Mkl$($61626364),1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"mkl_left"}
  !CheckEq{v,$6100,"mkl_left_v"}
  dirty{} : v=Cvi(fa{})
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"func"}
  !CheckEq{v,$6100,"func_v"}
  dirty{} : v=Cvi(fe{})
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"func_empty"}
  !CheckEq{v,0,"func_empty_v"}
  dirty{} : v=Cvi(fn{})
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"func_noreturn"}
  !CheckEq{v,0,"func_noreturn_v"}
  dirty{} : v=Cvi(fp{a$})
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"func_par"}
  !CheckEq{v,$6100,"func_par_v"}
  dirty{} : v=Cvi(fm{"xay"})
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"func_mid"}
  !CheckEq{v,$6100,"func_mid_v"}
  dirty{} : v=Cvi(fe{}+fa{})
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"func_cat"}
  !CheckEq{v,$6100,"func_cat_v"}
  dirty{} : v=Cvi(Peeks$(&a$,1))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"peeks"}
  !CheckEq{v,$6100,"peeks_v"}
  dirty{} : v=Cvi(Peeks$(&a$,0))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"peeks0"}
  !CheckEq{v,0,"peeks0_v"}
  dirty{} : v=Cvi(Peek$(&a$))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 16,$6100,"peek"}
  !CheckEq{v,$6100,"peek_v"}
  dirty{} : v=Cvi(Peek$(&ez$))
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"peek_empty"}
  !CheckEq{v,0,"peek_empty_v"}
  dirty{} : v=Cvi(Str$(7)) : MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 16,$3700,"str"}
  dirty{} : v=Cvi(UStr$(7)) : MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 16,$3700,"ustr"}
  dirty{} : v=Cvi(Mki$($6100))
  MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 8,$610000,"mki_direct"}
  dirty{} : v=Cvi(Mki$($6162))
  MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 8,$616200,"mki_direct2"}
  dirty{} : v=Cvi(Chr$(0)) : MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 16,0,"chr0"}
  !CheckEq{inpar{"a"} LSR 16,$6100,"param_function_lit"}
  !CheckEq{inpar{a$} LSR 16,$6100,"param_function_var"}
  !CheckEq{inpar{""} LSR 24,0,"param_function_empty"}
  !CheckEq{inpar{Mid$("xay",2,1)} LSR 16,$6100,"param_function_mid"}
  stpar{"a",r} : !CheckEq{r\n,$6100,"param_statement"}
  stpar{"",r} : !CheckEq{r\n LSR 8,0,"param_statement_empty"}
  Read rd$ : dirty{} : v=Cvi(rd$)
  MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 16,$6100,"read_data"}
  dirty{} : q$="abc"+Mki$(Cvi(a$)+1) : !CheckEq{Len(q$),5,"nested_len"}
  !CheckEq{Asc(Mid$(q$,4,1)),$61,"nested_hi"} : !CheckEq{Asc(Mid$(q$,5,1)),1,"nested_lo"}
  dirty{} : q$="abc"+Mki$(Cvi(Mid$("xay",2,1))+1) : !CheckEq{Asc(Mid$(q$,5,1)),1,"nested_mid_lo"}
  dirty{} : q$="abc"+Mki$(Cvi(fa{})+1) : !CheckEq{Asc(Mid$(q$,5,1)),1,"nested_func_lo"}
  dirty{} : q$="abc"+Mki$(Cvi(e$)+1) : !CheckEq{Asc(Mid$(q$,4,1)),0,"nested_empty_hi"}
!EndTestCase

!TestCase{files}
  f$="RAM:cviprobe.txt"
  If WriteFile(0,f$)
    FileOutput 0
    NPrint "a"
    NPrint "a"
    NPrint ""
    Print "aa"
    PopOutput
    CloseFile 0
  EndIf
  If ReadFile(0,f$)
    FileInput 0
    x$=Edit$(80)
    dirty{} : v=Cvi(x$) : MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 16,$6100,"edit_var"}
    dirty{} : v=Cvi(Edit$(80))
    MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 16,$6100,"edit_direct"}
    dirty{} : v=Cvi(Edit$(80))
    MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 24,0,"edit_direct_empty"}
    dirty{} : v=Cvi(Inkey$) : MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 16,$6100,"inkey_direct"}
    x$=Inkey$(1)
    dirty{} : v=Cvi(x$) : MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 16,$6100,"inkey_var"}
    dirty{} : v=Cvi(Inkey$) : MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 24,0,"inkey_eof"}
    PopInput
    CloseFile 0
  EndIf
  KillFile f$
  f$="RAM:cviprobe.dat"
  KillFile f$
  MaxLen fl$=4
  If OpenFile(0,f$)
    Fields 0,fl$
    fl$="WXYZ" : Put 0,0
    fl$="a" : Put 0,1
    fl$="" : Put 0,2
    Get 0,0 : Get 0,1
    dirty{} : v=Cvi(fl$)
    MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{Len(fl$),1,"get_len"}
    !CheckEq{p LSR 16,$6100,"get_var"}
    Get 0,0 : Get 0,2
    dirty{} : v=Cvi(fl$) : MOVE.l (a3),d0 : PutReg d0,p : !CheckEq{p LSR 24,0,"get_var_empty"}
    CloseFile 0
  EndIf
  KillFile f$
!EndTestCase
!TestCase{poked}
  k$="a" : Poke.b &k$+1,$EE
  dirty{} : v=Cvi(k$)
  MOVE.l (a3),d0 : PutReg d0,p
  Poke.b &k$+1,0
  !CheckEq{p LSR 16,$6100,"var_poked"}
  !CheckEq{v,$6100,"var_poked_v"}
!EndTestCase
!TestCase{inkey}
  dirty{} : v=Cvi(Inkey$)
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p LSR 24,0,"inkey_nokey"}
  !CheckEq{v,0,"inkey_nokey_v"}
!EndTestCase
Data$ "a"
