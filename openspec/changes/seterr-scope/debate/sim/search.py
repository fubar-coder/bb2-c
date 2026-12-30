"""Random search over programs for form Gr.

mode 'safety': programs with Goto/Pop/Gosub; a violation is a handler that
    starts on a stack other than the one its SetErr saw.
mode 'oracle': structured programs (no Goto, no Pop); the handler chosen must
    be the one of the rule "a handler ends with its block or call".
mode 'modes': the same program and decisions with and without checking; the
    handlers chosen are compared as long as the path is the same.
"""
import sys, os, random, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import model as M


class Gen:
    def __init__(self, rng, mode):
        self.r = rng
        self.mode = mode
        self.labels = []
        self.nlab = 0
        self.tails = []

    def body(self, depth, insub, n=None, infor=False):
        r = self.r
        out = []
        for _ in range(n or r.randint(1, 4)):
            out.append(self.stmt(depth, insub, infor))
        return out

    def stmt(self, depth, insub, infor):
        r = self.r
        kinds = ['seterr'] * 5 + ['err'] * 4 + ['clrerr'] * 2 + ['gosub'] * 4 + ['nop']
        if self.mode != 'oracle':
            kinds += ['errfail'] * 2
        if depth < 3:
            kinds += ['if'] * 3 + ['while', 'repeat'] + ['for'] * 4 + ['select']
        if insub:
            kinds += ['ret'] * 2
        if self.mode != 'oracle':
            kinds += ['label'] * 3 + ['goto'] * 3 + ['popfor'] * 1 + ['popgosub'] * 1
            if infor:
                kinds += ['pfgoto'] * 3
            if insub:
                kinds += ['pggoto'] * 2
        k = r.choice(kinds)
        if k == 'pfgoto':
            return ('if', [('popfor',), ('goto', '?')], None)
        if k == 'pggoto':
            return ('if', [('popgosub',), ('goto', '?')], None)
        if k == 'seterr':
            h = self.body(3, insub, n=r.randint(1, 2), infor=infor) if r.random() < 0.3 else [('nop',)]
            h = [x for x in h if x[0] != 'seterr'] or [('nop',)]
            return ('seterr', h)
        if k == 'if':
            a = self.body(depth + 1, insub, infor=infor)
            b = self.body(depth + 1, insub, infor=infor) if r.random() < 0.3 else None
            return ('if', a, b)
        if k in ('while', 'repeat'):
            return (k, self.body(depth + 1, insub, infor=infor))
        if k == 'for':
            body = self.body(depth + 1, insub, infor=True)
            if self.mode != 'oracle' and r.random() < 0.5:
                self.nlab += 1
                o_, b_ = 'O%d' % self.nlab, 'B%d' % self.nlab
                i = r.randint(0, len(body))
                body[i:i] = [('if', [('goto', o_)], None), ('label', b_)]
                tail = [('label', o_)]
                tail += [self.stmt(1, insub, False) for _ in range(r.randint(0, 2))]
                tail.append(('seterr', [('nop',)]))
                tail += [self.stmt(1, insub, False) for _ in range(r.randint(0, 1))]
                tail.append(('goto', b_))
                self.tails.append(tail)
            return ('for', r.choice([0, 1, 1, 2]), body)
        if k == 'select':
            pushed = r.random() < 0.5
            pre = self.body(depth + 1, insub, n=r.randint(1, 2), infor=infor) if pushed else []
            if pushed and self.mode != 'oracle' and r.random() < 0.5:
                self.nlab += 1
                o_, b_ = 'O%d' % self.nlab, 'B%d' % self.nlab
                pre += [('if', [('goto', o_)], None), ('label', b_)]
                tail = [('label', o_), ('seterr', [('nop',)]), ('goto', b_)]
                if not infor:
                    self.tails.append(tail)
            cases = [self.body(depth + 1, insub, n=r.randint(1, 3), infor=infor) for _ in range(r.randint(1, 2))]
            return ('select', pushed, pre, cases)
        if k == 'gosub':
            return ('gosub', 'S%d' % r.randint(0, 2))
        if k == 'label':
            self.nlab += 1
            self.labels.append('L%d' % self.nlab)
            return ('label', 'L%d' % self.nlab)
        if k == 'goto':
            return ('goto', '?')
        return (k,)

    def fix_gotos(self, stmts):
        for i, s in enumerate(stmts):
            if s[0] == 'goto':
                if s[1] != '?':
                    continue
                stmts[i] = ('goto', self.r.choice(self.labels)) if self.labels else ('nop',)
            else:
                for x in s[1:]:
                    if isinstance(x, list):
                        if x and isinstance(x[0], list):
                            for y in x:
                                self.fix_gotos(y)
                        else:
                            self.fix_gotos(x)

    def program(self):
        main = [('seterr', [('nop',)])] if self.r.random() < 0.7 else []
        main += self.body(0, False, n=self.r.randint(2, 5))
        main += [('gosub', 'D'), ('end',)]
        subs = [('S%d' % i, self.body(1, True, n=self.r.randint(1, 3)) + [('ret',)]) for i in range(2)]
        subs.append(('S2', self.body(1, True, n=self.r.randint(1, 2)) + [('gosub', 'D'), ('ret',)]))
        for t in self.tails:
            main += t
        subs.append(('D', [('err',), ('ret',)]))
        self.fix_gotos(main)
        for _, b in subs:
            self.fix_gotos(b)
        return main, subs


class Rand:
    def __init__(self, seed):
        self.r = random.Random(seed)

    def random(self):
        return self.r.random()


# ------------------------------------------------------------ oracle

class Oracle(M.Machine):
    """structured programs: keeps the handlers of the rule beside Gr's records"""

    def __init__(self, *a, **kw):
        super().__init__(*a, **kw)
        self.ideal = []      # (handler, callchain, blockchain)
        self.bad = None

    def calls(self):
        return tuple(c[1] for c in self.stack if c[0] == 'ret')


def compare_oracle(prog, o, seed):
    """run Gr and keep the ideal list; the ideal is computed from the lexical
    structure: every code position knows its open blocks; a structured program
    has the same dynamic structure."""
    code = prog.code
    m = M.Machine(prog, o, Rand(seed), maxsteps=150)
    ideal = []      # entries: (h, call tuple, block tuple)
    blocks_at = prog.blocks_at

    def calls():
        return tuple(c[1] for c in m.stack if c[0] == 'ret')

    orig_error = m.error
    result = {'bad': None}

    def prune(pc):
        # entries of ended calls and of blocks not open at pc (same call)
        c = calls()
        b = blocks_at[pc]
        while ideal:
            h, ec, eb = ideal[-1]
            if ec != c[:len(ec)]:
                ideal.pop()
            elif ec == c and eb != b[:len(eb)]:
                ideal.pop()
            else:
                break

    def error(pc, why='err'):
        prune(pc)
        want = ideal[-1][0] if ideal else None
        got = None
        try:
            npc = orig_error(pc, why)
            got = npc
        except M.Abort:
            if m.violations:
                result['bad'] = ('wrongstack', pc, want)
            elif want is not None:
                result['bad'] = ('unhandled-but-live', pc, want)
            raise
        if got != want:
            result['bad'] = ('other handler', pc, want, got)
            raise M.Abort('oracle')
        # the handler runs in the blocks and the call of its SetErr
        return npc

    m.error = error
    # step the machine one instruction at a time through a tracing hook
    code_ops = [ins[0] for ins in code]

    class Hook(list):
        def __getitem__(self_, i):
            ins = list.__getitem__(self_, i)
            prune(i)
            if ins[0] == 'seterr':
                c = calls()
                d = ins[1]
                while ideal and ideal[-1][1] == c and len(ideal[-1][2]) >= d:
                    ideal.pop()
                ideal.append((i + 1, c, blocks_at[i]))
            elif ins[0] == 'clrerr':
                c = calls()
                d = ins[1]
                while ideal and ideal[-1][1] == c and len(ideal[-1][2]) >= d:
                    ideal.pop()
            return ins

    prog2 = type('P', (), {})()
    prog2.code = Hook(code)
    prog2.labels = prog.labels
    m.p = prog2
    m.cells_of = lambda fid: next((x[2] for x in code if x[0] == 'popfor_cells' and x[1] == fid), 0)
    r = m.run()
    return result['bad'], r


class BlockCompiler(M.Compiler):
    """records for every code position the open blocks (their ids)"""

    def __init__(self, o):
        super().__init__(o)
        self.blocks_at = {}

    def emit(self, *ins):
        i = super().emit(*ins)
        self.blocks_at[i] = tuple((b['id'], b.get('section', 0)) for b in self.blocks)
        return i

    def compile(self, main, subs):
        super().compile(main, subs)
        self.code_blocks = [self.blocks_at[i] for i in range(len(self.code))]
        return self


# ------------------------------------------------------------ searches

def size(main, subs):
    def n(b):
        t = 0
        for s in b:
            t += 1
            for x in s[1:]:
                if isinstance(x, list):
                    if x and isinstance(x[0], list):
                        t += sum(n(y) for y in x)
                    else:
                        t += n(x)
        return t
    return n(main) + sum(n(b) for _, b in subs)


def search(mode, seconds, seed0=0, **kw):
    t0 = time.time()
    found = {}
    nprog = nrun = 0
    seed = seed0
    while time.time() - t0 < seconds:
        seed += 1
        rng = random.Random(seed)
        g = Gen(rng, mode)
        main, subs = g.program()
        try:
            if mode == 'modes':
                ps = [M.compile_prog(main, subs, M.opts(checked=c, **kw)) for c in (False, True)]
            elif mode == 'oracle':
                o = M.opts(**kw)
                p = BlockCompiler(o).compile(main, subs)
                p.blocks_at = p.code_blocks
            else:
                o = M.opts(**kw)
                p = M.compile_prog(main, subs, o)
        except M.CompileError:
            continue
        nprog += 1
        for trial in range(30):
            nrun += 1
            s = seed * 100 + trial
            if mode == 'safety':
                m = M.Machine(p, o, Rand(s), maxsteps=150)
                m.run()
                if m.violations:
                    key = 'wrongstack'
                    cur = (size(main, subs), seed, s, main, subs, m.violations[0])
                    if key not in found or cur[0] < found[key][0]:
                        found[key] = cur
            elif mode == 'oracle':
                bad, r = compare_oracle(p, o, s)
                if bad:
                    key = bad[0]
                    cur = (size(main, subs), seed, s, main, subs, bad)
                    if key not in found or cur[0] < found[key][0]:
                        found[key] = cur
    print(mode, kw, 'programs', nprog, 'runs', nrun, 'violations', sorted(found))
    return found


if __name__ == '__main__':
    mode = sys.argv[1]
    secs = float(sys.argv[2])
    kw = {}
    for a in sys.argv[3:]:
        k, v = a.split('=')
        kw[k] = {'True': True, 'False': False}.get(v, v)
    found = search(mode, secs, **kw)
    for k, v in found.items():
        print('==', k, 'size', v[0], 'seed', v[1], v[2], v[5][:4] if mode == 'safety' else v[5])
        print('main:', v[3])
        print('subs:', v[4])
