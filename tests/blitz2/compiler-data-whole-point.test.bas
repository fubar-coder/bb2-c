; compiler-data-whole-point (#1366) - a Data value with a point or an
; exponent whose written value is whole is taken as the whole literal of
; that value, at every width: Data.w 3.0 as Data.w 3, Data.l -2.0 as
; Data.l -2, Data.w 65535.0 as the bit pattern of Data.w 65535 (-1),
; Data.b 255.0 as Data.b 255 (-1 in a Byte variable).  What the whole
; literal refuses stays refused (the data sources of
; compiler-data-whole-point.test/: Data.w 65536.0, Data.b 256.0), and so
; does a fraction under Data.w and Data.l (Data.w 2.5, Data.l 2.5,
; Data.l .5; the fraction is not part of the fix).  The original refuses
; every Data.w and Data.l value with a point ("Bad Data") and a Data.b
; value from 128.0 on, so it does not compile this program.
; Correct: the values read back are those of the whole literals.
!TestCase{data_w}
  Restore data_w
  Read wa.w,wb.w,wc.w,wd.w
  !CheckEq{wa,3,"w_whole"}
  !CheckEq{wb,-2,"w_negative"}
  !CheckEq{wc,-1,"w_65535"}
  !CheckEq{wd,100,"w_exponent"}
!EndTestCase
!TestCase{data_l}
  Restore data_l
  Read la.l,lb.l,lc.l,ld.l,le.l,lf.l
  !CheckEq{la,2,"l_whole"}
  !CheckEq{lb,-2,"l_negative"}
  !CheckEq{lc,2,"l_exponent"}
  !CheckEq{ld,2147483647,"l_max"}
  !CheckEq{le,-2147483647,"l_min_plus_one"}
  !CheckEq{lf,70000,"l_beyond_word"}
!EndTestCase
!TestCase{data_b}
  Restore data_b
  Read ba.b,bb.b,bc.b,bd.b
  !CheckEq{ba,2,"b_whole"}
  !CheckEq{bb,-56,"b_200"}
  !CheckEq{bc,-1,"b_255"}
  !CheckEq{bd,-2,"b_negative"}
!EndTestCase
.data_w
  Data.w 3.0,-2.0,65535.0,1e2
.data_l
  Data.l 2.0,-2.0,2e0,2147483647.0,-2147483647.0,70000.0
.data_b
  Data.b 2.0,200.0,255.0,-2.0
