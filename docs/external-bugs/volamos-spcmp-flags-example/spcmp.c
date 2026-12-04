/* volamos: mathffp.library SPCmp leaves the condition codes reversed.
 *
 * Calls SPCmp(left=D1, right=D0) (LVO -42) and records the condition
 * codes the call returns (the Scc instructions do not change them) next
 * to the value in D0, for a few pairs of FFP numbers.
 *
 *   m68k-amigaos-gcc -noixemul -m68000 -O1 -o spcmp spcmp.c
 */
#include <exec/types.h>
#include <proto/exec.h>
#include <stdio.h>

static struct Library *MathBase;

struct flags { char gt, lt, eq, mi, vs, cs; };

static long spcmp(long left, long right, struct flags *f)
{
	register long l __asm__("d1") = left;
	register long r __asm__("d0") = right;
	register struct Library *b __asm__("a6") = MathBase;

	__asm__ volatile(
		"jsr -42(%%a6)\n\t"
		"sgt %[gt]\n\t"
		"slt %[lt]\n\t"
		"seq %[eq]\n\t"
		"smi %[mi]\n\t"
		"svs %[vs]\n\t"
		"scs %[cs]\n\t"
		: "+d"(r), "+d"(l), "+a"(b), [gt] "=m"(f->gt), [lt] "=m"(f->lt),
		  [eq] "=m"(f->eq), [mi] "=m"(f->mi), [vs] "=m"(f->vs),
		  [cs] "=m"(f->cs)
		:
		: "a0", "a1", "cc", "memory");
	return r;
}

static void one(const char *what, long left, long right)
{
	struct flags f;
	long d0 = spcmp(left, right, &f);

	printf("%-12s d1=%08lx d0=%08lx -> d0=%2ld  GT=%d LT=%d EQ=%d MI=%d VS=%d CS=%d\n",
	       what, left, right, d0, f.gt & 1, f.lt & 1, f.eq & 1, f.mi & 1,
	       f.vs & 1, f.cs & 1);
}

int main(void)
{
	MathBase = OpenLibrary("mathffp.library", 0);
	if (!MathBase) {
		printf("no mathffp.library\n");
		return 20;
	}
	/* FFP: mantissa in the high 24 bits (normalised, top bit set), sign
	   in bit 7, exponent (excess 64) in bits 0-6 */
	one("1.5 vs 2.5", 0xC0000041, 0xA0000042);
	one("2.5 vs 1.5", 0xA0000042, 0xC0000041);
	one("1.5 vs 1.5", 0xC0000041, 0xC0000041);
	one("-1.5 vs 1.5", 0xC00000C1, 0xC0000041);
	one("1.5 vs -1.5", 0xC0000041, 0xC00000C1);
	one("0 vs 1.5", 0x00000000, 0xC0000041);
	one("1.5 vs 0", 0xC0000041, 0x00000000);
	CloseLibrary(MathBase);
	return 0;
}
