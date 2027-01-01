"""python3 -I check.py WORK [programs [first seed]] - runs programs of the model on runtime.s (prototype.md).

Writes the code places.py makes of a program as 68000 code around runtime.s, the way the compiler will,
with the decisions of the model's run as a table, runs it under volamos and compares the traces.  Checked
too: the registers a statement has to keep, the answer of live at each statement, and that nothing is left
in the chain at the end.  Every second program has the flag of a SetInt routine.
Three kinds of runs: with the errtraplib of the port; with the CD's, where the Defers an error leaves go
without running; without memory for more than eight blocks.
WORK: a directory for what is assembled."""
import os, struct, subprocess, sys, tempfile
from multiprocessing import Pool
sys.dont_write_bytecode = True
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here + '/../model')
sys.setrecursionlimit(20000)
import chain, places, program, run, scenarios, wild                 # noqa: E402
from program import CALM, LIMIT, Invalid, generate, listing         # noqa: E402

EV = {k: i for i, k in enumerate(('s', 'l', 'd', 'D', 'h', 'H', 'g', 'c', 'r', 'end', 'break', 'report',
                                  'registers', 'chain', 'next'), 1)}
NAME = {v: k for k, v in EV.items()}
WITH_ID = 'sldDhHgc'
WORK = sys.argv[1] if len(sys.argv) > 1 else None


class Env(program.Env):
    """Notes each decision: 0, 1 or the number of the error."""
    def __init__(self, p):
        super().__init__(p)
        self.notes, self.deep = [], False

    def top(self, f, kind, id, silent=False):
        if self.deep:
            return f(kind, id)
        self.deep = True
        v = f(kind, id)
        self.deep = False
        if not silent:
            self.notes.append(int(v[1:]) if isinstance(v, str) else int(bool(v)))
        return v

    def ask(self, kind, id):
        return self.top(super().ask, kind, id)

    def error(self, kind, id):
        return self.top(super().error, kind, id, kind.startswith('e:nomem'))

    def ctrlc(self, id):
        return self.top(self.happens, 'break', id)


places.Env = Env


class Places(places.Places):
    """Notes at each statement what memlib is told: does a handler or a Defer need the memory?"""
    def emit(self, *e):
        super().emit(*e)
        if e[0] == 's':
            need = self.taker()[0] is not None or any(
                x for b in self.store + [self.main] for x in b.places)
            at = self.ptop
            while at is not None and not need:
                f = places.Frame(self, at + 3, None)
                need, at = any(f.places[i] for i in range(f.N)), f.prev()
            self.needs = getattr(self, 'needs', []) + [int(need)]


class Cd(Places):
    """With the CD's errtraplib."""
    def place(self, b, i, why):
        if why.startswith('an error'):
            b.places[i] = 0
        else:
            super().place(b, i, why)

    def error(self, msg):
        if self.taker()[0] is None:
            self.emit('report', msg)
            raise places.Stop('report')
        super().error(msg)


def load(d, v):
    return '%s #%d,%%d%d' % ('moveq' if -128 <= v < 128 else 'move.w', v, d)


def translate(k, m):
    """The program number k of the finished run m: its text and its line in the table."""
    c, chk, out = m.c, m.p.checked, []
    main = c.bodies[None]
    M, hsize = main.M, 20 if chk else 12
    nstore = max([b.N for b in c.bodies.values() if b.subs] or [0])
    hend = 12 + M * hsize
    if 16 + 4 * main.N + hend + 8 * (4 * nstore + hend) > 16000:
        return None                                 # larger than the variable area here
    BM = -32768 + 16 + 4 * main.N                   # the base of the main block from a5
    HEAD = 12 if chk else 4                         # the link of a block in a frame from a4
    starts = sorted((c.at[q], q) for q in m.p.procs)
    inside = {i[1]: i[5] for i in c.code if i[0] == 'seterr'}
    handler = {i[6]: i[1] for i in c.code if i[0] == 'seterr'}
    n = [0]

    def put(*l):
        out.extend('\t' + x for x in l)

    def mark(l):
        out.append(l + ':')

    def off(i):                                     # place i from the base
        return -4 * (i + 1)

    def hoff(h):
        return 12 + h * hsize

    def L(pc):
        return 'L%d_%d' % (k, pc)

    def new():
        n[0] += 1
        return 'x%d_%d' % (k, n[0])

    def ev(kind, id=0):
        put('move.l #0x%08x,-(%%sp)' % (EV[kind] << 24 | id), 'jsr event')

    def ask(yes=None, no=None):
        put('jsr answer')
        if no:
            put('jbeq ' + no)
        if yes:
            put('jbne ' + yes)

    def fails(cells):
        x = new()
        ask(no=x)
        put('lea %d(%%sp),%%sp' % (-4 * cells), 'trap #0')
        mark(x)

    def frame(q):
        N = c.bodies[q].N
        return (HEAD + 4 * N if N else 8 if chk else 0)

    def level(q, K, keep):
        """In a procedure: NE: a call by Gosub."""
        if keep:
            put('move.l %a1,-(%sp)', 'lea %d(%%sp),%%a1' % (4 * K + frame(q) + 4), 'cmpa.l %a4,%a1', 'movea.l (%sp)+,%a1')
        else:
            put('lea %d(%%sp),%%a1' % (4 * K + frame(q)), 'cmpa.l %a4,%a1')

    def one(at):
        x = new()
        put('tst.l ' + at, 'jbeq ' + x, 'move.l %d0,-(%sp)', 'movea.l %s,%%a0' % at, 'clr.l ' + at, 'jsr (%a0)',
            'move.l (%sp)+,%d0')
        mark(x)

    def many(at, n):
        put('pea ' + at, 'move.w #%d,-(%%sp)' % n, 'jsr recrun', 'addq.l #6,%sp')

    def choose(byP, q, K, keep, direct, search):
        """The two kinds of code of decision 3."""
        if not byP:
            direct()
        elif q:
            x, y = new(), new()
            level(q, K, keep)
            put('jbne ' + x)
            direct()
            put('jbra ' + y)
            mark(x)
            search()
            mark(y)
        else:
            search()

    for pc, i in enumerate(c.code):
        q = None
        for at, name in starts:
            if at <= pc:
                q = name
        reg, base = ('%a4', -HEAD) if q else ('%a5', BM)

        def at(i):
            return '%d(%s)' % (base + off(i), reg)
        if pc in inside:
            put('.word %d' % (-4 * inside[pc]))
            mark('H%d_%d' % (k, pc))
            put('move.l %d0,-(%sp)')
            ev('H', next(x for x, y in handler.items() if y == pc))
            put('jsr word', 'addq.l #4,%sp')
        if q and pc == c.at[q]:
            N = c.bodies[q].N
            mark('P%d_%d' % (k, pc))
            put('link %%a4,#%d' % -frame(q))
            if chk:
                put('clr.l -4(%a4)', 'clr.l -8(%a4)')
            if N:
                put(*['clr.l ' + at(x) for x in range(N)])
                put('move.l -32760(%%a5),%d(%%a4)' % -HEAD, 'lea %d(%%a4),%%a0' % (-HEAD - 4 * N + 1), 'move.l %a0,-32760(%a5)')
        mark(L(pc))
        op = i[0]
        if op == 'stmt':
            ev('s', i[1])
            put('jsr live', 'jsr needed')
            ask(yes='ctrl')
            fails(3)
        elif op == 'point':
            fails(3)
        elif op == 'jmp':
            put('jbra ' + L(i[1]))
        elif op == 'branch':
            ask(no=L(i[1]))
            if i[2] == 'loop':
                put('cmpi.w #%d,count' % CALM, 'jbcc ' + L(i[1]))
        elif op == 'again':
            x = new()
            ask(no=x)
            put('cmpi.w #%d,count' % CALM, 'jbcs ' + L(i[1]))
            mark(x)
        elif op == 'pass':
            ev('l', i[1])
        elif op == 'push':
            put(*['move.l #0x0fffffff,-(%sp)'] * i[1])
        elif op == 'drop':
            put('lea %d(%%sp),%%sp' % (4 * i[1]))
        elif op == 'goto':
            ev('g', i[1])
        elif op == 'on':
            x = new()
            ask(no=x)
            ev('g', i[1])
            ask(yes=L(i[2]))
            put('jbra ' + L(i[3]))
            mark(x)
        elif op == 'ends':
            _, byP, K, lo, hi, h, why, deep = i
            place = 'move.l #%d,-(%%sp)' % (4 * K << 16 | off(hi - 1) & 0xffff)

            def direct():
                if h is not None:
                    put('clr.l %d(%%a5)' % (BM + hoff(h)))
                if hi - lo == 1:
                    one(at(lo))
                elif hi > lo:
                    many(at(hi - 1), hi - lo)

            def search():
                if h is not None:
                    put('move.l #%d,-(%%sp)' % (4 * K << 16 | hoff(h)), 'jsr recclh', 'addq.l #4,%sp')
                if hi - lo == 1:
                    x = new()
                    if not K:
                        put('cmpa.l -32768(%a5),%sp', 'jbcs ' + x)
                    put(place, 'jsr recone', 'addq.l #4,%sp')
                    mark(x)
                elif hi > lo:
                    put('move.w #%d,-(%%sp)' % (hi - lo), place, 'jsr recblk', 'addq.l #6,%sp')
            put('jsr setregs')
            if deep:
                put('move.l #%d,-(%%sp)' % (hi - lo << 16 | hoff(h)), place, 'jsr recout', 'addq.l #8,%sp')
            else:
                choose(byP, q, K, True, direct, search)
            put('jsr keeps')
        elif op == 'defer':
            _, byP, K, place, lo, hi, looked, site, what = i
            ev('d', site)
            r, x = new(), new()

            def direct():
                put('lea %s(%%pc),%%a0' % r)
                if looked:
                    put('lea %d(%s),%%a1' % (base + off(lo) + 4, reg), load(1, hi - lo - 1), 'jsr recsrch')
                else:
                    put('move.l %%a0,%s' % at(place))

            def search():
                put('lea %d(%%sp),%%a1' % (4 * K), 'lea %s(%%pc),%%a0' % r, load(0, off(lo if looked else place)))
                put(*[load(1, hi - lo - 1), 'jsr recfind'] if looked else ['jsr recadd'])
            choose(byP, q, K, False, direct, search)
            put('jbra ' + x)
            mark(r)
            ev('D', site)
            if what is None:
                put('clr.l -(%sp)')
                fails(0)
                put('addq.l #4,%sp')
            else:
                put('jsr P%d_%d' % (k, c.at[what]))
                ev('r')
            put('jsr spoil', 'rts')
            mark(x)
        elif op == 'seterr':
            _, to, byP, K, h, _, id = i
            ev('h', id)
            put('lea H%d_%d(%%pc),%%a0' % (k, to))
            if byP:
                put('lea %d(%%sp),%%a1' % (4 * K), load(0, hoff(h)), 'jsr recset')
            else:
                a = BM + hoff(h)
                put('move.l %%a0,%d(%%a5)' % a, 'clr.l %d(%%a5)' % (a + 4), 'move.l %%sp,%d(%%a5)' % (a + 8))
                if chk:
                    put('move.l -4(%%a4),%d(%%a5)' % (a + 12), 'move.l -8(%%a4),%d(%%a5)' % (a + 16))
        elif op == 'noseterr':
            _, byP, K, h = i
            if h is not None:
                put('jsr setregs')
                put(*['move.l #%d,-(%%sp)' % (4 * K << 16 | hoff(h)), 'jsr recclh', 'addq.l #4,%sp'] if byP
                    else ['clr.l %d(%%a5)' % (BM + hoff(h))])
                put('jsr keeps')
        elif op == 'endseterr':
            _, byP, K, h, id = i
            put('move.l #%d,-(%%sp)' % (4 * K << 16 | hoff(h)), 'pea H%d_%d(%%pc)' % (k, handler[id]), 'jsr recend',
                'addq.l #8,%sp')
        elif op in ('gosub', 'call'):
            x = new()
            ask(no=x)
            put('cmpi.w #%d,count' % CALM, 'jbcc ' + x)
            ev('c', i[2])
            if op == 'call':
                put('jsr P%d_%d' % (k, i[1]), 'jsr keepd0')
            else:
                if chk:
                    put('move.l -4(%a4),-(%sp)', 'move.l %sp,-4(%a4)')
                put('jbsr ' + L(i[1]), 'jsr keepsall')
            ev('r')
            mark(x)
        elif op in ('return', 'popgosub'):
            test, K = (i[1], i[2]) if op == 'return' else (i[2], i[3])
            put('jsr setregs')
            if test and (K or op == 'popgosub' and not chk):
                put('move.w #%d,-(%%sp)' % (4 * K), 'jsr reccall', 'addq.l #2,%sp')
                test = False
            if op == 'return' and chk:
                put(*['jsr recret'] if test else ['move.l 4(%sp),-4(%a4)', 'move.l (%sp),4(%sp)', 'addq.l #4,%sp'])
                put('rts')
            elif op == 'return':
                if test:
                    x = new()
                    put('cmpa.l -32768(%a5),%sp', 'jbcs ' + x, 'jmp recdrop')
                    mark(x)
                put('rts')
            else:
                if chk:
                    put(*['jsr recpop'] if test else ['move.l 4(%sp),-4(%a4)', 'addq.l #8,%sp'])
                else:
                    put('addq.l #4,%sp')
                put('jsr keepsall')
                ev('g', i[1])
        elif op == 'pret':
            b = c.bodies[q]
            put('jsr setregs')
            if b.subs and nstore:
                put('jsr recproc')
            if b.N == 1:
                one(at(0))
            elif b.N:
                many(at(b.N - 1), b.N)
            if b.N:
                put('move.l %d(%%a4),-32760(%%a5)' % -HEAD)
            put('unlk %a4', 'rts')
        elif op == 'end':
            put('jsr recall')
            ev('end')
            put('jmp finished')
    mark(L(len(c.code)))
    put('.even')
    mark('Q%d' % k)
    put('.byte ' + ','.join(map(str, m.env.notes + [0])), '.even')
    mark('N%d' % k)
    put('.byte ' + ','.join(map(str, getattr(m, 'needs', []) + [0])), '.even')
    return 'M%d:\n' % k + '\n'.join(out) + '\n', '\t.long M%d,Q%d,%d,%d,%d,N%d\n' % (
        k, k, int(chk) | (k & 1) << 2, 4 * main.N << 16 | 4 * nstore, hend << 16 | hsize, k)


FRAME = r'''
        .text
begin:  movem.l %%d2-%%d7/%%a2-%%a6,-(%%sp)
        movea.l 4.w,%%a6
        suba.l  %%a1,%%a1
        jsr     -294(%%a6)               | FindTask
        movea.l %%d0,%%a0
        move.l  #trap,50(%%a0)           | its trap handler
        lea     dosname,%%a1
        moveq   #0,%%d0
        jsr     -552(%%a6)               | OpenLibrary
        move.l  %%d0,dosbase
        move.l  #buffer,point
        lea     table,%%a0
next:   move.l  %%a0,atnow
        movem.l (%%a0),%%d1-%%d6
        tst.l   %%d1
        beq     over
        move.l  %%d2,answers
        move.l  %%d6,needs
        clr.w   count
        move.l  %%sp,keepsp
        lea     vars,%%a1
        move.w  #3999,%%d0
1:      clr.l   (%%a1)+
        dbf     %%d0,1b
        lea     vars+32768,%%a5
        suba.l  %%a4,%%a4
        link    %%a4,#-8
        clr.l   -4(%%a4)
        clr.l   -8(%%a4)
        move.l  %%sp,%%d7
        move.l  %%d5,-(%%sp)
        move.l  %%d4,-(%%sp)
        move.l  %%d4,%%d0
        swap    %%d0
        lea     vars+16,%%a1
        adda.w  %%d0,%%a1                 | behind the places of the main program
        move.l  %%a1,mainblock
        move.l  %%d5,%%d0
        swap    %%d0
        lea     (%%a1,%%d0.w),%%a2
        move.l  %%a2,-(%%sp)
        move.l  %%a1,-(%%sp)
        move.l  %%d7,-(%%sp)
        move.l  #broke,-(%%sp)
        clr.l   -(%%sp)
        clr.l   -(%%sp)
        move.l  #sethook,-(%%sp)
        move.l  %%d3,-(%%sp)
        jsr     recinit
        lea     40(%%sp),%%sp
        movea.l %%d1,%%a0
        jmp     (%%a0)
over:   movem.l (%%sp)+,%%d2-%%d7/%%a2-%%a6
        moveq   #0,%%d0
        rts
ctrl:   jmp     recctrlc
broke:  move.l  #0x%(break)02x000000,-(%%sp)
        jsr     event
finished:                               | nothing may be left
        move.l  mainblock,%%d0
        cmp.l   vars+4,%%d0
        bne.s   1f
        moveq   #-1,%%d0
        cmp.l   vars+8,%%d0
        beq.s   limit
1:      move.l  #0x%(chain)02x000000,%%d0
        bsr     store
limit:  lea     vars+32768,%%a5
        jsr     recfinit
        move.l  #0x%(next)02x000000,%%d0
        bsr     store
        movea.l keepsp,%%sp
        movea.l dosbase,%%a6
        jsr     -60(%%a6)                | Output
        move.l  %%d0,%%d1
        move.l  #buffer,%%d2
        move.l  point,%%d3
        sub.l   %%d2,%%d3
        move.l  %%d2,point
        jsr     -48(%%a6)                | Write
        movea.l atnow,%%a0
        lea     24(%%a0),%%a0
        bra     next
report: move.l  %%d0,-(%%sp)
        move.l  #0x%(report)02x000000,-(%%sp)
        jsr     event
        jsr     word
        bra     limit                   | with nothing waiting the chain is left as it is
| 4(sp) = the event; keeps all registers
event:  move.l  %%d0,-(%%sp)
        cmpi.w  #%(LIMIT)d,count
        bcc     limit
        addq.w  #1,count
        move.l  8(%%sp),%%d0
        bsr     store
        move.l  (%%sp)+,%%d0
        move.l  (%%sp)+,(%%sp)
        rts
word:   move.l  %%d0,-(%%sp)
        move.l  8(%%sp),%%d0
        bsr.s   store
        move.l  (%%sp)+,%%d0
        rts
store:  move.l  %%a0,-(%%sp)
        movea.l point,%%a0
        move.l  %%d0,(%%a0)+
        move.l  %%a0,point
        movea.l (%%sp)+,%%a0
        rts
answer: movea.l answers,%%a0
        moveq   #0,%%d0
        move.b  (%%a0)+,%%d0
        move.l  %%a0,answers
        tst.l   %%d0
        rts
needed: movea.l needs,%%a0               | the answer of live
        move.b  (%%a0)+,%%d1
        move.l  %%a0,needs
        cmp.b   %%d0,%%d1
        bne     2f
        rts
spoil:  move.l  #0x0bad0bad,%%d0         | what a deferred statement may do to the registers
        move.l  %%d0,%%d1
        move.l  %%d0,%%d2
        move.l  %%d0,%%d3
        movea.l %%d0,%%a0
        movea.l %%d0,%%a1
        movea.l %%d0,%%a2
        movea.l %%d0,%%a3
        rts
setregs: move.w count,was
        movem.l known,%%d0-%%d7/%%a0-%%a3/%%a6
        rts
keeps:  movem.l %%d0-%%d7/%%a0-%%a3/%%a6,seen  | the end of a block: d0, or all if nothing has run
        cmpi.l  #0x12345600,seen
        bne.s   2f
        bra.s   4f
keepsall: movem.l %%d0-%%d7/%%a0-%%a3/%%a6,seen | a Return: all if nothing has run
4:      move.w  was,%%d0
        cmp.w   count,%%d0
        bne.s   3f
        lea     known,%%a0
        lea     seen,%%a1
        moveq   #12,%%d0
1:      cmpm.l  (%%a0)+,(%%a1)+
        bne.s   2f
        dbf     %%d0,1b
3:      rts
2:      move.l  #0x%(registers)02x000000,%%d0
        bra     store
keepd0: cmpi.l  #0x12345600,%%d0         | the end of a procedure: d0
        bne.s   2b
        rts
sethook: move.l %%a0,hook
        rts
trap:   addq.l  #4,%%sp                  | as errtraplib
        .if     %(cd)d
        movem.l %%a0-%%a1/%%a5,-(%%sp)     | the CD's: to direct, with the stack pointer of the newest handler
        lea     vars+32768,%%a5
        move    %%usp,%%a0
        moveq   #0,%%d1
        jsr     handler
        beq.s   3f
        movea.l %%d1,%%a0
        movea.l 8(%%a0),%%a0
        move    %%a0,%%usp
        move.l  #direct,%%d1
3:      movem.l (%%sp)+,%%a0-%%a1/%%a5
        bra.s   1f
        .endif
        pea     1f
        move.l  hook,-(%%sp)
        rts
1:      tst.l   %%d1
        bne.s   2f
        move.l  #report,%%d1
2:      move.l  %%d1,2(%%sp)
        rte
dosname: .asciz "dos.library"
        .even
known:  .long   0x12345600,0x12345601,0x12345602,0x12345603,0x12345604,0x12345605,0x12345606,0x12345607
        .long   0x12345608,0x12345609,0x1234560a,0x1234560b,0x1234560c
'''
SPACE = '''
        .bss
        .even
seen:   .space 52
hook:   .space 4
dosbase: .space 4
point:  .space 4
atnow:  .space 4
answers: .space 4
needs:  .space 4
keepsp: .space 4
mainblock: .space 4
count:  .space 2
was:    .space 2
vars:   .space 20000
buffer: .space 4000
'''


def words(trace):
    """The trace of the model as the program writes it."""
    out = []
    for e in trace:
        out.append(EV[e[0]] << 24 | (e[1] if e[0] in WITH_ID else 0))
        if e[0] in ('H', 'report'):
            out.append(int(e[-1][1:]))
    return out


def text(out):
    r, i = [], 0
    while i < len(out):
        k = NAME.get(out[i] >> 24, '?')
        r.append(k + (str(out[i] & 0xffffff) if k in WITH_ID else ''))
        i += 1
        if k in ('H', 'report') and i < len(out):
            r[-1] += '(%d)' % out[i]
            i += 1
    return ' '.join(r)


def batch(todo, how=''):
    """todo: [(name, program)]: how many were compared, and the differences."""
    code, table, want = [], [], []
    for name, p in todo:
        keep = dict(program.CHANCE)
        if p.script is None:            # asked at other places: a store of eight blocks is not in the model
            program.CHANCE['e:nomem-defer'] = program.CHANCE['e:nomem-seterr'] = 0
        try:
            m = (Cd if how == 'cd' else Places)(p)
            m.go()
            w = words(m.trace)
            made = translate(len(want), m)
        except (chain.Crash, Invalid, RecursionError):
            continue                    # no program, or its stack is wrong
        finally:
            program.CHANCE.update(keep)
        if made:
            code.append(made[0])
            table.append(made[1])
            want.append((name, p, w))
    with tempfile.TemporaryDirectory(dir=WORK) as d:
        with open(d + '/t.s', 'w') as f:
            runtime = open(here + '/runtime.s').read()
            if how == 'nomem':
                assert runtime.count('jsr     -198(%a6)') == 1
                runtime = runtime.replace('jsr     -198(%a6)', 'moveq   #0,%d0')
            f.write(FRAME % dict(EV, LIMIT=LIMIT, cd=how == 'cd') + runtime + '\n' + ''.join(code)
                    + '\t.even\ntable:\n' + ''.join(table) + '\t.long 0,0,0,0,0,0\n' + SPACE)
        r = subprocess.run(['m68k-amigaos-gcc', '-m68000', '-nostdlib', '-nostartfiles', '-x', 'assembler', d + '/t.s',
                            '-o', d + '/t'], capture_output=True, text=True)
        if r.returncode:
            raise RuntimeError('\n'.join(r.stderr.splitlines()[:20]))
        r = subprocess.run(['volamos', d + '/t'], capture_output=True, timeout=60)
    have = struct.unpack('>%dL' % (len(r.stdout) // 4), r.stdout[:len(r.stdout) // 4 * 4])
    runs, one = [], []
    for x in have:
        if x == EV['next'] << 24:
            runs.append([1 if how == 'nomem' and 0 < y < 4000 else y for y in one])     # the message
            one = []
        else:
            one.append(x)
    bad = [(program.size(p), name, listing(p), text(w), text(got))
           for (name, p, w), got in zip(want, runs) if got != w]
    if len(runs) < len(want):
        name, p, w = want[len(runs)]
        bad.append((0, name, listing(p), text(w), 'does not end: ' + text(one) + r.stderr.decode(errors='replace')[-300:]))
    return len(runs), bad


def sound(kind, p):
    """No For with values on the stack is left without Pop For: behind that the stack is wrong."""
    keep = dict(program.CHANCE)
    program.CHANCE['e:nomem-defer'] = program.CHANCE['e:nomem-seterr'] = 0
    try:
        if kind in ('wild', 'flat'):
            return wild.compare(p)[0] != 'no program'
        return run.compare(p, None, kind)[0] is None
    finally:
        program.CHANCE.update(keep)


def make(a):
    kind, first, n, how = a
    out = []
    for s in range(first, first + n):
        try:
            p = getattr(wild, kind)(s) if kind in ('wild', 'flat') else generate(s, False, kind)
        except Invalid:
            continue
        if sound(kind, p):
            out.append(('%s %d' % (kind, s), p))
    return batch(out, how)


def by_hand():
    out = []
    for name, p, _ in scenarios.SPEC + scenarios.DIRECT:
        scenarios.own(p)
        if not any('nomem' in k[0] for k in p.script or {}):
            out.append((name, p))
    return batch(out)


def no_memory():
    """The ninth block of a recursion finds no memory: the Defer runs at once, then the error."""
    from scenarios import P, B, D, H, If, L, END, RET, call, goto, gosub, s
    nine = {('e:nomem-defer', 2): {9}}
    return batch([
        ('a Defer', P([H(1, END), gosub('u')], {'u': [D(2), gosub('u')]}, script=nine)),
        ('a Defer, its place looked for', P([H(1, END), gosub('u')],
         {'u': [L(8), D(2), ['if', 77, B('If', goto(8)), None], gosub('u')]}, script={**nine, ('branch', 77): False})),
        ('a Defer in a block, no handler', P([D(1), gosub('u')], {'u': [If(D(2), gosub('u'))]}, script=nine)),
        ('a Defer behind a procedure', P([H(1, END), call('P')], {'u': [D(2), gosub('u')]},
         {'P': [D(3), gosub('u')]}, script=nine)),
        ('a SetErr, that of the eighth call takes it', P([H(1, END), gosub('u')], {'u': [H(2, s(3), RET), gosub('u')]},
         script={('e:nomem-seterr', 2): {9}})),
    ], 'nomem')


def main():
    if not WORK:
        sys.exit(__doc__)
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 2000
    first = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    bad = []
    for what, f in ('by hand', by_hand), ('no memory', no_memory):
        done, b = f()
        bad += b
        print('%-16s %7d programs, %d differ' % (what, done, len(b)))
    with Pool(max(1, os.cpu_count() // 2)) as pool:
        for kind in ('random', 'sparse', 'jumps', 'ons', 'wild', 'flat', 'random cd', 'jumps cd'):
            total = some = 0
            kind, _, how = kind.partition(' ')
            for d, b in pool.imap(make, [(kind, s, min(100, first + n - s), how) for s in range(first, first + n, 100)]):
                total += d
                some += len(b)
                bad += b
            print('%-16s %7d programs, %d differ' % (kind + (', the CD' if how else ''), total, some), flush=True)
    for size, name, t, want, got in sorted(bad)[:3]:
        print('\n---- %s\n%s\n; model:     %s\n; prototype: %s' % (name, t, want, got))
    print('\n' + ('FAILED' if bad else 'OK'))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
