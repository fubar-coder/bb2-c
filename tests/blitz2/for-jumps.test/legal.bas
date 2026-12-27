; legal.bas: none of these is an error
For i=1 To 3
  Goto the_for                     ; to the statement For of another loop
Next
the_for:For j=1 To 3
  If j=2 Then Goto j_next          ; inside one loop
  On j Gosub r1,r2             ; On Gosub: targets at different depths
  Restore dat
  a.l=?dat
  Gosub r2
j_next:Next
For k=1 To 3
  For l=1 To 3
    If l=2 Then Goto k_next        ; into the loop around
  Next
k_next:Next
Goto over
For m=1 To 3
r2:
  Return
dat:Data 1
  On m Goto m1,m2                  ; one depth
m1:
m2:
Next
r1:
Return
over:
On 1 Goto e1,e2
e1:
e2:
On 3 Goto e1,the_for
End
