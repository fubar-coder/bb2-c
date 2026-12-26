extern void callee(char *a, char *b, char *c);

void entry(char *a __asm("a0"), char *b __asm("a1"), char *c __asm("a2"))
{
    register long k6 __asm("a6");
    __asm__ volatile("" : "=a"(k6));
    callee(a, b, c);
    __asm__ volatile("" : : "a"(k6));
}
