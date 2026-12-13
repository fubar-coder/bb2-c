# Spec Delta

## MODIFIED Requirements

### Requirement: The results do not depend on where the code comes from
Every executable, every program run from the editor, every resident and
every file TED writes SHALL be byte-identical to what the previous blitz2
produces from the same source and options, with and without runtime
error checking, with "make smallest code", and in BB2 mode of
`blitz2-ab3`, apart from the differences a change names as intended
(`PREV_INTENDED`).

#### Scenario: The prev comparison
- **WHEN** `ctest --preset all` runs with the `prev` build of the commit before the change
- **THEN** the corpus, the CD corpus, the compiler tests, `ab3_cli`, `ted_ab` and the site examples report no difference that the change does not name as intended
