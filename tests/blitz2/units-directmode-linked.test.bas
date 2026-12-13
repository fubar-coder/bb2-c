; units-directmode-linked - a direct-mode line calls compilerlib units the
; program did not link (change compilerlib-routine-linking, task 4.3,
; design D6): the program's only compilerlib routine is q48divq (with its
; error check: runtime error checking is on for the debugger); the
; scripted debugger module types the lines of
; units-directmode-linked.dbgscript.src at the program start: a Long times
; a Quick with a fraction (mixmult) and a Long divided by it (lqdiv), the
; routines of a Quick under a Long type so far, neither in the program:
; blitz2 runs them from its resident copy of compilerlib; then a Long
; divided by a Quick 0 (lqdiv with its error check lqdivchk).  The case
; prints the module's log.
; Correct: n is floor(3*1.5) = 4 and m is trunc(3/1.5) = 2 (the original
; cut the Quick to 1: 3 and 3), the division by 0 stops with "GURU! -
; Division by Zero" (the module goes on: j is lqdiv's $7FFFFFFF, as with
; the previous blitz2), no "Library not Available in Direct Mode", and the
; case's division gives 4.5.
!TestCase{product}
  x.q=x : k.l=k : n.l=n : m.l=m : z.q=z : j.l=j
  !CheckEq{n,4,"mixmult"}
  !CheckEq{m,2,"lqdiv"}
  !CheckEq{j,$7FFFFFFF,"lqdiv_zero"}
  a.q=6.75 : b.q=1.5
  c.q=a/b
  !CheckQEq{c,4.5,"division"}
  ; the module's log
  Dim lg.b(4100)
  l.l=0
  If ReadFile(0,"CORPUS:scriptdbug.log")
    l=Lof(0)
    If l>4096 Then l=4096
    ReadMem 0,&lg(0),l
    CloseFile 0
  EndIf
  Poke.b &lg(0)+l,0
  NPrint Peek$(&lg(0))
!EndTestCase
