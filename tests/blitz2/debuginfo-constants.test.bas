; debuginfo-constants (#1273) - with the compiler option "Create Debug
; Info for executables" savefile writes a HUNK_SYMBOL block from the
; label list.  That list also holds every #constant of the program, and
; the original writes them too: with their value minus the address of
; the compiler's object buffer, a number that changes with the compiler's
; memory layout and lies far outside the code hunk.
; The data source consts.bas (compiled with debug-info = "on": the
; compiler option set in the compiler's start options, tedstub
; debuginfo=on) has two constants, answer and big, and two labels, lab and
; lab2.  The case reads the executable, walks its hunks to the symbol
; block and lists the names and counts the values outside the code hunk.
; Correct: the block holds the labels lab and lab2 only, both with an
; offset inside the code hunk.
!TestCase{symbols}
  m.l=AllocMem_(65536,1)
  !Require{m<>0,"alloc"}
  fh.l=Open_("@TESTDIR@/consts",1005)
  !Require{fh<>0,"open"}
  n.l=Read_(fh,m,65536)
  Close_ fh
  !Require{n>60 AND n<65536,"read"}
  !Require{Peek.l(m)=$3F3,"header"}
  ; the header: type, no resident names, table size, first and last hunk
  nh.l=Peek.l(m+16)-Peek.l(m+12)+1
  !Require{nh=1,"one_hunk"}
  p.l=m+20+nh*4
  !Require{Peek.l(p)=$3E9,"code_hunk"}
  codelen.l=(Peek.l(p+4) AND $3FFFFFFF)*4
  names$="" : count.l=0 : outside.l=0 : done.l=0
  Repeat
    t.l=Peek.l(p)
    Select t
      Case $3E9
        p=p+8+(Peek.l(p+4) AND $3FFFFFFF)*4
      Case $3EC
        p=p+4
        Repeat
          c.l=Peek.l(p)
          p=p+4
          If c<>0 Then p=p+4+c*4
        Until c=0
      Case $3F0
        p=p+4
        Repeat
          w.l=Peek.l(p)
          p=p+4
          If w<>0
            nm$="" : i.l=0
            While i<w*4 AND Peek.b(p+i)<>0
              nm$=nm$+Chr$(Peek.b(p+i))
              i=i+1
            Wend
            p=p+w*4
            v.l=Peek.l(p)
            p=p+4
            names$=names$+nm$+","
            count=count+1
            If v<0 OR v>=codelen Then outside=outside+1
          EndIf
        Until w=0
      Case $3F2
        done=1
      Default
        !Require{0,"unknown_hunk_type"}
    End Select
  Until done=1
  FreeMem_ m,65536
  !CheckStrEq{names$,"lab,lab2,","names"}
  !CheckEq{count,2,"count"}
  !CheckEq{outside,0,"outside"}
!EndTestCase
