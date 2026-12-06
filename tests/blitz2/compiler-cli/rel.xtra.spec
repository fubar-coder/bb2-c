; the .xtra of ok.xtra.spec with runtime error checking and the debugger
; on: the companion of rel.bb2 (-r switches both off)
b 1 0                                   ; vers 1, no icon
w $80 $80 0 $80 0 0 0 $80 $80 0 0 $80 $80 0 ; 14 switch words (formats.md 1.1)
l 16384 32768 4096 4096 8192 10240      ; 6 buffer sizes at 30
fill 1056 0                             ; residents, executable name, CLI argument
