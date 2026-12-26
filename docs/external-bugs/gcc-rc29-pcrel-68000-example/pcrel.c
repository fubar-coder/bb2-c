int n;
__attribute__((noinline)) void a(void) { n++; }
__attribute__((noinline)) void b(void) { n += 2; }
__attribute__((noinline)) void c(void) { n += 3; }

int sw(int x)
{
    switch (x) {
    case 0: a(); return 1;
    case 1: b(); return 2;
    case 2: c(); return 3;
    case 3: a(); b(); return 4;
    case 4: c(); a(); return 5;
    }
    return 0;
}
