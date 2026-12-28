; select-operand (#1441) - what a Select that keeps its value in a register needs
; of the compiler: the left operand of a comparison, in d0 or as a 48.16
; value in d0 and d1, stays while the right one is computed, whatever that
; one is; and a statement of a checked program keeps the registers.  Each
; right operand is compared once equal and once not, so that a left operand
; that is lost or replaced by the right one shows.  The Cases of a Float and
; a 48.16 Select that the original refuses (MOD, shifts) are here as well.
DEFTYPE .l

Macro operand                          ; left, unequal right, equal right, bit of bad
  r=(`1=`2):e=(`1=`3)
  If r<>0 OR e<>-1:bad+`4:EndIf
End Macro

Macro inselect                         ; value, wrong Case, right Case, bit of bad
  r=0
  Select `1
    Case `2:r=1
    Case `3:r=2
  End Select
  If r<>2:bad+`4:EndIf
End Macro

NEWTYPE .callrec
  a.w
  x.l
End NEWTYPE

Function.l own_select{n}
  r=0
  Select n
    Case 1:r=3
    Case n:r=n
  End Select
  Function Return r
End Function

Function.q own_quick{a.q}
  Function Return a*2
End Function

Macro calls                            ; library, Function, OS, elements, strings
  bad=0
  !operand{`1,Abs(-7),Abs(-5),1}
  !operand{`1,own_select{7},own_select{5},2}
  !operand{`1,own_quick{3.5},own_quick{2.5},4}
  !operand{`1,FindTask_(0)-me+7,FindTask_(0)-me+5,8}
  !operand{`1,al(two),al(one),16}
  !operand{`1,am(two,one),am(one,al(two)-6),32}
  !operand{`1,*rp\x,*rp\a,64}
  !operand{`1,rn()\x,rn()\a,128}
  !operand{`1,Val("7"),Val("5"),256}
  !operand{`1,Len(s$+"xy"),Len(s$),512}
  !operand{`1,Asc(s$)-90,Asc(s$)-92,1024}
  !operand{`1,(s$="abcde")+8,(s$<>"abcde")+5,2048}
  !operand{`1,Used BitMap+8,Used BitMap+6,4096}
  !operand{`1,Addr BitMap(0)-ab+7,Addr BitMap(0)-ab+5,8192}
  !operand{`1,Peek.l(?sc_data),Peek.l(?sc_data+4),16384}
  !operand{`1,&al(two)-pl+3,&al(two)-pl+1,32768}
  !operand{`1,Int(q7),Int(q5),65536}
  !operand{`1,Frac(q7/2)+6.5,Frac(q7/2)+4.5,131072}
End Macro

Macro whole                            ; operations of whole numbers
  bad=0
  !operand{`1,seven*one,two*two+one,1}
  !operand{`1,seven/one,ten/two,2}
  !operand{`1,big/10000,big/14000,4}
  !operand{`1,17 MOD ten,(seven+ten) MOD 6,8}
  !operand{`1,seven MOD 8,five MOD 8,16}
  !operand{`1,seven LSL one,ten ASR one,32}
  !operand{`1,(three AND two)+five,(three OR five)-two,64}
  !operand{`1,seven EOR 0,NOT (-6),128}
  !operand{`1,five BITSET one,seven BITCLR one,256}
  !operand{`1,(five BITTST 0)+8,(five BITTST one)+five,512}
  !operand{`1,-(-seven),-(-five),1024}
  !operand{`1,one+(one*(one+(two*(one+two)))),one+(one*(one+(one*(one+two)))),2048}
  !operand{`1,(big=big)+8,(big<>big)+5,4096}
  !operand{`1,wd*wd+3,wd*wd+1,8192}
End Macro

Macro quick                            ; operations with a Quick, also in 48.16
  bad=0
  !operand{`1,q7*q1,q2*q5/q2,1}
  !operand{`1,q7*one,q10/two,2}
  !operand{`1,q10/q2+q2,q10/q2,4}
  !operand{`1,ten/q2+two,ten/q2,8}
  !operand{`1,q17 MOD q10,q17 MOD q6,16}
  !operand{`1,q17 MOD ten,(q17*one) MOD q6,32}
  !operand{`1,q17 MOD 10,q17 MOD 6,64}
  !operand{`1,(q35*two) LSL one,(q35*one) LSL one-two,128}
  !operand{`1,-(q35*-two),-(q25*-two),256}
  !operand{`1,(q35*one=q35)+8,(q35*one<q25)+5,512}
  !operand{`1,big*q35/35000,big*q25/35000,1024}
  !operand{`1,q35+q35,q25+q25,2048}
  !operand{`1,(big*q35>q35)+8,(q35>big)+5,4096}
End Macro

Macro float                            ; operations and conversions of Floats
  bad=0
  !operand{`1,f7*f1,f10/f2,1}
  !operand{`1,f7+f1-f2,f7-f2,2}
  !operand{`1,f7*one,f10/two,4}
  !operand{`1,f7-q1,f7-q2,8}
  !operand{`1,f17 MOD f10,f17 MOD 6,16}
  !operand{`1,two^three,Int(two^two+1.5),32}
  !operand{`1,(f7>f2)+8,(f7<f2)+5,64}
  !operand{`1,-(-f7),-(f2-f7),128}
  !operand{`1,q35*two*f1,q25*one*f2,256}
  !operand{`1,f1+(f1+(f2*(f1+f2))),f1+(f2*f2),512}
End Macro

Macro checkall                         ; all groups with one left operand
  !calls{`1}
  bc=bad
  !whole{`1}
  bw=bad
  !quick{`1}
  bq=bad
  !float{`1}
  bf=bad
End Macro

Even
.sc_data
Dc.l 7,5

!TestBatchInit
  Dim al(3),am.w(3,3):Dim List rn.callrec(2)
  DEFTYPE.callrec rc
  *rp.callrec=rc
  rc\a=5,7
  AddItem rn():rn()\a=5,7
  al(1)=5:al(2)=7:am(1,1)=5:am(2,1)=7
  me=FindTask_(0):ab=Addr BitMap(0):pl=&al(1)
  s$="abcde"
  one=1:two=2:three=3:five=5:seven=7:ten=10:big=70000:wd.w=2
  q1.q=1:q2.q=2:q5.q=5:q6.q=6:q7.q=7:q10.q=10:q17.q=17:q25.q=2.5:q35.q=3.5
  f1.f=1:f2.f=2:f7.f=7:f10.f=10:f17.f=17
  vb.b=5:vw.w=5:vl=5:vq.q=5:vf.f=5
!EndTestBatchInit

!TestCase{byte_value}
  !checkall{vb}
  !CheckEq{bc,0,"calls"}
  !CheckEq{bw,0,"whole"}
  !CheckEq{bq,0,"quick"}
  !CheckEq{bf,0,"float"}
!EndTestCase

!TestCase{word_value}
  !checkall{vw}
  !CheckEq{bc,0,"calls"}
  !CheckEq{bw,0,"whole"}
  !CheckEq{bq,0,"quick"}
  !CheckEq{bf,0,"float"}
!EndTestCase

!TestCase{long_value}
  !checkall{vl}
  !CheckEq{bc,0,"calls"}
  !CheckEq{bw,0,"whole"}
  !CheckEq{bq,0,"quick"}
  !CheckEq{bf,0,"float"}
!EndTestCase

!TestCase{quick_value}
  !checkall{vq}
  !CheckEq{bc,0,"calls"}
  !CheckEq{bw,0,"whole"}
  !CheckEq{bq,0,"quick"}
  !CheckEq{bf,0,"float"}
!EndTestCase

!TestCase{float_value}
  !checkall{vf}
  !CheckEq{bc,0,"calls"}
  !CheckEq{bw,0,"whole"}
  !CheckEq{bq,0,"quick"}
  !CheckEq{bf,0,"float"}
!EndTestCase

!TestCase{wide_value}                  ; q25*two is a 48.16 value
  !checkall{(q25*two)}
  !CheckEq{bc,0,"calls"}
  !CheckEq{bw,0,"whole"}
  !CheckEq{bq,0,"quick"}
  !CheckEq{bf,0,"float"}
!EndTestCase

!TestCase{select_operators}
  bad=0
  !inselect{vf,17 MOD ten,(seven+ten) MOD 6,1}
  !inselect{vf,seven LSL one,ten ASR one,2}
  !inselect{vf,q17 MOD q10,q17 MOD q6,4}
  !inselect{vf,f17 MOD f10,f17 MOD 6,8}
  !inselect{q25*two,17 MOD ten,(seven+ten) MOD 6,16}
  !inselect{q25*two,seven LSL one,ten ASR one,32}
  !inselect{q25*two,q17 MOD q10,q17 MOD q6,64}
  !inselect{q25*two,f17 MOD f10,f17 MOD 6,128}
  !CheckEq{bad,0,"values"}
!EndTestCase

; Cases that need all of d0 to d7: to the right of value=... the same operand
; is "Expression too Complex", since the value has a register (or two)
!TestCase{deep_cases}
  c1=1:c2=2:c3=3:c4=4:c5=5:c6=6:c7=7:c8=8
  Macro deep                           ; value, second Case, result
    r=0
    Select `1
      Case c1+(c2+(c3+(c4+(c5+(c6+c7*c8))))):r=1
      Case `2:r=2
    End Select
    If r<>`3:bad+1:EndIf
  End Macro
  bad=0:w77.w=77:q77.q=77:f77.f=77
  !deep{w77,5,1}
  !deep{c1*77,5,1}
  !deep{q77,5,1}
  !deep{f77,5,1}
  !deep{q77*one,5,1}
  !deep{vq*one,5,2}
  !CheckEq{bad,0,"sum"}
  bad=0:h.q=0.5
  Macro deepwide                       ; value, result
    r=0
    Select `1
      Case h*c1+(h*c2+(h*c3+h*c4)):r=1
      Case 6:r=2
    End Select
    If r<>`2:bad+1:EndIf
  End Macro
  !deepwide{five,1}
  !deepwide{q5,1}
  !deepwide{q5*one,1}
  !deepwide{q6*one,2}
  !CheckEq{bad,0,"wide_sum"}
!EndTestCase

!TestCase{statement_registers}         ; the trap in front of a statement (Goto
  MOVE.l #$12345678,d0:MOVE.l #$9ABCDEF0,d1 ; itself uses no register)
  Goto sr_1
.sr_1
  PutReg d0,r0
  MOVE.l #$12345678,d0:MOVE.l #$9ABCDEF0,d1
  Goto sr_2
.sr_2
  PutReg d1,r1
  !CheckEq{r0,$12345678,"d0"}
  !CheckEq{r1,$9ABCDEF0,"d1"}
!EndTestCase
