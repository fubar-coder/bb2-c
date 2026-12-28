# Design

## Context

The string protocol of blitz2 (`docs/blitz2/expression-tree.md`, "Step 3e: strings"): the first string element of an evaluation gets the work area (`makesbase`: `workstart`, or a3 pushed), each element copies its text behind a3 and pushes its length (`copstring`), `+` adds the lengths (`addstrings`), a comparison calls `strcomp` ($CE00, both strings at the end of the work area), and the end of the evaluation ends the string with a 0. An assignment then calls `lastring` ($C700, local) or `astring` ($C701, global) of strings2lib, which reuses the variable's memory when the string fits its allocated length (-8) and otherwise frees it and allocates `len+9` bytes from memlib's local or global list. `Select` evaluates its string into the work area and keeps its pointer on the stack; each `Case` evaluates its expression into the work area too and calls `casestrcomp` ($CE01).

Memory layouts the fast paths rely on:

- A string variable or field holds the address of its characters (0 = no memory yet); -8 the allocated length, -4 the length, a 0 after the characters.
- A string literal in the literal area (`pokedata1`): its length as a long, the bytes, a pad byte to even. The address of the bytes has the length at -4; the length is also known at compile time.

compilerlib (library 64030) is the port's own library.

The decisions are the user's (round `strings`, `~/.local/share/bb2-c-work/decisions/rounds/strings/decisions.md`): the forms, the targets, the routines rather than inline code (for now), copy rather than move, the Select string copied once, function operands left out.

## Goals / Non-Goals

**Goals:** the forms of the proposal without the work area, each with the value of the general path; a host model and a bench loop per fast path (`compiler/fast-paths`).

**Non-Goals:** any change to strings1lib, strings2lib or strcomplib (they stay the original's interface for third-party code); a new string format; append, repeat, builder (proposal, "Not in scope").

## Decisions

### 1. Routines in compilerlib, called with registers

The new routines are entries of compilerlib from `$D61C` on (its header ends at `$D61B` today), not of strings2lib or strcomplib. Alternatives: inline code (rejected by the user for now: about 40 to 60 bytes per assignment), new entries of strings2lib.

Planned entries (names for the design; the exact registers in the tasks):

- **assign** (local and global form, as `lastring`/`astring`): a2 = the target variable or field, a0 = the source characters, d0 = the length. The rule of `stringass`: the target's memory is reused when the string fits, else it is freed first and new memory allocated (the user, 2026-12-28: free first). On out of memory memlib frees every string and does not return, so no order would keep the target's value; freeing first needs the least memory. A source in the target's own memory (`*p\name=rr\name` with `*p` at `rr`) always fits and is copied onto itself.
- **concat2** (local and global form): a2 = the target, a0/d0 = the first part, a1/d1 = the second part. Allocation as assign. Neither part may be the target's string (decision 3).
- **compare**: a0/d0 and a1/d1, the result in the CCR as `strcomp` leaves it (-1/0/1 by `MOVEQ`), so the condition code branches of `compiler/fast-paths` ("A comparison as the last operation of a condition") stay as they are. `strcomp2` ($CE02) has this interface but is a thunk around C and does not keep the registers the compiler needs live; compilerlib gets an assembler entry with `strcomp`'s loop (`CMPM.b`/`DBNE`) and its register contract.

For `=` and `<>` with a literal operand the compiler may compare the lengths first (the literal's length is a constant): different lengths give the result without a call. Whether this is inline code or the routine's first test is decided by measurement in the tasks.

### 2. Where the compiler decides

The decision is taken on the expression tree (`docs/blitz2/expression-tree.md`): the right-hand side of a string assignment, the operands of a string comparison, the expression of a `Case`. A node qualifies when it can be read without a call: a string literal, a variable, a field (through a pointer too), an array element, a field of an element of a NewType array or of the current element of a List; an index may be any expression without a call. Decision of the user, 2026-12-28: the rule is generalised, so that everything that needs no function call counts in this context the same as a direct variable access. Without a call nothing changes a variable between the operands. Anything else (a call, also in an index, or a concatenation of more than two parts) takes the present code unchanged. The literal is still written to the literal area as today; only its copy into the work area goes.

An assignment and a concatenation are decided for the whole right side, so nothing of the work area is in use then. A comparison can stand inside a string expression that is being built in the work area (`r$=b$+Str$(a$=c$)`): its operands are read directly too, the string around it stays as it is, and a3 and the stack are the same behind the comparison as in front of it (test `expr-string-depth`, "nested").

### 2a. Comparisons: each operand on its own

The user decided on 2026-12-28 that the rule holds for string comparisons too, where e.g. `v\s$`, a string field of a NewType variable or of a NewType array, is fine as well. This replaces for comparisons the decision of 2026-12-14 that both operands have to be simple and array elements stay out. For assignments and concatenation decision 2 holds: there no operand may contain a call.

- A simple operand here is a variable, a literal, an array element, a field of a NewType variable or of an element of a NewType array, at any depth of fields. Its characters are read in its own memory. A field through a pointer (`*p\s$`) belongs to it too (the user, 2026-12-28). So does a field of the current element of a List (`ll()\s$`; the user, 2026-12-28: into the comparisons too, with the safeguard), and `Len` and `Asc` take it as well (decision 5).
- *The safeguard for a List:* `NextItem` and the like are library functions that change the current element, so in `ll()\s$=Str$(NextItem(ll()))` the left side means the element before `NextItem`. Its address is taken in its place in the source, like an array index, with the check for a current element (`currentchk`) there; only the characters are read later. The element stays where it is in memory. `NextItem` takes the whole List, so here the left side is copied (*The order*). This source is a test, for both sides of the comparison.
- Any other operand is evaluated into the work area as today, and compare gets its address and length there. The evaluated operand uses the work area, and its space is given back behind the comparison as `strcomp` does today.
- *The order:* today the left operand is copied before the right one is evaluated. In `a$=f${}` the Function can change `a$` or move its memory, so a left operand is copied as today when the right one calls a Function of the program. The same holds for the other calls that can write a variable of the program: a library function with a parameter that takes a variable by its address (`BL_VARPTR`: `FileRequest$` and `ASLFileRequest$` write the path and the file name back, so `If p$=FileRequest$("",p$,f$)` means `p$` before the call), a library function with a parameter that takes a whole array or List (`BL_ARRAY`: `StringSort` and `StringSortItem` of risortlib swap its strings), and an AmigaOS call, which can get any address. Every other library function changes no variable of the program; one that writes to an address passed as a number is not recognised. An index of an array is evaluated in its place in the source; address and length of the characters are read when both operands are evaluated. For the right operand there is no such limit (`f${}=a$`).
- Two array elements (`a$(i)<a$(j)`, the comparison of a sort) are both read directly. The address of the first element is kept while the second index is computed; that address is the one of the variable in the array, which no evaluation moves, and the characters are read behind both. A bench loop of its own.
- An index can call a Function too (`a$(f{})="x"`): then the operand holds a call and is copied as any other operand with one.
- `Case`: the Select string is a copy of its own that nothing changes, so the order does not matter there.

### 2b. The questions to the tree (task 3.1)

`exprtree.h` ("The strings that are read in their own memory") has them, all without a side effect: `exprtree_strleaf` (the leaf of a literal or a path, calls in an index allowed), `exprtree_direct` (the same without a call: decision 2), `exprtree_canwrite` (a call that can write a variable, at any depth, for any operand: decision 2a), `exprtree_pointer` and `exprtree_samevar` (decision 3). They take an operand (a BINOP's `left`, `right`), an evaluation (EVAL) or a variable node (the target).

- *What the tree did not hold:* the steps of a path and the evaluations of its indexes are not linked to the variable, nor the leaf of an element to the operand. The facts (`EXR_*`: a call, a call that can write a variable, a pointer in the path, the path ends in a string) are noted while the source is read and kept in the nodes' unused fields, so no question walks the tree and the node keeps its size. An operand has its element's leaf in `left`, a RESULT its BINOP, an EVAL what its whole expression is in `right`.
- *What counts as a call:* what the source writes as one, also `Len`, `Asc`, `Int` and `Frac` compiled inline. An operation that becomes a jsr of a library routine (Float, Quick, a comparison of strings in an index, a runtime check, `ErrNum`) does not: it changes no variable.
- *What can write a variable:* a Function of the program, an AmigaOS call, and a library function whose parameter takes a variable by its address or a whole array or List (noted where that parameter is read, `handlevara` and `handlearr`).
- *Brackets* make no difference: `(a$)` is `a$`.
- *The same variable or field:* the variable the path begins with and the sum of its fields' offsets. Without a pointer in the path equal sums are the same fields; behind a pointer other fields can have the same sum and count as the same (the present code). Indexes are not compared.
- *A pointer to a string* (`*p.s`) is no string here: it keeps the present code.
- *The target of an assignment:* `dolet2` builds its path in a unit of its own that lives until the address code is written, but reads the node through `calcvar`, which gives back only its values; with `varparse` it has the node. The further targets of a comma list (`rr\a$="x","y"`) have no node: they are the next field of the type (`lastoffset`).

### 2c. The assignment in the compiler (tasks 3.2 and 3.3)

`dolet2` arms the decision before it evaluates the right side (`strletarm`), `evalbuild` takes it when that side is built and nothing of it is written (`strletdecide`), and `dolet2` asks for it behind the evaluation (`strletdone`). The nodes are marked (`EVF_DIRECT`, `ELF_DIRECT`, `BNF_DIRECT` for a concatenation): the leaf loads the address of the characters into a0, `evalexit` leaves no length on the stack, no `sbtolong` and no change of `stackuse`.

- *The target* comes last. Its path uses a2 only, because a target with an index (`EXR_INDEX`) takes the present code.
- *Two strings joined:* a path with an index ends with its address in a2. Of two such parts the first one's characters are kept in `D(regat)` while the second path is computed; what needs no code of its own (a literal, a variable, a field without an index) is loaded behind both.
- *A comma list:* a further target has no node. One string goes directly into it (`pulla2` instead of `pulla2st`); two joined, which have to be compared with the target, take the present code.
- *The libraries:* the uses of `workstart` and `copstring` are held back in every string expression (`strelemuse` counts the elements, `strmark` takes one that is read in its own memory off again) until the decision, so a program whose strings are all direct does not contain them. A program that needs them has them in the place they had before: the first use of another library and a new variable make the held back uses first (`strletflush`). So a program in which a new variable stands behind another string (`b$="x"+n$`, `n$` never assigned) still contains the two routines although it calls none; its relocations have to be kept then (`p5unit`, `unitwrite`).
- *Direct mode* has only the libraries of the program. A line takes the direct path when the program contains compilerlib, else the present code. A program that contains neither a string in the work area nor its library gives "Library not Available in Direct Mode" for a line that needs it (`a$=Str$(n)+a$`), as for every library a program does not use.

### 2d. The comparison in the compiler (tasks 4.1, 4.2)

`binopbuild` asks for each comparison of two strings, when both operands are built and nothing of them is written (`strbuild`): each operand on its own by `exprtree_direct`, a left one only when `exprtree_canwrite` says 0 for the right one. What it decides is noted on the nodes: `BNF_DIRECT` on the operator, `ELF_DIRECT` on the leaf of an operand read in its own memory. Such a leaf writes no code but its path; the operator writes the rest (`strcmpemit`).

- *Both direct:* a literal or a plain variable is loaded into `a0` or `a1` behind both operands. A path ends with its address in `a2`: the right one's is read from there, the left one's is kept in `D(regat)` when the right operand has a path too (`ELF_KEEP`). Kept is the address of the variable; the characters are read behind both operands.
- *One operand in the work area:* its length comes from the stack into `D(regat)`, `a3` goes back to its characters, and it is the first string of `strcmpl` or `streql`. When it stands on the right, `<` and `>` change places, `<=` and `>=` too. A direct left operand gets the string base in its place (`ELF_BASE`), so the base lies on the stack where it does with two evaluated operands.
- *d6:* the right operand of a comparison compiled for d6 is evaluated with d6 saved on the stack (`getelement`). When it leaves its length there, that length is in d6 behind the operand and the saved d6, the kept address, on the stack; the code takes both from there. Whether d6 was saved is decided by the register the operator was read at (`n->reg`): the typing pass can move a comparison one register higher, where nothing is saved. Two operands in the work area keep the code of #1457.
- *The length test* of `=` and `<>` is in the routine: `streqh` and `streql` (`$D622`, `$D623`) are `strcmph` and `strcmpl` with a comparison of the lengths in front. Measured with `If a$="..." Then c=1`, `a$` = "Hello, World of Blitz", cycles for the whole line:

  | | equal | first character differs, same length | "Hello, World" | bytes in the program | compiler |
  |---|---:|---:|---:|---|---:|
  | not at all | 724 | 217 | 496 | 0 | 0 |
  | in the routine | 740 | 233 | 149 | 22 once | +112 |
  | inline (a literal on the right) | 742 | 235 | 77 | 14 for each comparison | +96 |

  With different lengths and a different first character "not at all" takes 217 and the other two what they take for "Hello, World". That compared strings mostly differ in length is an assumption (a chain of `If a$="..."`); then the test pays, and for equal strings it costs 2 %. In the routine it costs a program nothing for each comparison, and it helps every `=` and `<>` (a variable, an element, an operand in the work area, a `Case`), not only one with a literal.
- *The libraries:* as in 2c; `strbuild` takes the elements read in their own memory off (`strmark`).
- *Direct mode* has only the libraries of the program: a line takes the direct comparison when the program contains compilerlib, else the present code. In a program without a string in the work area a line that needs it (`If a$+b$=c$`) gives "Library not Available in Direct Mode".

### 3. Targets and aliasing

Targets: a plain string variable (global, local, Shared, procedure parameter), a string field of a NewType variable, a string field through a pointer. Not: array elements, the current element of a List, a field with an index.

- *A target named in the source as an operand* (`a$=a$+b$`, `a$=b$+a$`, the same field also with an index) keeps the present code in a concatenation.
- *A concatenation with a pointer keeps the present code*, wherever the pointer is: in the path of the target (`*p\name`, `rr\next\name`) or of an operand (`rr\name=x$+*p\name`). The target can be an operand at run time there (`*p\name=x$+rr\name` with `*p` at `rr`), and the work area gives the right result for it. Always allocating new memory (the user's first choice) was built and measured: `*p\name=a$+b$` took 5374 cycles instead of 2160, for the `AllocMem` and the `FreeMem` of each assignment. The user, 2026-12-28, chose option A for the case `*p\name=a$+b$`: the present code. A check at run time is not wanted. The rule can come back with a fast allocator (change `string-memory-management`).
- *A plain assignment* through a pointer (`*p\name=b$`) reuses the memory as assign does: a source that is the target always fits, and allocating each time would cost an `AllocMem` and a `FreeMem` that today's code does not need. Decided by the user on 2026-12-28.

### 4. `Select` and `Case`

`Select` keeps its code: the Select string is copied once into the work area (no look-ahead over the Case lines without a syntax tree of the whole statement, the user's reason). A `Case` whose expression is a single simple operand in the sense of decision 2a compares it directly with the Select string through compare; any other `Case` expression keeps `casestrcomp`.

`docase` asks for this form as an assignment does, without a target (`strletarm(NULL)`, `strletdone`, section 2c), so it holds at the evaluation of the `Case` whatever `evaldepth` a compile error inside an expression has left, and in direct mode only when the program contains compilerlib. The string's address is then in `a0`; `docase` writes `move.l (a7),a1` and the call of `streqh`. A `Case` needs only equal or not equal, so the length test of section 2d applies to it. Cycles in `results-4-5.md`.

### 5. `Len` and `Asc` of a field, an array element and a List element

The intrinsics of `Len` and `Asc` (`compiler/intrinsics`) take, besides a plain variable, a field path (of a NewType variable or through a pointer), an array element (`a$(i)`), a field of an element of a NewType array (`v(i)\s$`) and a field of the current element of a List (`ll()\s$`). The user, 2026-12-28, sees no problem with `a$(i)` and `ll()\s$` for `Asc` and `Len`, and `v(i)\s$`, an element of a NewType array, is fine too.

The address is emitted as for any read of that element, with its runtime checks (the array subscript, the current element of a List); the length or first character is read from there. There is one argument only, so nothing is evaluated between the address and the read, and the order of decision 2a does not come up. An index can be any expression, also one with a call. The decision falls before the argument is read, so it is taken from the source text (`intrstrvar`), not from the tree. Direct mode, constant expressions, an argument in further brackets and a path whose name begins with `_` keep the call.

### 6. Linking

compilerlib is linked by units (`compiler/routine-linking`): a program holds only the string routines it calls. Each new routine is a unit of its own, or shares one only with routines it shares code with.

## Register contracts

File and line references: `programs/blitz2/src` at the commit that adds this section.

### The entries

All entries take addresses of characters. 0 is a string that was never assigned: the routine treats it as length 0 and does not read `-4(0)`, so no caller tests for it (the test costs the same cycles in the routine as inline and is there once). The length is read from the header at -4, which a literal has too (its place in the literal area + 4, `litstring`, eval.c:4433). `d0`, `d1`, `a0` and `a1` are changed, `d2`-`d7` and `a2`-`a5` are kept.

| Token | Entry | Inputs | Output | `a6` |
|---|---|---|---|---|
| `$D61C` / `$D61D` | assign, local / global | `a0` = source, `a2` = target variable, `a6` = memlib | the variable at `(a2)` | kept / +8 |
| `$D61E` / `$D61F` | concat2, memory reused, local / global | `a0`, `a1` = parts, neither of them the target's string; `a2`, `a6` as assign | as assign | kept / +8 |
| `$D620` | compare | `a0`, `a1` = both strings by their header | CCR as `strcomp` | kept |
| `$D621` | compare, left string by address and length | `a0`, `d0` = left characters (any address, also an odd one) and length; `a1` = right string by its header | CCR as `strcomp` | kept |
| `$D622` / `$D623` | `=` and `<>`: as `$D620` / `$D621`, the lengths compared first | as `$D620` / `$D621` | Z set when equal, the other flags undefined | kept |

The local entry comes first and the global one is +1, as `lastring`/`lastring + 1` (tokens2.c:1879). The second compare entry is for an operand in the work area, which has no header. With the evaluated operand on the right the caller exchanges the operands and mirrors the condition (`a$<f${}` is `f${}>a$`). Two operands in the work area keep `strcomp`.

`strcomp` keeps `d0`-`d7`; compare does not. A length has to be passed in `d0` for the work area, and at regat 0 nothing is live in `d0`/`d1`; above it the caller saves what it needs (below).

### What is live at each place

| Place | Live registers and stack | Consequence |
|---|---|---|
| Assignment, plain | None of `d0`-`d7`: the target's path is read at regat 1, the source at regat 0 (`stmtvars`, compile.c:1136), and the target's address code is written behind the source's (`letaddrstr`, tokens2.c:1782). A target without an index uses only `a2` (`stepemit`, parse.c:1614, `VST_BASE`, `VST_DEREF`, `VST_END`). | Load `a0`/`a1`, then the target into `a2`, then call. |
| Assignment, comma list | The address of the last field, pushed from `a2` in front of the next source (`pusha2`, tokens2.c:1929), and `a2` behind the call (`addq4a2`, tokens2.c:1886). | The entries keep `a2`. A direct source leaves no length on the stack, so the address comes back with `pulla2`, not `pulla2st` (tokens2.c:1866), which steps over a length. |
| Target through a pointer | As plain: only `a2`. | No extra rule. |
| String parameters of a procedure | The other parameters in `d1`-`d5` (tokens2.c:413). | This place keeps `lastring`, which keeps `d1`-`d7`. |
| Comparison at regat 0 | Nothing in `d0`-`d7`. The CCR must reach the `Scc`, or the `Bcc` that replaces it (`cpoke`, eval.c:2185; `doif2`, tokens1.c:1144). | Nothing between the call and the `Scc` changes the CCR; `movem` and `movea` do not. |
| Comparison at regat 1 to 7 | The values of the enclosing expression in `d0` to `d(regat-1)`; `d1` also at regat 0 when `fuckpos` is set (`savereg`, eval.c:4365). | `savereg`'s push in front of the call, its pull behind it, then the `Scc`. |
| Comparison with one operand in the work area | That operand's length on the stack, `a3` behind its characters; the string base of an enclosing evaluation below it (`makesbase`, eval.c:4385; `sbgot`, eval.c:1048). | Pop the length into the free register `D(regat)`, `suba.l D(regat),a3` (so `a3` is back where it was), then `savereg`'s push, then `d0` and `a0`. |
| `Case` | Nothing in `d0`-`d7` (regat 0, `docase`, tokens1.c:1417). The Select string's address at `(a7)`: a copy with a header, never 0 (`doselect`, tokens1.c:1461). | `a1` from `(a7)`, not popped; compare; `selbne`. |

`a0`, `a1` and `a2` are never live across the evaluation of another operand.

The global entries leave `a6` 8 above memlib's base, as `astring` does. The compiler remembers which library base is in `a6` (`lasta6`, `toreg`, libcall.c:1543), so a place that can load `a6` again in the same statement has to forget it (`lasta6 = -1`, as tokens1.c:482) behind a global entry. An assignment needs nothing: `stmtvars` (compile.c:1136) forgets it in front of every source, also in a comma list.

### Keeping the first operand's address

The address to keep is that of the variable (the element or field), not that of its characters; the characters are read behind both operands (decision 2a).

- *A path without an index and without a pointer* needs nothing kept: it is loaded with `move.l x(a4/a5),a0` behind the second operand. The same holds for a literal.
- *Any other path* (an index, a pointer, the current element of a List) ends in `a2`. `move.l a2,D(regat)` keeps it; the second operand is evaluated at regat + 1, as the right operand of every operator (`exprtree_enter`, eval.c:1912). `D(regat)` survives everything the second operand can contain: an index and its multiplication use `D(regat+1)` upwards (`makelmul`, parse.c:1592), a library function and a Function save the registers below their regat (`libenter`, eval.c:4128; `savem`, eval.c:4822), an operator's library call saves `d0`/`d1` (`savereg`). Behind it: `move.l D(regat),a0`, `move.l (a0),a0`.
- *The current element of a List:* the step `VST_LIST` with `currentchk` (parse.c:1621) runs where the operand stands in the source, so a `NextItem` in the second operand does not change the address kept. The element does not move in memory.
- *The stack* is not suited: the length of an operand in the work area lies on it, and at regat 7 `getelement` (eval.c:2769) saves `d6` there.
- *Regat 6:* the second operand is at regat 7, where `getelement` pushes `d6`, evaluates into `d6` and pops `d6` behind the operand. An operand that leaves a length on the stack breaks this order. A comparison does so today (an original bug, test `compiler-strcmp-d6`). A direct right operand leaves nothing on the stack and is not affected.

### The memory list of a target through a pointer

The compiler chooses the local or global entry by where the pointer variable is stored (`varmode`, tokens2.c:1879), not by where the string is. A procedure that gets a pointer to a global NewType variable therefore uses the local list for a string of the global one. Today this works as long as the string fits its memory, because nothing is freed; when it does not fit, memlib stops the program with "Unable to Free Memory" (an original bug, test `compiler-ptr-string-list`).

Decision 3 keeps the present code for a concatenation with a pointer, and a plain assignment frees memory in the same cases as before, so nothing changes for such a procedure. The bug is #1455.

## Risks / Trade-offs

- [The work area overflow of the original is no longer reproduced: a string longer than the work area copied by `copstring` overwrote the memory behind it; the direct paths do not use the work area] → a deviation of kind B in `docs/blitz2/deviations.md`, no bug-orig test needed (the old path is gone only for these forms).
- [A fast path changes the code of nearly every program: a mistake shows up everywhere] → the host model of each routine against the general path (`compiler/fast-paths`), `tests/blitz2/expr-strings.test.bas` for every form and target, and the corpus and CD passes in the prev comparison with `-DPREV_INTENDED`.
- [Register contracts: a routine called in the middle of an expression must keep what the compiler holds live (d0..d(regat-1), a2 in a comma list of assignments)] → assembler entries with the contract checked by a `KEEPS` case in the library tests, as for `strcomp`.
- [Code size: a call with a2/a0/d0 loaded can be longer than today's sequence for a short literal] → measured with the corpus; the bench loops decide (a fast path that is not faster is not kept, `compiler/fast-paths`).

## Migration Plan

None: the compiler emits the new code on the next build; programs compiled before keep working.

## Open Questions

- The exact token numbers and register assignments of the compilerlib entries (decided in the tasks; they do not change the approach).

## Measurements

Cycles per call before the change, on main 6536f2322 (2026-12-28): `bstr`
the larger of two runs of `ctest -R perf_bstr`, `bselect` one run;
"original" from `perf-original` (the CD's compiler and libraries). The
strings of the `bstr` loops have 21 characters ("Hello, World of Blitz",
both equal in the comparisons), those of `bselect` 5.

| Loop | Statement | cycles | original |
|---|---|---:|---:|
| `bstr.asg_s` | `r$=a$` | 1214.6 | 1368.3 |
| `bstr.asglit` | `r$="Hello, World of Blitz"` | 1153.1 | 1310.3 |
| `bstr.asgel` | `r$=s$(k)` | 1255.7 | 1413.9 |
| `bstr.concat` | `r$=a$+b$` | 2141.5 | 2318.9 |
| `bstr.concatlit` | `r$="Greetings: "+a$` | 1923.0 | 1930.0 |
| `bstr.concatptr` | `*pc\name=a$+b$` | 2160.0 | 2337.1 |
| `bstr.strcmp` | `If a$=b$` | 2133.1 | 2930.5 |
| `bstr.strcmplit` | `If a$="Hello, World of Blitz"` | 2074.9 | 2874.3 |
| `bstr.strcmpel` | `If s$(k)<s$(m)` | 2194.3 | 2989.8 |
| `bstr.lenel` | `c=Len(s$(3))` | 713.2 | 771.7 |
| `bstr.lenfld` | `c=Len(rr\name)` | 687.3 | 747.3 |
| `bstr.lenptr` | `c=Len(*pt\name)` | 689.2 | 747.3 |
| `bstr.lenaf` | `c=Len(va(k)\name)` | 761.2 | 821.3 |
| `bstr.lenlist` | `c=Len(nl()\name)` | 713.2 | 773.4 |
| `bstr.ascfld` | `c=Asc(rr\name)` | 757.8 | 816.2 |
| `bstr.ascptr` | `c=Asc(*pt\name)` | 755.8 | 814.3 |
| `bstr.ascaf` | `c=Asc(va(k)\name)` | 827.4 | 885.5 |
| `bstr.asclist` | `c=Asc(nl()\name)` | 780.5 | 837.6 |
| `bselect.stringc1` | `Select sv$`, constant Cases, the first matches | 5013.8 | 4497.3 |
| `bselect.stringc5` | the last matches | 9132.9 | 7764.5 |
| `bselect.stringcn` | none matches | 9122.5 | 7707.5 |
| `bselect.stringv1` | variable Cases, the first matches | 5058.6 | 4540.5 |
| `bselect.stringv5` | the last matches | 9418.9 | 8030.9 |
| `bselect.stringvn` | none matches | 9410.7 | 7988.5 |

## For a later change: Instr

Not in this change (the user, 2026-12-28: it comes later). What was found and decided so far:

- **`Instr` without the copies, as an intrinsic** (an idea of the user, 2026-12-28: the compiler has intrinsics already, and `Instr` could become one).
  - *Why:* both strings are copied into the work area before the library searches. `bstr.instr` (a 21-character text, "Blitz") takes 1988 cycles (budget), of which the search itself is about 400 (estimated). A one-off scan of the CD's detokenised sources (approximate, duplicates possible) found 52 calls; 48 have a constant search text, 44 of them one character.
  - *The form:* each argument on its own (the user, 2026-12-28: it is enough that one of the parameters is a variable, and an array would be fine too, so `a$(i)` or the like instead of `a$`). A variable, a field, an array element or a constant text is read where it is; any other argument is evaluated into the work area as today, and the routine gets its address there. So `Instr(a$,UCase$(b$))` and `Instr(UCase$(b$),a$)` save one copy each, `Instr(a$(i),"x")` both.
  - *The order:* today the first string is copied before the second argument is evaluated. In `Instr(a$,f${})` the Function can change `a$` or move its memory, so with a call of a Function in a later argument (the start position included) an argument in front of it is copied as today. An array index is evaluated in its place in the source; the characters and the length are read when all arguments are evaluated.
  - Unlike `Int`, `Len` and `Asc` it is no inline code but a call of a routine with registers (the characters and the length of both strings, the start position), and it has two or three parameters where the table `intrinsics` in `eval.c` takes one.
  - *To solve:* `CaseSense` is a state of stringfunclib, which a routine in compilerlib does not see, while an entry added to stringfunclib is missing with the CD's `acidlibs`. The check of the start position (`instrchk`, #287) has to stay. The search is the one of stringfunclib (`instr`), also for its results with an empty search text and a start behind the end.
  - *Not:* Boyer-Moore. Its table of 256 bytes has to be filled in each call; estimated, it pays from about 100 characters of text with a search text of 5 characters, and never for one or two.
