/*
 * flushlibs - asks for 256 MB, which is meant to fail, so that exec
 * removes the libraries and devices nobody has open from memory.  A
 * command of its own that has ended before the next one is loaded: what
 * ran before then no longer changes where the next command is loaded and
 * which free list its AllocMem walks (the benchmark, tests/perf; the pass
 * key flush=, tests/corpus/runner/corpus.h).
 *
 * Only for sessions in which nothing else loads a library at that moment:
 * ramlib of Kickstart 3.1 can free the segments of such a library twice
 * (alert 81000005, #1429).
 *
 * usage: flushlibs      (rc 0)
 * Linked with libnix13 (-mcrt=nix13): runs on Kickstart 1.x.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/dos.h>

#define FLUSH_SIZE (256UL * 1024 * 1024)

static const char usage[] =
    "usage: flushlibs\n"
    "  remove the libraries nobody has open from memory\n";

int main(int argc, char **argv)
{
    APTR m;

    (void)argv;
    if (argc > 1) {
        Write(Output(), (APTR)usage, sizeof usage - 1);
        return 0;
    }
    if ((m = AllocMem(FLUSH_SIZE, MEMF_PUBLIC)))
        FreeMem(m, FLUSH_SIZE);
    return 0;
}
