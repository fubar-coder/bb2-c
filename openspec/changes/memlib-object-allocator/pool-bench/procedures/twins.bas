DEFTYPE .l
Function$ firsttext{n.l}
  Function Return "["+String$("x",n)+"]"
End Function
Function$ nexttext{n.l}
  Function Return "["+String$("x",n)+"]"
End Function
Function.l storetext{n.l}
  u$="pre"+nexttext{n}+"!"
  Function Return Len(u$)
End Function
Dim counts.l(3,7)
MaxLen meter$=512
counterptr.l=Peek.l(&meter$+4)
If counterptr<256 Then NPrint "No counter address" : End
For j=0 To 7 : counts(0,j)=Peek.l(counterptr+4*j) : Next
x=Len("pre"+firsttext{5}+"!")
For j=0 To 7 : counts(1,j)=Peek.l(counterptr+4*j) : Next
y=Len("pre"+nexttext{5}+"!")
For j=0 To 7 : counts(2,j)=Peek.l(counterptr+4*j) : Next
z=storetext{5}
For j=0 To 7 : counts(3,j)=Peek.l(counterptr+4*j) : Next
NPrint "lengths ",x," ",y," ",z
For i=1 To 3
  For j=0 To 7
    Print counts(i,j)-counts(i-1,j)," "
  Next
  NPrint "done"
Next
End
