# Spec Delta

## MODIFIED Requirements

### Requirement: The website items of a fix
A fix of the language, the compiler's results or a library that a program or its author can notice SHALL also come with an entry on the website page of fixed original bugs and one row for the issue in the data file of the overview page (`site/data/`, with severity, one of the five levels 1-5 of `site/fix-overview`, topic, library or command, sentence, anchor and issue).

#### Scenario: The agent's report
- **WHEN** an agent delivers a fix that a program or its author can notice
- **THEN** its report proposes severity and topic, and the label, the website entry and the row are left to the coordinator

#### Scenario: A fix without a website entry
- **WHEN** an agent delivers a fix in TED, or one without a visible effect
- **THEN** its report says that it gets no website entry and no row, and the label is the coordinator's

#### Scenario: The row's fields
- **WHEN** the coordinator adds the row of an issue
- **THEN** the row holds severity (one of the levels 1-5), topic, library or command, sentence, anchor and issue

## ADDED Requirements

### Requirement: A fix without website items
A fix in TED, and a fix without a visible effect (a leak, a wrong free size, a case only under out of memory or a read error), SHALL have neither the website entry nor the row; it keeps its kind-F entry and its issue.

#### Scenario: A fix in TED
- **WHEN** a fix is a fix in TED
- **THEN** it has no website entry and no row, and keeps its kind-F entry and its issue

### Requirement: The label and the agent's proposal for a fix
Every fix SHALL come with the label `fixed-in-port` on the issue. The agent proposes in its report whether the fix gets an entry and a row and, if it does, severity and topic; the label, and the entry and the row where there is one, are the coordinator's step.

#### Scenario: The label
- **WHEN** an agent delivers any fix
- **THEN** the issue gets the label `fixed-in-port`, set by the coordinator
