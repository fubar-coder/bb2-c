DEFTYPE .q q1,q2,q3,q4,q5,q6,t
DEFTYPE .l l1,l2,l3,m
DEFTYPE .w w1
Dim a.q(4,4,4)
Function.q f{a.q,b.q,c.q,d.q,e.q,g.q}
  Function Return a+b*2+c*4+d*8+e*16+g*32
End Function
Function.l h{a.l,b.l,c.l,d.l}
  Function Return a+b*10+c*100+d*1000
End Function
q1=1.5:q2=2.25:q4=3.5:q5=-4.75:q6=5.125:l2=1000
t=q5*q6
q3=q1*q2:NPrint "r0 qmx ",q3
q3=q1+q2*q4:NPrint "r1 qmw ",q3
q3=q1+(q2+q4*q5):NPrint "r2 qmw ",q3
q3=q1+(q2+(q4+q5*q6)):NPrint "r3 qmw ",q3," ",q1+(q2+(q4+t))
q3=q1+(q2+(q4+(q6+q5*q6))):NPrint "r4 qmw ",q3
l1=q1*q2:NPrint "r0 qq ",l1
l1=l2+q1*q2:NPrint "r1 qq ",l1
l1=h{q1*q2,q2*q4,q4*q6,q6*q6}:NPrint "par qq ",l1
q3=q6 Mod q2:NPrint "r0 mod ",q3
q3=q1+q6 Mod q2:NPrint "r1 mod ",q3
q3=q1+(q2+(q6 Mod q2)):NPrint "r2 mod ",q3
q3=q1+(q2+(q4+(q6 Mod q2))):NPrint "r3 mod ",q3
q3=q6 Mod 2.25:NPrint "r0 modc ",q3
q3=f{q1*q2,q1*q4,q1*q6,q2*q4,q2*q6,q4*q6}:NPrint "par qmx ",q3
q3=f{q6 Mod q2,q6 Mod q1,q4 Mod q2,q4 Mod q1,q6 Mod q4,q5 Mod q2}:NPrint "par mod ",q3
a(1,2,3)=7.5
q3=a(q1*1.0-0.5,q2*q1-1.375,q4*q1-2.25):NPrint "idx ",q3
a(q1*1.0-0.5,q2*q1-1.375,q4*q1-2.25)=q1*q2:NPrint "lhs ",a(1,2,3)
q3=q1+(q2+(q4+Abs(q5*q6))):NPrint "fn deep ",q3
q3=q1+(q2+(q4+f{q5*q6,q1*q2,q1,q2,q4,q6})):NPrint "proc deep ",q3
a$=Str$(q1*q2)+Str$(q4*q6):NPrint a$
If q1*q2<q4*q6 Then NPrint "cmp ok"
For q3=q1*q2 To q4*q6 Step q1*q4:l3+1:Next:NPrint "for ",l3
Select q1*q2
Case q1*q2:NPrint "sel ok"
End Select
Poke.l ?dat,q1*q4:NPrint "poke ",Peek.l(?dat)
w1=q1*q2+q4*q6:NPrint "w ",w1
End
dat: Dc.l 0
