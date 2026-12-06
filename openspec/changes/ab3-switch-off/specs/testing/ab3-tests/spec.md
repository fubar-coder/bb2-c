# Spec Delta

## ADDED Requirements

### Requirement: AB3 mode is built and tested only with the option BLITZ2_AB3
AB3 mode is suspended until it is taken up again. The CMake option
`BLITZ2_AB3` SHALL default to `OFF`. With it `OFF` the build SHALL
neither build nor install `blitz2-ab3` and `tedstub-ab3`, and SHALL
register no test that compiles with them or with AmiBlitz3; every other
target and test SHALL configure, build and pass as with the option `ON`.

#### Scenario: A default configure
- **WHEN** the project is configured with the preset `amiga` and no further option
- **THEN** the configure and the build succeed without warnings, no `blitz2-ab3` and no `tedstub-ab3` is built, and `ctest -N` lists no test of `tests/ab3`, no CD pass of blitz2-ab3 and no AB3 token check of the testlib macros

#### Scenario: The preset oracle with the option off
- **WHEN** `ctest --preset oracle` runs in a build configured with `BLITZ2_AB3` off
- **THEN** no test runs and ctest ends without a failure

#### Scenario: The prev comparison with the option off
- **WHEN** `ctest --preset all` runs with the prev build and the option off
- **THEN** no prev test of AB3 mode is registered and every other prev test runs as with the option on

### Requirement: The AmiBlitz3 file formats keep their host tests
With `BLITZ2_AB3` `OFF` the host tests of the AmiBlitz3 file formats
(the tokenizer, the `xtra` headers, the command line of `shared/ab3job`)
SHALL stay registered and pass.

#### Scenario: Host preset with the option off
- **WHEN** `ctest --preset host` runs in a default configure
- **THEN** the host tests of the tokenizer, the `xtra` headers and `shared/ab3job` run and pass

### Requirement: The option on says that AB3 mode is suspended
With `BLITZ2_AB3` `ON` the configure SHALL say that AB3 mode is suspended
and not maintained, and SHALL register `blitz2-ab3`, `tedstub-ab3` and
the AB3 tests as before the switch-off; whether they build or pass is not
required.

#### Scenario: The option on
- **WHEN** the project is configured with `-DBLITZ2_AB3=ON`
- **THEN** the configure prints that AB3 mode is suspended and not maintained, and the targets `blitz2-ab3` and `tedstub-ab3` exist
