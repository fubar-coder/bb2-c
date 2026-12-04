/* volamos: exec.library SuperState()/UserState() are not implemented.
 *
 * Enters supervisor state with SuperState(), reads the status register
 * (MOVE from SR is privileged on the 68010 and up), returns with
 * UserState().  On the 68000 the MOVE from SR is not privileged, so the
 * program tests the S bit instead of relying on a privilege violation.
 *
 *   m68k-amigaos-gcc -noixemul -m68000 -O1 -o super super.c
 */
#include <exec/types.h>
#include <proto/exec.h>
#include <stdio.h>

int main(void)
{
	APTR ssp;
	unsigned short sr;

	ssp = SuperState();
	__asm__ volatile("move.w %%sr,%0" : "=d"(sr));
	UserState(ssp);

	printf("SuperState returned, SR=%04x S=%d\n", sr, (sr >> 13) & 1);
	return 0;
}
