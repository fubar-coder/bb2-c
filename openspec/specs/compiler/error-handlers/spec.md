# compiler/error-handlers Specification

## Purpose
Defines how long an error handler installed with SetErr applies, what ClrErr
and ErrFail act on, and in which state a handler starts after a runtime error.

## Requirements

### Requirement: A handler ends with its block
A SetErr written inside an If or Select SHALL apply until the innermost such block
ends; one in the body of a loop until the end of the pass ("A handler in a loop ends
with the pass"). Each branch of an If or Select, and the part of a Select in front of
its first Case, SHALL be a block of its own. Then the handler that applied before SHALL apply again, or none if
there was none. This SHALL hold with and without runtime error checking.

#### Scenario: An error behind the block
- **WHEN** handler A is installed, a block installs handler B and ends, and then a runtime error occurs
- **THEN** A runs, for each of For, While, Repeat, If, Else, Case and Default

#### Scenario: No outer handler
- **WHEN** a block installs the only handler and ends, and then a runtime error occurs
- **THEN** the error goes to the debugger or the error report

#### Scenario: The next pass
- **WHEN** a loop skips its SetErr with Goto in the second pass and a runtime error occurs there
- **THEN** the handler that applied before the loop runs, and not the one installed in the first pass

#### Scenario: Repeated installation
- **WHEN** a loop executes the same SetErr in 1000 passes and ends
- **THEN** the handler that applied before the loop applies again

#### Scenario: SetErr in front of the first Case
- **WHEN** a Select installs a handler in front of its first Case and ends, and then a library command raises an error
- **THEN** the handler that applied before the Select runs

#### Scenario: Nested blocks
- **WHEN** an outer and an inner block each install a handler and the inner block ends
- **THEN** an error in the rest of the outer block runs the outer block's handler

### Requirement: A handler in a loop ends with the pass
A SetErr in the body of a For, While or Repeat SHALL apply until the end of the pass that
executed it: in front of the Next, the Wend, the condition of Until or the Forever. The
condition of a While or Until SHALL be outside the pass.

#### Scenario: In front of the SetErr
- **WHEN** handler A is installed and a loop raises an error in front of its own SetErr, in the first pass or in a later one
- **THEN** A runs

#### Scenario: The condition of the loop
- **WHEN** handler A is installed, the body of a While or Repeat installs handler B, and the condition of the While or Until raises an error in any pass
- **THEN** A runs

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

### Requirement: A handler outside blocks belongs to the running code
A SetErr outside every block SHALL replace an earlier one of the same
subroutine call or of the main program, and SHALL apply until ClrErr or another
SetErr there.

#### Scenario: Handler at the start of the program
- **WHEN** a program starts with a SetErr and an error occurs in a procedure called from a nested subroutine
- **THEN** the handler runs

#### Scenario: A second SetErr
- **WHEN** a subroutine installs handler B and then handler C over handler A of the main program, and executes ClrErr
- **THEN** A applies again

### Requirement: A handler ends with its subroutine call
Every handler a subroutine called by Gosub or On..Gosub has installed SHALL end
with the Return or Pop Gosub of that call, and the handler that applied before
the call SHALL apply again. Each call SHALL have handlers of its own, also in a
recursion. This SHALL hold with and without runtime error checking.

#### Scenario: The subroutine has returned
- **WHEN** handler A is installed, a subroutine installs handler B and returns, other Gosubs use the same stack, and a runtime error occurs
- **THEN** A runs

#### Scenario: The same Gosub again
- **WHEN** handler A is installed, a loop calls a subroutine twice by the same Gosub, the first call installs handler B, and the second call raises an error before its SetErr
- **THEN** A runs

#### Scenario: The subroutine still runs
- **WHEN** a subroutine installs a handler and an error occurs in a deeper subroutine
- **THEN** the handler runs, and the Return behind it goes on behind the Gosub of its subroutine

#### Scenario: Recursion
- **WHEN** a subroutine that installs a handler calls itself to depth 20, the innermost call returns, and an error occurs in the call around it
- **THEN** the handler starts with the stack of that call, and all following Returns reach the statement behind their Gosub

#### Scenario: Pop Gosub
- **WHEN** handler A is installed, a nested subroutine installs handler B and leaves with two `Pop Gosub` and `Goto`, and then a library command raises an error
- **THEN** A runs

#### Scenario: A result in the registers
- **WHEN** a subroutine with a SetErr and without a Defer sets data and address registers in assembler in front of its Return
- **THEN** the code behind the Gosub finds them unchanged

#### Scenario: A loop at the start of the program
- **WHEN** a Repeat loop in front of all other code installs a handler and contains a label behind it, a Gosub to that label runs through the loop's end and returns, and then a library command raises an error in a second subroutine
- **THEN** the handler of the ended call does not run

### Requirement: A Return where nothing can wait
Without runtime error checking a Return in a program with a SetErr or a Defer SHALL be an RTS, unless a Gosub can run one of
them and one of these holds for its subroutine, together with those that Gotos or On..Gotos connect with it, directly or by
way of others: a SetErr or a Defer stands in front of it, outside every block or in a block open around it; a Goto leads back
over one; a block with one can be left without its end; there is a Pop Gosub.

#### Scenario: Another subroutine has the Defer
- **WHEN** the first of two subroutines has a Defer and ends with a Return, the second one has no Defer, SetErr and Pop Gosub, and no Goto or On..Goto leads from one into the other
- **THEN** the Return of the second one is an RTS

#### Scenario: In front of the first Defer
- **WHEN** a subroutine has a Return in front of its only Defer, and no Goto leads from behind the Defer to in front of that Return
- **THEN** that Return is an RTS

#### Scenario: Behind a block with a Defer
- **WHEN** the only Defer of a subroutine stands in an If without a Goto, and the Return behind its End If
- **THEN** the statement runs at the End If, and the Return is an RTS

#### Scenario: A Pop Gosub, and no Gosub can run the SetErr
- **WHEN** the only SetErr of a program stands in front of the first label and in no loop, and a subroutine has a Pop Gosub and a Return
- **THEN** both have the code of the program without the SetErr

### Requirement: End SetErr passes the error on
When a handler reaches its End SetErr, the handler SHALL end and the error it
took SHALL be raised again with the same message, for the outer handler, or the
debugger or error report if there is none. A handler deals with an error by
leaving with Goto, Return or End.

#### Scenario: To the outer handler
- **WHEN** handler A is installed, handler B of a loop takes an error and reaches its End SetErr
- **THEN** A runs and finds the message of that error

#### Scenario: No outer handler
- **WHEN** the only handler prints a text and reaches its End SetErr
- **THEN** the text is printed once and the error is reported as without a handler

#### Scenario: A second error inside the handler
- **WHEN** handler B takes an error, calls a subroutine that takes an error of its own with a handler and returns, and then reaches its End SetErr
- **THEN** the outer handler runs with the message of the error B took

### Requirement: An empty SetErr is no handler
A SetErr block without a statement or label SHALL register no handler; an earlier
handler of the same block SHALL end there. A program whose SetErr blocks are all
empty and that has no Defer SHALL get no additional code in Gosub, Return and Pop Gosub.

#### Scenario: Only an empty SetErr
- **WHEN** the only SetErr of a program is empty and a runtime error occurs behind it
- **THEN** the error is reported as without a handler

#### Scenario: The error passes an empty SetErr
- **WHEN** handler A is installed, a loop contains an empty SetErr and a runtime error occurs behind it
- **THEN** A runs

### Requirement: No memory for a handler
When SetErr cannot get memory for the Defer block of its call, it SHALL raise "Out of Memory!" without changing the registered
handlers. Eight calls by Gosub with a handler or a Defer at a time SHALL need no allocation, and neither SHALL a handler of the
main program in front of its first label that stands in no loop with a label.

#### Scenario: An allocation fails in a recursion
- **WHEN** handler A is installed in the main program, a recursion installs handlers until an allocation for one fails
- **THEN** the handler of the innermost call that has one runs with the message "Out of Memory!"

### Requirement: ClrErr acts on its own scope
A ClrErr in a block SHALL remove only the handler of that block and SHALL do
nothing if there is none. Outside every block it SHALL remove only the handlers
of the running subroutine call or main program. In a Statement or Function it
SHALL remove nothing.

#### Scenario: The outer handler applies again
- **WHEN** handler A is installed, a loop installs B and executes ClrErr, and then a runtime error occurs in the loop
- **THEN** A runs

#### Scenario: ClrErr in the handler and at the end of the section
- **WHEN** the handler of a block executes ClrErr and the program then passes the ClrErr at the end of the section in the same block
- **THEN** the outer handler is still registered

#### Scenario: A block without a SetErr
- **WHEN** handler A is installed and an If without a SetErr executes ClrErr
- **THEN** A is still registered

#### Scenario: ClrErr after Pop Gosub
- **WHEN** a subroutine with a SetErr leaves with `Pop Gosub` and `Goto`, and a second subroutine then executes ClrErr and Return
- **THEN** the Return goes on behind the Gosub of the second subroutine

#### Scenario: ClrErr in a subroutine
- **WHEN** handler A is installed and a subroutine without a SetErr executes ClrErr
- **THEN** A is still registered

### Requirement: ErrFail passes the error to the outer handler
ErrFail SHALL be allowed only between a SetErr and its End SetErr. There it SHALL do the
same as reaching the End SetErr. The innermost handler that still applies SHALL receive
the error; with no outer handler it SHALL go to the debugger or the error report. In a
handler that has taken no error it SHALL do nothing. Anywhere else, also in a subroutine
that a handler calls, ErrFail SHALL be a compile error at its line with the text
`ErrFail outside SetErr`.

#### Scenario: Rethrow
- **WHEN** handler A is installed, handler B of a loop traps an error and executes ErrFail
- **THEN** A runs and finds the message of the original error

#### Scenario: ErrFail after ClrErr inside an If
- **WHEN** handler B executes ClrErr and then, inside an If, ErrFail
- **THEN** A runs

#### Scenario: ErrFail in a subroutine of the handler
- **WHEN** a subroutine, a procedure or the main program contains an ErrFail that stands in no handler
- **THEN** the compiler reports `ErrFail outside SetErr` at its line, also when only a handler calls the subroutine

#### Scenario: Recursion
- **WHEN** a subroutine calls itself three times, each call has a handler that reaches its End SetErr, and the innermost call raises an error
- **THEN** each handler runs once, from the innermost to the outermost, with the same message

#### Scenario: ErrFail without an outer handler
- **WHEN** the only handler executes ErrFail
- **THEN** the error is reported as without a handler

### Requirement: The handler starts with the message and a clean string area
At the first statement of a handler, D0 SHALL hold the address of the error
message, and string expressions SHALL use the string work area from its normal
start.

#### Scenario: The message in D0
- **WHEN** a handler starts with `PutReg d0,err.l`
- **THEN** `Peek$(err)` is the message of the error

#### Scenario: An error inside a string expression
- **WHEN** an error occurs in a string function called in `"abc"+f{1}`
- **THEN** a string expression in the handler leaves the work area pointer where the same expression left it before the error

### Requirement: A block does not end inside a handler
A For, While, Repeat, If or Select that begins in front of a SetErr and ends
between that SetErr and its End SetErr SHALL be a compile error at the line where
the block ends, with the text `Block ends inside SetErr`.

#### Scenario: A one-line If
- **WHEN** `If x Then SetErr` stands in a line and the handler and its End SetErr in the next lines
- **THEN** the compiler reports `Block ends inside SetErr` at the line of the If

#### Scenario: End If in the handler
- **WHEN** an If begins in front of a SetErr and its End If stands in front of the End SetErr
- **THEN** the compiler reports `Block ends inside SetErr` at the line of the End If

#### Scenario: The whole handler in one line
- **WHEN** a line consists of `If x Then SetErr:End:End SetErr`
- **THEN** the program compiles

### Requirement: A block that begins inside a handler ends inside it
A For, While, Repeat, If or Select that begins between a SetErr and its End SetErr
and is still open at that End SetErr SHALL be a compile error at the line of the
End SetErr, with the text `End SetErr inside another block`.

#### Scenario: Loop open at End SetErr
- **WHEN** a While begins inside a handler and its Wend stands behind the End SetErr
- **THEN** the compiler reports `End SetErr inside another block` at the line of the End SetErr

#### Scenario: Block closed inside the handler
- **WHEN** a handler contains a complete If with its End If
- **THEN** the program compiles

### Requirement: A SetErr inside a handler is refused
A SetErr between a SetErr and its End SetErr SHALL stay the compile error "Can't
nest SetErr". A subroutine that the handler calls MAY install a handler of its own.

#### Scenario: A SetErr in a handler
- **WHEN** a second SetErr stands in front of the End SetErr of the first
- **THEN** the compiler reports "Can't nest SetErr" at its line

### Requirement: An open SetErr is reported
A source that ends between SetErr and End SetErr SHALL be the compile error `SetErr without End SetErr` at the line of the
SetErr. A Statement or Function between SetErr and End SetErr SHALL be the compile error `Procedure not allowed in SetErr` at
its line.

#### Scenario: No End SetErr
- **WHEN** a source has a SetErr in line 2 and no End SetErr
- **THEN** the compiler reports `SetErr without End SetErr` at line 2 and writes no executable

#### Scenario: A procedure in a handler
- **WHEN** a Statement is defined behind a SetErr and in front of its End SetErr
- **THEN** the compiler reports `Procedure not allowed in SetErr` at the line of the Statement

### Requirement: SetErr is refused in the debugger's direct mode
A SetErr in a line executed by the debugger SHALL be refused with "Illegal direct
mode command".

#### Scenario: SetErr as an EXC line
- **WHEN** `SetErr:End:End SetErr` is executed as a line of the debugger
- **THEN** the message is shown and the program's handlers are unchanged

### Requirement: SetInt routines do not touch handlers
A SetErr between SetInt and End SetInt SHALL be a compile error at its line,
with the text `SetErr not allowed in SetInt`. A SetErr, ClrErr, ErrFail or block
end that a SetInt routine reaches through a Gosub SHALL leave the handlers of
the interrupted program unchanged.

#### Scenario: A SetErr in an interrupt routine
- **WHEN** a SetInt block contains a SetErr
- **THEN** the compiler reports `SetErr not allowed in SetInt` at the line of the SetErr

#### Scenario: A subroutine called from an interrupt routine
- **WHEN** handler A is installed, a SetInt routine calls a subroutine with a SetErr, and later an error occurs in the main program
- **THEN** A runs

### Requirement: Handlers work with the original libraries
A program compiled with the original `acidlibs` SHALL follow the rules for
blocks, subroutines, ClrErr and ErrFail. It MAY keep the local memory of
abandoned procedures until its end.

#### Scenario: A loop and a subroutine with the CD's libraries
- **WHEN** a program with a handler outside, one inside a loop and one inside a subroutine is compiled with the CD's `acidlibs`, and an error occurs behind the loop and behind the Gosub
- **THEN** the outer handler runs both times

### Requirement: Programs without a handler are unchanged
The compiler SHALL generate the same code as the previous version for a program
without a SetErr and a Defer, also if it uses ClrErr or Pop Gosub. In a program where no call can execute a SetErr or a Defer, Gosub,
Return and Pop Gosub SHALL stay as they are.

#### Scenario: Comparison with the previous commit
- **WHEN** a program without SetErr and Defer is compiled with the same libraries by both compilers
- **THEN** the executables are byte-identical

#### Scenario: Only a handler at the start
- **WHEN** the only SetErr stands outside every loop in front of the first label
- **THEN** every Return has the same code as in the program without the SetErr
