; rob - review 2 of type-system-rework: operator speed (generated, not project infrastructure)
Dim t.l(41)
t0.l=0 : tt.l=0 : th.l=0 : tl.l=0 : t2.l=0 : i.l=0 : c.l=0
b1.b=11 : b2.b=7 : b3.b=0
w1.w=1234 : w2.w=57 : w3.w=0 : w5.w=20 : w6.w=3
l1.l=123456 : l2.l=789 : l3.l=0 : l4.l=100 : l5.l=20
q1.q=12.5 : q2.q=3.25 : q3.q=0 : q4.q=1.25
f1.f=12.5 : f2.f=3.25 : f3.f=0 : f4.f=1.25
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
For i=1 To 10000
b3=b1
Next
Gosub tod : t(2)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1+b2
Next
Gosub tod : t(3)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1-b2
Next
Gosub tod : t(4)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1*b2
Next
Gosub tod : t(5)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
b3=b1/b2
Next
Gosub tod : t(6)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
b3=b1 MOD b2
Next
Gosub tod : t(7)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=-b1
Next
Gosub tod : t(8)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1+1
Next
Gosub tod : t(9)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1*2
Next
Gosub tod : t(10)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1*10
Next
Gosub tod : t(11)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
b3=b1/2
Next
Gosub tod : t(12)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
b3=b1/10
Next
Gosub tod : t(13)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
b3=b1 MOD 10
Next
Gosub tod : t(14)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1+b2+b1
Next
Gosub tod : t(15)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1*b2+b1
Next
Gosub tod : t(16)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
b3=b1^b2
Next
Gosub tod : t(17)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1 LSL 3
Next
Gosub tod : t(18)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1 LSR 3
Next
Gosub tod : t(19)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1 ASR 3
Next
Gosub tod : t(20)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1 LSL sh
Next
Gosub tod : t(21)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1 LSR sh
Next
Gosub tod : t(22)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1 ASR sh
Next
Gosub tod : t(23)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1 AND b2
Next
Gosub tod : t(24)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1 OR b2
Next
Gosub tod : t(25)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1 EOR b2
Next
Gosub tod : t(26)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1&b2
Next
Gosub tod : t(27)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1|b2
Next
Gosub tod : t(28)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=NOT b1
Next
Gosub tod : t(29)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
b3=b1 AND 15
Next
Gosub tod : t(30)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
If b1<b2 Then c=1
Next
Gosub tod : t(31)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
If b1>b2 Then c=1
Next
Gosub tod : t(32)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
If b1=b2 Then c=1
Next
Gosub tod : t(33)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
If b1<>b2 Then c=1
Next
Gosub tod : t(34)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
If b1<=b2 Then c=1
Next
Gosub tod : t(35)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
If b1>5 Then c=1
Next
Gosub tod : t(36)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
If b1=0 Then c=1
Next
Gosub tod : t(37)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
If b1 Then c=1
Next
Gosub tod : t(38)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
c=b1<b2
Next
Gosub tod : t(39)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 10000
If b1>b2 AND b2<b1 Then c=1
Next
Gosub tod : t(40)=(tt-t0)&65535
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "asg ",t(2)," 10000 1"
NPrint "add ",t(3)," 10000 1"
NPrint "sub ",t(4)," 10000 1"
NPrint "mul ",t(5)," 10000 1"
NPrint "div ",t(6)," 2000 1"
NPrint "mod ",t(7)," 2000 1"
NPrint "neg ",t(8)," 10000 1"
NPrint "addc ",t(9)," 10000 1"
NPrint "mulc2 ",t(10)," 10000 1"
NPrint "mulc10 ",t(11)," 10000 1"
NPrint "divc2 ",t(12)," 2000 1"
NPrint "divc10 ",t(13)," 2000 1"
NPrint "modc10 ",t(14)," 2000 1"
NPrint "add3 ",t(15)," 10000 1"
NPrint "muladd ",t(16)," 10000 1"
NPrint "pow ",t(17)," 500 1"
NPrint "lslc ",t(18)," 10000 1"
NPrint "lsrc ",t(19)," 10000 1"
NPrint "asrc ",t(20)," 10000 1"
NPrint "lslv ",t(21)," 10000 1"
NPrint "lsrv ",t(22)," 10000 1"
NPrint "asrv ",t(23)," 10000 1"
NPrint "and ",t(24)," 10000 1"
NPrint "or ",t(25)," 10000 1"
NPrint "eor ",t(26)," 10000 1"
NPrint "amp ",t(27)," 10000 1"
NPrint "bar ",t(28)," 10000 1"
NPrint "not ",t(29)," 10000 1"
NPrint "andc ",t(30)," 10000 1"
NPrint "iflt ",t(31)," 10000 1"
NPrint "ifgt ",t(32)," 10000 1"
NPrint "ifeq ",t(33)," 10000 1"
NPrint "ifne ",t(34)," 10000 1"
NPrint "ifle ",t(35)," 10000 1"
NPrint "ifgtc ",t(36)," 10000 1"
NPrint "ifeq0 ",t(37)," 10000 1"
NPrint "iftrue ",t(38)," 10000 1"
NPrint "cmpval ",t(39)," 10000 1"
NPrint "ifand ",t(40)," 10000 1"
End
tod:
th=Peek.b($bfd700)&255
tl=Peek.b($bfd600)&255
t2=Peek.b($bfd700)&255
If t2<>th Then tl=Peek.b($bfd600)&255 : th=t2
tt=65535-((th LSL 8)+tl)
Return
