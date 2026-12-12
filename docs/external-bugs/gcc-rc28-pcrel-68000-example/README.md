# gcc 16.2-rc28: `-mpcrel` on the 68000 has no `jsr f(pc)` and no `d8(PC,Xn)`

`pcrel.c` has three small functions `a`, `b`, `c` and `sw`, which calls
them from a `switch` with a jump table.

    m68k-amigaos-gcc -m68000 -Os -c -o plain.o pcrel.c
    m68k-amigaos-gcc -m68000 -Os -mpcrel -c -o pcrel.o pcrel.c
    m68k-amigaos-objdump -dr plain.o | sed -n '/<_sw>/,$p'
    m68k-amigaos-objdump -dr pcrel.o | sed -n '/<_sw>/,$p'

Without `-mpcrel` (the call is `jsr %pc@(...)`, the jump table index is
read with `d8(PC,Xn)`):

    24:	303b 0806      	movew %pc@(2c <_sw+0x14>,d0:l),d0
    28:	4efb 0002      	jmp %pc@(2c <_sw+0x14>,d0:w)
    ...
    36:	4eba ffc8      	jsr %pc@(0 <_a>)

With `-mpcrel` (`-S` shows `lea (_a:w,pc),a0` / `jsr (a0)` and
`lea (L7:w,pc),a0` / `move.w (a0,d0.l),d0`):

    24:	41fa 000a      	lea %pc@(30 <_sw+0x18>),a0
    28:	3030 0800      	movew a0@(0,d0:l),d0
    2c:	4efb 0002      	jmp %pc@(30 <_sw+0x18>,d0:w)
    ...
    44:	41fa ffc2      	lea %pc@(8 <_b>),a0
    48:	4e90           	jsr a0@

Expected with `-mpcrel`: the same `jsr %pc@(...)` (or `bsr`) and
`move.w L(pc,d0.l),d0` as without it. `-m68020 -mpcrel` does emit
`bsr.l _a`.

The register-starved case that follows from it is `spill.c`:

    m68k-amigaos-gcc -m68000 -Os -mregparm=3 -mpcrel -ffixed-a3 -ffixed-a4 -ffixed-a5 -S -o /dev/null spill.c

    spill.c: In function 'entry':
    spill.c:9:1: error: unable to find a register to spill

(without `-mpcrel`, with `-mregparm=2`, or without the `-ffixed` options it compiles). The cycle counts
and the analysis are in `../gcc-rc28-pcrel-68000.md`.
