# Spec Delta

## ADDED Requirements

### Requirement: A Return where nothing can wait
Without runtime error checking a Return in a program with a SetErr or a Defer SHALL be an RTS, unless one of these holds for
its subroutine, together with those that Gotos or On..Gotos connect with it, directly or by way of others: a SetErr or a Defer
stands in front of it, outside every block or in a block open around it; a Goto leads back over one; a block with one can be
left without its end; there is a Pop Gosub.

#### Scenario: Another subroutine has the Defer
- **WHEN** the first of two subroutines has a Defer and ends with a Return, the second one has no Defer, SetErr and Pop Gosub, and no Goto or On..Goto leads from one into the other
- **THEN** the Return of the second one is an RTS

#### Scenario: In front of the first Defer
- **WHEN** a subroutine has a Return in front of its only Defer, and no Goto leads from behind the Defer to in front of that Return
- **THEN** that Return is an RTS

#### Scenario: Behind a block with a Defer
- **WHEN** the only Defer of a subroutine stands in an If without a Goto, and the Return behind its End If
- **THEN** the statement runs at the End If, and the Return is an RTS

## MODIFIED Requirements

### Requirement: Leaving a block ends its handler
Pop For, Pop While, Pop Repeat, Pop If and Pop Select SHALL end the handler of
the block they belong to and those of blocks inside it, also when the SetErr
stands behind the Pop in the source. A Goto out of a block SHALL end the handlers
of the blocks it leaves, also of a For without Pop For. A Goto within the same block SHALL end no handler.

#### Scenario: The handler leaves its block with Goto
- **WHEN** handler A is installed, an If installs handler B, an error enters B, and B leaves the If with Goto
- **THEN** the next runtime error runs A

#### Scenario: The guarded code leaves the block with Goto
- **WHEN** handler A is installed, a While loop installs handler B and is left with Goto, and then a runtime error occurs
- **THEN** A runs

#### Scenario: Another attempt
- **WHEN** a handler jumps with Goto to a label in the block of its SetErr, and the command there fails again
- **THEN** the same handler runs again

#### Scenario: Pop For before the SetErr
- **WHEN** a For loop contains an If with `Pop For` and `Goto` and behind it a SetErr, and a Goto behind the SetErr goes back in front of the If in the same pass, which then leaves through it
- **THEN** the handler does not run for a later error

#### Scenario: Pop For and Goto
- **WHEN** a For loop installs handler B over handler A and is left with `Pop For` and `Goto`, and then a runtime error occurs
- **THEN** A runs

#### Scenario: Pop For in an inner block
- **WHEN** an If inside a For loop installs handler B over handler A, executes `Pop For` and leaves the loop with `Goto`, and then a runtime error occurs
- **THEN** A runs

#### Scenario: A block left with Goto is entered again
- **WHEN** a While loop with a SetErr is left with Goto, entered again and ends normally
- **THEN** the handler that applied before the first entry applies again
