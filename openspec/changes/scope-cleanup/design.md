# Design

Status: the structure and the open questions, no decisions yet.

## The structure

A cleanup is a pair: a **release routine** and a **pointer** to what it releases. It
belongs to a scope, as a `SetErr` handler does: to a call, and in it to a block. Scopes
end from the inside out, so the cleanups are a stack, and there are two operations:

- **add** an entry to the innermost scope;
- **unwind to a place** in the nesting: take every entry from there on, the newest
  first, and run it.

These are the operations of the handlers in `seterr-scope` (D2 there). The difference
is what happens to an entry when its scope ends:

| Entry | The scope ends | An error passes through |
|---|---|---|
| handler | removed | takes the error, the unwinding ends |
| cleanup | run and removed | run and removed |

The pointer names the variable, not the memory it owns at the moment. A new buffer for
`a$` changes nothing in the list, and nothing is searched.

| Case | Release routine | Pointer |
|---|---|---|
| a local string | the string release of the runtime | the variable |
| a local NewType | generated for the type | the variable |
| a local array or List | generated for the element type, or a general one with a description | the variable |
| all locals of a call | generated for the procedure | the frame (A4) |
| `Defer` | generated from the deferred statement | the frame, A4 or 0 in the main program |
| the local list of memlib | `release` | the list to keep |

## What is given already

- Local variables are cleared at the entry of a procedure (`clrloc`). A routine that
  skips 0 can therefore run after an error at any place in the procedure.
- `seterrlib` starts a handler at one place, which already frees the local lists.

## Open questions

1. **An entry for each variable or one for each call?** One for each call costs the
   same for any number of variables, and the compiler knows them all. Entries of their
   own are then needed only for what is decided at run time (`Defer`).
2. **Where do the entries lie?** On a stack of their own like the handlers, on the
   same one, or in the frame on the processor's stack, linked. In the frame the address
   of an entry says its place against P of a handler, and a call needs no allocation;
   but a `Defer` in a block would change A7 there.
3. **The order at an error.** The variables lie on the part of the stack that the
   error leaves. The cleanups have to run before the stack pointer goes back to the
   handler's. Today `start` of seterrlib sets it first and then calls `release`.
4. **An error in a cleanup.** Does it replace the error on its way, or is it dropped?
   Do the remaining cleanups run? An entry has to leave the list before it runs, or it
   runs again.
5. **`Defer`:**
   - When are its arguments evaluated, at the `Defer` or when it runs? With a
     generated routine and the frame as its pointer: when it runs, so
     `Defer CloseFile n` sees the `n` of then. Values of the time of the `Defer`
     would have to be stored with the entry.
   - One statement, or a block up to an `End Defer`?
   - In a loop: a loop is one scope for all its passes (`seterr-scope` D1), so a
     `Defer` in it would add an entry in each pass and run them all at the exit.
     Is this wanted, or shall it run at the end of each pass?
   - In the main program outside all blocks: does it run at `End`, and what when the
     debugger ends the program?
   - Which statements are refused in it (`Goto`, `Return`, `Pop`, `SetErr`)?
   - In a SetInt routine: refused, as `SetErr` is?
6. **Exits past the compiler.** `AsmExit`, an assembler `RTS` and `Pop Gosub` out of a
   subroutine: which of them unwind?
7. **Return values.** The result of a Function must survive the cleanups, a local
   string as the result too.
8. **The libraries of the CD**, whose memlib has no `release` and whose errtraplib has
   one handler: which part works with them?
9. **Without a `SetErr`** an error ends the program and all memory is freed. Do the
   `Defer`s run then?

## Costs (D-056)

To be measured before the choice in question 1, on a 68000: the entry and exit of a
procedure with 0, 1 and 5 local strings, a string assignment in it, and an error out
of it; today, in the original, and for both variants. A procedure without anything to
release has to keep its cycles and bytes.
