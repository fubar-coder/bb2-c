/* volamos: mathtrans.library and mathffp.library results are not
 * bit-identical to the ROM's.
 *
 * Part 1 ("T" lines): mathtrans functions on a few arguments, printed as
 * raw FFP words.  Part 2 ("F" lines): the mathffp functions on a list of
 * FFP bit patterns, normal ones and unusual ones (zero with exponent
 * or sign bits set, mantissa without the top bit set), every unary
 * function and every ordered pair for the binary ones.  Run it on the ROM
 * and on volamos and diff the two outputs.
 *
 *   m68k-amigaos-gcc -noixemul -m68000 -O1 -o ffp ffp.c
 */
#include <exec/types.h>
#include <proto/exec.h>
#include <stdio.h>

static struct Library *MathBase, *MathTransBase;

/* FFP calling convention: arguments in D0 (and D1), result in D0 */
#define CALL1(base, lvo, a) ({                                        \
	register unsigned long _d0 __asm__("d0") = (a);               \
	register struct Library *_a6 __asm__("a6") = (base);          \
	__asm__ volatile("jsr " #lvo "(%%a6)"                         \
	    : "+d"(_d0) : "a"(_a6) : "d1", "a0", "a1", "cc", "memory"); \
	_d0; })
/* second argument (D1) first: SPCmp/SPAdd/... (left=D1, right=D0),
   SPPow(power=D1, arg=D0) */
#define CALL2(base, lvo, d1v, d0v) ({                                 \
	register unsigned long _d0 __asm__("d0") = (d0v);             \
	register unsigned long _d1 __asm__("d1") = (d1v);             \
	register struct Library *_a6 __asm__("a6") = (base);          \
	__asm__ volatile("jsr " #lvo "(%%a6)"                         \
	    : "+d"(_d0), "+d"(_d1) : "a"(_a6) : "a0", "a1", "cc", "memory"); \
	_d0; })

#define ONE  0x80000041UL
#define TWO  0x80000042UL
#define HALF 0x80000040UL
#define ONEP5 0xC0000041UL
#define THREE 0xC0000042UL
#define TEN  0xA0000044UL
#define HUNDRED 0xC8000047UL

#define TR1(name, lvo, a) \
	printf("T %-8s %08lx -> %08lx\n", name, (unsigned long)(a), CALL1(MathTransBase, lvo, a))

static const unsigned long pat[] = {
	/* normal */
	0x80000041, 0xC0000041, 0xA0000042, 0x800000C1, 0xC00000C1,
	0x80000040, 0xFFFFFF7F, 0x80000001, 0xFFFFFF41,
	/* zero, with other bits set */
	0x00000000, 0x00000080, 0x00000041, 0x000000C1, 0x00000001,
	/* mantissa without its top bit */
	0x40000041, 0x00000141, 0x7FFFFF41, 0x00800041, 0x40000042,
	0x20000041, 0xC0000000, 0x80000000, 0x800000C0, 0x00000040,
};
#define NPAT (sizeof pat / sizeof pat[0])

int main(void)
{
	unsigned i, j;

	setvbuf(stdout, NULL, _IOLBF, 0);	/* a hang shows the last line */
	MathBase = OpenLibrary("mathffp.library", 0);
	MathTransBase = OpenLibrary("mathtrans.library", 0);
	if (!MathBase || !MathTransBase) {
		printf("cannot open the math libraries\n");
		return 20;
	}

	/* mathtrans LVOs: Atan -30, Sin -36, Cos -42, Tan -48, Sinh -60,
	   Cosh -66, Tanh -72, Exp -78, Log -84, Pow -90, Sqrt -96,
	   Asin -114, Acos -120, Log10 -126 */
	printf("T %-8s %08lx %08lx -> %08lx\n", "Pow 1.5^2", TWO, ONEP5,
	       CALL2(MathTransBase, -90, TWO, ONEP5));
	printf("T %-8s %08lx %08lx -> %08lx\n", "Pow 2^.5", HALF, TWO,
	       CALL2(MathTransBase, -90, HALF, TWO));
	printf("T %-8s %08lx %08lx -> %08lx\n", "Pow 3^2", TWO, THREE,
	       CALL2(MathTransBase, -90, TWO, THREE));
	TR1("Exp 1", -78, ONE);
	TR1("Exp 2", -78, TWO);
	TR1("Log 2", -84, TWO);
	TR1("Log 10", -84, TEN);
	TR1("Log10 100", -126, HUNDRED);
	TR1("Sqrt 2", -96, TWO);
	TR1("Sin 1", -36, ONE);
	TR1("Cos 1", -42, ONE);
	TR1("Tan 1", -48, ONE);
	TR1("Atan 1", -30, ONE);
	TR1("Sinh 1", -60, ONE);
	TR1("Cosh 1", -66, ONE);
	TR1("Tanh 1", -72, ONE);
	TR1("Asin .5", -114, HALF);
	TR1("Acos .5", -120, HALF);

	/* mathffp LVOs: Fix -30, Cmp -42, Tst -48, Abs -54, Neg -60,
	   Add -66, Sub -72, Mul -78, Div -84, Floor -90, Ceil -96 */
	for (i = 0; i < NPAT; i++) {
		unsigned long a = pat[i];

		printf("F fix %08lx = %08lx\n", a, CALL1(MathBase, -30, a));
		printf("F abs %08lx = %08lx\n", a, CALL1(MathBase, -54, a));
		printf("F neg %08lx = %08lx\n", a, CALL1(MathBase, -60, a));
		printf("F floor %08lx = %08lx\n", a, CALL1(MathBase, -90, a));
		printf("F ceil %08lx = %08lx\n", a, CALL1(MathBase, -96, a));
		for (j = 0; j < NPAT; j++) {
			unsigned long b = pat[j];

			printf("F cmp %08lx %08lx = %08lx\n", a, b, CALL2(MathBase, -42, a, b));
			printf("F add %08lx %08lx = %08lx\n", a, b, CALL2(MathBase, -66, a, b));
			printf("F sub %08lx %08lx = %08lx\n", a, b, CALL2(MathBase, -72, a, b));
			printf("F mul %08lx %08lx = %08lx\n", a, b, CALL2(MathBase, -78, a, b));
			/* the ROM does not return from a division by zero (it raises the
			   CPU's zero divide), and with some unnormalised operands the
			   run did not come back (a hang, no output), so the division is
			   only done for normalised operands with an exponent */
			if ((a & 0x8000007FUL) > 0x80000000UL && (b & 0x8000007FUL) > 0x80000000UL)
				printf("F div %08lx %08lx = %08lx\n", a, b, CALL2(MathBase, -84, a, b));
		}
	}
	CloseLibrary(MathTransBase);
	CloseLibrary(MathBase);
	return 0;
}
