# Spec Delta

## ADDED Requirements

### Requirement: A Return where nothing can wait
In a program with a SetErr or a Defer a Return SHALL have the code of a program without them, unless one of these holds for
its subroutine, together with those that Gotos or On..Gotos connect with it, directly or by way of others: a SetErr or a Defer
stands in front of it, outside every block or in a block open around it; a Goto leads back over one; a block with one can be
left without its end; there is a Pop Gosub.

#### Scenario: Another subroutine has the Defer
- **WHEN** the first of two subroutines has a Defer and ends with a Return, the second one has no Defer, SetErr and Pop Gosub, and no Goto or On..Goto leads from one into the other
- **THEN** the Return of the second one is an RTS, without runtime error checking

#### Scenario: In front of the first Defer
- **WHEN** a subroutine has a Return in front of its only Defer, and no Goto leads from behind the Defer to in front of that Return
- **THEN** that Return is an RTS, without runtime error checking

#### Scenario: Behind a block with a Defer
- **WHEN** the only Defer of a subroutine stands in an If without a Goto, and the Return behind its End If
- **THEN** the statement runs at the End If, and the Return is an RTS, without runtime error checking
