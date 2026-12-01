; rmixq - review 2 of type-system-rework: operator speed (generated, not project infrastructure)
Dim t.l(44)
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
q3=w1+w2
Next
Gosub tod : t(2)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=w5*w2
Next
Gosub tod : t(3)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=w1/w2
Next
Gosub tod : t(4)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=l4/l5
Next
Gosub tod : t(5)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=l4+l5
Next
Gosub tod : t(6)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=l4*l5
Next
Gosub tod : t(7)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=b1+b2
Next
Gosub tod : t(8)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=b1/b2
Next
Gosub tod : t(9)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=l4*q2
Next
Gosub tod : t(10)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=l4+q2
Next
Gosub tod : t(11)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=l4/q2
Next
Gosub tod : t(12)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1/l5
Next
Gosub tod : t(13)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1+w2
Next
Gosub tod : t(14)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*w2
Next
Gosub tod : t(15)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1/w2
Next
Gosub tod : t(16)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=w2/q2
Next
Gosub tod : t(17)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=w1*0.5
Next
Gosub tod : t(18)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*0.5
Next
Gosub tod : t(19)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1+0.5
Next
Gosub tod : t(20)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*1.5
Next
Gosub tod : t(21)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1/4
Next
Gosub tod : t(22)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1/3
Next
Gosub tod : t(23)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1/100
Next
Gosub tod : t(24)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=(l4/l5)/w2
Next
Gosub tod : t(25)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=(w1/w2)/w5
Next
Gosub tod : t(26)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1+q2+q4
Next
Gosub tod : t(27)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*q2+q4
Next
Gosub tod : t(28)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*q2*q4
Next
Gosub tod : t(29)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*q2+q4*q2
Next
Gosub tod : t(30)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=-w1
Next
Gosub tod : t(31)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=w2 LSL 3
Next
Gosub tod : t(32)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1 LSL 2+q2
Next
Gosub tod : t(33)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1 ASR 2+q2
Next
Gosub tod : t(34)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=f1*q2
Next
Gosub tod : t(35)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=f1*f2
Next
Gosub tod : t(36)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=f1+f2
Next
Gosub tod : t(37)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=q1*0.3
Next
Gosub tod : t(38)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=w1/w2+q1
Next
Gosub tod : t(39)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=Int(q1)
Next
Gosub tod : t(40)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=Frac(q1)
Next
Gosub tod : t(41)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=Abs(q1)
Next
Gosub tod : t(42)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
q3=Sgn(q1)
Next
Gosub tod : t(43)=(tt-t0)&65535
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "q_ww_add ",t(2)," 2000 1"
NPrint "q_ww_mul ",t(3)," 2000 1"
NPrint "q_ww_div ",t(4)," 2000 1"
NPrint "q_ll_div ",t(5)," 2000 1"
NPrint "q_ll_add ",t(6)," 2000 1"
NPrint "q_ll_mul ",t(7)," 2000 1"
NPrint "q_bb_add ",t(8)," 2000 1"
NPrint "q_bb_div ",t(9)," 2000 1"
NPrint "q_lq_mul ",t(10)," 2000 1"
NPrint "q_lq_add ",t(11)," 2000 1"
NPrint "q_lq_div ",t(12)," 2000 1"
NPrint "q_ql_div ",t(13)," 2000 1"
NPrint "q_qw_add ",t(14)," 2000 1"
NPrint "q_qw_mul ",t(15)," 2000 1"
NPrint "q_qw_div ",t(16)," 2000 1"
NPrint "q_wq_div ",t(17)," 2000 1"
NPrint "q_wc_half ",t(18)," 2000 1"
NPrint "q_qc_half ",t(19)," 2000 1"
NPrint "q_qc_add_half ",t(20)," 2000 1"
NPrint "q_qc_mul15 ",t(21)," 2000 1"
NPrint "q_qc_div4 ",t(22)," 2000 1"
NPrint "q_qc_div3 ",t(23)," 2000 1"
NPrint "q_qc_div100 ",t(24)," 2000 1"
NPrint "q_nest_div ",t(25)," 2000 1"
NPrint "q_nest_div_w ",t(26)," 2000 1"
NPrint "q_qqq_add ",t(27)," 2000 1"
NPrint "q_qq_muladd ",t(28)," 2000 1"
NPrint "q_qq_mulmul ",t(29)," 2000 1"
NPrint "q_sumprod ",t(30)," 2000 1"
NPrint "q_w_asg_neg ",t(31)," 2000 1"
NPrint "q_w_lsl ",t(32)," 2000 1"
NPrint "q_q_lsl_add ",t(33)," 2000 1"
NPrint "q_q_asr_add ",t(34)," 2000 1"
NPrint "q_fq_mul ",t(35)," 2000 1"
NPrint "q_ff_mul ",t(36)," 2000 1"
NPrint "q_ff_add ",t(37)," 2000 1"
NPrint "q_fc ",t(38)," 2000 1"
NPrint "q_wdiv_add ",t(39)," 2000 1"
NPrint "q_q_int ",t(40)," 2000 1"
NPrint "q_q_frac ",t(41)," 2000 1"
NPrint "q_q_abs ",t(42)," 2000 1"
NPrint "q_q_sgn ",t(43)," 2000 1"
End
tod:
th=Peek.b($bfd700)&255
tl=Peek.b($bfd600)&255
t2=Peek.b($bfd700)&255
If t2<>th Then tl=Peek.b($bfd600)&255 : th=t2
tt=65535-((th LSL 8)+tl)
Return
