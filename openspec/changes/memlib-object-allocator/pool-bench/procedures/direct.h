/* Pair and phase measurements for the direct path. See bridge.s for
   two calibration controls which allocate exactly the raw Exec size. */
extern char bridge[];
enum { BRIDGE = SIZED+1, GATE, LIMIT = 32 };

static inline __attribute__((always_inline)) unsigned phase(const Calls *c,
        unsigned n, unsigned count, int taking, int real)
{
    unsigned begin = ticks();
    if (taking) {
        for (unsigned i = 0; i < count; ++i)
            objects[i] = vector(c->base,c->get,n,0,real);
    } else {
        for (unsigned i = count; i; --i)
            vector(c->base,c->put,n,objects[i-1],real);
    }
    return ticks()-begin;
}

static __attribute__((noipa)) unsigned take(const Calls *c, unsigned n, unsigned count)
{
    return phase(c,n,count,1,1);
}
static __attribute__((noipa)) unsigned take_control(const Calls *c, unsigned n, unsigned count)
{
    return phase(c,n,count,1,0);
}
static __attribute__((noipa)) unsigned give(const Calls *c, unsigned n, unsigned count)
{
    return phase(c,n,count,0,1);
}
static __attribute__((noipa)) unsigned give_control(const Calls *c, unsigned n, unsigned count)
{
    return phase(c,n,count,0,0);
}

/* Match a compiler's usual release on exit. Reuse an existing bucket
   for each empty frame and charge the frame calls to the real loop. */
static inline __attribute__((always_inline)) unsigned scope_loop(const Calls *c,
        const LibraryFile *lib, unsigned n, int real)
{
    Disable();
    unsigned begin = ticks();
    for (unsigned j = 0; j < 64; ++j) {
        if (real) invoke(lib->enter);
        Ref p = vector(c->base,c->get,n,0,real);
        if (!p) ++failed;
        if (real) invoke(lib->leave);
    }
    unsigned elapsed = ticks()-begin;
    Enable();
    return elapsed;
}

static void measure(unsigned mode, unsigned n, unsigned k, unsigned step)
{
    for (unsigned i = 0; i < k; ++i)
        order[i] = step ? (i*step)%k : k-1-i;
    unsigned before = AvailMem(MEMF_PUBLIC);
    LibraryFile *lib = mode < NEW_LOCAL || mode >= BRIDGE ? &current : &revised;
    int local = mode == OLD_LOCAL || mode == NEW_LOCAL;
    Calls c;
    /* Hold one 68-byte list bucket in the controls too. Otherwise
       the free extents that Exec encounters can differ by method. */
    Ref base = invoke(lib->init);
    if (mode == EXEC) {
        c.base = (Ref)SysBase;
        c.get = c.base-198;
        c.put = c.base-210;
    } else if (mode >= BRIDGE) {
        c.get = c.base = (Ref)bridge;
        c.put = c.base + (mode == BRIDGE ? 4 : 8);
    } else {
        c.base = base;
        if (local) invoke(lib->enter);
        c.get = c.base + (local ? 0 : mode == SIZED ? 16 : 8);
        c.put = c.get+4;
    }
    check(&c,mode >= BRIDGE ? EXEC : mode,n,k);
    unsigned repeat = k < 64 ? 64/k : 1;
    unsigned ctl = control(&c,n,k,repeat);
    unsigned total = timed(&c,n,k,repeat);
    text("pair"); field(mode); field(n); field(k); field(step);
    field(repeat); field(total); field(ctl); text("\n");
    if (k == LIMIT && !step) {
        unsigned a = 0, ac = 0, f = 0, fc = 0;
        for (unsigned j = 0; j < 4; ++j) {
            Disable();
            ac += take_control(&c,n,k);
            a += take(&c,n,k);
            for (unsigned i = 0; i < k; ++i) if (!objects[i]) ++failed;
            if (failed) { Enable(); return; }
            fc += give_control(&c,n,k);
            f += give(&c,n,k);
            Enable();
        }
        text("split"); field(mode); field(n); field(k*4);
        field(a); field(ac); field(f); field(fc); text("\n");
    }
    if (local) invoke(lib->leave);
    if (local && k == 1 && n == 96) {
        ctl = scope_loop(&c,lib,n,0);
        total = scope_loop(&c,lib,n,1);
        text("scope"); field(mode); field(n); field(64); field(total); field(ctl); text("\n");
    }
    invoke(lib->finish);
    if (AvailMem(MEMF_PUBLIC) != before) ++failed;
}

static void compare(void)
{
    if (!load_library(&current,"BIN:current") || !load_library(&revised,"BIN:revised")) {
        ++failed;
        return;
    }
    int nesting = SysBase->TDNestCnt;
    for (unsigned i = 0; i <= GATE; ++i) {
        measure(i,96,1,0);
        measure(i,96,LIMIT,0);
    }
    for (unsigned n = 104; n <= 112; n += 8) {
        measure(EXEC,n,1,0);
        measure(EXEC,n,LIMIT,0);
    }
    for (unsigned m = NEW_LOCAL; m <= SIZED; ++m) {
        measure(m,22,1,0);
        measure(m,22,12,0);
        measure(m,96,192,73);
    }
    if (SysBase->TDNestCnt != nesting) ++failed;
    if (current.seg) UnLoadSeg(current.seg);
    if (revised.seg) UnLoadSeg(revised.seg);
}
