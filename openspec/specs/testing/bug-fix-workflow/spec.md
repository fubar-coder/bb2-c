# testing/bug-fix-workflow Specification

## Purpose
Defines what each fix of an original bug delivers during the bug-fix
phase, so that every fix is a documented, tested, intended deviation from
the original and the repository's rules agree on it.

## Requirements

### Requirement: What a fix delivers
A fix of an original bug SHALL come with: one issue per bug; a test of the expected behaviour (`; @fixed-orig #NNN` or the equivalent in the suite of its area); a changed `BUG(orig)` comment ("Fixed (#N)"); an entry in `docs/*/deviations.md` as an intended deviation of kind F; and the website items of the requirement "The website items of a fix". The fix commit SHALL carry the closing line of the requirement "The closing line of a fix commit".

#### Scenario: A complete fix commit
- **WHEN** a fix is committed
- **THEN** the commit contains the code change, the converted test and the deviations entry; the commit message contains `Fixes #NNN`; other steps (label, website entry and overview row) are done by the coordinator and named in the report

#### Scenario: No bug-preserving variant
- **WHEN** a user needs the original's behaviour
- **THEN** the documentation points to the original compiler and libraries; the project offers no switch

#### Scenario: A fix without a row
- **WHEN** the website entry of a fix is added and the data file gets no row for its issue
- **THEN** the site build fails (`site/fix-overview`, consistency check)

### Requirement: Results change only as intended
A fix SHALL change the results (executables, TED files, library files) only where the fix needs it and SHALL name the changed result in the commit; every other result SHALL stay byte-identical to the previous commit. The comparison with the previous commit stays byte exact (`PREV_INTENDED`); the comparison with the original does not look at executables (`testing/original-comparisons`), so a changed executable needs no issue, no executable pair and no note in the CD table unless it changes an output or a compile result.

#### Scenario: Unrelated result differs
- **WHEN** the `prev` comparison shows a changed file the commit does not name
- **THEN** the commit is not accepted

#### Scenario: Changed executable, same results
- **WHEN** a commit changes the port's executables and no output or compile result
- **THEN** the commit names the change for `prev` (`PREV_INTENDED`) and adds nothing for the comparison with the original

### Requirement: Rules agree
CLAUDE.md, `.claude/agents/implementer.md`, `.claude/agents/tester.md`, `tests/README.md` and `docs/development.md` SHALL state the same fix workflow and the same test rules, and SHALL NOT say that original bugs are not fixed.

#### Scenario: Search for the old rule
- **WHEN** the files are searched for "Do not fix original bugs" or "REPRODUCED with the reference and FIXED"
- **THEN** no file states them as the current rule

### Requirement: A fix changes only the expectations of its issue
Before a fix is merged into `main`, the changed expected data SHALL be checked against the issues the fix names (`Fixes #N` lines of its commits): every added or changed case SHALL be a `[fixed #N]` case of one of these issues, the `[orig]` case paired with it, or an `[orig #N]` case of one of these issues. Any other added, changed or removed case SHALL be reported with its key. The check is a C tool (`tools/results fix-scope`) run on the branch against `main`; the agent of a fix runs it and names its result in the report, the coordinator runs it again before the merge. Further requirements say what an `[orig #N]` case is, what review a reported case needs, which expected data the check covers and how bug-orig tests and corpus files are projected onto cases.

#### Scenario: Only the fixed issue's cases
- **WHEN** a branch with `Fixes #N` changes only `KEY [orig]` / `KEY [fixed #N]` cases
- **THEN** the check passes

#### Scenario: A case of the original only
- **WHEN** a branch with `Fixes #N` turns an unqualified library case that the fixed port no longer produces into `KEY [orig #N]`
- **THEN** the check passes; with only other issues named it reports the case

#### Scenario: A fix changes another case
- **WHEN** a branch with `Fixes #N` also changes the expected value of an unqualified case or of a `[fixed #M]` case
- **THEN** the check reports that key and the merge waits until the case is reviewed and named in the commit

#### Scenario: No issue named
- **WHEN** a branch changes expected data and none of its commits has a `Fixes #N` line
- **THEN** the check reports every changed case

#### Scenario: A bug-orig fix
- **WHEN** a branch with `Fixes #7` adds `; @fixed-orig #7` to a bug-orig test and changes only that test's `ID.expect`
- **THEN** the check passes

#### Scenario: A bug-orig fix edits another test
- **WHEN** the same branch also changes the `ID.expect` of a test with `; @fixed-orig #8`, or of an open test
- **THEN** the check reports that test's cases

#### Scenario: The old name of the header
- **WHEN** a branch turns the header `; @fixed #N` of a fixed bug-orig test into `; @fixed-orig #N` and changes nothing else of it
- **THEN** the check reports none of its cases

#### Scenario: A corpus fix
- **WHEN** a branch with `Fixes #6` turns `tests/corpus/expect/corpus_runerr/t124_bitmaperr.out` into `.orig.out` and `.fixed-6.out` and changes nothing else in the directory
- **THEN** the check passes

#### Scenario: A corpus fix changes another output
- **WHEN** the same branch also changes `tests/corpus/expect/corpus/t01_int.out`
- **THEN** the check reports `corpus|t01_int|out|1`

### Requirement: fix-scope covers the tests that judge themselves
fix-scope SHALL check the bug-orig tests of the model of
`testing/basic-test-runner` against the issues a fix names: setting
`fixed-orig = N`, `fixed = N` or `extension = N` in a test's own
configuration SHALL pass for issue N. A changed check or expected value in a test source, a changed
assertion or a changed declaration of a deviation SHALL be reported with
the test, the case and the check or query, and SHALL be reviewed and named
in the commit before the merge.

#### Scenario: Only the fixed issue
- **WHEN** a branch with `Fixes #N` sets `fixed-orig = N` in one test's configuration and changes nothing else of the tests
- **THEN** the check passes

#### Scenario: A fix changes an expected value
- **WHEN** the same branch also changes the expected value of a check in another test's source
- **THEN** the check reports that test, case and check

#### Scenario: The test of an extension
- **WHEN** a branch with `Fixes #N` sets `extension = N` in one test's configuration and changes nothing else of the tests
- **THEN** the check passes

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

### Requirement: The closing line of a fix commit
The fix commit SHALL contain a line `Fixes #NNN`, so that the issue is closed by the push.

#### Scenario: The closing line
- **WHEN** a fix commit is pushed
- **THEN** its line `Fixes #NNN` closes the issue

### Requirement: The case of the original in the library expected data
An `[orig #N]` case of one of the issues a fix names SHALL, in the library expected data, be a case of the original that the port no longer reaches because of the fix of issue N, so that no `[fixed #N]` counterpart is possible; an `[orig]` case that becomes `[orig #N]` with its value SHALL count as unchanged.

#### Scenario: An unchanged value
- **WHEN** a branch with `Fixes #N` turns `KEY [orig]` into `KEY [orig #N]` with the same value
- **THEN** the check counts the case as unchanged

#### Scenario: A changed value
- **WHEN** the branch also changes the value while turning the case into `KEY [orig #N]`
- **THEN** the check reports the key

### Requirement: Review of a case outside the fixed issue
A case reported by the check as any other added, changed or removed case means that the fix also affects other behaviour; it SHALL be reviewed, and the fix commit SHALL name it with the reason (for example a further issue it fixes, with its own `Fixes #M` and `[fixed #M]` case), before the merge.

#### Scenario: A reviewed case
- **WHEN** a case is reported and the fix commit names it with a further issue `Fixes #M` and its `[fixed #M]` case
- **THEN** the merge may go ahead

#### Scenario: An unnamed case
- **WHEN** a case is reported and the commit does not name it
- **THEN** the merge waits

### Requirement: The expected data the check covers
Expected data SHALL be the library expected data (`libs/tests/expected`), the bug-orig tests and the corpus expected data (`tests/corpus/expect`).

#### Scenario: The three kinds
- **WHEN** a branch changes a file under `libs/tests/expected`, a bug-orig test or a file under `tests/corpus/expect`
- **THEN** the check covers the change

### Requirement: Projection of bug-orig tests onto cases
A bug-orig test SHALL be projected onto cases (one per section of `ID.expect` and `ID.orig`; with `; @fixed-orig #N` the pair `[orig]` / `[fixed #N]`, without it the open test's cases; the marker's old name `; @fixed #N`, in a base tree that still has it, SHALL give the same cases), and an added `; @fixed-orig #N` header or a changed `ID.expect` or `ID.orig` SHALL count as cases of issue N.

#### Scenario: The projection of a fixed test
- **WHEN** a bug-orig test has `; @fixed-orig #N`
- **THEN** its sections project onto the pair `[orig]` / `[fixed #N]`

#### Scenario: The projection of an open test
- **WHEN** a bug-orig test has no marker
- **THEN** its sections project onto the open test's cases

### Requirement: Projection of corpus files onto cases
Every file of the corpus directory SHALL be projected onto the case `PASS|NAME|OBS|1` (qualifier from its name), a changed or added unqualified file being reported, and the turning of an unqualified file into `NAME.orig.EXT` and `NAME.fixed-N.EXT` of a named issue SHALL pass.

#### Scenario: A qualified pair
- **WHEN** a branch with `Fixes #N` turns an unqualified file into `NAME.orig.EXT` and `NAME.fixed-N.EXT`
- **THEN** the check passes

#### Scenario: An added unqualified file
- **WHEN** a branch adds an unqualified file to the corpus directory
- **THEN** the check reports it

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
