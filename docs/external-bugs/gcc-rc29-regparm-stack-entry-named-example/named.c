/* compiled with -mregparm -mregparm-stack-entry: sum takes its arguments
   in the registers of -mregparm, named in the registers its declaration
   names */
long sum(long a, long b, char *p) { return a + b + *p; }
long named(long a __asm("d0"), long b __asm("d2"), char *p __asm("a1")) { return a + b + *p; }
