; modf-call.bas: modf.bas and a call of $D404 never made
z.w=0
f.f=7.5
r.f=f+2
g.f=f Mod 2
If z=1 Then SysJsr $D404
End
