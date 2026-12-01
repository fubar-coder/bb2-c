; rmixl - review 2 of type-system-rework: operator speed (generated, not project infrastructure)
Dim t.l(48)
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
For i=1 To 2000
l3=w1+w2
Next
Gosub tod : t(2)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=w1-w2
Next
Gosub tod : t(3)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=w1*w2
Next
Gosub tod : t(4)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=w1/w2
Next
Gosub tod : t(5)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=w1 MOD w2
Next
Gosub tod : t(6)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=b1+b2
Next
Gosub tod : t(7)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=b1*b2
Next
Gosub tod : t(8)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=l1+w1
Next
Gosub tod : t(9)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=l1*w2
Next
Gosub tod : t(10)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=l1/w2
Next
Gosub tod : t(11)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=l1+q1
Next
Gosub tod : t(12)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=l1*q2
Next
Gosub tod : t(13)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=l4/q2
Next
Gosub tod : t(14)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=q1+q2
Next
Gosub tod : t(15)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=q1*q2
Next
Gosub tod : t(16)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=q1/q2
Next
Gosub tod : t(17)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=w1*q2
Next
Gosub tod : t(18)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=w1+q2
Next
Gosub tod : t(19)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=l4*f2
Next
Gosub tod : t(20)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=f1+q1
Next
Gosub tod : t(21)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=w1*0.5
Next
Gosub tod : t(22)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=l1*0.5
Next
Gosub tod : t(23)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=l1/2
Next
Gosub tod : t(24)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=-w1
Next
Gosub tod : t(25)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=w1 LSL 3
Next
Gosub tod : t(26)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=w1 LSR 3
Next
Gosub tod : t(27)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=NOT w1
Next
Gosub tod : t(28)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=w1 AND w2
Next
Gosub tod : t(29)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=q1 LSL 2
Next
Gosub tod : t(30)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
l3=q1 AND 7
Next
Gosub tod : t(31)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=b1+b2
Next
Gosub tod : t(32)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=b1*b2
Next
Gosub tod : t(33)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=w1+q1
Next
Gosub tod : t(34)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=w1*q2
Next
Gosub tod : t(35)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=q1*q2
Next
Gosub tod : t(36)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=q1+q2
Next
Gosub tod : t(37)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=w1*0.5
Next
Gosub tod : t(38)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=l1/l2
Next
Gosub tod : t(39)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=l1+l2
Next
Gosub tod : t(40)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=f1*f2
Next
Gosub tod : t(41)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=w1/2+w2
Next
Gosub tod : t(42)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=w1+l2
Next
Gosub tod : t(43)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
w3=w1/w2*w2
Next
Gosub tod : t(44)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
b3=w1+w2
Next
Gosub tod : t(45)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
b3=b1+q2
Next
Gosub tod : t(46)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
b3=b1/b2
Next
Gosub tod : t(47)=(tt-t0)&65535
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "l_ww_add ",t(2)," 2000 1"
NPrint "l_ww_sub ",t(3)," 2000 1"
NPrint "l_ww_mul ",t(4)," 2000 1"
NPrint "l_ww_div ",t(5)," 2000 1"
NPrint "l_ww_mod ",t(6)," 2000 1"
NPrint "l_bb_add ",t(7)," 2000 1"
NPrint "l_bb_mul ",t(8)," 2000 1"
NPrint "l_lw_add ",t(9)," 2000 1"
NPrint "l_lw_mul ",t(10)," 2000 1"
NPrint "l_lw_div ",t(11)," 2000 1"
NPrint "l_lq_add ",t(12)," 2000 1"
NPrint "l_lq_mul ",t(13)," 2000 1"
NPrint "l_lq_div ",t(14)," 2000 1"
NPrint "l_qq_add ",t(15)," 2000 1"
NPrint "l_qq_mul ",t(16)," 2000 1"
NPrint "l_qq_div ",t(17)," 2000 1"
NPrint "l_wq_mul ",t(18)," 2000 1"
NPrint "l_wq_add ",t(19)," 2000 1"
NPrint "l_lf_mul ",t(20)," 2000 1"
NPrint "l_fq_add ",t(21)," 2000 1"
NPrint "l_wc_half ",t(22)," 2000 1"
NPrint "l_lc_half ",t(23)," 2000 1"
NPrint "l_l_divc2 ",t(24)," 2000 1"
NPrint "l_w_neg ",t(25)," 2000 1"
NPrint "l_w_lsl ",t(26)," 2000 1"
NPrint "l_w_lsr ",t(27)," 2000 1"
NPrint "l_w_not ",t(28)," 2000 1"
NPrint "l_ww_and ",t(29)," 2000 1"
NPrint "l_q_lsl ",t(30)," 2000 1"
NPrint "l_q_and ",t(31)," 2000 1"
NPrint "w_bb_add ",t(32)," 2000 1"
NPrint "w_bb_mul ",t(33)," 2000 1"
NPrint "w_wq_add ",t(34)," 2000 1"
NPrint "w_wq_mul ",t(35)," 2000 1"
NPrint "w_qq_mul ",t(36)," 2000 1"
NPrint "w_qq_add ",t(37)," 2000 1"
NPrint "w_wc_half ",t(38)," 2000 1"
NPrint "w_ll_div ",t(39)," 2000 1"
NPrint "w_ll_add ",t(40)," 2000 1"
NPrint "w_ff_mul ",t(41)," 2000 1"
NPrint "w_divadd ",t(42)," 2000 1"
NPrint "w_wl_add ",t(43)," 2000 1"
NPrint "w_ww_divmul ",t(44)," 2000 1"
NPrint "b_ww_add ",t(45)," 2000 1"
NPrint "b_bq_add ",t(46)," 2000 1"
NPrint "b_bb_div ",t(47)," 2000 1"
End
tod:
th=Peek.b($bfd700)&255
tl=Peek.b($bfd600)&255
t2=Peek.b($bfd700)&255
If t2<>th Then tl=Peek.b($bfd600)&255 : th=t2
tt=65535-((th LSL 8)+tl)
Return
