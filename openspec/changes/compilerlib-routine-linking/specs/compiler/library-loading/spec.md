# Spec Delta

## MODIFIED Requirements

### Requirement: The results do not depend on where the code comes from
Every executable, every program run from the editor, every resident and
every file TED writes SHALL be byte-identical to what the previous blitz2
produces from the same source and options, with and without runtime
error checking and with "make smallest code", apart from the differences
a change names as intended (`PREV_INTENDED`).

#### Scenario: The prev comparison
- **WHEN** `ctest --preset all` runs with the `prev` build of the commit before the change
- **THEN** the corpus, the CD corpus, the compiler tests, `ted_ab` and the site examples report no difference that the change does not name as intended
