; the input of the tests of "hunkcheck kick1" (cmake/check-kick1hunks.cmake):
; a code hunk with one relocation (the long at `table`)
	section	code,code
start:	lea	table(pc),a0
	rts
table:	dc.l	start
