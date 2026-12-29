/* POLICY selects the amount of storage for a new pool. A full pool
   stays in place. No per-class growth counters are needed. */
#define CAP4 1
#define CAP6 2
#define CAP8 3
#define BANDS 4
#define GROW2 5
#define GROW4 6
#define STEP 7
#define EXACT_CLASS 8
_Static_assert(HEADER == 16 && AREA == 384 && EXTRA == 1, "sized pools");

static inline unsigned slot_area(Ref base)
{
    return (unsigned)pool(base)->meta.units << 3;
}

static unsigned next_area(State *s, unsigned c)
{
    (void)s;
#if POLICY == EXACT_CLASS
    _Static_assert(CLASS_AREA % MID_WIDTH == 0 && CLASS_AREA % 8 == 0 &&
                   CLASS_AREA <= 400 && CLASS_AREA >= 2*MID_WIDTH, "slot area");
    return c == 7 ? CLASS_AREA : AREA;
#elif POLICY == CAP4
    static const uint16_t area[] = {0, 48, 64, 96, 128, 192, 256, 384};
#elif POLICY == CAP6
    static const uint16_t area[] = {0, 72, 96, 144, 192, 288, 384, 384};
#elif POLICY == CAP8
    static const uint16_t area[] = {0, 96, 128, 192, 256, 384, 384, 384};
#elif POLICY == BANDS
    static const uint16_t area[] = {0, 96, 96, 192, 192, 192, 384, 384};
#elif POLICY == STEP
    return (s->full[c] || s->full[c+7]) ? 384 : 192;
#elif POLICY == GROW2 || POLICY == GROW4
    Ref last = s->full[c] ? s->full[c] : s->full[c+7];
    if (last) {
        unsigned twice = 2 * slot_area(last);
        return twice < AREA ? twice : AREA;
    }
#if POLICY == GROW2
    static const uint16_t area[] = {0, 24, 32, 48, 64, 96, 128, 192};
#else
    static const uint16_t area[] = {0, 48, 64, 96, 128, 192, 256, 384};
#endif
#else
#error Unknown pool policy
#endif
#if POLICY != STEP && POLICY != EXACT_CLASS
    return area[c];
#endif
}

/* Enter with Forbid held and the fast available list empty. Return
   with Forbid held on success, released on failure. Only equal-size
   spares can change class. Check at most two Fast and one Chip spare. */
static unsigned obtain_pool(State *s, unsigned c)
{
    unsigned area = next_area(s,c);
    unsigned id = c;
    Ref base = 0;
    for (unsigned i = fast_count; i; --i) {
        if (slot_area(fast_spare[i-1]) == area) {
            base = fast_spare[i-1];
            fast_spare[i-1] = fast_spare[--fast_count];
            break;
        }
    }
    if (!base) {
        id = c+CLASS_COUNT;
        if (s->available[id]) return id;
        if (chip_spare && slot_area(chip_spare) == area) {
            base = chip_spare;
            chip_spare = 0;
        }
    }
    if (!base) {
        Permit();
        base = (Ref)AllocMem(HEADER + area,MEMF_PUBLIC);
        if (!base) return 0;
        id = c + ((TypeOfMem(address(base)) & MEMF_CHIP) ? CLASS_COUNT : 0);
        format_pool(base,id,area);
        Forbid();
    } else if (pool(base)->meta.id != id) {
        format_pool(base,id,area);
    }
    join(s,base);
    return id;
}
