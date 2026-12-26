#include <stdio.h>

/* a caller compiled without register arguments, with the prototypes a
   program that uses the stack convention has */
long sum(long a, long b, char *p);
long named(long a, long b, char *p);

int main(void)
{
    char c = 'A';

    printf("sum   %ld\n", sum(1, 2, &c));       /* 1 + 2 + 65 = 68 */
    printf("named %ld\n", named(1, 2, &c));     /* 68 expected */
    return 0;
}
