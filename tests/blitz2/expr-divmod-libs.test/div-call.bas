; div-call.bas: div.bas and a call of $CB00 never made
z.w=0
f.f=7.5
r.f=f+2
q.q=7.5
s.q=q/3
If z=1 Then SysJsr $CB00
End
