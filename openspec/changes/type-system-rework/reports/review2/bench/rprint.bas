; rprint - review 2 of type-system-rework: operator speed (generated, not project infrastructure)
Dim t.l(17)
t0.l=0 : tt.l=0 : th.l=0 : tl.l=0 : t2.l=0 : i.l=0 : c.l=0
b1.b=11 : b2.b=7 : b3.b=0
w1.w=1234 : w2.w=57 : w3.w=0 : w5.w=20 : w6.w=3
l1.l=123456 : l2.l=789 : l3.l=0 : l4.l=100 : l5.l=20
q1.q=12.5 : q2.q=3.25 : q3.q=0 : q4.q=1.25
f1.f=12.5 : f2.f=3.25 : f3.f=0 : f4.f=1.25
sh.w=3 : n=10
Dim aw.w(20)
BitMap 0,320,256,3
VWait 5
BLITZ
BitMapOutput 0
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
For i=1 To 500
Locate 0,0 : Print w1
Next
Gosub tod : t(2)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print w1+w2
Next
Gosub tod : t(3)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print l1
Next
Gosub tod : t(4)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print l1+l2
Next
Gosub tod : t(5)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print q1
Next
Gosub tod : t(6)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print q1+q2
Next
Gosub tod : t(7)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print q1*q2
Next
Gosub tod : t(8)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print w5*w2
Next
Gosub tod : t(9)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print w1/w2
Next
Gosub tod : t(10)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print b1
Next
Gosub tod : t(11)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print b1+b2
Next
Gosub tod : t(12)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print f1
Next
Gosub tod : t(13)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print f1+f2
Next
Gosub tod : t(14)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print l4*q2
Next
Gosub tod : t(15)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 500
Locate 0,0 : Print 1
Next
Gosub tod : t(16)=(tt-t0)&65535
VWait 2
AMIGA
DefaultOutput
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "pr_w ",t(2)," 500 1"
NPrint "pr_ww_add ",t(3)," 500 1"
NPrint "pr_l ",t(4)," 500 1"
NPrint "pr_ll_add ",t(5)," 500 1"
NPrint "pr_q ",t(6)," 500 1"
NPrint "pr_qq_add ",t(7)," 500 1"
NPrint "pr_qq_mul ",t(8)," 500 1"
NPrint "pr_ww_mul ",t(9)," 500 1"
NPrint "pr_ww_div ",t(10)," 500 1"
NPrint "pr_b ",t(11)," 500 1"
NPrint "pr_bb_add ",t(12)," 500 1"
NPrint "pr_f ",t(13)," 500 1"
NPrint "pr_ff_add ",t(14)," 500 1"
NPrint "pr_lq_mul ",t(15)," 500 1"
NPrint "pr_c ",t(16)," 500 1"
End
tod:
th=Peek.b($bfd700)&255
tl=Peek.b($bfd600)&255
t2=Peek.b($bfd700)&255
If t2<>th Then tl=Peek.b($bfd600)&255 : th=t2
tt=65535-((th LSL 8)+tl)
Return
