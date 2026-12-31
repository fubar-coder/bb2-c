# Round 8: break the test in the Return

The user has chosen participant F's form G with the test in the Return ("Gr",
/tmp/seterr-debate/r7/F.md, section 4). Only F has examined it so far. The user
approved this task:

- **Goal:** a handler ends exactly with its block or its subroutine call.
- **Fixed:** the test stands in the Return and at Pop Gosub, only in programs
  with a SetErr behind the first label. After a Goto out of a For without
  Pop For the loop counts as still open.
- **Must:** a handler never starts on a wrong stack; programs without SetErr
  stay unchanged.
- **Task:** try to break the form with concrete programs, with and without
  runtime error checking. Look for simplifications too.

## The form

Gosub, On..Gosub and the stack stay as they are. Records lie in a stack of their
own (linked blocks, design.md D2): handler address, stored stack pointer P,
depth, with checking the heads of both lists; no slot, no return address.
`topsp` is P of the newest record, $FFFFFFFF for none.

```
Return (with checking: behind jsr gosubret):
    cmpa.l  topsp,a7
    bcc.s   1f            ; without checking: P <= A7. With checking the branch
    rts                   ; must be the one for P < A7
1:  jmp     drop          ; removes every record of the ended call, then rts
```

A record of the ended call has P at or below the slot of its return address,
outer ones lie above. Behind Pop Gosub the same test, with a `jsr` to drop.
Block ends, Pop For/While/Repeat/If/Select and ClrErr remove records of the own
call with depth >= d; own means P not above A7 plus the bytes the open blocks
keep. Because of the user's rule on Goto out of a For, a record installed before
that loop then counts as an outer one, in both modes alike.
At an error the newest record with A7 <= P is taken (design.md D4, D5, D6, D7).
The compiler repeats the pass when code compiled before the first such SetErr
would have needed the test. drop, SetErr, ClrErr and block ends do nothing while
A7 is above the base stored at program start (SetInt routines).

F's findings to verify, not to believe: exact at the Return because no library
frame is on the stack there; ErrFail needs its pointer cleared when `drop` or
SetErr releases that record; calls ended by an assembler RTS are not seen; flags
are lost at the Return; the same test behind a For end closes the unsafe case of
a SetErr reached by a Goto out of the loop that later goes on.

## Questions

1. Sequences that start a handler on a wrong stack, remove a live handler, keep
   an ended one, or send a Return to a wrong place. Both modes, RunErrsOff,
   recursion, On..Gosub, Pop Gosub (several, in a For), handlers that Return /
   Goto / Gosub / ErrFail, errors between any two instructions, interrupts
   between test and drop, further record blocks, out of memory.
2. "Only programs with a SetErr behind the first label": is that condition
   right? What about ClrErr or a block end in a subroutine when the only SetErr
   stands in front of the first label, or a Goto back to that SetErr from inside
   a subroutine? (A name alone in a line is a label too.)
3. A subroutine with a SetErr that assembler ends with RTS, or that is called by
   JSR/BSR: what exactly happens, and is it safe?
4. The rule "without Pop For the loop is still open": does the text of the form
   give this in both modes for SetErr, ClrErr, block ends and errors? Is it safe
   when the loop goes on after a jump back? Is the test behind For ends needed
   for the "must", and what does it cost?
5. SetErr behind a Pop For of its loop: compile error or removal through the
   repeated pass?
6. The repeated pass: which condition triggers it, and is it sound?
7. The CD's errtraplib, SetInt, the debugger (EVL/EXC, Step Out).
8. Branch conditions, A7 at the test, cycles and bytes of the exact sequences in
   every form of Return and Pop Gosub. Anything simpler or cheaper?

Read as needed: openspec/changes/archive/2026-12-31-seterr-scope/ (design.md still describes the
older form of D3), programs/blitz2/src/{compile,stmts,tokens1,tokens2}.c,
libs/gosublib/gosublib.c, libs/acidlibs/{errtraplib,memlib}.c,
docs/blitz2/{call-frames,for-loops}.md, all reports in /tmp/seterr-debate/r7/.

Rules: repositories read-only; no builds, no emulator, no commits, no GitHub.
Simulations only in your own directory, each run about a minute. Say what is
read, simulated or inferred. If the form fails, say so plainly.

## Added after the start (user)

Two cases are the program author's responsibility and need no extra code: a Goto
out of a subroutine back to a SetErr in front of the first label, and a handler
registered after a Goto out of a For without Pop For whose loop then goes on.
Name what happens in one line for the documentation; do not count them as breaks.
A correct Goto (out of If/While/Repeat/Select, or with Pop For / Pop Gosub) must
still work.
