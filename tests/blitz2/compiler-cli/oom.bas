; blitz2-compiler: out of memory during a compile - the allocation of the
; text of the macro of oominc.bb2 (205 bytes) fails (cases.txt: under
; inject), the console shows the file name, the line and "Out of Memory",
; no executable, return code 10; without the failure (its twin) it
; compiles
Include "oominc.bb2"
!m
NPrint a$
End
