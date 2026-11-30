; rmixc - review 2 of type-system-rework: operator speed (generated, not project infrastructure)
Dim t.l(43)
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
If w1<l1 Then c=1
Next
Gosub tod : t(2)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If l1<w1 Then c=1
Next
Gosub tod : t(3)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If b1<w1 Then c=1
Next
Gosub tod : t(4)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If q1<l4 Then c=1
Next
Gosub tod : t(5)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If l4<q1 Then c=1
Next
Gosub tod : t(6)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If q1<w2 Then c=1
Next
Gosub tod : t(7)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If w2<q1 Then c=1
Next
Gosub tod : t(8)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If f1<q2 Then c=1
Next
Gosub tod : t(9)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If f1<w2 Then c=1
Next
Gosub tod : t(10)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If f1<l4 Then c=1
Next
Gosub tod : t(11)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If w1+w2>w5 Then c=1
Next
Gosub tod : t(12)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If l1+l2>l4 Then c=1
Next
Gosub tod : t(13)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If q1+q2>q4 Then c=1
Next
Gosub tod : t(14)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If q1*q2>q4 Then c=1
Next
Gosub tod : t(15)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If l4*q2>q1 Then c=1
Next
Gosub tod : t(16)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If w5*w2>w1 Then c=1
Next
Gosub tod : t(17)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If w1/w2>w5 Then c=1
Next
Gosub tod : t(18)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If w1=1234 Then c=1
Next
Gosub tod : t(19)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If q1=12.5 Then c=1
Next
Gosub tod : t(20)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If q1>0 Then c=1
Next
Gosub tod : t(21)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If f1>0 Then c=1
Next
Gosub tod : t(22)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If q1<100 Then c=1
Next
Gosub tod : t(23)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If l1 AND 1 Then c=1
Next
Gosub tod : t(24)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If w1 AND 1 Then c=1
Next
Gosub tod : t(25)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If w1 MOD 2=0 Then c=1
Next
Gosub tod : t(26)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If n/2=Int(n/2) Then c=1
Next
Gosub tod : t(27)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If b1<b2 Then c=1
Next
Gosub tod : t(28)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If b1=11 Then c=1
Next
Gosub tod : t(29)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If q1>q2 AND q1<q4 Then c=1
Next
Gosub tod : t(30)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If NOT w1 Then c=1
Next
Gosub tod : t(31)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
If w1=1 OR w2=57 Then c=1
Next
Gosub tod : t(32)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
n=n+1
Next
Gosub tod : t(33)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
n=n-1
Next
Gosub tod : t(34)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
n=w1
Next
Gosub tod : t(35)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
n=w1*3
Next
Gosub tod : t(36)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
n=l4*2
Next
Gosub tod : t(37)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
c=aw(w2)
Next
Gosub tod : t(38)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
c=aw(w2+1)
Next
Gosub tod : t(39)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
c=aw(q2)
Next
Gosub tod : t(40)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
c=aw(q2+1)
Next
Gosub tod : t(41)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
c=aw(w6*2+1)
Next
Gosub tod : t(42)=(tt-t0)&65535
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "if_wl ",t(2)," 2000 1"
NPrint "if_lw ",t(3)," 2000 1"
NPrint "if_bw ",t(4)," 2000 1"
NPrint "if_ql ",t(5)," 2000 1"
NPrint "if_lq ",t(6)," 2000 1"
NPrint "if_qw ",t(7)," 2000 1"
NPrint "if_wq ",t(8)," 2000 1"
NPrint "if_fq ",t(9)," 2000 1"
NPrint "if_fw ",t(10)," 2000 1"
NPrint "if_fl ",t(11)," 2000 1"
NPrint "if_ww_add ",t(12)," 2000 1"
NPrint "if_ll_add ",t(13)," 2000 1"
NPrint "if_qq_add ",t(14)," 2000 1"
NPrint "if_qq_mul ",t(15)," 2000 1"
NPrint "if_lq_mul ",t(16)," 2000 1"
NPrint "if_ww_mul ",t(17)," 2000 1"
NPrint "if_ww_div ",t(18)," 2000 1"
NPrint "if_w_c ",t(19)," 2000 1"
NPrint "if_q_c ",t(20)," 2000 1"
NPrint "if_q_gt0 ",t(21)," 2000 1"
NPrint "if_f_gt0 ",t(22)," 2000 1"
NPrint "if_q_ltc ",t(23)," 2000 1"
NPrint "if_l_and ",t(24)," 2000 1"
NPrint "if_w_and ",t(25)," 2000 1"
NPrint "if_w_mod ",t(26)," 2000 1"
NPrint "if_n_half ",t(27)," 2000 1"
NPrint "if_bb ",t(28)," 2000 1"
NPrint "if_b_c ",t(29)," 2000 1"
NPrint "if_q_andq ",t(30)," 2000 1"
NPrint "if_not ",t(31)," 2000 1"
NPrint "if_w_or ",t(32)," 2000 1"
NPrint "n_inc ",t(33)," 2000 1"
NPrint "n_dec ",t(34)," 2000 1"
NPrint "n_asg_w ",t(35)," 2000 1"
NPrint "n_mulc ",t(36)," 2000 1"
NPrint "n_lmul ",t(37)," 2000 1"
NPrint "arr_w ",t(38)," 2000 1"
NPrint "arr_wadd ",t(39)," 2000 1"
NPrint "arr_q ",t(40)," 2000 1"
NPrint "arr_qadd ",t(41)," 2000 1"
NPrint "arr_wmul ",t(42)," 2000 1"
End
tod:
th=Peek.b($bfd700)&255
tl=Peek.b($bfd600)&255
t2=Peek.b($bfd700)&255
If t2<>th Then tl=Peek.b($bfd600)&255 : th=t2
tt=65535-((th LSL 8)+tl)
Return
