/* Workaround for the report gcc-rc27-setw-or.md. License: GPL-3.0-or-later. */
/* m68k-amigaos-gcc -m68000 -Os -S setw_union.c: the value is read first,
   then written as the low word (byte) of the register through a union, so
   that no (x & mask) | zero_extend(y) is formed */
union w { unsigned long l; unsigned short w[2]; };
union b { unsigned long l; unsigned char b[4]; };

unsigned long setw_mem(unsigned long c __asm__("d0"), const unsigned short *p __asm__("a0"))
{
    unsigned short v = *p;
    union w u;

    u.l = c;
    u.w[1] = v;         /* the low word: big-endian, so the second one */
    return u.l;
}
unsigned long setw_idx(unsigned long c __asm__("d0"), const unsigned short *p __asm__("a0"))
{
    unsigned short v = p[(short)(c << 2)];
    union w u;

    u.l = c;
    u.w[1] = v;
    return u.l;
}
unsigned long setw_reg(unsigned long c __asm__("d0"), unsigned short v __asm__("d1"))
{
    union w u;

    u.l = c;
    u.w[1] = v;
    return u.l;
}
unsigned long setb_mem(unsigned long c __asm__("d0"), const unsigned char *p __asm__("a0"))
{
    unsigned char v = *p;
    union b u;

    u.l = c;
    u.b[3] = v;         /* the low byte */
    return u.l;
}
