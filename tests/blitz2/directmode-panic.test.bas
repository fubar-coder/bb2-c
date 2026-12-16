; directmode-panic - !PANIC! in the stop requester while a direct-mode line
; is compiled or runs, then a compile and a run of another program (change
; compiler-ui-to-ted, task 8.1).  RemTask takes the program's process away
; in the middle of the compiler's work, on the lent part of the compiler's
; stack: the compiler must have its error exit, its stack limit and its
; state back for what follows.  In one session of the editor (the job lines
; of the test) run
;   compiling   its direct-mode line is a macro that expands to itself: the
;               compile of the line never ends, PANIC comes in the middle
;               of it
;   other       compiled and run, with two direct-mode lines
;   running     its direct-mode line is compiled and waits for ever, PANIC
;               comes while it runs
;   again       other.bas once more, then this driver with a line of its own
; The programs raise TRAP #15 themselves, as debuglib does for the
; debugger (the block behind the trap: line, locals, globals, error text,
; Blitz mode), and run without runtime error checking: with it PANIC leaves
; the debugger's interrupt server behind (#24), whose code the next compile
; overwrites.
; Correct: nothing of compiling and running comes behind their line; the
; lines of the others are compiled and run, v is 5 and w 12.
DEFTYPE .l
Macro first
v=5
End Macro
Macro second
w=v+7
End Macro

!TestCase{driver}
  MOVEM.l d0-d7/a0-a6,-(a7)
  TRAP #15
  Dc.l dpline1,0,0,0
  Dc.w 0
  TRAP #15
  Dc.l dpline2,0,0
dperror:
  Dc.l 0
  Dc.w 0
  MOVEM.l (a7)+,d0-d7/a0-a6
  !CheckEq{v,5,"v"}
  !CheckEq{w,12,"w"}
  !CheckEq{Peek.l(&dperror),0,"error"}
  Goto dpdone
dpline1:
  Dc.b "!first",0
  Even
dpline2:
  Dc.b "!second",0
  Even
.dpdone
!EndTestCase
