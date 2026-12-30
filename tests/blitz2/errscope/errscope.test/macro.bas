; a SetErr from a macro, twice, and an empty one from an empty macro
Macro handler
SetErr:NPrint `1:End:End SetErr
End Macro
Macro nothing
End Macro
!handler{1}
If i=0 Then i=1:!handler{2}:i=2
SetErr
!nothing
End SetErr
