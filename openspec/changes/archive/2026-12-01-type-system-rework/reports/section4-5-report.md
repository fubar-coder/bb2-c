# Task 4.5 report: no destination (a Quick, a Long or a Float)

Findings: design.md, "Findings of task 4.5". PREV_INTENDED:
`prev-intended/4.5.txt`, for the switch of the check
`prev-intended/4.5-overflow.txt`.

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
checking and overflow checking "OverFlow Error"), Frac the fraction with
the argument's sign as a Quick, both inline without a library call.

## The switch of the overflow check: decided

The first implementation checked with runtime error checking (`debugga`)
alone; BB2's own overflow checks of conversions (eval.c `overchk`: Long
to Word and the like, the same "OverFlow Error" of runerrlib) need the
"overflow checking" option as well. Options: runtime error checking
alone / as the other overflow checks.

The user's answer (2026-11-28, rounds/tree/decisions.md, "type-system-rework
4.5: the switch of Int's overflow check"): "Wie die anderen
Überlaufprüfungen". Implemented: `p5int48` writes the check under
overchk's condition (runtime error checking, the option `optreq2ga4`, not
`cfetchmode`); without it the Long wraps. The BASIC test model's key
`overflow-check` sets the option (tests/README.md);
expr-tsr-intrinsic-checked checks both settings with runtime error
checking on. Details: design.md, "The check's switch".
