; select-calls (#1441) - the value of a Select stays while its Cases are
; compared, whatever a Case computes: every pair of types of value and Case,
; and as the Case every kind of element, call and operation.  In front of the
; Case that matches always stands one that does not and is computed when the
; program runs, so that a destroyed value would show.
DEFTYPE .l

Macro kind                             ; value, wrong Case, right Case, bit of bad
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

Function.l own_select{n}               ; a Select of its own, with the same types
  r=0
  Select n*1.5
    Case n:r=1
    Case n+n/2.0:r=2
  End Select
  Select n
    Case r:r=3
    Case n:r=r+n
  End Select
  Function Return r-2
End Function

Function$ own_string{n}
  Select Chr$(n+48)
    Case "x":a$="?"
    Case Str$(n):a$="n"+Str$(n)
  End Select
  Function Return a$
End Function

Macro kinds                            ; a value of 5 in the type to be tested
  bad=0
  !kind{`1,Abs(-7),Abs(-5),1}
  !kind{`1,own_select{7},own_select{5},2}
  !kind{`1,FindTask_(0)-me+7,FindTask_(0)-me+5,4}
  !kind{`1,al(two),al(one),8}
  !kind{`1,Val("7"),Val("5"),16}
  !kind{`1,Len(s$+"xy"),Len(s$),32}
  !kind{`1,seven*one,two*two+one,64}
  !kind{`1,seven/one,(seven+three)/two,128}
  !kind{`1,(s$="abcde")+8,(s$<>"abcde")+5,512}
  !kind{`1,q7*q1,q10/q2,1024}
  !kind{`1,f7*f1,f10/f2,2048}
  !kind{`1,q7*one,q10/two,4096}
  !kind{`1,(two^three)-one,Int((two^two)+1.5),8192}
  !kind{`1,Peek.l(?sc_data),Peek.l(?sc_data+4),16384}
  !kind{`1,*rp\x,*rp\a,32768}
  !kind{`1,Used BitMap+8,Used BitMap+6,65536}
  !kind{`1,Int(q7),Int(q5),131072}
  !kind{`1,-(-seven),-(-five),524288}
End Macro

Macro whole_kinds                      ; not for a Float value: the original refuses them there
  !kind{`1,(seven+two*five) MOD (five*two),(seven+two*five) MOD (three*two),256}
  !kind{`1,seven LSL one,ten ASR one,262144}
End Macro

Even
.sc_data
Dc.l 7,5

!TestBatchInit
  Dim al(3),am.w(3,3)
  DEFTYPE.callrec rc
  *rp.callrec=rc
  rc\a=5,7
  al(1)=5:al(2)=7:am(1,1)=5:am(2,1)=7
  me=FindTask_(0)
  s$="abcde"
  one=1:two=2:three=3:five=5:seven=7:ten=10
  q1.q=1:q2.q=2:q5.q=5:q7.q=7:q10.q=10
  f1.f=1:f2.f=2:f7.f=7:f10.f=10
  vb.b=5:vw.w=5:vl=5:vq.q=5:vf.f=5
  nb.b=7:nw.w=7:nl=7:nq.q=7:nf.f=7
!EndTestBatchInit

!TestCase{pairs}                       ; bad: 1 Byte Case, 2 Word, ... 32 a 48.16 value
  Macro pairs
    bad=0
    !kind{`1,nb,vb,1}
    !kind{`1,nw,vw,2}
    !kind{`1,nl,vl,4}
    !kind{`1,nq,vq,8}
    !kind{`1,nf,vf,16}
    !kind{`1,nq*one,vq*one,32}
  End Macro
  !pairs{vb}
  !CheckEq{bad,0,"byte"}
  !pairs{vw}
  !CheckEq{bad,0,"word"}
  !pairs{vl}
  !CheckEq{bad,0,"long"}
  !pairs{vq}
  !CheckEq{bad,0,"quick"}
  !pairs{vf}
  !CheckEq{bad,0,"float"}
  !pairs{vq*one}
  !CheckEq{bad,0,"wide"}
  a$="ab":b$="abc":c$="ab":bad=0
  !kind{a$,b$,c$,1}
  !CheckEq{bad,0,"string"}
!EndTestCase

!TestCase{all_types_in_front}          ; one value, a wrong Case of every type
  Macro front
    r=0
    Select `1
      Case nb:r=1
      Case nw:r=2
      Case nl:r=3
      Case nq:r=4
      Case nf:r=5
      Case nq*one:r=6
      Case 7:r=7
      Case 7.5:r=8
      Case `2:r=9
    End Select
    If r<>9:bad+`3:EndIf
  End Macro
  bad=0
  !front{vb,vl,1}
  !front{vw,vf,2}
  !front{vl,vq,4}
  !front{vq,vq*one,8}
  !front{vf,vb,16}
  !front{vq*one,vw,32}
  hq.q=-2.25:hf.f=-2.25
  !front{hq,hf,64}
  !front{hf,hq,128}
  !front{hq*one,hf,256}
  big=70000
  !front{big,big,512}
  !front{q2*big,big+big,1024}
  !CheckEq{bad,0,"values"}
!EndTestCase

!TestCase{kinds_whole}                 ; bad: the bits of the kinds in the macro
  !kinds{vb}
  !whole_kinds{vb}
  !CheckEq{bad,0,"byte"}
  !kinds{vw}
  !whole_kinds{vw}
  !CheckEq{bad,0,"word"}
  !kinds{vl}
  !whole_kinds{vl}
  !CheckEq{bad,0,"long"}
!EndTestCase

!TestCase{kinds_fraction}
  !kinds{vq}
  !whole_kinds{vq}
  !CheckEq{bad,0,"quick"}
  !kinds{vf}
  !CheckEq{bad,0,"float"}
  !kinds{vq*one}
  !CheckEq{bad,0,"wide"}
!EndTestCase

!TestCase{two_indexes}
  Macro index2
    r=0
    Select `1
      Case am(two,one):r=1
      Case am(one,al(two)-6):r=2
    End Select
    If r<>2:bad+`2:EndIf
  End Macro
  bad=0
  !index2{vb,1}
  !index2{vw,2}
  !index2{vl,4}
  !index2{vq,8}
  !index2{vf,16}
  !index2{vq*one,32}
  !CheckEq{bad,0,"values"}
!EndTestCase

!TestCase{kinds_string}
  Dim sa$(2)
  sa$(1)="n5":sa$(2)="n7":v$="n5":bad=0
  !kind{v$,own_string{7},own_string{5},1}
  !kind{v$,sa$(two),sa$(one),2}
  !kind{v$,"n"+Str$(seven),"n"+Str$(five),4}
  !kind{v$,UCase$(v$),LCase$("N5"),8}
  !kind{v$,Chr$(110)+Chr$(55),Chr$(110)+Chr$(53),16}
  !kind{v$,v$+" ",Peek$(?ks_text),32}
  !kind{v$,"",v$,64}
  !CheckEq{bad,0,"kinds"}
  !kind{Str$(five)+v$,v$+Str$(five),"5n5",128}
  !CheckEq{bad,0,"computed"}
  Goto ks_end
.ks_text
  Dc.b "n5",0
  Even
.ks_end
!EndTestCase
