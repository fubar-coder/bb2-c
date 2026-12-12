# gcc 16.2-rc28: `-mregparm=4` passes an argument in the fixed register a3

`regparm.c` has one function, `g`, which calls `f` with four pointers and
then reads the global register variable `keep` (a3).

    m68k-amigaos-gcc -m68000 -Os -ffixed-a3 -mregparm=4 -S -o - regparm.c

Actual:

    _g:
    	move.l a2,-(sp)
    	lea (3,a0),a3
    	lea (2,a0),a2
    	lea (1,a0),a1
    	jsr _f
    	move.b (a3),d0
    	move.l (sp)+,a2
    	rts

`a3` is loaded with the fourth argument and read as `keep` after the
call; it is not saved and restored (a2 is). Expected: the fourth pointer
goes to another register (`d0`, as `-mregparm=3` does) or to the stack.

With `-mregparm=3` the same file gives `move.l a0,d0` / `addq.l #3,d0`
for the fourth argument and leaves a3 alone. The analysis is in
`../gcc-rc28-regparm-fixed-register.md`.
