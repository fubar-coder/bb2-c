# Proposal

## Why

The memory of a program's strings comes from two kinds of lists in memlib: the global one, which lives until the program ends, and a local one for each running procedure, which is freed as a whole when the procedure ends. The compiler chooses the list of an assignment by where the variable at the start of the target's path is stored. For a string behind a pointer that says nothing about the string: in a procedure, `*p\name=a$` uses the procedure's local list also when `*p` points to a global variable. When the new string does not fit, the old memory is not found and the program stops with "Unable to Free Memory" (#1455, a bug of the original).

The direction is the user's (2026-12-28, the round `strings`, `~/.local/share/bb2-c-work/decisions/rounds/strings/decisions.md`): 1. variables that go out of scope must free their string; 2. parameters of statements and functions are **not** local variables; 3. there may be only one memory pool for strings.

## What Changes

- Use the shared object allocator from `memlib-object-allocator` for the
  port's string storage. A global or local variable, field, array element
  or List item can own a string. Assignment, `MaxLen` and release through
  a pointer follow the target, independent of where the pointer lives.
- **A variable that goes out of scope frees its string:** at the end of a procedure, on every way out of it, the strings of its local variables are freed one by one: plain variables, fields of local NewType variables, elements of local arrays and Lists. Today the local list is freed as a whole instead.
- **Parameters are not local variables:**
  - What a pointer parameter points to does not belong to the procedure. It is not freed at the end, and a string assigned through the pointer stays valid behind the call.
  - A string parameter (`Statement s{a$}`) gets a copy of its own, as today. That copy belongs to the call and is freed at its end.
- **Always new memory for a concatenation through a pointer:** the user's rule for `*p\name=a$+b$` (new memory, copy, then free the old memory) is not used in `string-direct-paths`, which keeps the copy through the work area there: with exec's `AllocMem` and `FreeMem` the rule took 5374 cycles instead of 2160. With a faster way to get memory it is taken up again here, in procedures too.
- **A base for String v2:** the pool and the string format are designed so that a library command can later get a string parameter ByVal (a pointer to the string, read without a copy) or ByRef (a pointer to the string variable, which the command can change). With one pool a ByRef command does not have to know where the variable is stored. For ByVal the format has to say what a command can rely on, for example a 0 behind the characters, which a literal does not always have today.
- First implement [#1460](https://github.com/fubar-coder/bb2-c/issues/1460)
  for the fixed string work area. Both ported serial readers will use
  [StringWorkRemaining](design.md#stringworkremaining) in `strings1lib`
  to obtain the writable byte count at a3, including the terminator.
  When the arena arrives, change the query to follow the active view.
- Build temporary results in a shared, growable arena with a contiguous
  view per active builder. Preserve direct function returns into the
  caller's buffer and the layout expected by legacy libraries.
- Keep the current capacity, length, characters and trailing zero of an
  allocated variable. Raw addresses remain usable and distinct variables
  keep independent writable storage.
- Measure fresh allocation for pointer concatenation against the work
  area before changing the fast path. Correct ownership applies either way.

## Not in scope

- String v2 itself, the new kinds of string parameters for libraries: a later change of its own. This change prepares for it (above).
- Array arguments of library commands in procedures (#1456), a different cause.
- The general object allocator and its pool policies belong to
  [memlib-object-allocator](../memlib-object-allocator/proposal.md).
- Garbage collection, reference counting, copy-on-write, delayed copying
  of literal fragments and transferring an arena buffer to a variable.
- Extending the lifetime of a pointer to a local after its owner exits.

## Capabilities

### New Capabilities

- `compiler/string-memory` covers string ownership, release, the active
  writable view and its extent for the two serial readers.

### Modified Capabilities

- `compiler/fast-paths`: "A concatenation with a pointer uses the work area" (added by `string-direct-paths`), if the rule of new memory is taken up again.
- `libs/local-memory`: to be checked in the design; its requirements describe the lists of a procedure, from which the strings are taken out.
  The design retains those lists for containers and third-party callers.
  No change to their guarantees is expected.

## Impact

- Integrate after `string-direct-paths` and `memlib-object-allocator`.
  Start with `strings1lib`, `seriallib`, `riseriallib` and their tests.
  Keep the complete CD library path working. The migrated port libraries
  require the port's `strings1lib` with internal token `$C602`. A mixed
  build with the CD's `strings1lib` and either migrated library is
  unsupported.
- The remaining changes affect `programs/blitz2/src/`, `libs/compilerlib/`
  and the string and `MaxLen` routines of `libs/acidlibs/`.
- Name changed library files and program executables in `PREV_INTENDED`.
  Check the fix for #1455 with `compiler-ptr-string-list`, string
  ownership across calls, nested builders, legacy calls, memory use and
  A500 benchmarks as described in [the design](design.md).
