# Task 4.5 report: no destination (a Quick, a Long or a Float)

Findings: design.md, "Findings of task 4.5". PREV_INTENDED:
`prev-intended/4.5.txt`.

## Open question: the argument of Int and Frac (intrinsics)

The spec of this change (requirement "Without a destination a 48.16 value
is a Quick, a Long or a Float") gives every untyped parameter the run-time
form. Int and Frac take a parameter of unknown type, and for a Quick
argument the spec `compiler/intrinsics` makes them inline code working on
a Quick in d0 (the tests intrinsic-int, intrinsic-int-lib and
intrinsic-frac count the JSRs of `Int(q1+qa(1))`, `Frac(q1+qa(1))` and
the like: 0 extra calls). The two requirements meet in `Int(q+l)` with a
48.16 argument: the run-time form would need the library call (1 to 3
JSRs more, the intrinsics requirement broken); the inline code keeps the
low 32 bits (`Int(q+l)` with q=1.5, l=100000 gives -31070, the value of
the base).

Committed: the base behaviour for the argument of an intrinsic (the low
32 bits, inline), so 4.5 is not ticked.

Options:

1. **Inline 48.16 forms of Int and Frac (recommended).** Where the
   argument is a 48.16 value, Int is the pair towards zero as a Long
   (`p5qtrunc`'s code, the low 32 bits of the whole part beyond the Long
   range as every whole conversion wraps, I8) and Frac (in its
   assignment-to-a-Quick place) the fraction of the magnitude with the
   argument's sign, which always fits a Quick. Exact values, no call;
   about 40 lines in eval.c's intrinsic code plus test cases. Frac in
   other places stays the library's call with the run-time form.
2. **The library call with the run-time form.** Exact values; the
   intrinsics spec and its tests change (more calls for an expression
   argument).
3. **Leave it.** The argument of an intrinsic stays the low 32 bits;
   the no-destination requirement names the exception (spec change).
