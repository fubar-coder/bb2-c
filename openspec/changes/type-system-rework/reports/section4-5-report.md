# Task 4.5 report: no destination (a Quick, a Long or a Float)

Findings: design.md, "Findings of task 4.5". PREV_INTENDED:
`prev-intended/4.5.txt`.

## The argument of Int and Frac (intrinsics): decided

The spec of this change gives every untyped parameter the run-time form;
Int and Frac take a parameter of unknown type and are inline code for a
Quick argument (spec `compiler/intrinsics`). Passing the run-time form
would have needed the library call (1 to 3 JSRs more in intrinsic-int,
intrinsic-int-lib and intrinsic-frac); keeping the low 32 bits gave
`Int(q+l)` -31070 for q=1.5, l=100000.

The user's answer (2026-11-28, recorded in the decisions repository's
rounds/tree/decisions.md, "type-system-rework 4.5: Int and Frac of a
48.16 argument"): "Inline. Mit Fehler-Prüfung, falls eingeschaltet", and
"Ja, ohne Fehlerprüfung darf die Umwandlung von 48.16 nach Long
überlaufen". Implemented: Int of a 48.16 argument is the value towards
zero as a Long (wrapped beyond the Long range; with runtime error
checking "OverFlow Error"), Frac the fraction with the argument's sign as
a Quick, both inline without a library call.

## Open point: the switch of the overflow check

The Int check runs with runtime error checking (`debugga`) alone. BB2's
own overflow checks of conversions (eval.c `overchk`: Long to Word and
the like, the same "OverFlow Error" of runerrlib) run only when the
"overflow checking" option is on as well; the test configurations leave
that option off. Options:

1. **Runtime error checking alone (committed).** As the user's answer
   names it; testable with `runtime-errors = "on"`.
2. **Like `overchk`: runtime error checking and the overflow option.**
   Consistent with BB2's other overflow errors; the test needs a
   configuration with the option on (no test key sets it today).

Recommendation: 1, unless the user wants the Int check to behave as the
other overflow checks.
