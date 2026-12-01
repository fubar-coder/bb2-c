DEFTYPE .l
Function$ fn{}
End Function
Function$ fs{}
  zz$="0123456789"
End Function
Function$ fc{c}
  If c Then Function Return "a"
End Function
!TestCase{ink1}
  x$=Inkey$
  !CheckEq{Len(x$),0,"len"}
  !CheckEq{Asc(x$),-1,"asc"}
!EndTestCase
!TestCase{ink2}
  v=Cvi(Inkey$)
  !CheckEq{v,0,"cvi"}
!EndTestCase
!TestCase{noret}
  d$=String$("Z",60) : q$="abc"+fn{}+"d"
  !CheckEq{Len(q$),4,"cat_len"}
  !CheckStrEq{q$,"abcd","cat"}
  d$=String$("Z",60) : q$="abc"+fs{}+"d"
  !CheckStrEq{q$,"abcd","cat_s"}
  d$=String$("Z",60) : q$="abc"+fc{0}+"d"
  !CheckStrEq{q$,"abcd","cat_c0"}
  d$=String$("Z",60) : q$="abc"+fc{1}+"d"
  !CheckStrEq{q$,"abcad","cat_c1"}
  d$=String$("Z",60) : q$=fn{}
  !CheckEq{Len(q$),0,"alone_len"}
  d$=String$("Z",60) : v=Cvi(fn{})
  MOVE.l a3,d0 : PutReg d0,pa
  MOVE.l (a3),d0 : PutReg d0,p
  d$=""
  MOVE.l a3,d0 : PutReg d0,pb
  !CheckEq{pa-pb,0,"a3_minus_base"}
  !CheckEq{p,0,"bytes"}
  d$=String$("Z",60) : v=Cvi(fs{})
  MOVE.l a3,d0 : PutReg d0,pa
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{pa-pb,0,"s_a3_minus_base"}
  !CheckEq{p,0,"s_bytes"}
  d$=String$("Z",60) : v=Cvi(fc{0})
  MOVE.l (a3),d0 : PutReg d0,p
  !CheckEq{p,0,"c0_bytes"}
!EndTestCase
