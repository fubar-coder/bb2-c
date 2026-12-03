/* Reproducer for the report gcc-rc27-instr-spill.md. License: GPL-3.0-or-later. */
/* m68k-amigaos-gcc -m68000 -O2 -fomit-frame-pointer -ffixed-a3 -ffixed-a4 -ffixed-a5 -ffixed-a6 -S instr.c */
typedef unsigned char UBYTE;
extern short csense;
static inline UBYTE upcase(UBYTE c) { return (UBYTE)(c - 'a') <= 25 ? c & 0xdf : c; }
long instr(UBYTE *s __asm__("d0"), const UBYTE *f __asm__("d1"),
           const long *sp __asm__("a2"))
{
    long slen, flen, last, cnt, n;
    const UBYTE *p, *a, *b;
    UBYTE f0;
    long pos = 0;

    flen = sp[-2];
    slen = sp[-1];
    last = slen - flen;
    if (pos > last)
        return 0;
    if (!flen)
        return pos + 1;
    cnt = last - pos;
    p = s + pos;
    if (csense) {
        f0 = *f;
        do {
            if (*p++ == f0) {
                a = p;
                b = f + 1;
                for (n = flen - 1; n; n--)
                    if (*a++ != *b++)
                        break;
                if (!n)
                    return p - s;
            }
        } while (--cnt >= 0);
    } else {
        f0 = upcase(*f);
        do {
            if (upcase(*p++) == f0) {
                a = p;
                b = f + 1;
                for (n = flen - 1; n; n--)
                    if (upcase(*a++) != upcase(*b++))
                        break;
                if (!n)
                    return p - s;
            }
        } while (--cnt >= 0);
    }
    return 0;
}
