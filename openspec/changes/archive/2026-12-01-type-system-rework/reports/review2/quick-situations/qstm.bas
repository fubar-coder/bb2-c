; qstm - statements of the Quick situations (generated, throw-away)
Dim t.l(28)
t0.l=0 : tt.l=0 : th.l=0 : tl.l=0 : t2.l=0 : i.l=0 : c.l=0
b1.b=11 : b2.b=7 : b3.b=0
w1.w=1234 : w2.w=57 : w3.w=0 : w5.w=20 : w6.w=3
l1.l=123456 : l2.l=789 : l3.l=0 : l4.l=100 : l5.l=20
q1.q=12.5 : q2.q=3.25 : q3.q=0 : q4.q=1.25
sh.w=3 : n=10
Dim aw.w(20)
VWait 5
BLITZ
Poke.b $bfde00,0 : Poke.b $bfdf00,0
Poke.b $bfd400,99 : Poke.b $bfd500,0
Poke.b $bfd600,$ff : Poke.b $bfd700,$ff
Poke.b $bfdf00,$51 : Poke.b $bfde00,$11
VWait 2
Gosub tod : t0=tt
For i=1 To 20000
Next
Gosub tod : t(0)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 150000
Next
Gosub tod : t(1)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=(q1+q2)/2
Next
Gosub tod : t(2)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=(q1+q2)*q4
Next
Gosub tod : t(3)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=(q1-q2)*0.5
Next
Gosub tod : t(4)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=(q1+q2)*2
Next
Gosub tod : t(5)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1/2+q2
Next
Gosub tod : t(6)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*2+q2
Next
Gosub tod : t(7)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If q1+q2+q4>q1 Then c=1
Next
Gosub tod : t(8)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If q1-q2<0 Then c=1
Next
Gosub tod : t(9)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If q1*2>q4 Then c=1
Next
Gosub tod : t(10)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=q1*2
Next
Gosub tod : t(11)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=q1/2
Next
Gosub tod : t(12)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=q1*2
Next
Gosub tod : t(13)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1+q2-q4+q1
Next
Gosub tod : t(14)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1+l4-w1
Next
Gosub tod : t(15)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=-q1+q2
Next
Gosub tod : t(16)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*w2+q2
Next
Gosub tod : t(17)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
c=aw(q2+q4)
Next
Gosub tod : t(18)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1/4
Next
Gosub tod : t(19)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*4
Next
Gosub tod : t(20)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*0.25
Next
Gosub tod : t(21)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=q1+q2+q4
Next
Gosub tod : t(22)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=q1+q2+q4
Next
Gosub tod : t(23)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=q1*q2
Next
Gosub tod : t(24)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=(q1+q2)/q4
Next
Gosub tod : t(25)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*(q2+q4)
Next
Gosub tod : t(26)=(tt-t0)&65535
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "avg ",t(2)," 2000 1"
NPrint "summul ",t(3)," 2000 1"
NPrint "diffhalf ",t(4)," 2000 1"
NPrint "sum2 ",t(5)," 2000 1"
NPrint "half_add ",t(6)," 2000 1"
NPrint "dbl_add ",t(7)," 2000 1"
NPrint "if3 ",t(8)," 2000 1"
NPrint "ifdiff0 ",t(9)," 2000 1"
NPrint "ifdbl ",t(10)," 2000 1"
NPrint "l_dbl ",t(11)," 2000 1"
NPrint "w_half ",t(12)," 2000 1"
NPrint "w_dbl ",t(13)," 2000 1"
NPrint "add4 ",t(14)," 2000 1"
NPrint "mixadd ",t(15)," 2000 1"
NPrint "negadd ",t(16)," 2000 1"
NPrint "wmuladd ",t(17)," 2000 1"
NPrint "idxsum ",t(18)," 2000 1"
NPrint "div4 ",t(19)," 2000 1"
NPrint "mul4 ",t(20)," 2000 1"
NPrint "mulq ",t(21)," 2000 1"
NPrint "w_sum3 ",t(22)," 2000 1"
NPrint "l_sum3 ",t(23)," 2000 1"
NPrint "w_mul ",t(24)," 2000 1"
NPrint "sumdivq ",t(25)," 2000 1"
NPrint "mulsum ",t(26)," 2000 1"
End
tod:
th=Peek.b($bfd700)&255
tl=Peek.b($bfd600)&255
t2=Peek.b($bfd700)&255
If t2<>th Then tl=Peek.b($bfd600)&255 : th=t2
tt=65535-((th LSL 8)+tl)
Return
