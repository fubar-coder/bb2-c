/*
 * memfreeother - allocate blocks that another task frees, for the self
 * test of inject's track (tests/bug-orig/inject-track.cmake):
 *
 *   memfreeother free     AllocMem(12), a helper process FreeMem's it, then
 *                         AllocMem(12) and FreeMem again (the address of the
 *                         first block is probably reused); nothing is left
 *   memfreeother keep     AllocMem(12) and AllocMem(40); the helper frees
 *                         the first; the second is left (never freed)
 *
 * prints "memfreeother: MODE".  rc 0, rc 20 for bad arguments or without
 * memory.  The helper's own structures (the process, its stack) are
 * allocated by this process and freed by another task when it ends too:
 * how many blocks that are depends on the system.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dostags.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <string.h>

static UBYTE *block;
static struct Task *parent;

static void helper(void)
{
    FreeMem(block, 12);
    Signal(parent, SIGBREAKF_CTRL_E);
}

int main(int argc, char **argv)
{
    int keep;
    UBYTE *second;

    if (argc != 2 || (strcmp(argv[1], "free") && strcmp(argv[1], "keep")))
        return 20;
    keep = !strcmp(argv[1], "keep");
    parent = FindTask(NULL);
    SetSignal(0, SIGBREAKF_CTRL_E);
    block = AllocMem(12, MEMF_PUBLIC);
    if (!block || (keep && !AllocMem(40, MEMF_PUBLIC)))
        return 20;
    if (!CreateNewProcTags(NP_Entry, (ULONG)helper, NP_Name, (ULONG)"memfreeother helper",
                           NP_StackSize, 4096, TAG_DONE))
        return 20;
    Wait(SIGBREAKF_CTRL_E);
    Delay(25);                          /* the helper has ended: its structures are freed */
    if (!keep) {
        second = AllocMem(12, MEMF_PUBLIC);
        if (!second)
            return 20;
        FreeMem(second, 12);
    }
    Write(Output(), keep ? "memfreeother: keep\n" : "memfreeother: free\n", 19);
    return 0;
}
