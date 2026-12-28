; select-include (#1441) - an included file between a Select and its first Case:
; one that begins with the Case and one with a statement (tokenised by the
; build from select-include.case.src and select-include.code.src).
DEFTYPE .l

!TestCase{include_file}
  t=0:k=0:vl=5:one=1:vq.q=5
  MOVE.l a7,d0:PutReg d0,sp0
  Select vl
    Include "CORPUS:src/select-include.case"
    Case 5:t+100
  End Select
  Select vq*one
    Include "CORPUS:src/select-include.code"
    Case 5:t+3000
  End Select
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{t,3020,"bodies"}
  !CheckEq{k,7,"code"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase
