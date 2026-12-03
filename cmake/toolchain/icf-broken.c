/* cmake/check-toolchain.cmake, test toolchain_icf_broken: icf.c with
   entry_c a plain function too; gcc folds the two, plain_c becomes a jump
   to entry_c - the check must fail */
extern unsigned long ext(unsigned long);

unsigned long entry_c(unsigned long n, unsigned long m)
{
    unsigned long s = 1, i;

    for (i = 0; i < n; i++)
        s ^= ext(i + m);
    return s;
}

unsigned long plain_c(unsigned long n, unsigned long m)
{
    unsigned long s = 1, i;

    for (i = 0; i < n; i++)
        s ^= ext(i + m);
    return s;
}
