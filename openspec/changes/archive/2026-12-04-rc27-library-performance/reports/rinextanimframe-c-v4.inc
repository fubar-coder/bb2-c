/* The best C-only form (V4) of the ANIM5 plane decoder from the RINextAnimFrame analysis (rinextanimframe-analysis.md, proposal 6): about 1.036 of the original, fragile; kept as reference for #1253. */
static void plane5(const UBYTE *ops, UBYTE *column, ULONG mod)
{
    UWORD col = deltacolumns, c, k;
    UBYTE *dst;
    UBYTE v, op;

    do {
        dst = column++;
        k = *ops++;
        __asm__("" : "+a"(ops));
        if (k) {
            k--;
            __asm__("" : "+d"(k));
            do {
                op = *ops++;
                __asm__("" : "+a"(ops));
                if (!op) {                  /* run */
                    c = *ops++;
                    __asm__("" : "+a"(ops));
                    v = *ops++;
                    __asm__("" : "+a"(ops));
                    c = (UBYTE)(c - 1);
                    do {
                        *dst = v;
                        dst += mod;
                        __asm__("" : "+a"(dst));
                    } while (c-- != 0);
                } else if ((BYTE)op < 0) {  /* copy */
                    c = COUNT(op & 0x7f);
                    do {
                        *dst = *ops++;
                        dst += mod;
                        __asm__("" : "+a"(dst), "+a"(ops));
                    } while (c-- != 0);
                } else                      /* skip */
                    dst += bl_mulu_w(op, (UWORD)mod);
            } while (k-- != 0);
        }
    } while (col-- != 0);
}
