; debuginfo-labels - the compiler option "Create Debug Info for
; executables" (the data option debug-info = "on", tedstub debuginfo=on):
; savefile writes a HUNK_SYMBOL block with the labels of the program, each
; with its offset in the code hunk.
; The data source consts.bas has two constants and the labels lab and lab2
; (lab first).  The case reads the compiled executable, walks its hunks to
; the symbol block and looks at the two labels: both are in the block, in
; the order of the source, and their offsets lie inside the code hunk,
; lab2 behind lab.
; Whether the constants are in the block too: debuginfo-constants.test.bas.
!TestCase{labels}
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
  names$="," : vlab.l=-1 : vlab2.l=-1 : done.l=0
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
            If nm$="lab" Then vlab=v
            If nm$="lab2" Then vlab2=v
          EndIf
        Until w=0
      Case $3F2
        done=1
      Default
        !Require{0,"unknown_hunk_type"}
    End Select
  Until done=1
  FreeMem_ m,65536
  !Check{Instr(names$,",lab,")>0,"has_lab"}
  !Check{Instr(names$,",lab2,")>Instr(names$,",lab,"),"order"}
  !Check{vlab>=0 AND vlab<codelen,"lab_inside"}
  !Check{vlab2>vlab AND vlab2<codelen,"lab2_inside"}
!EndTestCase
