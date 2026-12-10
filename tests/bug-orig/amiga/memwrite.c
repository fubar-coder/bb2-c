/*
 * memwrite - write one byte behind a fresh block of memory, for the self
 * test of inject's pad=SIZE and guard=SIZE options
 * (tests/bug-orig/inject-padsize.cmake):
 *
 *   memwrite [chip] OFFSET    AllocMem(12, MEMF_PUBLIC or MEMF_CHIP), the
 *                             byte there inverted (a write of the byte's own
 *                             value would change nothing) OFFSET bytes
 *                             behind its end (OFFSET 0 is the byte right
 *                             behind it), then
 *                             FreeMem; prints "memwrite: OFFSET"
 *   memwrite [chip] none      the same without the write
 *
 * Only safe under inject with a pad of more than OFFSET bytes; with "none"
 * it runs anywhere.  rc 0, rc 20 for bad arguments or without memory.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    ULONG flags = MEMF_PUBLIC, off = 0;
    int i = 1, write = 1;
    char line[40], *end;
    UBYTE *mem;

    if (i < argc && !strcmp(argv[i], "chip")) {
        flags = MEMF_CHIP;
        i++;
    }
    if (i + 1 != argc)
        return 20;
    if (!strcmp(argv[i], "none"))
        write = 0;
    else {
        off = strtoul(argv[i], &end, 10);
        if (end == argv[i] || *end)
            return 20;
    }
    mem = AllocMem(12, flags);
    if (!mem)
        return 20;
    if (write)
        mem[12 + off] = (UBYTE)~mem[12 + off];
    FreeMem(mem, 12);
    if (write)
        sprintf(line, "memwrite: %lu\n", off);
    else
        strcpy(line, "memwrite: none\n");
    Write(Output(), line, strlen(line));
    return 0;
}
