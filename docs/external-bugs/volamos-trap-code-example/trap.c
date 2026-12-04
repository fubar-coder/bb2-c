/* volamos: CPU exceptions are not delivered to tc_TrapCode.
 *
 * Installs a trap handler in the task's tc_TrapCode (RKM Exec, "Task
 * Exceptions": exec calls it in supervisor mode with the exception number
 * as a long word on the stack; the handler removes it and ends with RTE),
 * then takes TRAP #1 and a division by zero (any argument: only the
 * division).
 *
 *   m68k-amigaos-gcc -noixemul -m68000 -O1 -o trap trap.c
 */
#include <exec/tasks.h>
#include <proto/exec.h>
#include <stdio.h>

volatile unsigned long trapno;
volatile unsigned long count;

/* the handler: store the number, count, pop the number, return */
__asm__(
	".text\n"
	".even\n"
	"_myhandler:\n"
	"\tmove.l (%sp)+,_trapno\n"
	"\taddq.l #1,_count\n"
	"\trte\n");
extern void myhandler(void);

int main(int argc, char **argv)
{
	struct Task *t = FindTask(NULL);
	APTR old = t->tc_TrapCode;

	t->tc_TrapCode = (APTR)myhandler;

	if (argc < 2) {
		__asm__ volatile("trap #1");
		printf("trap #1: count=%lu number=%lu\n", count, trapno);
	}

	{
		unsigned long q = 100;
		unsigned short zero = 0;

		__asm__ volatile("divu.w %1,%0" : "+d"(q) : "d"(zero) : "cc");
	}
	printf("divu #0: count=%lu number=%lu\n", count, trapno);

	t->tc_TrapCode = old;
	return 0;
}
