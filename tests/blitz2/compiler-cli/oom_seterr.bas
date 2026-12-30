; oom_seterr - blitz2-compiler: out of memory for the data of the first pass
; about the SetErr of a program (cases.txt: inject lets an allocation of 136
; bytes fail, a block of errscope.h; +3 passes over those of the start): the
; line where the SetErr turns out to count, the statement behind its first one,
; and "Out of Memory", no executable; without the failure (its twin) it compiles
While n<3
  SetErr
    End
  End SetErr
  n+1
Wend
End
