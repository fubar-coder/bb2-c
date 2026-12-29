/* Run the C pool core on a host arena. Test either a specific class
   layout including unused tails, or every slot area divisible by the
   stride and eight for the variable-size policies. */
#include "pool.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(NDEBUG) || UINTPTR_MAX <= UINT32_MAX
#error The test uses assertions and the 64-bit host arena adapter.
#endif

unsigned char *arena;
static State state;

static unsigned round_trip(unsigned id, unsigned bytes, unsigned n)
{
    unsigned width = stride[size_class(id)];
    unsigned count = bytes/width;
    enum { START = 16, GUARD = 16 };
    unsigned end = START + HEADER + bytes;
    arena = malloc(end + GUARD);
    assert(arena);
    memset(arena,0x53,end + GUARD);
#ifdef POLICY
    format_pool(START,id,bytes);
    assert(pool(START)->meta.units*8 == bytes);
#else
    format_pool(&state,START,id);
#endif
    attach_pool(&state,START,0);
    assert(pool(START)->meta.id == id);

    Ref refs[AREA / 12];
    for (unsigned i = 0; i < count; ++i) {
        Ref a = take_slot(&state,id,0);
        assert(a == START + HEADER + width*i && a+n < end);
        memset(arena+a,42+i,n);
        arena[a+n] = (a-START)/4;
        refs[i] = a;
    }
    assert(!state.available[id] && state.full[id] == START);
    for (unsigned k = 0; k < count; ++k) {
        /* 37 is coprime to every capacity up to 32. */
        unsigned i = (k*37+3)%count;
        Ref a = refs[i];
        for (unsigned j = 0; j < n; ++j) assert(arena[a+j] == 42+i);
        Ref p = a - 4*arena[a+n];
        assert(p == START);
#ifdef POLICY
        assert(pool(p)->meta.units*8 == bytes);
#endif
        assert(release_slot(&state,p,a) == (k+1 == count ? START : 0));
    }
    assert(!state.available[id] && !state.full[id]);
    for (unsigned j = START + HEADER + count*width; j < end; ++j)
        assert(arena[j] == 0x53);
    for (unsigned j = 0; j < GUARD; ++j)
        assert(arena[j] == 0x53 && arena[end+j] == 0x53);
    free(arena);
    return count;
}

int main(void)
{
    unsigned samples = 0;
    for (unsigned id = 1; id <= 2*CLASS_COUNT; ++id) {
        unsigned width = stride[size_class(id)];
#ifdef CLASS_TEST
        unsigned bytes = AREA;
#ifdef CLASS_AREA
        if (width == MID_WIDTH) bytes = CLASS_AREA;
#endif
        for (unsigned n = 1; n < width; ++n)
            samples += round_trip(id,bytes,n);
#else
        for (unsigned bytes = 2*width; bytes <= AREA; bytes += width) {
            if (bytes & 7) continue;
            for (unsigned n = 1; n < width; ++n)
                samples += round_trip(id,bytes,n);
        }
#endif
    }
#ifdef CLASS_TEST
    printf("%u class layout slot round trips OK\n",samples);
#else
    printf("%u variable-area slot round trips OK\n",samples);
#endif
}
