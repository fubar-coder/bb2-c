; bselect - perf benchmark: the forms of Select, change compiler-select-case (#1441)
; @checked
; (@checked: the program runs a second time as bselectchk, compiled with runtime error checking)
; Every loop makes 500 passes over one Select whose Cases have empty bodies; the empty For loop
; is subtracted (line empty), so a value is the cycles of one Select with all it executes.
; Names: the type of the value (wide: a 48.16 value, q*n, its computation included), then c for
; five constant Cases, v for five variables of the value's type (wide: Quick variables), then
; which Case matches: 1 the first, 5 the last, n none.
DEFTYPE .l
Dim t(47),al(3)
bv.b=0 : b1.b=1 : b2.b=2 : b3.b=3 : b4.b=4 : b5.b=5
wv.w=0 : w1.w=1 : w2.w=2 : w3.w=3 : w4.w=4 : w5.w=5
lv.l=0 : l1.l=1 : l2.l=2 : l3.l=3 : l4.l=4 : l5.l=5
qv.q=0 : q1.q=1.5 : q2.q=2.5 : q3.q=3.5 : q4.q=4.5 : q5.q=5.5
fv.f=0 : f1.f=1.5 : f2.f=2.5 : f3.f=3.5 : f4.f=4.5 : f5.f=5.5
xv.q=0 : x1.q=1 : x2.q=2 : x3.q=3 : x4.q=4 : x5.q=5
sv$="" : s1$="text1" : s2$="text2" : s3$="text3" : s4$="text4" : s5$="text5"
i=0 : n=1 : al(1)=5 : t0=0 : tt=0 : th=0 : tl=0 : t2=0 : ov=0 : te=0
VWait 5
BLITZ
Poke.b $bfde00,0 : Poke.b $bfdf00,0
Poke.b $bfd400,$ff : Poke.b $bfd500,$ff
Poke.b $bfd600,$ff : Poke.b $bfd700,$ff
Poke.b $bfdf00,$51 : Poke.b $bfde00,$11
VWait 2
Gosub tod : t0=tt
Gosub tod : ov=tt-t0
Gosub tod : t0=tt
For i=1 To 500
Next
Gosub tod : te=tt-t0-ov
bv=1
Gosub tod : t0=tt
For i=1 To 500
Select bv
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(1)=tt-t0-ov
bv=5
Gosub tod : t0=tt
For i=1 To 500
Select bv
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(2)=tt-t0-ov
bv=9
Gosub tod : t0=tt
For i=1 To 500
Select bv
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(3)=tt-t0-ov
bv=1
Gosub tod : t0=tt
For i=1 To 500
Select bv
Case b1
Case b2
Case b3
Case b4
Case b5
End Select
Next
Gosub tod : t(4)=tt-t0-ov
bv=5
Gosub tod : t0=tt
For i=1 To 500
Select bv
Case b1
Case b2
Case b3
Case b4
Case b5
End Select
Next
Gosub tod : t(5)=tt-t0-ov
bv=9
Gosub tod : t0=tt
For i=1 To 500
Select bv
Case b1
Case b2
Case b3
Case b4
Case b5
End Select
Next
Gosub tod : t(6)=tt-t0-ov
wv=1
Gosub tod : t0=tt
For i=1 To 500
Select wv
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(7)=tt-t0-ov
wv=5
Gosub tod : t0=tt
For i=1 To 500
Select wv
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(8)=tt-t0-ov
wv=9
Gosub tod : t0=tt
For i=1 To 500
Select wv
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(9)=tt-t0-ov
wv=1
Gosub tod : t0=tt
For i=1 To 500
Select wv
Case w1
Case w2
Case w3
Case w4
Case w5
End Select
Next
Gosub tod : t(10)=tt-t0-ov
wv=5
Gosub tod : t0=tt
For i=1 To 500
Select wv
Case w1
Case w2
Case w3
Case w4
Case w5
End Select
Next
Gosub tod : t(11)=tt-t0-ov
wv=9
Gosub tod : t0=tt
For i=1 To 500
Select wv
Case w1
Case w2
Case w3
Case w4
Case w5
End Select
Next
Gosub tod : t(12)=tt-t0-ov
lv=1
Gosub tod : t0=tt
For i=1 To 500
Select lv
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(13)=tt-t0-ov
lv=5
Gosub tod : t0=tt
For i=1 To 500
Select lv
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(14)=tt-t0-ov
lv=9
Gosub tod : t0=tt
For i=1 To 500
Select lv
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(15)=tt-t0-ov
lv=1
Gosub tod : t0=tt
For i=1 To 500
Select lv
Case l1
Case l2
Case l3
Case l4
Case l5
End Select
Next
Gosub tod : t(16)=tt-t0-ov
lv=5
Gosub tod : t0=tt
For i=1 To 500
Select lv
Case l1
Case l2
Case l3
Case l4
Case l5
End Select
Next
Gosub tod : t(17)=tt-t0-ov
lv=9
Gosub tod : t0=tt
For i=1 To 500
Select lv
Case l1
Case l2
Case l3
Case l4
Case l5
End Select
Next
Gosub tod : t(18)=tt-t0-ov
qv=1.5
Gosub tod : t0=tt
For i=1 To 500
Select qv
Case 1.5
Case 2.5
Case 3.5
Case 4.5
Case 5.5
End Select
Next
Gosub tod : t(19)=tt-t0-ov
qv=5.5
Gosub tod : t0=tt
For i=1 To 500
Select qv
Case 1.5
Case 2.5
Case 3.5
Case 4.5
Case 5.5
End Select
Next
Gosub tod : t(20)=tt-t0-ov
qv=9
Gosub tod : t0=tt
For i=1 To 500
Select qv
Case 1.5
Case 2.5
Case 3.5
Case 4.5
Case 5.5
End Select
Next
Gosub tod : t(21)=tt-t0-ov
qv=1.5
Gosub tod : t0=tt
For i=1 To 500
Select qv
Case q1
Case q2
Case q3
Case q4
Case q5
End Select
Next
Gosub tod : t(22)=tt-t0-ov
qv=5.5
Gosub tod : t0=tt
For i=1 To 500
Select qv
Case q1
Case q2
Case q3
Case q4
Case q5
End Select
Next
Gosub tod : t(23)=tt-t0-ov
qv=9
Gosub tod : t0=tt
For i=1 To 500
Select qv
Case q1
Case q2
Case q3
Case q4
Case q5
End Select
Next
Gosub tod : t(24)=tt-t0-ov
fv=1.5
Gosub tod : t0=tt
For i=1 To 500
Select fv
Case 1.5
Case 2.5
Case 3.5
Case 4.5
Case 5.5
End Select
Next
Gosub tod : t(25)=tt-t0-ov
fv=5.5
Gosub tod : t0=tt
For i=1 To 500
Select fv
Case 1.5
Case 2.5
Case 3.5
Case 4.5
Case 5.5
End Select
Next
Gosub tod : t(26)=tt-t0-ov
fv=9
Gosub tod : t0=tt
For i=1 To 500
Select fv
Case 1.5
Case 2.5
Case 3.5
Case 4.5
Case 5.5
End Select
Next
Gosub tod : t(27)=tt-t0-ov
fv=1.5
Gosub tod : t0=tt
For i=1 To 500
Select fv
Case f1
Case f2
Case f3
Case f4
Case f5
End Select
Next
Gosub tod : t(28)=tt-t0-ov
fv=5.5
Gosub tod : t0=tt
For i=1 To 500
Select fv
Case f1
Case f2
Case f3
Case f4
Case f5
End Select
Next
Gosub tod : t(29)=tt-t0-ov
fv=9
Gosub tod : t0=tt
For i=1 To 500
Select fv
Case f1
Case f2
Case f3
Case f4
Case f5
End Select
Next
Gosub tod : t(30)=tt-t0-ov
xv=1
Gosub tod : t0=tt
For i=1 To 500
Select xv*n
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(31)=tt-t0-ov
xv=5
Gosub tod : t0=tt
For i=1 To 500
Select xv*n
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(32)=tt-t0-ov
xv=9
Gosub tod : t0=tt
For i=1 To 500
Select xv*n
Case 1
Case 2
Case 3
Case 4
Case 5
End Select
Next
Gosub tod : t(33)=tt-t0-ov
xv=1
Gosub tod : t0=tt
For i=1 To 500
Select xv*n
Case x1
Case x2
Case x3
Case x4
Case x5
End Select
Next
Gosub tod : t(34)=tt-t0-ov
xv=5
Gosub tod : t0=tt
For i=1 To 500
Select xv*n
Case x1
Case x2
Case x3
Case x4
Case x5
End Select
Next
Gosub tod : t(35)=tt-t0-ov
xv=9
Gosub tod : t0=tt
For i=1 To 500
Select xv*n
Case x1
Case x2
Case x3
Case x4
Case x5
End Select
Next
Gosub tod : t(36)=tt-t0-ov
sv$="text1"
Gosub tod : t0=tt
For i=1 To 500
Select sv$
Case "text1"
Case "text2"
Case "text3"
Case "text4"
Case "text5"
End Select
Next
Gosub tod : t(37)=tt-t0-ov
sv$="text5"
Gosub tod : t0=tt
For i=1 To 500
Select sv$
Case "text1"
Case "text2"
Case "text3"
Case "text4"
Case "text5"
End Select
Next
Gosub tod : t(38)=tt-t0-ov
sv$="text9"
Gosub tod : t0=tt
For i=1 To 500
Select sv$
Case "text1"
Case "text2"
Case "text3"
Case "text4"
Case "text5"
End Select
Next
Gosub tod : t(39)=tt-t0-ov
sv$="text1"
Gosub tod : t0=tt
For i=1 To 500
Select sv$
Case s1$
Case s2$
Case s3$
Case s4$
Case s5$
End Select
Next
Gosub tod : t(40)=tt-t0-ov
sv$="text5"
Gosub tod : t0=tt
For i=1 To 500
Select sv$
Case s1$
Case s2$
Case s3$
Case s4$
Case s5$
End Select
Next
Gosub tod : t(41)=tt-t0-ov
sv$="text9"
Gosub tod : t0=tt
For i=1 To 500
Select sv$
Case s1$
Case s2$
Case s3$
Case s4$
Case s5$
End Select
Next
Gosub tod : t(42)=tt-t0-ov
lv=9
Gosub tod : t0=tt
For i=1 To 500
Select lv
Default
End Select
Next
Gosub tod : t(43)=tt-t0-ov
lv=1
Gosub tod : t0=tt
For i=1 To 500
Select lv
n=1
Case 1
End Select
Next
Gosub tod : t(44)=tt-t0-ov
wv=5
Gosub tod : t0=tt
For i=1 To 500
Select wv
Case l1
Case l2
Case l3
Case l4
Case l5
End Select
Next
Gosub tod : t(45)=tt-t0-ov
wv=5
Gosub tod : t0=tt
For i=1 To 500
Select wv
Case w1+w2
Case w2*w3
Case al(n)
End Select
Next
Gosub tod : t(46)=tt-t0-ov
lv=1
Gosub tod : t0=tt
For i=1 To 500
Select lv
Case 1
Pop Select
Goto popsel_out
End Select
popsel_out:
Next
Gosub tod : t(47)=tt-t0-ov
AMIGA
NPrint "empty ",te," 500 1"
NPrint "bytec1 ",t(1)," 500 1"
NPrint "bytec5 ",t(2)," 500 1"
NPrint "bytecn ",t(3)," 500 1"
NPrint "bytev1 ",t(4)," 500 1"
NPrint "bytev5 ",t(5)," 500 1"
NPrint "bytevn ",t(6)," 500 1"
NPrint "wordc1 ",t(7)," 500 1"
NPrint "wordc5 ",t(8)," 500 1"
NPrint "wordcn ",t(9)," 500 1"
NPrint "wordv1 ",t(10)," 500 1"
NPrint "wordv5 ",t(11)," 500 1"
NPrint "wordvn ",t(12)," 500 1"
NPrint "longc1 ",t(13)," 500 1"
NPrint "longc5 ",t(14)," 500 1"
NPrint "longcn ",t(15)," 500 1"
NPrint "longv1 ",t(16)," 500 1"
NPrint "longv5 ",t(17)," 500 1"
NPrint "longvn ",t(18)," 500 1"
NPrint "quickc1 ",t(19)," 500 1"
NPrint "quickc5 ",t(20)," 500 1"
NPrint "quickcn ",t(21)," 500 1"
NPrint "quickv1 ",t(22)," 500 1"
NPrint "quickv5 ",t(23)," 500 1"
NPrint "quickvn ",t(24)," 500 1"
NPrint "floatc1 ",t(25)," 500 1"
NPrint "floatc5 ",t(26)," 500 1"
NPrint "floatcn ",t(27)," 500 1"
NPrint "floatv1 ",t(28)," 500 1"
NPrint "floatv5 ",t(29)," 500 1"
NPrint "floatvn ",t(30)," 500 1"
NPrint "widec1 ",t(31)," 500 1"
NPrint "widec5 ",t(32)," 500 1"
NPrint "widecn ",t(33)," 500 1"
NPrint "widev1 ",t(34)," 500 1"
NPrint "widev5 ",t(35)," 500 1"
NPrint "widevn ",t(36)," 500 1"
NPrint "stringc1 ",t(37)," 500 1"
NPrint "stringc5 ",t(38)," 500 1"
NPrint "stringcn ",t(39)," 500 1"
NPrint "stringv1 ",t(40)," 500 1"
NPrint "stringv5 ",t(41)," 500 1"
NPrint "stringvn ",t(42)," 500 1"
NPrint "default ",t(43)," 500 1"
NPrint "code ",t(44)," 500 1"
NPrint "wordlong ",t(45)," 500 1"
NPrint "wordcalc ",t(46)," 500 1"
NPrint "popsel ",t(47)," 500 1"
End
tod:
th=Peek.b($bfd700)&255
th=(th LSL 8)+(Peek.b($bfd600)&255)
tl=Peek.b($bfd500)&255
tt=Peek.b($bfd400)&255
t2=Peek.b($bfd500)&255
If t2<>tl Then tt=Peek.b($bfd400)&255 : tl=t2
tl=(tl LSL 8)+tt
t2=Peek.b($bfd700)&255
t2=(t2 LSL 8)+(Peek.b($bfd600)&255)
If t2<>th OR tl<8 OR tl>65527 Then Goto tod
tt=-1-((th LSL 16)+tl)
Return
