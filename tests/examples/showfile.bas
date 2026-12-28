; showfile - the test helper of the examples' test (tests/examples): prints
; a file that an example wrote. An IFF file (FORM) chunk by chunk, with
; the fields of an 8SVX VHDR and the sum of the BODY bytes; any other
; file as text with numbered lines.
;   showfile FILE...

Statement showfile{f$}
If ReadFile(0,f$)=0 Then NPrint "can't read ",f$ : Statement Return
size.l=Lof(0)
NPrint f$,": ",size," bytes"
mem.l=AllocMem(size+4,65536)
If mem=0 Then NPrint "out of memory" : CloseFile 0 : Statement Return
ReadMem 0,mem,size
CloseFile 0

If size>=12 AND Peek.l(mem)=$464F524D           ; "FORM"
  NPrint "FORM ",Peek.l(mem+4)," ",Peeks$(mem+8,4)
  If Peek.l(mem+4)<>size-8 Then NPrint "FORM size is not the file size - 8"
  o.l=12
  While o+8<=size
    id$=Peeks$(mem+o,4) : l.l=Peek.l(mem+o+4)
    NPrint id$," ",l
    d.l=mem+o+8
    If id$="VHDR"
      NPrint "  oneShotHiSamples  ",Peek.l(d)
      NPrint "  repeatHiSamples   ",Peek.l(d+4)
      NPrint "  samplesPerHiCycle ",Peek.l(d+8)
      NPrint "  samplesPerSec     ",Peek.w(d+12) AND $FFFF
      NPrint "  ctOctave          ",Peek.b(d+14)
      NPrint "  sCompression      ",Peek.b(d+15)
      NPrint "  volume            ",Hex$(Peek.l(d+16))
    EndIf
    If id$="NAME" Then NPrint "  ",Peeks$(d,l)
    If id$="BODY"
      sum.l=0 : mn=0 : mx=0
      For i.l=0 To l-1
        b=Peek.b(d+i) : sum+b
        If b<mn Then mn=b
        If b>mx Then mx=b
      Next
      NPrint "  sum ",sum,", from ",mn," to ",mx
      NPrint "  first: ",Peek.b(d)," ",Peek.b(d+1)," ",Peek.b(d+2)," ",Peek.b(d+3)
    EndIf
    o+8+((l+1) AND -2)
  Wend
  If o<>size Then NPrint "the chunks end at ",o
Else
  n=1 : s$=""
  For i.l=0 To size-1
    c=Peek.b(mem+i) AND 255
    If c=10
      NPrint n,": ",s$ : n+1 : s$=""
    Else
      s$=s$+Chr$(c)
    EndIf
  Next
  If s$<>"" Then NPrint n,": ",s$," (no newline at the end)"
EndIf
FreeMem mem,size+4
End Statement

If NumPars<1 Then NPrint "usage: showfile FILE..." : End
For a=1 To NumPars
  showfile{Par$(a)}
Next
End
