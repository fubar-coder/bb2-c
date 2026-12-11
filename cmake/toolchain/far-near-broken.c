/* cmake/check-toolchain.cmake, test toolchain_far_near_broken: far.c
   without __far, so the object is in .bss, addressed through a4 - the
   check must fail */
struct S { long a, b[20]; };
extern struct S fs;
struct S fs;
long near;
long get(void) { return fs.b[3] + near; }
