; modq-call.bas: modq.bas and a call of $D403 never made
z.w=0
f.f=7.5
r.f=f+2
q.q=7.5
s.q=q Mod 3
If z=1 Then SysJsr $D403
End
