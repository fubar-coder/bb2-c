# Spec Delta

## MODIFIED Requirements

### Requirement: A Goto changes nothing on the stack
In a program without a Defer and without a SetErr that is not empty, a Goto out of a loop SHALL
leave what the loop has on the stack.

#### Scenario: Out and back
- **WHEN** in such a program the body of a loop jumps out with Goto and the code there jumps back into the body without Pop For
- **THEN** the loop goes on and makes the right number of passes, with and without runtime error checking
