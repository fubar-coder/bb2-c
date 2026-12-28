# compiler/runtime-check-directives Specification

## Purpose

RunErrsOff and RunErrsOn turn the runtime error checks off and on for a part
of the source. The parts of a program fit together whichever side of a
directive they are on.

## Requirements

### Requirement: The directives switch checks only
In a program compiled with runtime error checking, RunErrsOff SHALL leave out
the checks of the source that follows and RunErrsOn SHALL restore them. The
option at the start of the compile SHALL decide the layout of data and stack
for the whole program.

#### Scenario: A checked procedure called from an unchecked section
- **WHEN** a procedure compiled with checks is called from between RunErrsOff and RunErrsOn and an array index in it is out of range
- **THEN** the error "Array Subscript out of Range" is raised

#### Scenario: No statement traps in an unchecked section
- **WHEN** statements stand between RunErrsOff and RunErrsOn
- **THEN** their code contains no TRAP per statement

### Requirement: No effect without runtime error checking
In a program compiled without runtime error checking the directives SHALL
have no effect.

#### Scenario: The same source with and without the directives
- **WHEN** a source is compiled without runtime error checking, once with RunErrsOff and RunErrsOn and once with both removed
- **THEN** the two executables are identical

### Requirement: Data and Read fit across the directives
In a program compiled with runtime error checking a Read SHALL read the
values of any Data block, whichever side of the directives each is on. Only a
checked Read SHALL raise "Data type mismatch".

#### Scenario: Checked Data, unchecked Read, and the reverse
- **WHEN** Data of every type lies on one side of a directive and the Read on the other
- **THEN** every variable has its value

#### Scenario: One Read for two blocks
- **WHEN** Restore selects a checked block for one pass and an unchecked one for the next
- **THEN** the same Read reads both correctly

#### Scenario: A mismatch in unchecked Data
- **WHEN** a checked Read of a Long meets a Data.w of an unchecked section
- **THEN** the error "Data type mismatch" is raised

### Requirement: Loops fit across the directives
A For and its Next or Pop For SHALL work with the stack balanced, whichever
side of the directives each is on.

#### Scenario: For checked, Next unchecked, and the reverse
- **WHEN** a For lies on one side of a directive and its Next or Pop For on the other
- **THEN** the loop runs the right number of times, no error is raised and the stack pointer is as before the For

### Requirement: Select fits across the directives
A Select, its Case and Default, and its End Select or Pop Select SHALL work
with the stack balanced, whichever side of the directives each is on.

#### Scenario: Every type of value
- **WHEN** a Select of a word, a long, a string or a 48.16 value lies on one side of a directive and its Case and End Select on the other
- **THEN** the right Case is taken, no error is raised and the stack pointer is as before the Select

### Requirement: Mode checks know the mode
A check for Blitz or Amiga mode SHALL use the mode the program is in, also
when the mode was changed in an unchecked section.

#### Scenario: BLITZ in an unchecked section
- **WHEN** BLITZ is executed between RunErrsOff and RunErrsOn and a command for Blitz mode follows in the checked section
- **THEN** the command runs without an error

### Requirement: Procedures and SetInt routines can contain the directives
A Statement, Function or SetInt routine SHALL compile and run correctly when
it starts on one side of a directive and ends on the other.

#### Scenario: A Function that starts unchecked and ends checked
- **WHEN** RunErrsOn stands inside a Function that started in an unchecked section
- **THEN** the program compiles and the Function returns its value

#### Scenario: A SetInt routine that ends unchecked
- **WHEN** RunErrsOff stands inside a SetInt routine
- **THEN** the routine runs at each interrupt and the program goes on

#### Scenario: A checked procedure in an unchecked routine
- **WHEN** a SetInt routine in an unchecked section calls a Statement compiled with checks
- **THEN** the routine and the program run on
