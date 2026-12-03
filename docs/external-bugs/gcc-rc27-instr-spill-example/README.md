# gcc 16.2-rc27: pointer of a byte-compare loop spilled to the stack

`instr.c` is a substring search (`instr`) with a case-sensitive and a
case-insensitive branch; the case-sensitive inner loop is the one that
changes. Four address registers are reserved (`-ffixed-a3` to
`-ffixed-a6`).

Compile with each toolchain and compare:

    FLAGS="-m68000 -O2 -fomit-frame-pointer -ffixed-a3 -ffixed-a4 -ffixed-a5 -ffixed-a6"
    /opt/m68k-amigaos-gcc-16.2-rc25/bin/m68k-amigaos-gcc $FLAGS -S -o instr25.s instr.c
    /opt/m68k-amigaos-gcc-16.2-rc27/bin/m68k-amigaos-gcc $FLAGS -S -o instr27.s instr.c
    grep -n -B5 -A3 'dbne' instr25.s instr27.s

Look at the loop at the label `L8` in both listings.

Expected (rc25): the pointer stays in an address register,

    L8:
    	move.b (a2)+,d7
    	move.b (a0)+,d1
    	cmp.b d7,d1
    	dbne d0,L8

Actual (rc27): one pointer is loaded from the stack and stored back in
every iteration,

    L8:
    	move.l 28(sp),a1
    	move.b (a1)+,d4
    	move.l a1,28(sp)
    	move.b (a2)+,d3
    	cmp.b d4,d3
    	dbne d7,L8

With only `-ffixed-a3 -ffixed-a4 -ffixed-a5` (a6 free) both toolchains
keep both pointers in registers.
