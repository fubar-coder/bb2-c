# Spec Delta

## REMOVED Requirements

### Requirement: The editor start stays unchanged
**Reason**: The compiler is a static library linked into the programs that use it, and the `comdata` interface through which `blitz2-ab3` started the editor is removed (the user's decision of 2026-12-06, rounds/first-release, "Architecture: compiler as a static library, three programs, comdata removed"). The user chose (a) for Q7 of design.md: `blitz2-ab3` is a command-line compiler only, there is no editor with AB3 mode.
**Migration**: The editor is started with `blitz2` (spec `editor/program-start`); `blitz2-ab3` without `-s` prints "no source given (-s)" and its usage and ends with return code 20, and its usage says so in its last line.
