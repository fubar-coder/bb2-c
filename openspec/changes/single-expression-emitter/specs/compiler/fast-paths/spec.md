## ADDED Requirements

### Requirement: The forms of the expression emitter are measured
The benchmark SHALL have a loop with a budget for each expression form that the previous emitter wrote faster or that the single emitter writes faster (the list: `tests/README.md`, "The benchmark", program `bexpr`). A change of the compiler's code generation SHALL NOT make one of them slower than its budget.

#### Scenario: A form regresses
- **WHEN** a compiler change converts the literal of `q=0.9` at run time again
- **THEN** the loop of `q=0.9` exceeds its budget and the benchmark fails

#### Scenario: A form gets faster
- **WHEN** a slice of the emitter writes `f=-2.5` as one move
- **THEN** the commit names the cycles before and after and tightens the loop's budget
