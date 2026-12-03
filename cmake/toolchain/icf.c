/* cmake/check-toolchain.cmake: an __entrypoint routine and a plain
   function with the same body stay apart - plain_c keeps its own code
   (identical code folding would make it a jump to entry_c, and it would
   lose the register saves the plain function owes its caller) */
extern unsigned long ext(unsigned long);

__entrypoint unsigned long entry_c(unsigned long n, unsigned long m)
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
