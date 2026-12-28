Dim s$(3)
n.l=1
If a$="one" Then n=2
If s$(n)<s$(n+1) Then n=3
While b$<>a$ : n=4 : Wend
n=(a$>=s$(1))
If a$=b$+"x" Then n=5
