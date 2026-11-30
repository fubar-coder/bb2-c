; qsit - candidate code sequences of the Quick situations (inline assembler; generated, throw-away)
Dim t.l(19)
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
JSR qmo
Next
Gosub tod : t(4)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #-$C8000,d0
MOVE.l #$34000,d1
JSR qmo
Next
Gosub tod : t(5)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
JSR qmw
Next
Gosub tod : t(6)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #-$C8000,d0
MOVE.l #$34000,d1
JSR qmw
Next
Gosub tod : t(7)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
JSR qmx
Next
Gosub tod : t(8)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #-$C8000,d0
MOVE.l #$34000,d1
JSR qmx
Next
Gosub tod : t(9)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #-$C8000,d0
MOVE.l #-$34000,d1
JSR qmx
Next
Gosub tod : t(10)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
ASR.l #1,d0
Next
Gosub tod : t(11)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
ADD.l d0,d0
BVC.s s1a
SUBX.l d0,d0
NOT.l d0
BCHG #31,d0
s1a:
Next
Gosub tod : t(12)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l d0,d1
ASL.l #3,d0
BVC.s s3a
ADD.l d1,d1
SUBX.l d0,d0
NOT.l d0
BCHG #31,d0
s3a:
Next
Gosub tod : t(13)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
ADD.l d1,d0
MOVE.l #$14000,d1
CMP.l d1,d0
SGT d2
Next
Gosub tod : t(14)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
ADD.l d1,d0
BVC.s cs1
SPL d0
EXT d0
ADD d0,d0
ADDQ #1,d0
BRA.s cs2
cs1:
MOVE.l #$14000,d1
CMP.l d1,d0
cs2:
SGT d2
Next
Gosub tod : t(15)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
ADD.l d1,d0
MOVE.l #$C8000,d1
ADD.l d1,d0
Next
Gosub tod : t(16)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
MOVEQ #0,d2
ADD.l d1,d0
BVC.s k1
BMI.s k1p
SUBQ #2,d2
k1p:
ADDQ #1,d2
k1:
MOVE.l #$C8000,d1
ADD.l d1,d0
BVC.s k2
BMI.s k2p
SUBQ #2,d2
k2p:
ADDQ #1,d2
k2:
TST d2
BNE ovf
Next
Gosub tod : t(17)=(tt-t0)&65535
Gosub tod : t0=tt
For i=1 To 2000
MOVE.l #$C8000,d0
MOVE.l #$34000,d1
ADD.l d1,d0
BVS.s av1
ASR.l #1,d0
BRA.s av2
av1:
ROXR.l #1,d0
av2:
Next
Gosub tod : t(18)=(tt-t0)&65535
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "load2 ",t(2)," 2000 1"
NPrint "load1 ",t(3)," 2000 1"
NPrint "mul_orig ",t(4)," 2000 1"
NPrint "mul_orig_neg ",t(5)," 2000 1"
NPrint "mulw ",t(6)," 2000 1"
NPrint "mulw_neg ",t(7)," 2000 1"
NPrint "muls ",t(8)," 2000 1"
NPrint "muls_neg ",t(9)," 2000 1"
NPrint "muls_negneg ",t(10)," 2000 1"
NPrint "asr1 ",t(11)," 2000 1"
NPrint "asl1sat ",t(12)," 2000 1"
NPrint "asl3sat ",t(13)," 2000 1"
NPrint "cmpsum_ref ",t(14)," 2000 1"
NPrint "cmpsum ",t(15)," 2000 1"
NPrint "add3_ref ",t(16)," 2000 1"
NPrint "add3k ",t(17)," 2000 1"
NPrint "avg ",t(18)," 2000 1"
MOVE.l #$C8000,d0 : MOVE.l #$34000,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $C8000 $34000 ",Hex$(r)
MOVE.l #$C8000,d0 : MOVE.l #$34000,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $C8000 $34000 ",Hex$(r)
MOVE.l #-$C8000,d0 : MOVE.l #$34000,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw -$C8000 $34000 ",Hex$(r)
MOVE.l #-$C8000,d0 : MOVE.l #$34000,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx -$C8000 $34000 ",Hex$(r)
MOVE.l #-$C8000,d0 : MOVE.l #-$34000,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw -$C8000 -$34000 ",Hex$(r)
MOVE.l #-$C8000,d0 : MOVE.l #-$34000,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx -$C8000 -$34000 ",Hex$(r)
MOVE.l #$7FFF0000,d0 : MOVE.l #$20000,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $7FFF0000 $20000 ",Hex$(r)
MOVE.l #$7FFF0000,d0 : MOVE.l #$20000,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $7FFF0000 $20000 ",Hex$(r)
MOVE.l #-$7FFF0000,d0 : MOVE.l #$20000,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw -$7FFF0000 $20000 ",Hex$(r)
MOVE.l #-$7FFF0000,d0 : MOVE.l #$20000,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx -$7FFF0000 $20000 ",Hex$(r)
MOVE.l #$18000,d0 : MOVE.l #$18000,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $18000 $18000 ",Hex$(r)
MOVE.l #$18000,d0 : MOVE.l #$18000,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $18000 $18000 ",Hex$(r)
MOVE.l #-$18000,d0 : MOVE.l #$18000,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw -$18000 $18000 ",Hex$(r)
MOVE.l #-$18000,d0 : MOVE.l #$18000,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx -$18000 $18000 ",Hex$(r)
MOVE.l #$10001,d0 : MOVE.l #$1,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $10001 $1 ",Hex$(r)
MOVE.l #$10001,d0 : MOVE.l #$1,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $10001 $1 ",Hex$(r)
MOVE.l #-$10001,d0 : MOVE.l #$1,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw -$10001 $1 ",Hex$(r)
MOVE.l #-$10001,d0 : MOVE.l #$1,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx -$10001 $1 ",Hex$(r)
MOVE.l #$80000000,d0 : MOVE.l #$10000,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $80000000 $10000 ",Hex$(r)
MOVE.l #$80000000,d0 : MOVE.l #$10000,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $80000000 $10000 ",Hex$(r)
MOVE.l #$80000000,d0 : MOVE.l #-$10000,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $80000000 -$10000 ",Hex$(r)
MOVE.l #$80000000,d0 : MOVE.l #-$10000,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $80000000 -$10000 ",Hex$(r)
MOVE.l #$1,d0 : MOVE.l #-$1,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $1 -$1 ",Hex$(r)
MOVE.l #$1,d0 : MOVE.l #-$1,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $1 -$1 ",Hex$(r)
MOVE.l #$80000000,d0 : MOVE.l #$80000000,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $80000000 $80000000 ",Hex$(r)
MOVE.l #$80000000,d0 : MOVE.l #$80000000,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $80000000 $80000000 ",Hex$(r)
MOVE.l #$7FFFFFFF,d0 : MOVE.l #$7FFFFFFF,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $7FFFFFFF $7FFFFFFF ",Hex$(r)
MOVE.l #$7FFFFFFF,d0 : MOVE.l #$7FFFFFFF,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $7FFFFFFF $7FFFFFFF ",Hex$(r)
MOVE.l #$7FFFFFFF,d0 : MOVE.l #$80000000,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $7FFFFFFF $80000000 ",Hex$(r)
MOVE.l #$7FFFFFFF,d0 : MOVE.l #$80000000,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $7FFFFFFF $80000000 ",Hex$(r)
MOVE.l #$B504F3,d0 : MOVE.l #$B504F3,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $B504F3 $B504F3 ",Hex$(r)
MOVE.l #$B504F3,d0 : MOVE.l #$B504F3,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $B504F3 $B504F3 ",Hex$(r)
MOVE.l #$B50500,d0 : MOVE.l #$B50500,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $B50500 $B50500 ",Hex$(r)
MOVE.l #$B50500,d0 : MOVE.l #$B50500,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $B50500 $B50500 ",Hex$(r)
MOVE.l #-$B50500,d0 : MOVE.l #$B50500,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw -$B50500 $B50500 ",Hex$(r)
MOVE.l #-$B50500,d0 : MOVE.l #$B50500,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx -$B50500 $B50500 ",Hex$(r)
MOVE.l #$12345678,d0 : MOVE.l #-$9ABC,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw $12345678 -$9ABC ",Hex$(r)
MOVE.l #$12345678,d0 : MOVE.l #-$9ABC,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx $12345678 -$9ABC ",Hex$(r)
MOVE.l #-$12345678,d0 : MOVE.l #-$19ABC,d1 : JSR qmw : PutReg d0,r
NPrint "; qmw -$12345678 -$19ABC ",Hex$(r)
MOVE.l #-$12345678,d0 : MOVE.l #-$19ABC,d1 : JSR qmx : PutReg d0,r
NPrint "; qmx -$12345678 -$19ABC ",Hex$(r)
End
ovf:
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
; candidate: d0 = the low 32 bits of the 48.16 product of the 16.16 values d0 * d1, cut down (no saturation)
qmw:
MOVE.l d2,a0 : MOVE.l d3,a1
MOVE.l d0,d2 : MULU d1,d2 : CLR d2 : SWAP d2
MOVE.l d0,d3 : SWAP d3 : MULU d1,d3 : ADD.l d3,d2
SWAP d1
MOVE d0,d3 : MULU d1,d3 : ADD.l d3,d2
SWAP d0
SWAP d2
TST d0 : BPL.s qmw1 : SWAP d1 : SUB d1,d2 : SWAP d1
qmw1: TST d1 : BPL.s qmw2 : SWAP d0 : SUB d0,d2 : SWAP d0
qmw2: MULU d0,d1 : ADD d1,d2 : SWAP d2 : MOVE.l d2,d0
MOVE.l a1,d3 : MOVE.l a0,d2
RTS
; candidate: d0 = the 48.16 product of the 16.16 values d0 * d1, cut down, saturated to a Quick
qmx:
MOVE.l d2,a0 : MOVE.l d3,a1 : MOVE.l d4,-(a7)
MOVEQ #0,d4
MOVE.l d0,d2 : MULU d1,d2 : CLR d2 : SWAP d2
MOVE.l d0,d3 : SWAP d3 : MULU d1,d3 : ADD.l d3,d2
SWAP d1
MOVE d0,d3 : MULU d1,d3 : ADD.l d3,d2 : ADDX d4,d4
SWAP d0
MOVE d0,d3 : MULU d1,d3
SWAP d2 : ADD d3,d2 : SWAP d3 : ADDX d3,d4
TST d0 : BPL.s qmx1 : SWAP d1 : SUB d1,d2 : SWAP d1 : SUBX d1,d4
qmx1: TST d1 : BPL.s qmx2 : SWAP d0 : SUB d0,d2 : SWAP d0 : SUBX d0,d4
qmx2: MOVE d2,d3 : ADD d3,d3 : SUBX d3,d3 : CMP d4,d3 : BNE.s qmx3
SWAP d2 : MOVE.l d2,d0
qmx4: MOVE.l (a7)+,d4 : MOVE.l a1,d3 : MOVE.l a0,d2
RTS
qmx3: ADD d4,d4 : SUBX.l d0,d0 : NOT.l d0 : BCHG #31,d0 : BRA.s qmx4
tod:
th=Peek.b($bfd700)&255
tl=Peek.b($bfd600)&255
t2=Peek.b($bfd700)&255
If t2<>th Then tl=Peek.b($bfd600)&255 : th=t2
tt=65535-((th LSL 8)+tl)
Return
