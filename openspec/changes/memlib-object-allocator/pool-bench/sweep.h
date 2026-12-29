/* Additional matched workloads, with up to 128 objects in one pool.
   192 objects across many pools exercise cache misses and list order. */
enum { LARGE = 192 };
static Ref format_storage[BYTES/4];

static Ref raw_run(State *s, Ref bytes, Ref count)
{
    (void)s;
    void *obj[LARGE];
    for (unsigned i = 0; i < count; ++i) {
        obj[i] = AllocMem(bytes, MEMF_PUBLIC);
        if (!obj[i]) ++failed;
    }
    for (unsigned i = count; i; --i)
        if (obj[i-1]) FreeMem(obj[i-1], bytes);
    return count;
}

static Ref pool_run(State *s, Ref bytes, Ref count)
{
    Ref obj[LARGE];
    for (unsigned i = 0; i < count; ++i) obj[i] = new_object(s, bytes);
    for (unsigned i = count; i; --i)
        if (obj[i-1]) drop_object(s, obj[i-1], bytes);
    return count;
}

static Ref cold_run(State *s, Ref bytes, Ref count)
{
    pool_run(s, bytes, count);
    flush();
    return count;
}

/* 73 is coprime to 192. Both allocators see the same free order. */
static Ref mixed_exec(State *s, Ref bytes, Ref count)
{
    (void)s;
    void *obj[LARGE];
    for (unsigned i = 0; i < count; ++i) {
        obj[i] = AllocMem(bytes, MEMF_PUBLIC);
        if (!obj[i]) ++failed;
    }
    unsigned j = 0;
    for (unsigned i = 0; i < count; ++i) {
        if (obj[j]) FreeMem(obj[j], bytes);
        j += 73;
        if (j >= count) j -= count;
    }
    return count;
}

static Ref mixed_pool(State *s, Ref bytes, Ref count)
{
    Ref obj[LARGE];
    for (unsigned i = 0; i < count; ++i) obj[i] = new_object(s, bytes);
    unsigned j = 0;
    for (unsigned i = 0; i < count; ++i) {
        if (obj[j]) drop_object(s, obj[j], bytes);
        j += 73;
        if (j >= count) j -= count;
    }
    flush();
    return count;
}

static void args(unsigned a, unsigned b)
{
    for (unsigned i = 0; i < N; ++i) {
        x[i] = a;
        y[i] = b;
    }
}

/* Exercise both memory types and overwrite every slot between take and
   return. The second fill must recover all slots including the final one. */
static int check_class(unsigned bytes, unsigned capacity)
{
    unsigned c = classify(bytes);
    for (unsigned id = c; id <= 14; id += 7) {
        Ref base = (Ref)format_storage;
        format_pool(states, base, id);
        for (unsigned pass = 0; pass < 2; ++pass) {
            Ref objects[128];
            attach_pool(states, base, 0);
            for (unsigned i = 0; i < capacity; ++i) {
#if FAST
                Ref a = fast_take(states, id);
#else
                Ref a = take_slot(states, id, 0);
#endif
                if (a - base - HEADER >= AREA || (a - base - HEADER) % bytes) return 0;
                objects[i] = a;
                for (unsigned j = 0; j < bytes; j += 4)
                    *(Ref *)address(a+j) = i + j + 1;
            }
            if (states->full[id] != base || states->available[id]) return 0;
            for (unsigned k = 0; k < capacity; ++k) {
                unsigned i = pass ? k : capacity - k - 1;
                Ref a = objects[i];
                for (unsigned j = 0; j < bytes; j += 4)
                    if (*(Ref *)address(a+j) != i+j+1) return 0;
                if (find_pool(states, a, c) != base) return 0;
#if FAST
                Ref dead = fast_return(states, base, a);
#else
                Ref dead = release_slot(states, base, a);
#endif
                if (dead != (k+1 == capacity ? base : 0)) return 0;
            }
            if (states->full[id] || states->available[id] || states->cache[c]) return 0;
        }
    }
    return 1;
}

static void compare(void)
{
#if FAST == 3
    int nesting = SysBase->TDNestCnt;
#endif
    static const unsigned sizes[] = {12, 16, 24, 32, 48, 64, 96, 128, 192, 256, 384};
    reset();
#ifdef OWNER
    text("owner");
#else
    text("sweep");
#endif
    field(AREA); field(FAST); text("\n");
    for (unsigned z = 0; z < sizeof sizes / sizeof sizes[0]; ++z) {
        unsigned bytes = sizes[z], cap = AREA / bytes;
        if (AREA % bytes || cap < 2) continue;
        if (bytes >= 96) stride[7] = bytes;
        if (!check_class(bytes, cap)) { ++failed; return; }
        args((Ref)format_storage, classify(bytes));
        report("format", bytes, format_pool, N, 1);
        for (unsigned k = 1; k <= cap; ++k) {
            if (k != 1 && k != 2 && k != 4 && k != 8 && k != 12 && k != 16 &&
                k != 24 && k != 32 && k != cap) continue;
            unsigned n = 48 / k;
            if (n < 2) n = 2;
            args(bytes, k);
            text("batch"); field(bytes); field(k); text("\n");
            report("exec", bytes, raw_run, n, 1);
            report("cold", bytes, cold_run, n, 1);
            pool_run(states, bytes, 1);
            report("warm", bytes, pool_run, n, 1);
            flush();
        }
        if (bytes == 32 || bytes == 96) {
            args(bytes, LARGE);
            text("batch"); field(bytes); field(LARGE); text("\n");
            report("exec", bytes, raw_run, 2, 1);
            report("cold", bytes, cold_run, 2, 1);
            report("mixed-exec", bytes, mixed_exec, 2, 1);
            report("mixed-pool", bytes, mixed_pool, 2, 1);
        }
        for (unsigned id = 1; id <= 14; ++id)
            if (states->available[id] || states->full[id]) ++failed;
#if FAST == 3
        if (SysBase->TDNestCnt != nesting) ++failed;
#endif
        if (failed) return;
    }
}
