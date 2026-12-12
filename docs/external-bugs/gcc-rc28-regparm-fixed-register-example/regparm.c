register char *keep asm("a3");

extern void f(const char *a, const char *b, const char *c, const char *d);

char g(const char *p)
{
    f(p, p + 1, p + 2, p + 3);
    return *keep;
}
