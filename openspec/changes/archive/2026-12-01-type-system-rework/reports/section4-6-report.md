# Task 4.6: comparisons against the model (2026-11-28)

I evaluated the compound comparisons below with the model
(`exprmatrix candidates --exprs`, rule set TSR) under the contexts dl, if
and df, with q=20000.5 p=0.25 q2=14285.5 q3=3 w.w=3 v.w=-7 b.b=100
l.l=100000 m.l=-3 f.f=2.5 g.f=40001.0. The same lines then ran on the port
(base c22b77cdf, before this task's change) as a Blitz test. Every value
agrees with TSR. One probe line, `(l>q)*3` under df, was a mistake in the
probe: it is not a comparison at the top and gives -3 in both.
Columns: id, expression, P+ (the model's old rule), TSR (equal to the port).
A `!` marks a value where the model sees an overflow.

```
c01dl	q+q>40000	-1	-1
c01if	q+q>40000	T	T
c01df	q+q>40000	00000000!	800000C1
c02dl	q*2>40000	-1	-1
c02if	q*2>40000	T	T
c02df	q*2>40000	00000000!	800000C1
c03dl	l*q*2>0	-1	-1
c03if	l*q*2>0	T	T
c03df	l*q*2>0	00000000	800000C1
c04dl	q+q=40001	-1	-1
c04if	q+q=40001	T	T
c04df	q+q=40001	00000000!	800000C1
c05dl	-(q+q)<-40000	-1	-1
c05if	-(q+q)<-40000	T	T
c05df	-(q+q)<-40000	00000000!	800000C1
c06dl	q-l<0	-1	-1
c06if	q-l<0	T	T
c06df	q-l<0	800000C1	800000C1
c07dl	l/3>33333.3	-1	0
c07if	l/3>33333.3	T	F
c07df	l/3>33333.3	800000C1	00000000
c08dl	l/7>q2	-1	-1
c08if	l/7>q2	T	T
c08df	l/7>q2	00000000	800000C1
c09dl	w/2=1.5	-1	-1
c09if	w/2=1.5	T	T
c09df	w/2=1.5	800000C1	800000C1
c10dl	w/2>1	0	0
c10if	w/2>1	F	F
c10df	w/2>1	00000000	00000000
c11dl	w/2*2=w	0	0
c11if	w/2*2=w	F	F
c11df	w/2*2=w	00000000	00000000
c12dl	w/2*2<q3	0	-1
c12if	w/2*2<q3	F	T
c12df	w/2*2<q3	800000C1	800000C1
c13dl	b+b+b>255	-1	-1
c13if	b+b+b>255	T	T
c13df	b+b+b>255	800000C1	800000C1
c14dl	b*b>9000	-1	-1
c14if	b*b>9000	T	T
c14df	b*b>9000	800000C1	800000C1
c15dl	w*v<-20	-1	-1
c15if	w*v<-20	T	T
c15df	w*v<-20	800000C1	800000C1
c16dl	l*l>0	-1!	-1!
c16if	l*l>0	T!	T!
c16df	l*l>0	800000C1!	800000C1!
c17dl	l*m<0	-1	-1
c17if	l*m<0	T	T
c17df	l*m<0	800000C1	800000C1
c18dl	f*q>50000	-1	-1
c18if	f*q>50000	T	T
c18df	f*q>50000	800000C1	800000C1
c19dl	q+f>20003	0	0
c19if	q+f>20003	F	F
c19df	q+f>20003	00000000	00000000
c20dl	g=q+q	0!	-1
c20if	g=q+q	F!	T
c20df	g=q+q	00000000!	800000C1
c21dl	q+q=g	0!	-1
c21if	q+q=g	F!	T
c21df	q+q=g	00000000!	800000C1
c22dl	q*4>g	0!	-1
c22if	q*4>g	F!	T
c22df	q*4>g	00000000!	800000C1
c23dl	l>q	-1	-1
c23if	l>q	T	T
c23df	l>q	800000C1	800000C1
c24dl	q<l	-1	-1
c24if	q<l	T	T
c24df	q<l	800000C1	800000C1
c25dl	p<0.3	-1	-1
c25if	p<0.3	T	T
c25df	p<0.3	800000C1	800000C1
c26dl	p*p<0.0625	0	0
c26if	p*p<0.0625	F	F
c26df	p*p<0.0625	00000000	00000000
c27dl	(q+q)/2>20000	0!	-1
c27if	(q+q)/2>20000	F!	T
c27df	(q+q)/2>20000	00000000!	800000C1
c28dl	(q+q>40000)+1	0	0
c28if	(q+q>40000)+1	F	F
c28df	(q+q>40000)+1	80000041!	00000000
c29dl	(l>q)*3	-3	-3
c29if	(l>q)*3	T	T
c29df	(l>q)*3	C00000C2	C00000C2
c30dl	q+q>40000.25	0!	-1
c30if	q+q>40000.25	F!	T
c30df	q+q>40000.25	00000000!	800000C1
c31dl	q*q>400000000	-1	-1
c31if	q*q>400000000	T	T
c31df	q*q>400000000	00000000!	800000C1
c32dl	w+v>-5	-1	-1
c32if	w+v>-5	T	T
c32df	w+v>-5	800000C1	800000C1
c33dl	b-200<0	-1	-1
c33if	b-200<0	T	T
c33df	b-200<0	800000C1	800000C1
c34dl	l/3>33333	0	0
c34if	l/3>33333	F	F
c34df	l/3>33333	00000000	00000000
c35dl	l/3.0>33333	-1	-1
c35if	l/3.0>33333	T	T
c35df	l/3.0>33333	800000C1	800000C1
c36dl	m/2<-1	0	0
c36if	m/2<-1	F	F
c36df	m/2<-1	00000000	00000000
c37dl	m/2.0<-1	-1	-1
c37if	m/2.0<-1	T	T
c37df	m/2.0<-1	800000C1	800000C1
c38dl	q/0.5>40000	-1	-1
c38if	q/0.5>40000	T	T
c38df	q/0.5>40000	00000000	800000C1
c39dl	l+q>100000	-1	-1
c39if	l+q>100000	T	T
c39df	l+q>100000	800000C1	800000C1
c40dl	l-q*5<0	-1	-1
c40if	l-q*5<0	T	T
c40df	l-q*5<0	800000C1	800000C1
c41dl	f>l/3	0	0
c41if	f>l/3	F	F
c41df	f>l/3	00000000	00000000
c42dl	g>l/3	-1	-1
c42if	g>l/3	T	T
c42df	g>l/3	800000C1	800000C1
c43dl	g/3>l/3	0	0
c43if	g/3>l/3	F	F
c43df	g/3>l/3	00000000	00000000
c44dl	l/4>f*10000	0	0
c44if	l/4>f*10000	F	F
c44df	l/4>f*10000	00000000	00000000
c45dl	q+q<>40001	0	0
c45if	q+q<>40001	F	F
c45df	q+q<>40001	800000C1!	00000000
c46dl	q2*l>1428550000	0	0
c46if	q2*l>1428550000	F	F
c46df	q2*l>1428550000	00000000	00000000
c47dl	l/7=14285	-1	-1
c47if	l/7=14285	T	T
c47df	l/7=14285	800000C1	800000C1
c48dl	l/7<q2	0	0
c48if	l/7<q2	F	F
c48df	l/7<q2	800000C1	00000000
c49dl	q2>l/7	0	0
c49if	q2>l/7	F	F
c49df	q2>l/7	800000C1	00000000
c50dl	w/2<1.5	0	0
c50if	w/2<1.5	F	F
c50df	w/2<1.5	00000000	00000000
c51dl	1.5>w/2	0	0
c51if	1.5>w/2	F	F
c51df	1.5>w/2	00000000	00000000
c52dl	q*l>l*q	0	0
c52if	q*l>l*q	F	F
c52df	q*l>l*q	00000000	00000000
c53dl	b/2=50	-1	-1
c53if	b/2=50	T	T
c53df	b/2=50	800000C1	800000C1
c54dl	v/2=-3	-1	-1
c54if	v/2=-3	T	T
c54df	v/2=-3	800000C1	800000C1
c55dl	v/2<-3	0	0
c55if	v/2<-3	F	F
c55df	v/2<-3	00000000	00000000
c56dl	v Mod 4>2	0	0
c56if	v Mod 4>2	F	F
c56df	v Mod 4>2	00000000	00000000
c57dl	q Mod 7>2	0	0
c57if	q Mod 7>2	F	F
c57df	q Mod 7>2	00000000	00000000
```

## Other probes

- `If q*l` with q=16384, l=262144 (2^32): false on the base (the low 32
  bits of the whole part), true after the change; the model: true (no
  destination: a Float 4294967296). `While`/`Until` the same
  (expr-tsr-compare, case a_condition_with_a_wide_value).
- `While q*l AND n<1`: 0 on the port and by the rules (AND takes the 48.16
  operand as a Long, which wraps to 0).
- `l/3>13333.2` with l=40000 gives -1 on the port and 0 in the model,
  because the compiler judges the literal by its FFP value, which is exact
  in 16.16 (design.md, findings of 4.6; task 3.3).
- Select converts each Case to the Select's type before it compares:
  `Select w` (w=3) with `Case 3.5` matches; `Select w` (4467) with
  `Case l` (l=70003) matches; `Select l/3` (l=10) with `Case 10/3.0`
  matches. This is the open question of the report.
