# Spec Delta

## ADDED Requirements

### Requirement: Which strings are read without a call
The compiler SHALL treat as a string read without a call: a literal, a
variable, a field, an array element, a field of an element of a NewType array
and of the current element of a List, each also through a pointer. A call in
an index SHALL count as a call.

#### Scenario: A source with a call
- **WHEN** a program has `r$=f${}`, `r$=Str$(n)` or `r$=a$(f{})`
- **THEN** the compiled code is the same as before this change

### Requirement: A string that is read without a call is assigned with one copy
An assignment of a single string read without a call to a string variable or
to a string field without an index, also through a pointer, SHALL copy the
characters directly into the target, without the string work area. The
target's memory SHALL be reused when the string fits; otherwise it SHALL be
freed before new memory is allocated.

#### Scenario: The sources
- **WHEN** a program assigns to `r$` a literal, a variable, `a$(i)`, `v\s$`, `v(i)\s$`, `*p\s$` and `ll()\s$`, each empty, never assigned, shorter and longer than what `r$` holds
- **THEN** `r$` and `Len(r$)` are those of the source, the source is unchanged, and the compiled code makes no copy into the work area

#### Scenario: A field assigned to itself through a pointer
- **WHEN** `*p` points to `rr` and a program runs `*p\name=rr\name` and `rr\name=*p\name`
- **THEN** `rr\name` keeps its characters and its length

### Requirement: Two strings read without a call are joined in the target
An assignment of `x+y`, two strings read without a call, to such a target that
is not named as an operand SHALL copy both parts directly into the target. The
target's memory SHALL be reused when the result fits; otherwise it SHALL be
freed before new memory is allocated.

#### Scenario: Variables and literals
- **WHEN** a program runs `r$=a$+b$`, `r$="x"+a$`, `r$=a$+"x"` and `rr\name=a$(i)+v(i)\s$`, with empty parts, and with a result that fits and one that does not
- **THEN** the target holds the first part followed by the second, and the operands are unchanged

#### Scenario: The target is named as an operand
- **WHEN** a program has `a$=a$+b$`, `a$=b$+a$` or a concatenation of three parts
- **THEN** the compiled code is the same as before this change

### Requirement: A concatenation with a pointer always gets new memory
Where the path of the target or of an operand of such a concatenation goes
through a pointer, the result SHALL always get new memory, and the target's
old memory SHALL be freed only after both parts are copied. Inside a
procedure, a concatenation whose target's path goes through a pointer SHALL
be compiled as before this change (#1455).

#### Scenario: The target is an operand through a pointer
- **WHEN** `*p` points to `rr` and a program runs `*p\name=rr\name+x$`, `*p\name=x$+rr\name`, `rr\name=*p\name+x$` and `rr\name=x$+*p\name`, also with a pointer field in the path (`rr\next\name`), with a result that fits the old memory and one that does not
- **THEN** the target holds the two parts as they were before the assignment

#### Scenario: No memory is lost
- **WHEN** a loop runs `*p\name=a$+b$` 1000 times
- **THEN** the free memory after the loop is that after its first pass

#### Scenario: A pointer to a global variable in a procedure
- **WHEN** a Statement with a pointer parameter `*p`, called with the address of a global variable, runs `*p\name=a$+b$` with a result that fits the old memory
- **THEN** the global variable's field holds the two parts, and the compiled code is the same as before this change

### Requirement: A comparison reads each string without a call in its own memory
In `=`, `<>`, `<`, `<=`, `>` and `>=` of two strings, as a condition and as a
value, the compiler SHALL read each operand that is a string read without a
call in its own memory, whatever the other operand is. An operand with a call
or an operator is evaluated into the work area as before. The result SHALL be
that of the general path.

#### Scenario: Every pair of operands
- **WHEN** a program compares, with every operator, a literal, a variable, `a$(i)`, `v\s$`, `v(i)\s$`, `*p\s$`, `ll()\s$` and `UCase$(a$)` with each other, with equal strings, a prefix of the other, empty strings and characters from `$80`
- **THEN** each result is that of the general path, in `If`, `While`, `Until` and as a value

### Requirement: A comparison keeps the order of its operands
A left operand SHALL be copied as before when the right one calls a Function
of the program, a library function that takes a variable by its address, or
AmigaOS. An index and the current element of a List SHALL be evaluated
in their place in the source.

#### Scenario: A Function that changes the left operand
- **WHEN** a program has `If a$=f${}` and `f$` assigns a longer string to `a$`
- **THEN** the comparison uses `a$` as it was before the call

#### Scenario: A library function that writes the left operand
- **WHEN** a program has `If p$=FileRequest$("",p$,f$)`
- **THEN** the compiled code is the same as before this change

#### Scenario: An AmigaOS call that writes the left operand
- **WHEN** a program has a comparison of `a$` with `Str$()` of an AmigaOS call that writes into the characters of `a$`
- **THEN** the comparison uses `a$` as it was before the call

#### Scenario: A List whose current element changes
- **WHEN** a program has `If ll()\s$=Str$(NextItem(ll()))` and `If Str$(NextItem(ll()))=ll()\s$`
- **THEN** the first compares the element before `NextItem`, the second the one behind it

### Requirement: A Case reads a string without a call in its own memory
A `Case` of a string Select whose expression is a single string read as above
SHALL be compared directly with the Select's string; another expression is
evaluated into the work area as before. The Select's string is copied once.

#### Scenario: Cases of a string Select
- **WHEN** a Select of `a$` has the Cases `"x"`, `b$`, `c$(i)`, `v\s$` and `f${}`, and a body assigns to `a$`
- **THEN** the same body runs as before this change, and only `f${}` is copied into the work area
