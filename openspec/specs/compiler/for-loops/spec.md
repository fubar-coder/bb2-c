# compiler/for-loops Specification

## Purpose

Defines what a For loop computes, what it keeps on the stack while it runs,
how a program leaves it early, and which jumps into and out of loops the
compiler and the runtime error checking report.

## Requirements

### Requirement: Values and order of evaluation
For SHALL store the start value in the counter, then compute the counter's
address, the end value and the step, in this order and each once. A change
of the variables they came from SHALL NOT change the number of passes. Next
SHALL add the step to the counter in memory, so that a change of the counter
in the body counts.

#### Scenario: The end value changes in the body
- **WHEN** `n=3`, `For i=1 To n` runs and its body sets `n=100`
- **THEN** the loop makes 3 passes

#### Scenario: The end value uses the counter
- **WHEN** `i=5` and `For i=1 To i+5` runs
- **THEN** the loop makes 6 passes, since the end value is 6

#### Scenario: A counter that is an array element
- **WHEN** `For a(k)=1 To 3` runs and its body changes `k`
- **THEN** the element chosen at the For counts to 3 and no other element changes

### Requirement: Test before the body
A loop SHALL compare before each pass, in the direction of the step's sign,
with a step of 0 counting as positive. After the loop the counter SHALL hold
the first value beyond the end. A Byte or Word counter SHALL wrap at its
limits.

#### Scenario: No pass
- **WHEN** `For i=5 To 1` runs without a Step
- **THEN** the body does not run and `i` is 5

#### Scenario: A negative step known at run time only
- **WHEN** `s=-2` and `For i=5 To 1 Step s` runs
- **THEN** `i` is 5, 3 and 1 in the body and -1 afterwards

### Requirement: Stack use without runtime error checking
Without runtime error checking an open loop SHALL keep on the stack only the
end value and the step that are not constant, and the address of a counter
that is not a simple variable.

#### Scenario: A constant loop
- **WHEN** the body of `For i=1 To 10` or of `For i=10 To 1 Step -1` reads the stack pointer
- **THEN** it is the one before the For

#### Scenario: A dynamic end value
- **WHEN** the body of `For i.l=1 To n` reads the stack pointer
- **THEN** it is 4 below the one before the For

### Requirement: Loops in recursive code
Each entry of a loop SHALL have its own end value and step, also when a
Gosub or a procedure enters the same loop again while it runs.

#### Scenario: Recursion through Gosub
- **WHEN** a subroutine runs `For k=1 To n`, and its body changes `n` and calls the subroutine again through Gosub, saving and restoring `k`
- **THEN** the outer loop still ends at its own end value

### Requirement: Open loops form a list with runtime error checking
In a program compiled with runtime error checking For SHALL make an entry in
a list of the open loops of its invocation, in every section, and the end of
the loop and Pop For SHALL remove it.

#### Scenario: Nested loops
- **WHEN** the list is read in the inner of two loops
- **THEN** it has two entries, the inner loop's first; behind both loops it is empty

### Requirement: Next and Pop For check the open loop
With checks on, Next and Pop For SHALL raise the runtime error "Next without
For" unless the newest entry of the list lies where the loop they belong to
has it, seen from the stack pointer.

#### Scenario: A subroutine without Return
- **WHEN** a subroutine inside the body of a loop is called by Gosub and runs on into the loop's Next without Return
- **THEN** the error "Next without For" is raised

#### Scenario: A jump into a loop that does not run
- **WHEN** a Goto outside every loop jumps into the body of a loop
- **THEN** its Next raises "Next without For"

#### Scenario: Pop For of the wrong loop
- **WHEN** a Pop For that the compiler counts for the inner loop is executed after the inner loop was removed, and the outer loop has another size on the stack
- **THEN** the error "Next without For" is raised

#### Scenario: Pop For in a subroutine
- **WHEN** a subroutine inside the body of a loop, called by Gosub, executes Pop For
- **THEN** the error "Next without For" is raised

### Requirement: Pop For removes a loop
Pop For SHALL remove what the innermost open loop of the source has on the
stack. A further Pop For in the same block SHALL remove the next outer loop.
The count SHALL go back to that of the block's start at the end of the block
or of its branch, and behind an unconditional Goto, Return or End. A Pop For
without a loop left SHALL be the compile error "Next without For".

#### Scenario: Two loops of different size
- **WHEN** `Pop For:Pop For:Goto out` is executed in a constant loop inside a loop with a dynamic end value, and in the reverse case
- **THEN** the stack pointer at `out` is the one before the outer For

#### Scenario: Pop For in several blocks
- **WHEN** three If blocks of one loop each contain a Pop For and leave the loop
- **THEN** each of them removes that loop

#### Scenario: Leaving a loop with Return
- **WHEN** a subroutine executes `Pop For:Return` in its only loop
- **THEN** it returns behind its Gosub

#### Scenario: Pop For behind the loop
- **WHEN** a Pop For stands in a subroutine behind the loop's Next, outside every loop
- **THEN** the compiler reports "Next without For"

### Requirement: A Goto changes nothing on the stack
In a program without a Defer and without a SetErr that is not empty, a Goto out of a loop SHALL
leave what the loop has on the stack.

#### Scenario: Out and back
- **WHEN** in such a program the body of a loop jumps out with Goto and the code there jumps back into the body without Pop For
- **THEN** the loop goes on and makes the right number of passes, with and without runtime error checking

### Requirement: A jump from one loop into another is an error
A Goto or On..Goto that leaves a loop and enters another one SHALL be a
compile error that names the line of the jump.

#### Scenario: Sibling loops
- **WHEN** the body of one loop jumps to a label in the body of the loop behind or before it
- **THEN** the compiler reports the error at the line of the Goto

#### Scenario: A jump to the For itself
- **WHEN** the target is the statement `For` of another loop
- **THEN** there is no error

### Requirement: On..Goto needs one For depth
An On..Goto whose targets lie at different For depths SHALL be a compile
error.

#### Scenario: One target outside
- **WHEN** an On..Goto in a loop has one target in the loop and one behind it
- **THEN** the compiler reports the error at the line of the On..Goto

#### Scenario: On..Gosub
- **WHEN** an On..Gosub has targets at different For depths
- **THEN** there is no error
