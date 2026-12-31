# Design

## The structure

The handlers are a stack ordered by their place in the program, the call and in it the block
([seterr-scope](../archive/2026-12-31-seterr-scope/design.md), D2). It has two operations: add, and
remove down to a place. This change adds none. It moves one removal: a pass of a loop is a scope of
its own, as a branch of an `If` is, so the removal of the loop's own handler stands at the end of the
pass and no longer at the exit of the loop.

## Decided (2026-12-31)

1. **A handler ends with the pass** of the loop in whose body its `SetErr` stands, as a `Defer` will.
   A loop with a `SetErr` may become slower for it.
2. **The condition of `While` and `Until` is outside the pass,** as the `Next` of a `For` is. An error in
   it goes to the handler outside the loop, in the first pass as in all others.
3. **`ErrFail` stands only in a handler,** between `SetErr` and `End SetErr`; elsewhere it is a compile
   error.

## The end of a pass

| Loop | The removal today | The end of the pass |
|---|---|---|
| `For` | behind the branch back | in front of the change of the counter, for each variable of `Next i,j` |
| `While` | at the target of the branch out | at the `Wend`, in front of the branch back |
| `Repeat` .. `Until` | behind the branch back | in front of the condition |
| `Repeat` .. `Forever` | none | in front of the branch back |

- The removal is that of a block end: to the running call and the depth of the loop's body, so it
  also takes what an `On..Goto` has left of blocks inside.
- **Only a loop with a `SetErr` directly in its body** gets it there. The compiler knows this at the
  end of the loop without the first pass. Such a loop needs no removal at its exit any more: the last
  pass has removed its handler, and a loop without a pass has installed none.
- **A loop with a `SetErr` only in a block inside it** keeps the removal at its exit and its code.
- `Goto`, `Pop`, Return and a runtime error stay as they are.

## ErrFail

`doerrfail` refuses it when it stands in no handler, also in a program without a `SetErr`, in a
procedure and in a line of the debugger. In a handler it does what the `End SetErr` does, as today.
The routine of seterrlib for `ErrFail` elsewhere goes; its number stays free, so the others
keep theirs.

## Costs (D-056)

In cycles of a 68000, without checking. "Before" was measured for `seterr-scope`, "Now" on the
code as built, in the same way: the cycle-exact A500 of `tests/perf`, 2000 passes for each value,
less the same loop without the `SetErr`; repeated runs differ by up to 3 cycles.

| | Original | Before | Now |
|---|---|---|---|
| a pass with a `SetErr` in the body | 108 | 449 (it replaces the one before) | 760, in a `For` 766 (319 to add, 421 to remove, the jump over the handler) |
| the exit of that loop, also without a pass | 0 | about 420 | 0 |
| a loop with a `SetErr` only in an inner block | 0 | 60 at the exit | the same |
| a loop without a `SetErr` | - | - | the same, byte-identical |

With checking a pass costs 1301 more, in a `For` 1343, the debugger's trap in front of the `SetErr`
(433) included; the exit costs nothing there either.

## Risks

- A program written for the port of the last days that relies on the handler of an earlier pass gets the
  outer handler. The documentation names it.
- A subroutine that several handlers call to pass the error on has to return to the handler, which then
  executes `ErrFail` or reaches its `End SetErr`.
