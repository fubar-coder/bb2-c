# Proposal

## Why

The memory of a program's strings comes from two kinds of lists in memlib: the global one, which lives until the program ends, and a local one for each running procedure, which is freed as a whole when the procedure ends. The compiler chooses the list of an assignment by where the variable at the start of the target's path is stored. For a string behind a pointer that says nothing about the string: in a procedure, `*p\name=a$` uses the procedure's local list also when `*p` points to a global variable. When the new string does not fit, the old memory is not found and the program stops with "Unable to Free Memory" (#1455, a bug of the original).

The direction is the user's (2026-12-28, the round `strings`, `~/.local/share/bb2-c-work/decisions/rounds/strings/decisions.md`): 1. variables that go out of scope must free their string; 2. parameters of statements and functions are **not** local variables; 3. there may be only one memory pool for strings.

## What Changes

- **One pool for strings:** every string's memory comes from the same pool, whatever holds the string: a global or local variable, a field, an array or List element, a string behind a pointer. An assignment, `MaxLen` and the freeing of old memory no longer depend on where the target or its pointer is stored.
- **A variable that goes out of scope frees its string:** at the end of a procedure, on every way out of it, the strings of its local variables are freed one by one: plain variables, fields of local NewType variables, elements of local arrays and Lists. Today the local list is freed as a whole instead.
- **Parameters are not local variables:**
  - What a pointer parameter points to does not belong to the procedure. It is not freed at the end, and a string assigned through the pointer stays valid behind the call.
  - A string parameter (`Statement s{a$}`) gets a copy of its own, as today. That copy belongs to the call and is freed at its end.
- **Always new memory for a concatenation through a pointer:** the user's rule for `*p\name=a$+b$` (new memory, copy, then free the old memory) is not used in `string-direct-paths`, which keeps the copy through the work area there: with exec's `AllocMem` and `FreeMem` the rule took 5374 cycles instead of 2160. With a faster way to get memory it is taken up again here, in procedures too.
- **A base for String v2:** the pool and the string format are designed so that a library command can later get a string parameter ByVal (a pointer to the string, read without a copy) or ByRef (a pointer to the string variable, which the command can change). With one pool a ByRef command does not have to know where the variable is stored. For ByVal the format has to say what a command can rely on, for example a 0 behind the characters, which a literal does not always have today.
- The executables of programs with strings in procedures change (an intended change, `-DPREV_INTENDED`). What a correct program prints and writes stays the same.

## Not in scope

- String v2 itself, the new kinds of string parameters for libraries: a later change of its own. This change prepares for it (above).
- Array arguments of library commands in procedures (#1456), a different cause.

## Open questions

For the design; none is decided.

- **How the pool gets its memory.** Today every new string is an `AllocMem` of exec and every freed one a `FreeMem`. An allocator of its own for strings (size classes, freed blocks kept for reuse) is an option of this change: "No string allocator for now" (the round, 2026-12-14) does not apply here (the user, 2026-12-28: the string memory management is meant to be reworked). To be weighed: speed, memory on the A500, fragmentation, and when memory goes back to the system.
- **The string format** (the user, 2026-12-28: the string format is open to discussion too). Today a variable holds the address of the characters; the allocated length is at -8, the length at -4, a 0 behind the characters, and memlib's own 8 bytes (link, size) lie in front. The allocated length and memlib's size say nearly the same, so links in both directions might fit without more memory. Who relies on the format today: the code the compiler writes (`Len` and `Asc` inline, the routines of `string-direct-paths`), the port's libraries, the CD's `acidlibs`, third-party libraries, and programs that read a string by its address (`Peek`, inline assembler, AmigaOS calls, which need the 0). What of it has to stay is to be decided.
- **The string work area.** Today an expression is built in a work area of fixed size and then copied into the variable's memory; a result longer than the area overwrites the memory behind it. With a fast allocator an expression could be built in a block of the pool that the variable takes over. Whether the work area stays, and for what, depends on the allocator.
- **The cost of freeing.** memlib looks for a block from the start of its list. With all strings in one list that search gets longer the more strings a program holds. Links in both directions would make it unnecessary, for about 4 more bytes per string; to be measured on the A500, for speed and memory.
- **Local arrays and Lists themselves.** Their memory comes from the local list too. Does the local list stay for them, with only the strings moved out of it? Then the strings of their elements have to be freed before the list is.
- **The end of a procedure.** Code per variable, or a table of the strings' places and one routine. The number of strings in a local array is known only at run time. A procedure without strings should cost nothing more.
- **Ways out other than the end:** `Statement Return` and `Function Return`, a runtime error caught by `SetErr`, the end of the program from inside a procedure.
- **A pointer to a local variable that outlives the procedure.** It points to freed memory, as today; nothing is planned for it.
- **The CD's `acidlibs`.** A program compiled by the port has to work with the original memlib, strings2lib and maxlenlib too. They have a local and a global entry each; whether using only the global ones is enough is to be checked.
- **Third-party libraries** that use memlib's local entries keep them.

## Capabilities

### New Capabilities

- `compiler/string-memory`: which memory a string gets, who owns it (variables, parameters, what a pointer points to), and when it is freed.

### Modified Capabilities

- `compiler/fast-paths`: "A concatenation with a pointer uses the work area" (added by `string-direct-paths`), if the rule of new memory is taken up again.
- `libs/local-memory`: to be checked in the design; its requirements describe the lists of a procedure, from which the strings are taken out.

## Impact

- Order: after `string-direct-paths`, whose routines in compilerlib have a local and a global entry each. With one pool the local ones are no longer needed.
- Code: `programs/blitz2/src/` (string assignment and procedure parameters in `tokens2.c`, the end of a procedure, `MaxLen`), `libs/acidlibs/` (memlib, strings2lib, maxlenlib), `libs/compilerlib/`.
- Results (rule 3): the executables with strings in procedures, and the libraries changed.
- Tests: `compiler-ptr-string-list` (bug-orig) becomes the test of the fix of #1455. New ones for a global string without memory that a procedure assigns through a pointer, strings of local fields, arrays and Lists, recursion, every way out of a procedure, and free memory after many calls. Bench loops for calls with local strings and for assignments in a program with many strings.
