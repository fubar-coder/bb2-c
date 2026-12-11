/* cmake/check-toolchain.cmake, test toolchain_far_broken: far.c with an
   attribute that is ignored after the struct's definition, which gives the
   warning (-Wattributes) an older gcc gives for __far there - the check
   must fail */
struct S { long a, b[20]; };
extern struct S __attribute__((packed)) fs;
struct S __far fs;
long near;
long get(void) { return fs.b[3] + near; }
