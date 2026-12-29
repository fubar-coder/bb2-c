/* Untimed switch at a real Permit. Run with interrupts enabled. */
#include <exec/tasks.h>
static struct Task other;
static unsigned stack[1024];
static volatile unsigned phase, predecessor, switched;

static void wake_worker(void)
{
    if (phase == 1) {
        predecessor = (unsigned)paused->link;
        phase = 2;
        Signal(&other, SIGBREAKF_CTRL_C);
    }
}

static void worker(void)
{
    Wait(SIGBREAKF_CTRL_C);
    unsigned p = predecessor;
    if (phase != 2 || !paused || paused->link != (uint32_t *)p) ++failed;
    if (detach(p+8) != p) ++failed;
    block(p)->next = 1; /* a suspended reader may no longer follow this */
    if (!paused || paused->link == (uint32_t *)p) ++failed;
    else ++switched;
    phase = 3;
    Wait(0);
}

static void compare(void)
{
    (void)ticks;
    base = ((unsigned)backing_area + 7) & ~7u;
    int nest = SysBase->ThisTask->tc_TDNestCnt;
    setup(MAX_EVENTS,0);
    for (unsigned i = 0; i < MAX_EVENTS; ++i) insert(refs[i]);
    other.tc_Node.ln_Name = (char *)"global list reader";
    other.tc_Node.ln_Type = NT_TASK;
    other.tc_Node.ln_Pri = 5;
    other.tc_SPLower = stack;
    other.tc_SPReg = other.tc_SPUpper = stack+1024;
    AddTask(&other,(APTR)worker,NULL);
    phase = 1;
    if (detach(refs[0]+8) != refs[0] || phase != 3 || !switched || paused)
        ++failed;
    Forbid();
    RemTask(&other);
    Permit();
    if (nest != SysBase->ThisTask->tc_TDNestCnt) ++failed;
    for (unsigned i = MAX_EVENTS-1; i; --i) {
        if (refs[i] != predecessor && detach(refs[i]+8) != refs[i]) ++failed;
    }
    for (unsigned h=0; h<HEADS; ++h) if (heads[h]) ++failed;
    text("switch"); field(phase); field(switched); text("\n");
}
