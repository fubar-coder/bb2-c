; rcand - review 2 of type-system-rework: candidate code sequences (inline assembler; generated, not project infrastructure)
Dim t.l(21)
t0.l=0 : tt.l=0 : th.l=0 : tl.l=0 : t2.l=0 : i.l=0 : r.l=0 : f.f=0 : q.q=0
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
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
Next
Gosub tod : t(2)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
Next
Gosub tod : t(3)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
ADD.l d1,d0
BVC.s an1
ADD.l d0,d0
SUBX.l d0,d0
BCHG #31,d0
an1:
Next
Gosub tod : t(4)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
ADD.l d1,d0
BVS ovf
Next
Gosub tod : t(5)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l d0,d1
ADD.l d1,d1
SUBX.l d1,d1
NEG.l d0
NEGX.l d1
MOVE.l d0,d2
ADD.l d2,d2
SUBX.l d2,d2
CMP.l d1,d2
BEQ.s nn1
MOVE.l d1,d0
ADD.l d0,d0
SUBX.l d0,d0
NOT.l d0
BCHG #31,d0
nn1:
Next
Gosub tod : t(6)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
NEG.l d0
BVC.s nb1
SUBQ.l #1,d0
nb1:
Next
Gosub tod : t(7)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
MOVE.l d1,d2
MOVE.l d0,d1
ADD.l d1,d1
SUBX.l d1,d1
MOVE.l d2,d3
ADD.l d3,d3
SUBX.l d3,d3
ADD.l d2,d0
ADDX.l d3,d1
MOVE.l #$C8000,d2
MOVE.l d2,d3
ADD.l d3,d3
SUBX.l d3,d3
ADD.l d2,d0
ADDX.l d3,d1
MOVE.l d0,d2
ADD.l d2,d2
SUBX.l d2,d2
CMP.l d1,d2
BEQ.s a3n
MOVE.l d1,d0
ADD.l d0,d0
SUBX.l d0,d0
NOT.l d0
BCHG #31,d0
a3n:
Next
Gosub tod : t(8)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
ADD.l d1,d0
BVS ovf
MOVE.l #$C8000,d1
ADD.l d1,d0
BVS ovf
Next
Gosub tod : t(9)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
JSR qmo
Next
Gosub tod : t(10)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #-$C8000,d0
MOVE.l #$34000,d1
JSR qmo
Next
Gosub tod : t(11)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
MOVE.l d1,d2
MOVE.l d0,d1
ADD.l d1,d1
SUBX.l d1,d1
MOVE.l d2,d3
ADD.l d3,d3
SUBX.l d3,d3
SysJsr $D611
MOVE.l d0,d2
ADD.l d2,d2
SUBX.l d2,d2
CMP.l d1,d2
BEQ.s mn1
MOVE.l d1,d0
ADD.l d0,d0
SUBX.l d0,d0
NOT.l d0
BCHG #31,d0
mn1:
Next
Gosub tod : t(12)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
JSR qms
Next
Gosub tod : t(13)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #-$C8000,d0
MOVE.l #$34000,d1
JSR qms
Next
Gosub tod : t(14)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #-$C8000,d0
MOVE.l #$34000,d1
MOVE.l d1,d2
MOVE.l d0,d1
ADD.l d1,d1
SUBX.l d1,d1
MOVE.l d2,d3
ADD.l d3,d3
SUBX.l d3,d3
SysJsr $D611
MOVE.l d0,d2
ADD.l d2,d2
SUBX.l d2,d2
CMP.l d1,d2
BEQ.s mn2
MOVE.l d1,d0
ADD.l d0,d0
SUBX.l d0,d0
NOT.l d0
BCHG #31,d0
mn2:
Next
Gosub tod : t(15)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
JSR q2f
Next
Gosub tod : t(16)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$4000,d0
JSR q2f
Next
Gosub tod : t(17)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE #1234,d0
MOVE #57,d1
JSR wmn
Next
Gosub tod : t(18)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE #1234,d0
MOVE #57,d1
JSR wmc
Next
Gosub tod : t(19)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE #1234,d0
MOVE #57,d1
JSR wmo
Next
Gosub tod : t(20)=(tt-t0)&65535
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "load2 ",t(2)," 2000 1"
NPrint "load1 ",t(3)," 2000 1"
NPrint "add_now ",t(4)," 2000 1"
NPrint "add_bvs ",t(5)," 2000 1"
NPrint "neg_now ",t(6)," 2000 1"
NPrint "neg_bvc ",t(7)," 2000 1"
NPrint "add3_now ",t(8)," 2000 1"
NPrint "add3_bvs ",t(9)," 2000 1"
NPrint "mul_orig ",t(10)," 2000 1"
NPrint "mul_orig_neg ",t(11)," 2000 1"
NPrint "mul_now ",t(12)," 2000 1"
NPrint "mul_cand ",t(13)," 2000 1"
NPrint "mul_cand_neg ",t(14)," 2000 1"
NPrint "mul_now_neg ",t(15)," 2000 1"
NPrint "q2f_cand ",t(16)," 2000 1"
NPrint "q2f_cand_small ",t(17)," 2000 1"
NPrint "wmod_now ",t(18)," 2000 1"
NPrint "wmod_cand ",t(19)," 2000 1"
NPrint "wmod_orig ",t(20)," 2000 1"
MOVE.l #$C8000,d0 : MOVE.l #$34000,d1 : JSR qms : PutReg d0,r
NPrint "; qms $C8000 $34000 ",Hex$(r)
MOVE.l #-$C8000,d0 : MOVE.l #$34000,d1 : JSR qms : PutReg d0,r
NPrint "; qms -$C8000 $34000 ",Hex$(r)
MOVE.l #-$C8000,d0 : MOVE.l #-$34000,d1 : JSR qms : PutReg d0,r
NPrint "; qms -$C8000 -$34000 ",Hex$(r)
MOVE.l #$7FFF0000,d0 : MOVE.l #$20000,d1 : JSR qms : PutReg d0,r
NPrint "; qms $7FFF0000 $20000 ",Hex$(r)
MOVE.l #-$7FFF0000,d0 : MOVE.l #$20000,d1 : JSR qms : PutReg d0,r
NPrint "; qms -$7FFF0000 $20000 ",Hex$(r)
MOVE.l #$18000,d0 : MOVE.l #$18000,d1 : JSR qms : PutReg d0,r
NPrint "; qms $18000 $18000 ",Hex$(r)
MOVE.l #-$18000,d0 : MOVE.l #$18000,d1 : JSR qms : PutReg d0,r
NPrint "; qms -$18000 $18000 ",Hex$(r)
MOVE.l #$10001,d0 : MOVE.l #$1,d1 : JSR qms : PutReg d0,r
NPrint "; qms $10001 $1 ",Hex$(r)
MOVE.l #-$10001,d0 : MOVE.l #$1,d1 : JSR qms : PutReg d0,r
NPrint "; qms -$10001 $1 ",Hex$(r)
MOVE.l #$80000000,d0 : MOVE.l #$10000,d1 : JSR qms : PutReg d0,r
NPrint "; qms $80000000 $10000 ",Hex$(r)
MOVE.l #$80000000,d0 : MOVE.l #-$10000,d1 : JSR qms : PutReg d0,r
NPrint "; qms $80000000 -$10000 ",Hex$(r)
MOVE.l #$1,d0 : MOVE.l #-$1,d1 : JSR qms : PutReg d0,r
NPrint "; qms $1 -$1 ",Hex$(r)
MOVE.l #$C8000,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f $C8000 ",Hex$(r)
Poke.l &q,$C8000 : f=q : r=Peek.l(&f)
NPrint "; qutofl $C8000 ",Hex$(r)
MOVE.l #$4000,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f $4000 ",Hex$(r)
Poke.l &q,$4000 : f=q : r=Peek.l(&f)
NPrint "; qutofl $4000 ",Hex$(r)
MOVE.l #-$C8000,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f -$C8000 ",Hex$(r)
Poke.l &q,-$C8000 : f=q : r=Peek.l(&f)
NPrint "; qutofl -$C8000 ",Hex$(r)
MOVE.l #$1,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f $1 ",Hex$(r)
Poke.l &q,$1 : f=q : r=Peek.l(&f)
NPrint "; qutofl $1 ",Hex$(r)
MOVE.l #$7FFFFFFF,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f $7FFFFFFF ",Hex$(r)
Poke.l &q,$7FFFFFFF : f=q : r=Peek.l(&f)
NPrint "; qutofl $7FFFFFFF ",Hex$(r)
MOVE.l #$80000000,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f $80000000 ",Hex$(r)
Poke.l &q,$80000000 : f=q : r=Peek.l(&f)
NPrint "; qutofl $80000000 ",Hex$(r)
MOVE.l #$12345678,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f $12345678 ",Hex$(r)
Poke.l &q,$12345678 : f=q : r=Peek.l(&f)
NPrint "; qutofl $12345678 ",Hex$(r)
MOVE.l #-$12345678,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f -$12345678 ",Hex$(r)
Poke.l &q,-$12345678 : f=q : r=Peek.l(&f)
NPrint "; qutofl -$12345678 ",Hex$(r)
MOVE.l #$FFFFFF,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f $FFFFFF ",Hex$(r)
Poke.l &q,$FFFFFF : f=q : r=Peek.l(&f)
NPrint "; qutofl $FFFFFF ",Hex$(r)
MOVE.l #$1FFFFFF,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f $1FFFFFF ",Hex$(r)
Poke.l &q,$1FFFFFF : f=q : r=Peek.l(&f)
NPrint "; qutofl $1FFFFFF ",Hex$(r)
MOVE.l #$1FFFFFE,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f $1FFFFFE ",Hex$(r)
Poke.l &q,$1FFFFFE : f=q : r=Peek.l(&f)
NPrint "; qutofl $1FFFFFE ",Hex$(r)
MOVE.l #0,d0 : JSR q2f : PutReg d0,r
NPrint "; q2f 0 ",Hex$(r)
Poke.l &q,0 : f=q : r=Peek.l(&f)
NPrint "; qutofl 0 ",Hex$(r)
End
ovf:
ADD.l d0,d0 : SUBX.l d0,d0 : BCHG #31,d0
RTS
; the original's quickmult (the CD's code, as disassembled from a 2.10 executable)
qmo:
MOVEM.l d2-d4,-(a7)
MOVEQ #0,d2
TST.l d0 : BPL qmo1 : NEG.l d0 : MOVEQ #-1,d2
qmo1: TST.l d1 : BPL qmo2 : NEG.l d1 : NOT d2
qmo2: MOVE.l d0,d3 : MOVE.l d0,d4 : MULU d1,d0 : CLR d0 : SWAP d0 : SWAP d3 : MULU d1,d3 : ADD.l d3,d0
SWAP d1 : MOVE.l d4,d3 : MULU d1,d4 : ADD.l d4,d0 : SWAP d3 : MULU d1,d3 : SWAP d3 : ADD.l d3,d0
TST d2 : BEQ qmo3 : NEG.l d0
qmo3: MOVEM.l (a7)+,d2-d4
RTS
; candidate: d0 = the two 16.16 values d0 * d1, cut down, saturated to a Quick
qms:
MOVEM.l d2-d4,-(a7)
MOVE.l d0,d2 : EOR.l d1,d2 : MOVE.l d2,a0
TST.l d0 : BPL.s qms1 : NEG.l d0
qms1: TST.l d1 : BPL.s qms2 : NEG.l d1
qms2: MOVE.l d0,d2 : SWAP d2
MOVE.l d1,d3 : SWAP d3
MOVE d0,d4
MULU d1,d0
MULU d2,d1
MULU d3,d4
MULU d3,d2
MOVE d0,d3
CLR d0 : SWAP d0
ADD.l d1,d0 : BCS.s qmsat
ADD.l d4,d0 : BCS.s qmsat
CMP.l #$7FFF,d2 : BHI.s qmsat
SWAP d2 : CLR d2
ADD.l d2,d0 : BCS.s qmsat
MOVE.l a0,d2 : BMI.s qmneg
TST.l d0 : BMI.s qmsatp
qmout: MOVEM.l (a7)+,d2-d4
RTS
qmneg: TST d3 : BEQ.s qmn1 : ADDQ.l #1,d0 : BCS.s qmsatn
qmn1: CMP.l #$80000000,d0 : BHI.s qmsatn : NEG.l d0 : BRA.s qmout
qmsat: MOVE.l a0,d2 : BMI.s qmsatn
qmsatp: MOVE.l #$7FFFFFFF,d0 : BRA.s qmout
qmsatn: MOVE.l #$80000000,d0 : BRA.s qmout
; candidate: d0 = the Quick d0 as a Float (FFP), rounded to 24 bits
q2f:
MOVEQ #80,d1
TST.l d0 : BEQ.s q2f9 : BPL.s q2f1
NEG.l d0 : BMI.s q2f0 : ADD #128,d1 : BRA.s q2f1
q2f0: ADD #128,d1 : BRA.s q2f4
q2f1: CMP.l #$FFFF,d0 : BHI.s q2f2 : SWAP d0 : SUB #16,d1
q2f2: CMP.l #$FFFFFF,d0 : BHI.s q2f3 : LSL.l #8,d0 : SUBQ #8,d1
q2f3: TST.l d0 : BMI.s q2f4
q2f5: SUBQ #1,d1 : ADD.l d0,d0 : BPL.s q2f5
q2f4: ADD.l #$80,d0 : BCC.s q2f6 : ROXR.l #1,d0 : ADDQ #1,d1
q2f6: MOVE.b d1,d0
q2f9: RTS
; the port's Word Mod today (modlib domodword), the original's, and a candidate without d2
wmn: MOVE.l d2,-(a7) : EXT.l d0 : DIVS d1,d0 : SWAP d0 : TST d0 : BEQ.s wmn1
MOVE d0,d2 : EOR d1,d2 : BPL.s wmn1 : ADD d1,d0
wmn1: MOVE.l (a7)+,d2
RTS
wmo: EXT.l d0 : DIVS d1,d0 : SWAP d0 : TST d0 : BPL wmo1 : ADD d1,d0
wmo1: RTS
wmc: EXT.l d0 : DIVS d1,d0 : SWAP d0 : TST d0 : BEQ.s wmc1 : EOR d0,d1 : BPL.s wmc1 : EOR d0,d1 : ADD d1,d0
wmc1: RTS
tod:
th=Peek.b($bfd700)&255
tl=Peek.b($bfd600)&255
t2=Peek.b($bfd700)&255
If t2<>th Then tl=Peek.b($bfd600)&255 : th=t2
tt=65535-((th LSL 8)+tl)
Return
