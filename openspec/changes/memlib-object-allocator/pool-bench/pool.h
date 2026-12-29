/* C experiment for memlib-object-allocator. No platform calls in the core. */
#ifndef POOL_BENCH_H
#define POOL_BENCH_H

#include <stdint.h>
#if HEADER != 8 && HEADER != 16
#error Build with HEADER=8 or HEADER=16
#endif
#ifndef AREA
#define AREA 384
#endif
#if AREA == 192 && defined(FIXED_TAIL)
/* Half-size control. All seven classes still divide the slot area. */
#elif AREA != 384 && (HEADER != 16 || (AREA != 768 && AREA != 1536))
#error Larger slot areas require the 16-byte layout
#endif

#ifndef CUTOFF
#define CUTOFF 96
#endif
#if CUTOFF == 64
#define CLASS_COUNT 6
#elif defined(MID_WIDTH) && CUTOFF == 96
#define CLASS_COUNT 8
#else
#define CLASS_COUNT 7
#endif
#if defined(MID_WIDTH) || CUTOFF != 96
#if !defined(FIXED_TAIL) || HEADER != 16 || AREA != 384
#error The class experiments require the Variant A layout.
#endif
#if defined(MID_WIDTH)
_Static_assert(MID_WIDTH > 64 && MID_WIDTH < 96 && MID_WIDTH % 4 == 0 &&
               (CUTOFF == MID_WIDTH || CUTOFF == 96), "intermediate class");
#endif
#endif

/* Fast lists, then the same number of Chip lists. Zero is reserved. */
typedef uint32_t Ref;
typedef struct {
    Ref prev;
#ifdef POLICY
    uint16_t used;
    uint8_t id, units;  /* slot area in eight-byte units */
#else
    uint16_t used, id;
#endif
} Meta;
typedef struct {
    Ref next, first;
#if HEADER == 16
    Meta meta;
#endif
} Pool;
typedef struct {
    Ref next;
    Meta meta;
} Slot;
typedef struct {
    Ref available[2*CLASS_COUNT+1], full[2*CLASS_COUNT+1];
#ifndef FIXED_TAIL
    Ref cache[8];
#endif
} State;
_Static_assert(sizeof(Pool) == HEADER && sizeof(Slot) == 12, "68000 layout");

/* A native Amiga address, or a byte offset in the host's test arena. */
#if UINTPTR_MAX > UINT32_MAX
extern unsigned char *arena;
static inline void *address(Ref ref) { return arena + ref; }
#else
static inline void *address(Ref ref) { return (void *)(uintptr_t)ref; }
#endif
static inline Pool *pool(Ref ref) { return address(ref); }
static inline Slot *slot(Ref ref) { return address(ref); }
static inline unsigned size_class(unsigned id) {
    return id > CLASS_COUNT ? id - CLASS_COUNT : id;
}
static inline Ref next_pool(Ref p) {
#if HEADER == 8
    return pool(p)->next & ~3u;
#else
    return pool(p)->next;
#endif
}

typedef Ref Operation(State *, Ref, Ref);
#ifdef SWEEP
extern uint16_t stride[CLASS_COUNT+1];
#else
extern const uint16_t stride[CLASS_COUNT+1];
#endif
Operation attach_pool, take_slot, release_slot;
#ifdef POLICY
Ref format_pool(Ref base, unsigned id, unsigned area);
#else
Operation format_pool;
#endif
#ifndef FIXED_TAIL
Operation find_pool;
#endif
#endif
