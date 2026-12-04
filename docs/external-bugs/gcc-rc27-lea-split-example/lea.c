/* Reproducer for the report gcc-rc27-lea-split.md. License: GPL-3.0-or-later. */
/* m68k-amigaos-gcc -m68000 -Os -freorder-blocks-algorithm=simple -S lea.c: the address of a static object plus a constant */
static const unsigned long tab[10] = { 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000 };
static struct { char a[42]; char buf[32]; } st;

/* the address of a static object plus a constant offset, returned */
const unsigned long *tab_end(void)
{
    return tab + 10;
}
char *st_buf(void)
{
    return st.buf;
}
/* the end of the table as a start of a downward walk, as printlib's makelong */
unsigned long walk(unsigned long v __asm__("d0"))
{
    const unsigned long *p = tab + 10;
    unsigned long n = 0;

    while (--p >= tab) {
        while (v >= *p) {
            v -= *p;
            n++;
        }
    }
    return n;
}
