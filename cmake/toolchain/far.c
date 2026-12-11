/* cmake/check-toolchain.cmake: __far on an object of a struct type that is
   defined before - no warning, the object in .bssfar, addressed
   absolutely (TED's scdata, programs/ted/src/screen.h) */
struct S { long a, b[20]; };
extern struct S __far fs;
struct S __far fs;
long near;
long get(void) { return fs.b[3] + near; }
