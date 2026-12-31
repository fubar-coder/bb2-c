; seterr-errfail-directmode (OpenSpec change seterr-pass-scope, #1475) -
; ErrFail in a line of the debugger's direct mode, which stands in no handler.
; The scripted debugger module (tests/corpus/amiga/scriptdbug.c) types the
; lines of seterr-errfail-directmode.dbgscript.src at the Stop of the case,
; behind an error that handler B took; the case prints the module's log.
; Correct: "ErrFail outside SetErr", the line is not run (B stays installed and
; takes the next error), the next line is.
DEFTYPE .l
!TestCase{refused}
  a=0:b=0:n=0:k=1
  SetErr                              ; A
    a+1
    Goto se_end
  End SetErr
  If k
    SetErr                            ; B
      b+1
      If b=1 Then Goto se_stop
      Goto se_end
    End SetErr
    MOVE.l #0,d0:TRAP #0
.se_stop
    Stop
    MOVE.l #0,d0:TRAP #0
  EndIf
.se_end
  ClrErr
  !CheckEq{n,1,"next_line"}
  !CheckEq{a,0,"outer_handler"}
  !CheckEq{b,2,"block_handler"}
  Dim lg.b(4100)                      ; the module's log
  l=0
  If ReadFile(0,"CORPUS:scriptdbug.log")
    l=Lof(0)
    If l>4096 Then l=4096
    ReadMem 0,&lg(0),l
    CloseFile 0
  EndIf
  Poke.b &lg(0)+l,0
  NPrint Peek$(&lg(0))
!EndTestCase
