; defer-errors (OpenSpec change scope-cleanup, #1477) - what a Defer refuses:
; the data sources of defer-errors.test/ each end a compile with one message
; at the line of the Defer (asserted in defer-errors.test.toml).  A Defer
; holds one call: of a Statement, of the operating system, of a command or a
; function of a library, or Free with an object.  All else is "Not allowed in
; Defer"; a list of variables, a SetInt routine, a Defer without a statement,
; a Function of the program, which is refused as a statement everywhere, and
; more Defers than the program has room for have messages of their own.  The case itself has no Defer.
; Correct: each compile gives its result.
!TestCase{refused}
  n.l=1
  !CheckEq{n,1,"compiled"}
!EndTestCase
