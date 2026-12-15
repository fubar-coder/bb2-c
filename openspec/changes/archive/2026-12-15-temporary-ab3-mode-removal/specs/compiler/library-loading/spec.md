# Spec Delta

## MODIFIED Requirements

### Requirement: Some library code stays resident
The code SHALL stay resident for a library that constant evaluation runs
in place (flag `LIBF_CONSTOK`), for the libraries of `deflibs`, for the
compiler's own library and for the userlibs of `blitz2:userlibs/`.

#### Scenario: Constant evaluation
- **WHEN** a constant expression calls a routine of a `LIBF_CONSTOK` library during the compile
- **THEN** the routine runs from memory without a read of the file

### Requirement: The results do not depend on where the code comes from
Every executable, every program run from the editor, every resident and
every file TED writes SHALL be byte-identical to what the previous blitz2
produces from the same source and options, with and without runtime
error checking and with "make smallest code".

#### Scenario: The prev comparison
- **WHEN** `ctest --preset all` runs with the `prev` build of the commit before the change
- **THEN** the corpus, the CD corpus, the compiler tests, `ted_ab` and the site examples report no difference
