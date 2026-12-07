## ADDED Requirements

### Requirement: The prev comparison can refuse a larger executable
With the cache option `PREV_NOTLARGER` on, the corpus and compile-only comparisons with the `prev` build SHALL fail for an executable that is larger than the one the `prev` compiler writes for the same source and configuration, unless the source is listed in `PREV_GROW` (entries of the form of `PREV_INTENDED`). The report line of a differing executable SHALL give both sizes.

#### Scenario: An executable grows
- **WHEN** `PREV_NOTLARGER` is on and a corpus program's executable is 4 bytes larger than prev's and listed in `PREV_INTENDED` only
- **THEN** the pass fails and names the program and both sizes

#### Scenario: A named growth
- **WHEN** the same program is listed in `PREV_GROW`
- **THEN** the pass passes and reports the growth as intended

#### Scenario: A stale growth entry
- **WHEN** a program listed in `PREV_GROW` is not larger than prev's
- **THEN** the pass fails and names the stale entry
