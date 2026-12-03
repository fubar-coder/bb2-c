/* Reproducer for the report gcc-rc27-setw-or.md. License: GPL-3.0-or-later. */
/* m68k-amigaos-gcc -m68000 -Os -S setw.c: the low word (byte) of a register replaced by a value from memory or a register */
/* the low word of a register replaced by a word from memory */
unsigned long setw_mem(unsigned long c __asm__("d0"), const unsigned short *p __asm__("a0"))
{
    return (c & 0xffff0000UL) | *p;
}
unsigned long setw_idx(unsigned long c __asm__("d0"), const unsigned short *p __asm__("a0"))
{
    return (c & 0xffff0000UL) | p[(short)(c << 2)];
}
unsigned long setw_reg(unsigned long c __asm__("d0"), unsigned short v __asm__("d1"))
{
    return (c & 0xffff0000UL) | v;
}
unsigned long setb_mem(unsigned long c __asm__("d0"), const unsigned char *p __asm__("a0"))
{
    return (c & 0xffffff00UL) | *p;
}
