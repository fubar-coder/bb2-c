; more Defers in a subroutine than there is room for in the blocks of eight calls
Statement s{}:End Statement
Macro ten
Defer s{}:Defer s{}:Defer s{}:Defer s{}:Defer s{}
Defer s{}:Defer s{}:Defer s{}:Defer s{}:Defer s{}
End Macro
Macro hundred
!ten:!ten:!ten:!ten:!ten:!ten:!ten:!ten:!ten:!ten
End Macro
Gosub many
End
many:
!hundred:!hundred:!hundred:!hundred:!hundred
!hundred:!hundred:!hundred:!hundred:!hundred
Return
