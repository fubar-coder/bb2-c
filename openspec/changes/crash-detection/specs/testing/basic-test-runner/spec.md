# Spec Delta

## ADDED Requirements

### Requirement: The session end crash
The query `session` SHALL accept the word `crash` for a session that
ended by the crash detection. Such a cell SHALL be judged like one that
ended by `timeout` for every other query: no `rc`, no `inject`, the end
entries and checks as the result file has them.

#### Scenario: A migrated declaration
- **WHEN** a test declares `session = "== crash"` for `libs=cd` and the original divides by zero
- **THEN** the cell passes that point

#### Scenario: The old declaration
- **WHEN** a test still declares `session = "== timeout"` and the session ends with a crash
- **THEN** the cell fails naming `session` with `crash`

### Requirement: The crash queries
The queries `crash.vector`, `crash.alert` and `crash.address` SHALL hold
the vector, the alert code and the fault address of the session's first
crash as integers (`CMP integer`, `exists`), and `crash.task` the name of
its task (string predicates); a value the crash does not have SHALL be
not captured, and a predicate of the wrong kind SHALL be refused naming
file and line.

#### Scenario: A division by zero
- **WHEN** a cell asserts `"crash.vector" = "== 5"` and its program divides by zero
- **THEN** the point holds, and `"crash.address" = "exists"` fails as not captured

#### Scenario: A wrong predicate
- **WHEN** a test declares `"crash.task" = "== 5"`
- **THEN** the runner refuses it naming the file and line

### Requirement: The run settings of the crash check
The run settings SHALL accept `crash-grace` (whole seconds, at least 1),
`crash-check` (only `"off"`) and `end-on-alert` (only `"any"`), each part
of the session key; any other value SHALL be refused naming file, line
and key. A case with one of them SHALL NOT share a session with other
sources.

#### Scenario: A test whose job goes on after a crash
- **WHEN** a test sets `crash-check = "off"`
- **THEN** its sessions run without the crash check and end as before

#### Scenario: A wrong value
- **WHEN** a test sets `crash-check = "on"` or `crash-grace = 0`
- **THEN** the runner fails naming the file, line and key
