"""Host model of form Gr (round 8): a mini compiler for BASIC-like programs
and a runtime with a cell-accurate stack (one cell = one long).

Addresses grow downwards; here the stack is a list and 'depth' = len(stack).
  address condition P <= A7   <=>  dP >= dA
  address condition P <  A7   <=>  dP >  dA
  "live at an error" A7 <= P  <=>  dA >= dP

Options (the form as written and the variants):
  checked      runtime error checking (chklayout): Gosub pushes head+ret, For an entry
  popg         test behind Pop Gosub: 'same' (the Return's test of that mode) or 'strict'
  dropbound    drop removes while P <= A7-at-drop-entry ('a7') or with the inline test's own
               condition evaluated at the inline test ('inline')
  fortest      test (P < A7) behind every For end / Pop For (F's finding, not in the form)
  seltest      the same behind every Select pop
  own          'K' (P <= A7 + bytes of open blocks, the form) or 'a7' (P <= A7)
  popremove    'single' (removal at a Pop only if a SetErr stands before it) or
               'repeat' (second pass: removal if the block has a SetErr anywhere)
  asmrts       'asmrts' statements skip the test (assembler RTS)
"""
import random

CELL = ('cell',)


class Abort(Exception):
    pass


class CompileError(Exception):
    pass


# ------------------------------------------------------------------ compiler

def has_seterr(body):
    for s in body:
        if s[0] == 'seterr':
            return True
        for x in s[1:]:
            if isinstance(x, list):
                if x and isinstance(x[0], tuple):
                    if has_seterr(x):
                        return True
                else:
                    for y in x:
                        if isinstance(y, list) and has_seterr(y):
                            return True
    return False


class Compiler:
    def __init__(self, opts):
        self.o = opts
        self.code = []
        self.labels = {}
        self.blocks = []        # open blocks: dict
        self.bid = 0
        self.gotos = []

    def emit(self, *ins):
        self.code.append(list(ins))
        return len(self.code) - 1

    def depth(self):
        return len(self.blocks)

    def K(self):
        return sum(b['cells'] for b in self.blocks)

    def marks(self):
        return [b for b in self.blocks if b.get('popped')]

    def restore(self, before):
        for b in self.blocks:
            if b.get('popped') and b not in before:
                b['popped'] = False
                b['cells'] = b['cells_saved']

    def open(self, kind, cells, body_for_repeat=None):
        self.bid += 1
        b = {'kind': kind, 'id': self.bid, 'cells': cells, 'seen': False, 'popped': False,
             'has': False}
        if body_for_repeat is not None:
            b['has'] = has_seterr(body_for_repeat)
        self.blocks.append(b)
        return b

    def forchain(self):
        return tuple(b['id'] for b in self.blocks if b['kind'] == 'for')

    def end_removal(self, b):
        if b['seen']:
            self.emit('blockrm', self.depth(), self.K())

    def stmt(self, s):
        o = self.o
        op = s[0]
        if op in ('err', 'clrerr', 'errfail', 'end', 'nop', 'ret', 'popgosub', 'asmrts'):
            if op == 'clrerr':
                self.emit('clrerr', self.depth(), self.K())
            else:
                self.emit(op)
        elif op == 'label':
            self.labels[s[1]] = (len(self.code), self.forchain(), self.depth())
        elif op == 'goto':
            i = self.emit('goto', s[1])
            self.gotos.append((i, self.forchain()))
        elif op == 'gosub':
            self.emit('gosub', s[1])
        elif op == 'seterr':
            for b in self.blocks:
                b['seen'] = True
            i = self.emit('seterr', self.depth(), self.K(), None)
            before = self.marks()
            self.body(s[1])
            self.restore(before)
            self.code[i][3] = len(self.code)
        elif op == 'if':
            then, els = s[1], s[2]
            br = self.emit('ifbr', None)
            before = self.marks()
            b = self.open('if', 0)
            self.body(then)
            self.end_removal(b)
            self.blocks.pop()
            self.restore(before)
            if els is None:
                self.code[br][1] = len(self.code)
            else:
                jmp = self.emit('jmp', None)
                self.code[br][1] = len(self.code)
                b = self.open('if', 0)
                self.body(els)
                self.end_removal(b)
                self.blocks.pop()
                self.restore(before)
                self.code[jmp][1] = len(self.code)
        elif op == 'while':
            top = len(self.code)
            br = self.emit('whilebr', None)
            before = self.marks()
            b = self.open('while', 0)
            self.body(s[1])
            self.end_removal(b)
            self.blocks.pop()
            self.restore(before)
            self.emit('jmp', top)
            self.code[br][1] = len(self.code)
        elif op == 'repeat':
            top = len(self.code)
            before = self.marks()
            b = self.open('repeat', 0)
            self.body(s[1])
            self.end_removal(b)
            self.blocks.pop()
            self.restore(before)
            self.emit('until', top)
        elif op == 'for':
            nval, body = s[1], s[2]
            cells = nval + (1 if o['checked'] else 0)
            b = self.open('for', cells, body)
            fid = b['id']
            self.emit('forenter', fid, nval)
            jt = self.emit('jmp', None)
            start = len(self.code)
            self.body(body)
            self.code[jt][1] = len(self.code)
            # Next
            nx = self.emit('nextbr', fid, None)
            self.code[nx][2] = start
            self.end_removal(b)
            self.emit('popfor_cells', fid, cells)
            if o['fortest'] and cells:
                self.emit('ftest')
            self.blocks.pop()
        elif op == 'popfor':
            for b in reversed(self.blocks):
                if b['kind'] == 'for' and not b['popped']:
                    break
            else:
                raise CompileError('Next without For')
            b['popped'] = True
            seen = b['seen'] or (o['popremove'] == 'repeat' and b['has'])
            idx = self.blocks.index(b)
            if seen:
                self.emit('blockrm', idx + 1, self.K())
            self.emit('popfor_cells', b['id'], b['cells'])
            # the popped loop's cells are gone for the code that follows
            if o['fortest'] and b['cells']:
                self.emit('ftest')
            b['cells_saved'] = b['cells']
            b['cells'] = 0
        elif op == 'restorepop':      # end of a branch holding a Pop For
            for b in self.blocks:
                if b.get('popped'):
                    b['popped'] = False
                    b['cells'] = b['cells_saved']
        elif op == 'select':
            pushed, pre, cases = s[1], s[2], s[3]
            b = self.open('select', 1 if pushed else 0)
            if pushed:
                self.emit('selpush')
            self.body(pre)
            if pushed:
                self.end_removal_select(b)
                self.emit('selpop')
                b['cells'] = 0
                if o['seltest']:
                    self.emit('ftest')
            ends = []
            for cb in cases:
                b['section'] = b.get('section', 0) + 1
                nb = self.emit('casebr', None)
                before = self.marks()
                self.body(cb)
                self.restore(before)
                self.end_removal(b)
                ends.append(self.emit('jmp', None))
                self.code[nb][1] = len(self.code)
            for j in ends:
                self.code[j][1] = len(self.code)
            self.blocks.pop()
        elif op == 'popif':
            pass
        else:
            raise ValueError(op)

    def end_removal_select(self, b):
        if b['seen'] and self.o.get('precase', True):
            self.emit('blockrm', self.depth(), self.K())

    def body(self, stmts):
        for s in stmts:
            self.stmt(s)

    def compile(self, main, subs):
        self.body(main)
        self.emit('end')
        for name, body in subs:
            self.labels[name] = (len(self.code), (), 0)
            self.body(body)
        self.emit('end')
        for ins in self.code:
            if ins[0] == 'gosub' and ins[1] not in self.labels:
                raise CompileError('label')
        for i, chain in self.gotos:
            t = self.labels.get(self.code[i][1])
            if t is None:
                raise CompileError('label')
            tc = t[1]
            n = min(len(tc), len(chain))
            if tc[:n] != chain[:n]:
                raise CompileError('Goto from one For loop into another')
        return self


# ------------------------------------------------------------------ runtime

class Rec:
    __slots__ = ('h', 'dP', 'depth', 'snap', 'call', 'gen', 'taint')

    def __init__(self, h, dP, depth, snap, call, taint=False):
        self.h, self.dP, self.depth, self.snap, self.call = h, dP, depth, snap, call
        self.taint = taint

    def __repr__(self):
        return 'R(h=%d,dP=%d,d=%d,c=%d)' % (self.h, self.dP, self.depth, self.call)


class Machine:
    def __init__(self, prog, opts, rng, maxsteps=400, trace=False):
        self.p = prog
        self.o = opts
        self.rng = rng
        self.stack = []
        self.recs = []
        self.uid = 0
        self.lasttaken = None
        self.maxsteps = maxsteps
        self.events = []      # (step, 'take', h, pc) / violations
        self.violations = []
        self.trace = [] if trace else None
        self.loopvals = {}
        self.exempted = False

    def new(self):
        self.uid += 1
        return self.uid

    def cur_call(self):
        for c in reversed(self.stack):
            if c[0] == 'ret':
                return c[1]
        return 0

    def dA(self):
        return len(self.stack)

    # ---- record operations
    def release(self, r):
        if r is self.lasttaken:
            self.lasttaken = None

    def pop_rec(self):
        r = self.recs.pop()
        self.release(r)
        return r

    def drop(self, bound):
        """remove while P <= A7 (bound = depth of A7)"""
        while self.recs and self.recs[-1].dP >= bound:
            self.pop_rec()

    def own(self, r, K):
        if self.o['own'] == 'K':
            return r.dP >= self.dA() - K
        return r.dP >= self.dA()

    def remove_blocks(self, d, K):
        while self.recs and self.own(self.recs[-1], K) and self.recs[-1].depth >= d:
            self.pop_rec()

    def note_pop(self):
        # "a handler registered after a Goto out of a For without Pop For
        # whose loop then goes on": the exempted case
        if any(r.taint and r.dP > self.dA() for r in self.recs):
            self.exempted = True

    def ftest(self):
        # P < A7  <=>  dP > dA
        if self.recs and self.recs[-1].dP > self.dA():
            self.drop(self.dA() + 1)

    # ---- error
    def error(self, pc, why='err'):
        dA = self.dA()
        while self.recs:
            r = self.recs[-1]
            if dA >= r.dP:
                break
            self.pop_rec()
        if not self.recs:
            self.events.append(('unhandled', pc))
            raise Abort('unhandled')
        r = self.recs[-1]
        self.lasttaken = r
        ok = tuple(self.stack[:r.dP]) == r.snap
        self.events.append(('take', r.h, pc))
        if not ok:
            if (r.taint or self.exempted) and self.o.get('exempt'):
                raise Abort('exempt')
            self.violations.append(('wrongstack', r.h, pc, r.dP, list(r.snap), list(self.stack)))
            raise Abort('wrongstack')
        del self.stack[r.dP:]
        return r.h

    def run(self):
        code = self.p.code
        lab = self.p.labels
        o = self.o
        pc = 0
        steps = 0
        forcount = {}
        try:
            while steps < self.maxsteps:
                steps += 1
                ins = code[pc]
                op = ins[0]
                if self.trace is not None:
                    self.trace.append((pc, tuple(ins), [c[0] for c in self.stack], list(self.recs)))
                npc = pc + 1
                if op == 'end':
                    return 'end'
                elif op == 'nop':
                    pass
                elif op == 'err':
                    if self.rng.random() < 0.8:
                        npc = self.error(pc)
                elif op == 'errfail':
                    if self.lasttaken is not None:
                        i = self.recs.index(self.lasttaken)
                        while len(self.recs) > i:
                            self.pop_rec()
                    if self.events and any(e[0] == 'take' for e in self.events):
                        npc = self.error(pc, 'errfail')
                elif op == 'clrerr':
                    self.remove_blocks(ins[1], ins[2])
                elif op == 'blockrm':
                    self.remove_blocks(ins[1], ins[2])
                elif op == 'seterr':
                    d, K = ins[1], ins[2]
                    self.remove_blocks(d, K)
                    h = pc + 1
                    base = 0
                    for i in range(len(self.stack) - 1, -1, -1):
                        if self.stack[i][0] == 'ret':
                            base = i + 1
                            break
                    self.recs.append(Rec(h, self.dA(), d, tuple(self.stack), self.cur_call(),
                                         taint=(self.dA() != base + K)))
                    npc = ins[3]
                elif op == 'ftest':
                    self.ftest()
                elif op == 'goto':
                    t = lab[ins[1]][0]
                    npc = t
                elif op == 'jmp':
                    npc = ins[1]
                elif op == 'gosub':
                    if len(self.stack) > 24:
                        raise Abort('deep')
                    u = self.new()
                    if o['checked']:
                        self.stack.append(('head', u))
                    self.stack.append(('ret', u, pc + 1))
                    npc = lab[ins[1]][0]
                elif op in ('ret', 'asmrts'):
                    st = self.stack
                    if o['checked']:
                        if not (len(st) >= 2 and st[-1][0] == 'ret' and st[-2][0] == 'head'):
                            if op == 'asmrts':
                                raise Abort('asmrts-bad')
                            # gosubret: "Return without Gosub", a runtime error
                            npc = self.error(pc, 'rwg')
                            pc = npc
                            continue
                        if op == 'asmrts':
                            ret = st.pop()
                            npc = ret[2]
                        else:
                            ret = st.pop()
                            st.pop()
                            st.append(ret)          # gosubret: moved up one long
                            self.ret_test(checked=True)
                            st.pop()
                            npc = ret[2]
                    else:
                        if not (st and st[-1][0] == 'ret'):
                            raise Abort('crash-ret')
                        if op == 'ret':
                            self.ret_test(checked=False)
                        ret = st.pop()
                        npc = ret[2]
                elif op == 'popgosub':
                    st = self.stack
                    if o['checked']:
                        if not (len(st) >= 2 and st[-1][0] == 'ret' and st[-2][0] == 'head'):
                            npc = self.error(pc, 'rwg')
                            pc = npc
                            continue
                        st.pop()
                        st.pop()
                    else:
                        if not (st and st[-1][0] == 'ret'):
                            raise Abort('crash-pop')
                        st.pop()
                    self.popg_test()
                elif op == 'ifbr' or op == 'whilebr' or op == 'casebr':
                    if self.rng.random() < 0.5:
                        npc = ins[1]
                elif op == 'until':
                    if self.rng.random() < 0.4:
                        npc = ins[1]
                elif op == 'forenter':
                    fid, nval = ins[1], ins[2]
                    u = self.new()
                    if o['checked']:
                        self.stack.append(('fent', fid, u))
                    for k in range(nval):
                        self.stack.append(('val', fid, u))
                elif op == 'nextbr':
                    fid = ins[1]
                    st = self.stack
                    cells = self.cells_of(fid)
                    if not self.for_on_top(fid):
                        if o['checked']:
                            npc = self.error(pc, 'nwf')
                            pc = npc
                            continue
                        if cells:
                            raise Abort('crash-next')
                    forcount[fid] = forcount.get(fid, 0) + 1
                    if forcount[fid] < 6 and self.rng.random() < 0.45:
                        npc = ins[2]
                    else:
                        forcount[fid] = 0
                elif op == 'popfor_cells':
                    fid, cells = ins[1], ins[2]
                    if cells:
                        if not self.for_on_top(fid):
                            if o['checked']:
                                npc = self.error(pc, 'nwf')
                                pc = npc
                                continue
                            raise Abort('crash-popfor')
                        del self.stack[-cells:]
                        self.note_pop()
                elif op == 'selpush':
                    self.stack.append(('sel', self.new()))
                elif op == 'selpop':
                    if not (self.stack and self.stack[-1][0] == 'sel'):
                        raise Abort('crash-selpop')
                    self.stack.pop()
                    self.note_pop()
                else:
                    raise ValueError(op)
                pc = npc
            return 'limit'
        except Abort as e:
            return str(e)

    def cells_of(self, fid):
        for ins in self.p.code:
            if ins[0] == 'popfor_cells' and ins[1] == fid:
                return ins[2]
        return 0

    def for_on_top(self, fid):
        cells = self.cells_of(fid)
        if not cells:
            return True
        st = self.stack
        if len(st) < cells:
            return False
        u = st[-1]
        if u[0] not in ('val', 'fent') or u[1] != fid:
            return False
        return all(c[0] in ('val', 'fent') and c[1] == fid and c[2] == u[2] for c in st[-cells:])

    def ret_test(self, checked):
        if not self.recs or self.o.get('retbranch') == 'none':
            return
        dA = self.dA()
        top = self.recs[-1].dP
        # unchecked: P <= A7 (bcc); checked (the brief): P < A7 (bhi)
        jump = (top > dA) if (checked and self.o.get('retbranch', 'brief') == 'brief') else (top >= dA)
        if jump:
            self.drop(dA if self.o['dropbound'] == 'a7' else (dA + 1 if checked and self.o.get('retbranch', 'brief') == 'brief' else dA))

    def popg_test(self):
        if not self.recs or self.o['popg'] == 'none':
            return
        dA = self.dA()
        top = self.recs[-1].dP
        checked = self.o['checked']
        if self.o['popg'] == 'strict':
            jump = top > dA
        else:
            # the Return's test of this mode
            jump = (top > dA) if checked else (top >= dA)
        if jump:
            if self.o['dropbound'] == 'a7':
                # jsr drop: A7 inside drop is one long deeper
                self.drop(dA + 1)
            else:
                # drop repeats the inline condition at its caller's level
                strict = self.o['popg'] == 'strict' or checked
                self.drop(dA + 1 if strict else dA)


def compile_prog(main, subs, opts):
    return Compiler(opts).compile(main, subs)


DEFAULT = dict(checked=False, popg='strict', dropbound='a7', fortest=True, seltest=True,
               own='K', popremove='repeat', retbranch='brief')


def opts(**kw):
    d = dict(DEFAULT)
    d.update(kw)
    return d


def dump(prog):
    lines = []
    inv = {}
    for n, v in prog.labels.items():
        inv.setdefault(v[0], []).append(n)
    for i, ins in enumerate(prog.code):
        for n in inv.get(i, []):
            lines.append('.%s' % n)
        lines.append('  %3d %s' % (i, ' '.join(str(x) for x in ins)))
    return '\n'.join(lines)
